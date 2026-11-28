// FBX を読む（ufbx を使う。バイナリ・文字のどちらも）。
//   骨: 骨の属性（LimbNode など）を持つ節。無ければ全部の節。人型の骨は名前と親子で決める。
//   初期姿勢: 節の既定の姿勢（アニメーションを掛けない値）。T ポーズでなくても、合わせ込みは
//             「初期姿勢からの回転」で骨の向きを決めるので、腕や脚の向きは正しく出る。
//   動き: いちばん長いアニメーションを 30 fps で読み取る。節の行列（前回転・ピボット・拡大を
//         含む）を親から順に掛けてワールドにし、回転は 3 本の軸を長さ 1 にして取り出す。
// 座標と単位はファイルのまま（向きと単位の違いは合わせ込みが初期姿勢から決める）。

#include "motion_math.hpp"

#include "ufbx.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <unordered_map>

namespace mdsmotion {
namespace {

bool Fail(std::string* error, const std::string& why) {
    if (error)
        *error = "FBX: " + why;
    return false;
}

Quat RotationOf(const ufbx_matrix& m) {
    Mat3 r;
    for (int c = 0; c < 3; ++c) {
        const Vec3 axis = Normalize({static_cast<float>(m.cols[c].x), static_cast<float>(m.cols[c].y),
                                     static_cast<float>(m.cols[c].z)});
        r.m[0][c] = axis.x;
        r.m[1][c] = axis.y;
        r.m[2][c] = axis.z;
    }
    return ToQuat(r);
}

Vec3 PositionOf(const ufbx_matrix& m) {
    return {static_cast<float>(m.cols[3].x), static_cast<float>(m.cols[3].y), static_cast<float>(m.cols[3].z)};
}

struct SceneDeleter {
    void operator()(ufbx_scene* s) const { ufbx_free_scene(s); }
};

} // namespace

bool ReadFbx(const std::vector<std::uint8_t>& bytes, HumanoidClip* out, std::string* error) {
    ufbx_load_opts opts = {};
    ufbx_error err = {};
    std::unique_ptr<ufbx_scene, SceneDeleter> scene(ufbx_load_memory(bytes.data(), bytes.size(), &opts, &err));
    if (!scene) {
        char buf[512];
        ufbx_format_error(buf, sizeof buf, &err);
        return Fail(error, buf);
    }

    // ---- 骨の節 -------------------------------------------------------------------
    std::vector<const ufbx_node*> nodes;
    for (size_t i = 0; i < scene->nodes.count; ++i) {
        const ufbx_node* n = scene->nodes.data[i];
        if (!n->is_root && n->bone != nullptr)
            nodes.push_back(n);
    }
    if (nodes.empty())
        for (size_t i = 0; i < scene->nodes.count; ++i)
            if (!scene->nodes.data[i]->is_root)
                nodes.push_back(scene->nodes.data[i]);
    if (nodes.empty())
        return Fail(error, "骨がありません");
    std::unordered_map<const ufbx_node*, int> indexOf;
    for (std::size_t i = 0; i < nodes.size(); ++i)
        indexOf[nodes[i]] = static_cast<int>(i);
    std::vector<std::string> names;
    std::vector<int> parents;
    for (const ufbx_node* n : nodes) {
        names.emplace_back(n->name.data, n->name.length);
        int parent = -1;
        for (const ufbx_node* p = n->parent; p != nullptr; p = p->parent) {
            const auto it = indexOf.find(p);
            if (it != indexOf.end()) {
                parent = it->second;
                break;
            }
        }
        parents.push_back(parent);
    }
    const std::vector<int> slot = MapHumanoidJoints(names, parents);

    // ---- アニメーション -----------------------------------------------------------------
    const ufbx_anim_stack* stack = nullptr;
    for (size_t i = 0; i < scene->anim_stacks.count; ++i) {
        const ufbx_anim_stack* s = scene->anim_stacks.data[i];
        if (stack == nullptr || s->time_end - s->time_begin > stack->time_end - stack->time_begin)
            stack = s;
    }
    if (stack == nullptr || stack->anim == nullptr)
        return Fail(error, "アニメーションがありません");
    const double begin = stack->time_begin;
    const double duration = std::max(0.0, stack->time_end - stack->time_begin);

    HumanoidClip clip;
    clip.frameRate = 30.0f;
    clip.frameCount = static_cast<int>(duration * 30.0 + 1e-3) + 1;
    std::vector<int> trackOf(nodes.size(), -1);
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        if (slot[i] < 0)
            continue;
        ClipTrack t;
        t.bone = static_cast<HumanBone>(slot[i]);
        t.restPosition = PositionOf(nodes[i]->node_to_world);
        t.restRotation = RotationOf(nodes[i]->node_to_world);
        t.rotation.reserve(static_cast<std::size_t>(clip.frameCount));
        t.position.reserve(static_cast<std::size_t>(clip.frameCount));
        trackOf[i] = static_cast<int>(clip.tracks.size());
        clip.tracks.push_back(std::move(t));
    }
    if (clip.tracks.empty())
        return Fail(error, "人型の骨が見つかりません");

    // 1 フレームぶんのワールドの行列（要る節とその祖先だけ、親から順に計算して覚えておく）。
    const std::size_t all = scene->nodes.count;
    std::vector<ufbx_matrix> world(all);
    std::vector<int> stamp(all, -1);
    const auto worldOf = [&](const ufbx_node* n, double time, int frame, auto&& self) -> const ufbx_matrix& {
        const std::size_t id = n->typed_id;
        if (stamp[id] == frame)
            return world[id];
        const ufbx_transform local = ufbx_evaluate_transform(stack->anim, n, time);
        const ufbx_matrix m = ufbx_transform_to_matrix(&local);
        if (n->parent == nullptr || n->is_root) {
            world[id] = n->is_root ? n->node_to_world : m;
        } else {
            const ufbx_matrix& p = self(n->parent, time, frame, self);
            world[id] = ufbx_matrix_mul(&p, &m);
        }
        stamp[id] = frame;
        return world[id];
    };
    for (int f = 0; f < clip.frameCount; ++f) {
        const double time = begin + static_cast<double>(f) / 30.0;
        for (std::size_t i = 0; i < nodes.size(); ++i) {
            if (trackOf[i] < 0)
                continue;
            const ufbx_matrix& m = worldOf(nodes[i], time, f, worldOf);
            ClipTrack& t = clip.tracks[static_cast<std::size_t>(trackOf[i])];
            t.rotation.push_back(RotationOf(m));
            t.position.push_back(PositionOf(m));
        }
    }
    if (clip.Find(HumanBone::Hips) == nullptr)
        return Fail(error, "腰（Hips）が見つかりません");
    *out = std::move(clip);
    return true;
}

} // namespace mdsmotion
