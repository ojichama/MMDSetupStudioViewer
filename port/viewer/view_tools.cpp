#include "view_tools.hpp"

#include "ui_theme.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace mdsviewer {

namespace {

constexpr float kPi = 3.14159265f;

struct Projected {
    ImVec2 screen;
    float depth; // 手前ほど小さい
    bool visible; // カメラの前にある
};

// モデルの座標 → 画面の位置（行ベクトル × 行列。D3D と同じ並び）。
Projected Project(const float m[4][4], const float p[3], ImVec2 position, ImVec2 size) {
    const float x = p[0] * m[0][0] + p[1] * m[1][0] + p[2] * m[2][0] + m[3][0];
    const float y = p[0] * m[0][1] + p[1] * m[1][1] + p[2] * m[2][1] + m[3][1];
    const float z = p[0] * m[0][2] + p[1] * m[1][2] + p[2] * m[2][2] + m[3][2];
    const float w = p[0] * m[0][3] + p[1] * m[1][3] + p[2] * m[2][3] + m[3][3];
    Projected out{};
    out.visible = w > 0.01f;
    if (!out.visible)
        return out;
    out.screen = ImVec2(position.x + (x / w * 0.5f + 0.5f) * size.x,
                        position.y + (0.5f - y / w * 0.5f) * size.y);
    out.depth = z / w;
    return out;
}

float Distance(ImVec2 a, ImVec2 b) {
    return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y));
}

std::uint32_t MeshIndex(const mdssim::MeshView& mesh, std::size_t at) {
    return mesh.indexSize == 4 ? reinterpret_cast<const std::uint32_t*>(mesh.indices)[at]
                               : reinterpret_cast<const std::uint16_t*>(mesh.indices)[at];
}

void VertexPosition(const mdssim::MeshView& mesh, std::size_t index, float out[3]) {
    std::memcpy(out, mesh.vertices + index * mesh.vertexStride, 3 * sizeof(float));
}

// 0xAARRGGBB（D3D の色）→ ImGui の色。
ImU32 FromArgb(std::uint32_t argb) {
    return IM_COL32((argb >> 16) & 0xFF, (argb >> 8) & 0xFF, argb & 0xFF, (argb >> 24) & 0xFF);
}

// 剛体の枠を線で描くための点: 中心 + 軸 × 係数。
struct Frame {
    const mdssim::RigidInfo* rigid;
    void Point(float x, float y, float z, float out[3]) const {
        for (int c = 0; c < 3; ++c)
            out[c] = rigid->position[c] + rigid->axes[0][c] * x + rigid->axes[1][c] * y +
                     rigid->axes[2][c] * z;
    }
};

} // namespace

ImU32 RigidGroupColor(int group) {
    static const std::uint32_t kPalette[16] = {
        0xFFFFD47Fu, 0xFFD4FF7Fu, 0xFF7FFF7Fu, 0xFF7FFFD4u, 0xFF7FD4FFu, 0xFF7F7FFFu,
        0xFFD47FFFu, 0xFFFF5400u, 0xFFFFFF00u, 0xFF00FF55u, 0xFF00FFFFu, 0xFF0055FFu,
        0xFF5400FFu, 0xFFFF00FFu, 0xFFFF0054u, 0xFF7F7F00u};
    return FromArgb(kPalette[group & 15]);
}

bool ViewTools::BoneShown(const ViewScene& scene, std::size_t index) const {
    if (!(*scene.bones)[index].visible)
        return false;
    if (scene.boneMask == nullptr || scene.boneMask->empty())
        return true;
    return (index < scene.boneMask->size() && (*scene.boneMask)[index]) ||
           (index < bones_.size() && bones_[index]);
}

bool ViewTools::SelectionCenter(const ViewScene& scene, float out[3]) const {
    double sum[3] = {0.0, 0.0, 0.0};
    int count = 0;
    const auto add = [&](const float p[3]) {
        for (int c = 0; c < 3; ++c)
            sum[c] += p[c];
        ++count;
    };
    if (scene.bonePositions != nullptr)
        for (std::size_t i = 0; i < bones_.size() && i < scene.bonePositions->size(); ++i)
            if (bones_[i])
                add((*scene.bonePositions)[i].data());
    if (scene.rigids != nullptr)
        for (std::size_t i = 0; i < rigids_.size() && i < scene.rigids->size(); ++i)
            if (rigids_[i])
                add((*scene.rigids)[i].position);
    if (scene.joints != nullptr)
        for (std::size_t i = 0; i < joints_.size() && i < scene.joints->size(); ++i)
            if (joints_[i])
                add((*scene.joints)[i].position);
    if (count == 0 && scene.mesh != nullptr && scene.mesh->vertices != nullptr)
        for (std::size_t i = 0; i < vertices_.size() && i < scene.mesh->vertexCount; ++i)
            if (vertices_[i]) {
                float p[3];
                VertexPosition(*scene.mesh, i, p);
                add(p);
            }
    if (count == 0)
        return false;
    for (int c = 0; c < 3; ++c)
        out[c] = static_cast<float>(sum[c] / count);
    return true;
}

void ViewTools::Reset(std::size_t vertexCount, std::size_t boneCount, std::size_t rigidCount,
                      std::size_t jointCount) {
    vertices_.assign(vertexCount, 0);
    bones_.assign(boneCount, 0);
    rigids_.assign(rigidCount, 0);
    joints_.assign(jointCount, 0);
    facePicked_ = false;
    primaryBone_ = -1;
    pressed_ = false;
}

void ViewTools::ClearSelection() {
    std::fill(vertices_.begin(), vertices_.end(), std::uint8_t(0));
    std::fill(bones_.begin(), bones_.end(), std::uint8_t(0));
    std::fill(rigids_.begin(), rigids_.end(), std::uint8_t(0));
    std::fill(joints_.begin(), joints_.end(), std::uint8_t(0));
    facePicked_ = false;
    primaryBone_ = -1;
}

int ViewTools::SelectionCount() const {
    int count = 0;
    for (const std::vector<std::uint8_t>* list : {&vertices_, &bones_, &rigids_, &joints_})
        for (std::uint8_t flag : *list)
            count += flag ? 1 : 0;
    return count;
}

mdssim::Selection ViewTools::ToSelection() const {
    mdssim::Selection selection;
    const auto collect = [](const std::vector<std::uint8_t>& flags, std::vector<int>& out) {
        for (std::size_t i = 0; i < flags.size(); ++i)
            if (flags[i])
                out.push_back(static_cast<int>(i));
    };
    collect(vertices_, selection.vertices);
    collect(bones_, selection.bones);
    collect(rigids_, selection.rigids);
    collect(joints_, selection.joints);
    selection.faces = facePicked_ && !selection.vertices.empty();
    return selection;
}

void ViewTools::SelectOnlyBone(int bone) {
    std::fill(bones_.begin(), bones_.end(), std::uint8_t(0));
    primaryBone_ = -1;
    if (bone >= 0 && static_cast<std::size_t>(bone) < bones_.size()) {
        bones_[static_cast<std::size_t>(bone)] = 1;
        primaryBone_ = bone;
    }
}

ViewTools::CameraDelta ViewTools::CameraInput(bool hovered, bool active) {
    CameraDelta delta;
    const ImGuiIO& io = ImGui::GetIO();
    if (hovered)
        delta.wheel = io.MouseWheel;
    if (!active)
        return delta;
    const bool left = io.MouseDown[ImGuiMouseButton_Left];
    const bool right = io.MouseDown[ImGuiMouseButton_Right];
    const bool middle = io.MouseDown[ImGuiMouseButton_Middle];
    if (right || (left && !RegionMode())) {
        delta.rotateX = io.MouseDelta.x;
        delta.rotateY = io.MouseDelta.y;
    } else if (middle) {
        delta.panX = io.MouseDelta.x;
        delta.panY = io.MouseDelta.y;
    }
    return delta;
}

bool ViewTools::Select(const float m[4][4], const ViewScene& scene, ImVec2 position, ImVec2 size,
                       bool hovered, bool active) {
    const ImGuiIO& io = ImGui::GetIO();
    const ImVec2 mouse = io.MousePos;
    const bool leftDown = io.MouseDown[ImGuiMouseButton_Left];
    if (active && leftDown && !pressed_ && hovered) {
        pressed_ = true;
        moved_ = false;
        pressPosition_ = mouse;
    }
    if (!pressed_)
        return false;
    if (Distance(mouse, pressPosition_) > mdsui::Sc(4.0f))
        moved_ = true;
    if (leftDown)
        return false; // まだ押している
    pressed_ = false;

    const bool add = io.KeyShift, remove = io.KeyCtrl;
    const auto apply = [&](std::vector<std::uint8_t>& flags, const std::vector<int>& hits) {
        if (!add && !remove)
            std::fill(flags.begin(), flags.end(), std::uint8_t(0));
        for (int index : hits)
            if (index >= 0 && static_cast<std::size_t>(index) < flags.size())
                flags[static_cast<std::size_t>(index)] = remove ? 0 : 1;
    };

    // ---- 範囲（頂点のボックス・サークル）----
    if (RegionMode()) {
        if (!moved_ || scene.mesh == nullptr || scene.mesh->vertices == nullptr)
            return false;
        const ImVec2 lo(std::min(pressPosition_.x, mouse.x), std::min(pressPosition_.y, mouse.y));
        const ImVec2 hi(std::max(pressPosition_.x, mouse.x), std::max(pressPosition_.y, mouse.y));
        const float radius = Distance(pressPosition_, mouse);
        std::vector<int> hits;
        std::vector<std::uint8_t> inside(scene.mesh->vertexCount, 0);
        for (std::size_t i = 0; i < scene.mesh->vertexCount; ++i) {
            float p[3];
            VertexPosition(*scene.mesh, i, p);
            const Projected q = Project(m, p, position, size);
            if (!q.visible)
                continue;
            inside[i] = shape == Shape::Box
                            ? (q.screen.x >= lo.x && q.screen.x <= hi.x && q.screen.y >= lo.y &&
                               q.screen.y <= hi.y)
                            : Distance(q.screen, pressPosition_) <= radius;
            if (inside[i] && target == Target::Vertex)
                hits.push_back(static_cast<int>(i));
        }
        if (target == Target::Face && scene.mesh->indices != nullptr) {
            // 面は、3 頂点とも範囲に入っているものだけ。その頂点を選ぶ。
            std::vector<std::uint8_t> taken(scene.mesh->vertexCount, 0);
            for (std::size_t f = 0; f + 2 < scene.mesh->indexCount; f += 3) {
                const std::uint32_t corner[3] = {MeshIndex(*scene.mesh, f), MeshIndex(*scene.mesh, f + 1),
                                                 MeshIndex(*scene.mesh, f + 2)};
                if (corner[0] >= inside.size() || corner[1] >= inside.size() ||
                    corner[2] >= inside.size() || !inside[corner[0]] || !inside[corner[1]] ||
                    !inside[corner[2]])
                    continue;
                for (std::uint32_t v : corner)
                    if (!taken[v]) {
                        taken[v] = 1;
                        hits.push_back(static_cast<int>(v));
                    }
            }
        }
        apply(vertices_, hits);
        facePicked_ = target == Target::Face;
        return true;
    }
    if (moved_)
        return false; // ドラッグ（回転）だった

    // ---- クリック: いちばん近いものを 1 つ ----
    int best = -1;
    float bestDistance = 0.0f, bestDepth = 0.0f;
    const auto consider = [&](int index, const float p[3], float reach) {
        const Projected q = Project(m, p, position, size);
        if (!q.visible)
            return;
        const float d = Distance(q.screen, mouse);
        if (d > reach)
            return;
        // 画面上でほぼ同じ近さなら、手前のものを選ぶ。
        if (best < 0 || d < bestDistance - 1.0f || (d < bestDistance + 1.0f && q.depth < bestDepth)) {
            best = index;
            bestDistance = d;
            bestDepth = q.depth;
        }
    };
    if (target == Target::Bone && scene.bones != nullptr && scene.bonePositions != nullptr) {
        // 間引いて見えていないボーンは拾わない（見えているものだけ選べるほうが迷わない）。
        for (std::size_t i = 0; i < scene.bones->size() && i < scene.bonePositions->size(); ++i)
            if (BoneShown(scene, i))
                consider(static_cast<int>(i), (*scene.bonePositions)[i].data(), mdsui::Sc(12.0f));
        apply(bones_, best >= 0 ? std::vector<int>{best} : std::vector<int>{});
        primaryBone_ = best >= 0 && !remove ? best : -1;
        if (primaryBone_ < 0) // 外したあとは、残っている中のどれかを代表にする
            for (std::size_t i = 0; i < bones_.size() && primaryBone_ < 0; ++i)
                if (bones_[i])
                    primaryBone_ = static_cast<int>(i);
    } else if (target == Target::Rigid && scene.rigids != nullptr) {
        for (std::size_t i = 0; i < scene.rigids->size(); ++i)
            if (groupMask & (1u << (*scene.rigids)[i].group))
                consider(static_cast<int>(i), (*scene.rigids)[i].position, mdsui::Sc(18.0f));
        apply(rigids_, best >= 0 ? std::vector<int>{best} : std::vector<int>{});
    } else if (target == Target::Joint && scene.joints != nullptr) {
        for (std::size_t i = 0; i < scene.joints->size(); ++i)
            consider(static_cast<int>(i), (*scene.joints)[i].position, mdsui::Sc(12.0f));
        apply(joints_, best >= 0 ? std::vector<int>{best} : std::vector<int>{});
    } else if (target == Target::Face && scene.mesh != nullptr && scene.mesh->vertices != nullptr &&
               scene.mesh->indices != nullptr) {
        // マウスの下にある面のうち、いちばん手前のもの。
        const mdssim::MeshView& mesh = *scene.mesh;
        std::vector<Projected> points(mesh.vertexCount);
        for (std::size_t i = 0; i < mesh.vertexCount; ++i) {
            float p[3];
            VertexPosition(mesh, i, p);
            points[i] = Project(m, p, position, size);
        }
        std::vector<int> hits;
        float nearest = 0.0f;
        for (std::size_t f = 0; f + 2 < mesh.indexCount; f += 3) {
            const std::uint32_t i0 = MeshIndex(mesh, f), i1 = MeshIndex(mesh, f + 1),
                                i2 = MeshIndex(mesh, f + 2);
            if (i0 >= points.size() || i1 >= points.size() || i2 >= points.size())
                continue;
            const Projected &a = points[i0], &b = points[i1], &c = points[i2];
            if (!a.visible || !b.visible || !c.visible)
                continue;
            const float d1 = (mouse.x - b.screen.x) * (a.screen.y - b.screen.y) -
                             (a.screen.x - b.screen.x) * (mouse.y - b.screen.y);
            const float d2 = (mouse.x - c.screen.x) * (b.screen.y - c.screen.y) -
                             (b.screen.x - c.screen.x) * (mouse.y - c.screen.y);
            const float d3 = (mouse.x - a.screen.x) * (c.screen.y - a.screen.y) -
                             (c.screen.x - a.screen.x) * (mouse.y - a.screen.y);
            if ((d1 < 0.0f || d2 < 0.0f || d3 < 0.0f) && (d1 > 0.0f || d2 > 0.0f || d3 > 0.0f))
                continue; // 三角形の外
            const float depth = (a.depth + b.depth + c.depth) / 3.0f;
            if (hits.empty() || depth < nearest) {
                nearest = depth;
                hits = {static_cast<int>(i0), static_cast<int>(i1), static_cast<int>(i2)};
            }
        }
        apply(vertices_, hits);
        facePicked_ = true;
    } else if (target == Target::Vertex && scene.mesh != nullptr &&
               scene.mesh->vertices != nullptr) {
        for (std::size_t i = 0; i < scene.mesh->vertexCount; ++i) {
            float p[3];
            VertexPosition(*scene.mesh, i, p);
            consider(static_cast<int>(i), p, mdsui::Sc(8.0f));
        }
        apply(vertices_, best >= 0 ? std::vector<int>{best} : std::vector<int>{});
        facePicked_ = false;
    }
    return true;
}

void ViewTools::Draw(ImDrawList* list, const float m[4][4], const ViewScene& scene,
                     ImVec2 position, ImVec2 size) const {
    list->PushClipRect(position, ImVec2(position.x + size.x, position.y + size.y), true);
    const auto line = [&](const float a[3], const float b[3], ImU32 color, float thickness) {
        const Projected p = Project(m, a, position, size), q = Project(m, b, position, size);
        if (p.visible && q.visible)
            list->AddLine(p.screen, q.screen, color, thickness);
    };

    // ---- 干渉: 接している剛体のメッシュ（薄い橙）と、交差した面（赤）----
    // 色は Win32 版と同じ。交差した面は、隠れていても見えるように全部描く。接している面は、
    // こちらを向いている面だけ描く（奥行きでの隠れは見ていない。Win32 版は隠れた所を描かない）。
    if (scene.clash != nullptr && scene.mesh != nullptr && scene.mesh->vertices != nullptr &&
        scene.mesh->indices != nullptr) {
        const mdssim::MeshView& mesh = *scene.mesh;
        const ImDrawListFlags savedFlags = list->Flags;
        list->Flags &= ~ImDrawListFlags_AntiAliasedFill; // 面が多いので、縁のぼかしは付けない
        const auto faces = [&](const std::vector<unsigned char>& marks, ImU32 color, bool frontOnly) {
            const std::size_t count = std::min(marks.size(), mesh.indexCount / 3);
            for (std::size_t f = 0; f < count; ++f) {
                if (!marks[f])
                    continue;
                ImVec2 corner[3];
                bool ok = true;
                for (int k = 0; k < 3 && ok; ++k) {
                    const std::size_t at = f * 3 + static_cast<std::size_t>(k);
                    const std::uint32_t index =
                        mesh.indexSize == 4 ? reinterpret_cast<const std::uint32_t*>(mesh.indices)[at]
                                            : reinterpret_cast<const std::uint16_t*>(mesh.indices)[at];
                    if (index >= mesh.vertexCount) {
                        ok = false;
                        break;
                    }
                    float p[3];
                    VertexPosition(mesh, index, p);
                    const Projected q = Project(m, p, position, size);
                    ok = q.visible;
                    corner[k] = q.screen;
                }
                if (!ok)
                    continue;
                // 画面の上での回る向き。モデルの面は、表から見ると時計回り（D3D の決まり）。
                const float turn = (corner[1].x - corner[0].x) * (corner[2].y - corner[0].y) -
                                   (corner[1].y - corner[0].y) * (corner[2].x - corner[0].x);
                if (frontOnly && turn <= 0.0f)
                    continue;
                list->AddTriangleFilled(corner[0], corner[1], corner[2], color);
            }
        };
        faces(scene.clash->contactFaces, IM_COL32(0xFF, 0x8C, 0x00, 0x70), true);
        faces(scene.clash->hitFaces, IM_COL32(0xFF, 0x1E, 0x3C, 0xC8), false);
        list->Flags = savedFlags;
    }

    // ---- 剛体: 形の枠を、グループの色で。接している剛体は、表示を切っていても橙で出す ----
    const std::vector<unsigned char>* touching =
        scene.clash != nullptr && !scene.clash->contactRigids.empty() ? &scene.clash->contactRigids
                                                                      : nullptr;
    if ((showRigids || touching != nullptr) && scene.rigids != nullptr) {
        for (std::size_t i = 0; i < scene.rigids->size(); ++i) {
            const mdssim::RigidInfo& rigid = (*scene.rigids)[i];
            if (!(groupMask & (1u << rigid.group)))
                continue;
            const bool selected = i < rigids_.size() && rigids_[i];
            const bool touched = touching != nullptr && i < touching->size() && (*touching)[i];
            if (!showRigids && !touched)
                continue;
            const ImU32 color = selected ? IM_COL32(0xFF, 0xC0, 0x00, 0xFF)
                                : touched ? IM_COL32(0xFF, 0x8C, 0x00, 0xFF)
                                          : (RigidGroupColor(rigid.group) & 0x00FFFFFFu) | 0xB0000000u;
            const float thickness = mdsui::Sc(selected || touched ? 2.0f : 1.0f);
            const Frame frame{&rigid};
            // 軸 a・b の面の上の円弧。中心は剛体の中心から Y 軸の向きに centerY ずらした所。
            // from〜to は角度（度）で、0 が軸 a の向き、90 が軸 b の向き。
            const auto arc = [&](int a, int b, float radius, float centerY, float from, float to) {
                const int steps = 12;
                float previous[3];
                for (int k = 0; k <= steps; ++k) {
                    const float angle = (from + (to - from) * k / steps) * kPi / 180.0f;
                    float v[3] = {0.0f, centerY, 0.0f}, point[3];
                    v[a] += std::cos(angle) * radius;
                    v[b] += std::sin(angle) * radius;
                    frame.Point(v[0], v[1], v[2], point);
                    if (k > 0)
                        line(previous, point, color, thickness);
                    std::memcpy(previous, point, sizeof point);
                }
            };
            if (rigid.shape == 0) { // 球: 3 つの輪
                arc(0, 1, rigid.size[0], 0.0f, 0.0f, 360.0f);
                arc(1, 2, rigid.size[0], 0.0f, 0.0f, 360.0f);
                arc(2, 0, rigid.size[0], 0.0f, 0.0f, 360.0f);
            } else if (rigid.shape == 1) { // 箱: 12 本の辺
                float corner[8][3];
                for (int k = 0; k < 8; ++k)
                    frame.Point((k & 1 ? 1.0f : -1.0f) * rigid.size[0],
                                (k & 2 ? 1.0f : -1.0f) * rigid.size[1],
                                (k & 4 ? 1.0f : -1.0f) * rigid.size[2], corner[k]);
                for (int k = 0; k < 8; ++k)
                    for (int bit = 1; bit <= 4; bit <<= 1)
                        if (!(k & bit))
                            line(corner[k], corner[k | bit], color, thickness);
            } else { // カプセル: 上下の輪、4 本の柱、両端の半円
                const float radius = rigid.size[0], half = rigid.size[1] * 0.5f;
                arc(0, 2, radius, half, 0.0f, 360.0f);
                arc(0, 2, radius, -half, 0.0f, 360.0f);
                for (int k = 0; k < 4; ++k) {
                    const float angle = kPi * 0.5f * k;
                    float top[3], bottom[3];
                    frame.Point(std::cos(angle) * radius, half, std::sin(angle) * radius, top);
                    frame.Point(std::cos(angle) * radius, -half, std::sin(angle) * radius, bottom);
                    line(top, bottom, color, thickness);
                }
                arc(0, 1, radius, half, 0.0f, 180.0f); // 上の端の半円（X-Y 面と Z-Y 面）
                arc(2, 1, radius, half, 0.0f, 180.0f);
                arc(0, 1, radius, -half, 180.0f, 360.0f); // 下の端
                arc(2, 1, radius, -half, 180.0f, 360.0f);
            }
        }
    }

    // ---- ジョイント: 小さな黄色い四角（PMXE と同じ色。選んだものは橙）----
    if ((showJoints || target == Target::Joint) && scene.joints != nullptr) {
        const float r = mdsui::Sc(3.5f);
        for (std::size_t i = 0; i < scene.joints->size(); ++i) {
            const Projected p = Project(m, (*scene.joints)[i].position, position, size);
            if (!p.visible)
                continue;
            const bool selected = i < joints_.size() && joints_[i];
            const float half = selected ? r * 1.4f : r;
            list->AddRectFilled(ImVec2(p.screen.x - half, p.screen.y - half),
                                ImVec2(p.screen.x + half, p.screen.y + half),
                                selected ? IM_COL32(0xFF, 0x60, 0x00, 0xFF)
                                         : IM_COL32(0xFF, 0xE0, 0x00, 0xE0));
            list->AddRect(ImVec2(p.screen.x - half, p.screen.y - half),
                          ImVec2(p.screen.x + half, p.screen.y + half), IM_COL32(0, 0, 0, 0xA0));
        }
    }

    // ---- 面として選んだ頂点: 3 頂点とも選ばれている面を、薄く塗る ----
    if (facePicked_ && scene.mesh != nullptr && scene.mesh->vertices != nullptr &&
        scene.mesh->indices != nullptr) {
        const mdssim::MeshView& mesh = *scene.mesh;
        const ImDrawListFlags savedFlags = list->Flags;
        list->Flags &= ~ImDrawListFlags_AntiAliasedFill;
        for (std::size_t f = 0; f + 2 < mesh.indexCount; f += 3) {
            const std::uint32_t corner[3] = {MeshIndex(mesh, f), MeshIndex(mesh, f + 1),
                                             MeshIndex(mesh, f + 2)};
            if (corner[0] >= vertices_.size() || corner[1] >= vertices_.size() ||
                corner[2] >= vertices_.size() || !vertices_[corner[0]] || !vertices_[corner[1]] ||
                !vertices_[corner[2]])
                continue;
            ImVec2 screen[3];
            bool ok = true;
            for (int k = 0; k < 3 && ok; ++k) {
                float p[3];
                VertexPosition(mesh, corner[k], p);
                const Projected q = Project(m, p, position, size);
                ok = q.visible;
                screen[k] = q.screen;
            }
            if (ok)
                list->AddTriangleFilled(screen[0], screen[1], screen[2], IM_COL32(0xFF, 0x8C, 0x1E, 0x60));
        }
        list->Flags = savedFlags;
    }

    // ---- ボーン: 親へ線、位置に印（回転だけ = 丸、移動できる = 四角）----
    if (showBones && scene.bones != nullptr && scene.bonePositions != nullptr) {
        const ImU32 blue = IM_COL32(0x50, 0x78, 0xFF, 0xFF);
        const ImU32 chosen = IM_COL32(0xFF, 0x50, 0xB4, 0xFF);
        const std::size_t count = std::min(scene.bones->size(), scene.bonePositions->size());
        for (std::size_t i = 0; i < count; ++i) {
            const mdssim::BoneInfo& bone = (*scene.bones)[i];
            if (!BoneShown(scene, i) || bone.parent < 0 ||
                static_cast<std::size_t>(bone.parent) >= count)
                continue;
            // 間引いているときは、親が隠れていれば、見えている先祖までさかのぼってつなぐ。
            int parent = bone.parent;
            for (int guard = 0; guard < 64 && parent >= 0 && static_cast<std::size_t>(parent) < count &&
                                !BoneShown(scene, static_cast<std::size_t>(parent));
                 ++guard)
                parent = (*scene.bones)[static_cast<std::size_t>(parent)].parent;
            if (parent < 0 || static_cast<std::size_t>(parent) >= count ||
                !BoneShown(scene, static_cast<std::size_t>(parent)))
                continue;
            line((*scene.bonePositions)[static_cast<std::size_t>(parent)].data(),
                 (*scene.bonePositions)[i].data(), (blue & 0x00FFFFFFu) | 0x90000000u, mdsui::Sc(1.0f));
        }
        for (std::size_t i = 0; i < count; ++i) {
            const mdssim::BoneInfo& bone = (*scene.bones)[i];
            if (!BoneShown(scene, i))
                continue;
            const Projected p = Project(m, (*scene.bonePositions)[i].data(), position, size);
            if (!p.visible)
                continue;
            const bool selected = i < bones_.size() && bones_[i];
            const ImU32 color = selected ? chosen : blue;
            const float r = mdsui::Sc(selected ? 5.0f : 4.0f), thickness = mdsui::Sc(1.5f);
            if (bone.movable)
                list->AddRect(ImVec2(p.screen.x - r, p.screen.y - r),
                              ImVec2(p.screen.x + r, p.screen.y + r), color, 0.0f, 0, thickness);
            else
                list->AddCircle(p.screen, r, color, 16, thickness);
            if (selected)
                list->AddCircleFilled(p.screen, mdsui::Sc(2.0f), color);
        }
    }

    // ---- 選んだ頂点: 点 ----
    if (scene.mesh != nullptr && scene.mesh->vertices != nullptr) {
        const ImU32 dot = IM_COL32(0xFF, 0x8C, 0x1E, 0xFF);
        const float r = mdsui::Sc(1.6f);
        const std::size_t count = std::min(vertices_.size(), scene.mesh->vertexCount);
        for (std::size_t i = 0; i < count; ++i) {
            if (!vertices_[i])
                continue;
            float p[3];
            VertexPosition(*scene.mesh, i, p);
            const Projected q = Project(m, p, position, size);
            if (q.visible)
                list->AddRectFilled(ImVec2(q.screen.x - r, q.screen.y - r),
                                    ImVec2(q.screen.x + r, q.screen.y + r), dot);
        }
    }

    // ---- 範囲の指定の途中 ----
    if (pressed_ && moved_ && RegionMode()) {
        const ImVec2 mouse = ImGui::GetIO().MousePos;
        const ImU32 edge = IM_COL32(0xFF, 0xFF, 0xFF, 0xE0), fill = IM_COL32(0xFF, 0xFF, 0xFF, 0x28);
        if (shape == Shape::Box) {
            list->AddRectFilled(pressPosition_, mouse, fill);
            list->AddRect(pressPosition_, mouse, edge, 0.0f, 0, mdsui::Sc(1.0f));
        } else {
            const float radius = Distance(pressPosition_, mouse);
            list->AddCircleFilled(pressPosition_, radius, fill, 48);
            list->AddCircle(pressPosition_, radius, edge, 48, mdsui::Sc(1.0f));
        }
    }
    list->PopClipRect();
}

} // namespace mdsviewer
