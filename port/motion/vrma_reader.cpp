// VRMA（VRM のアニメーション）を読む。中身は glTF のバイナリ（GLB）で、
//   extensions.VRMC_vrm_animation.humanoid.humanBones … 人型の骨 → 節（node）の番号
//   nodes … 初期姿勢（規格で T ポーズ）。translation・rotation（または matrix）
//   animations[0] … 節ごとの rotation と translation（scale は使わない）
// 30 fps で読み取り、節の親子をたどってワールドの回転と位置にする。座標と単位は元のまま
//（右手系・Y が上・m）。向きと単位の違いは合わせ込み（Retarget）が初期姿勢から決める。

#include "json_lite.hpp"
#include "motion_math.hpp"

#include <algorithm>
#include <cstring>

namespace mdsmotion {
namespace {

bool Fail(std::string* error, const std::string& why) {
    if (error)
        *error = "VRMA: " + why;
    return false;
}

std::uint32_t U32(const std::uint8_t* p) {
    return static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1]) << 8) |
           (static_cast<std::uint32_t>(p[2]) << 16) | (static_cast<std::uint32_t>(p[3]) << 24);
}

struct NamedBone {
    const char* name;
    HumanBone bone;
};
const NamedBone kVrmBones[] = {
    {"hips", HumanBone::Hips}, {"spine", HumanBone::Spine}, {"chest", HumanBone::Chest},
    {"upperChest", HumanBone::UpperChest}, {"neck", HumanBone::Neck}, {"head", HumanBone::Head},
    {"leftShoulder", HumanBone::LeftShoulder}, {"leftUpperArm", HumanBone::LeftUpperArm},
    {"leftLowerArm", HumanBone::LeftLowerArm}, {"leftHand", HumanBone::LeftHand},
    {"rightShoulder", HumanBone::RightShoulder}, {"rightUpperArm", HumanBone::RightUpperArm},
    {"rightLowerArm", HumanBone::RightLowerArm}, {"rightHand", HumanBone::RightHand},
    {"leftUpperLeg", HumanBone::LeftUpperLeg}, {"leftLowerLeg", HumanBone::LeftLowerLeg},
    {"leftFoot", HumanBone::LeftFoot}, {"leftToes", HumanBone::LeftToes},
    {"rightUpperLeg", HumanBone::RightUpperLeg}, {"rightLowerLeg", HumanBone::RightLowerLeg},
    {"rightFoot", HumanBone::RightFoot}, {"rightToes", HumanBone::RightToes},
};

// 指の名前（左右・種類・段）。親指は 1.0 と 0.x で段の呼び方が違うので別に扱う。
bool FingerBone(const std::string& name, bool thumbHasMetacarpal, HumanBone* out) {
    static const char* kKinds[5] = {"Thumb", "Index", "Middle", "Ring", "Little"};
    for (int side = 0; side < 2; ++side) {
        const std::string pre = side == 0 ? "left" : "right";
        if (name.compare(0, pre.size(), pre) != 0)
            continue;
        for (int kind = 0; kind < 5; ++kind) {
            const std::string k = pre + kKinds[kind];
            if (name.compare(0, k.size(), k) != 0)
                continue;
            const std::string seg = name.substr(k.size());
            int index = -1;
            if (kind == 0 && thumbHasMetacarpal)
                index = seg == "Metacarpal" ? 0 : seg == "Proximal" ? 1 : seg == "Distal" ? 2 : -1;
            else
                index = seg == "Proximal" ? 0 : seg == "Intermediate" ? 1 : seg == "Distal" ? 2 : -1;
            if (index < 0)
                return false;
            const int base = static_cast<int>(side == 0 ? HumanBone::LeftThumbProximal
                                                        : HumanBone::RightThumbProximal);
            *out = static_cast<HumanBone>(base + kind * 3 + index);
            return true;
        }
    }
    return false;
}

class Gltf {
public:
    const JsonValue* json = nullptr;
    const std::uint8_t* bin = nullptr;
    std::size_t binSize = 0;

    // accessor を float の列に（成分 components 個ずつ）。正規化された整数も受ける。
    bool Floats(int index, int components, std::vector<float>& out) const {
        const JsonValue* accessors = json->Get("accessors");
        const JsonValue* views = json->Get("bufferViews");
        if (!accessors || !views || index < 0 || index >= static_cast<int>(accessors->array.size()))
            return false;
        const JsonValue& a = accessors->array[static_cast<std::size_t>(index)];
        const JsonValue* viewIndex = a.Get("bufferView");
        const JsonValue* countV = a.Get("count");
        const JsonValue* typeV = a.Get("componentType");
        if (!viewIndex || !countV || !typeV)
            return false;
        const int view = viewIndex->Int();
        if (view < 0 || view >= static_cast<int>(views->array.size()))
            return false;
        const JsonValue& v = views->array[static_cast<std::size_t>(view)];
        if (const JsonValue* buffer = v.Get("buffer"); buffer && buffer->Int() != 0)
            return false; // .vrma は BIN の 1 つだけ
        const std::size_t count = static_cast<std::size_t>(countV->Num());
        const int type = typeV->Int();
        const std::size_t size = type == 5126 ? 4 : (type == 5122 || type == 5123) ? 2 : 1;
        const std::size_t stride = v.Get("byteStride") ? static_cast<std::size_t>(v.Get("byteStride")->Num())
                                                         : size * static_cast<std::size_t>(components);
        const std::size_t base = static_cast<std::size_t>(v.Get("byteOffset") ? v.Get("byteOffset")->Num() : 0) +
                                 static_cast<std::size_t>(a.Get("byteOffset") ? a.Get("byteOffset")->Num() : 0);
        if (count == 0 || base + stride * (count - 1) + size * static_cast<std::size_t>(components) > binSize)
            return false;
        out.resize(count * static_cast<std::size_t>(components));
        for (std::size_t i = 0; i < count; ++i) {
            const std::uint8_t* p = bin + base + stride * i;
            for (int c = 0; c < components; ++c) {
                const std::uint8_t* q = p + size * static_cast<std::size_t>(c);
                float f = 0.0f;
                switch (type) {
                case 5126: std::memcpy(&f, q, 4); break;
                case 5120: f = std::max(static_cast<std::int8_t>(*q) / 127.0f, -1.0f); break;
                case 5121: f = *q / 255.0f; break;
                case 5122: {
                    std::int16_t s;
                    std::memcpy(&s, q, 2);
                    f = std::max(s / 32767.0f, -1.0f);
                    break;
                }
                case 5123: {
                    std::uint16_t s;
                    std::memcpy(&s, q, 2);
                    f = s / 65535.0f;
                    break;
                }
                default: return false;
                }
                out[i * static_cast<std::size_t>(components) + static_cast<std::size_t>(c)] = f;
            }
        }
        return true;
    }
};

// 1 本のアニメーションの読み取り口（ある節の rotation か translation）。
struct Sampler {
    std::vector<float> times;
    std::vector<float> values;
    int components = 4;
    bool step = false;
    bool cubic = false; // 値は (入りの傾き, 値, 出の傾き) の 3 つ組。値の点を直線でつなぐ

    void At(float t, float* out) const {
        const std::size_t n = times.size();
        const auto value = [&](std::size_t i, int c) {
            const std::size_t k = cubic ? i * 3 + 1 : i;
            return values[k * static_cast<std::size_t>(components) + static_cast<std::size_t>(c)];
        };
        std::size_t i = 0;
        if (t <= times.front() || n == 1) {
            i = 0;
        } else if (t >= times.back()) {
            i = n - 1;
        } else {
            i = static_cast<std::size_t>(std::upper_bound(times.begin(), times.end(), t) - times.begin()) - 1;
            const float a = (t - times[i]) / std::max(times[i + 1] - times[i], 1e-9f);
            if (!step) {
                if (components == 4) {
                    const Quat q = Slerp({value(i, 0), value(i, 1), value(i, 2), value(i, 3)},
                                         {value(i + 1, 0), value(i + 1, 1), value(i + 1, 2), value(i + 1, 3)}, a);
                    out[0] = q.x, out[1] = q.y, out[2] = q.z, out[3] = q.w;
                } else {
                    for (int c = 0; c < components; ++c)
                        out[c] = value(i, c) + (value(i + 1, c) - value(i, c)) * a;
                }
                return;
            }
        }
        for (int c = 0; c < components; ++c)
            out[c] = value(i, c);
    }
};

} // namespace

bool ReadVrma(const std::vector<std::uint8_t>& glb, HumanoidClip* out, std::string* error) {
    // ---- GLB の入れ物 ------------------------------------------------------------
    if (glb.size() < 20 || std::memcmp(glb.data(), "glTF", 4) != 0 || U32(glb.data() + 4) != 2)
        return Fail(error, "glTF 2.0 のバイナリではありません");
    std::string jsonText;
    const std::uint8_t* bin = nullptr;
    std::size_t binSize = 0;
    for (std::size_t pos = 12; pos + 8 <= glb.size();) {
        const std::size_t len = U32(glb.data() + pos);
        const std::uint32_t type = U32(glb.data() + pos + 4);
        if (pos + 8 + len > glb.size())
            return Fail(error, "ファイルが途中で切れています");
        if (type == 0x4E4F534Au) // "JSON"
            jsonText.assign(reinterpret_cast<const char*>(glb.data() + pos + 8), len);
        else if (type == 0x004E4942u) { // "BIN\0"
            bin = glb.data() + pos + 8;
            binSize = len;
        }
        pos += 8 + len;
    }
    JsonValue root;
    if (jsonText.empty() || !ParseJson(jsonText, &root))
        return Fail(error, "JSON が読めません");
    Gltf gltf{&root, bin, binSize};

    // ---- 人型の骨 ----------------------------------------------------------------
    const JsonValue* ext = root.Get("extensions");
    ext = ext ? ext->Get("VRMC_vrm_animation") : nullptr;
    const JsonValue* human = ext ? ext->Get("humanoid") : nullptr;
    const JsonValue* bones = human ? human->Get("humanBones") : nullptr;
    if (bones == nullptr || bones->type != JsonValue::Type::Object)
        return Fail(error, "VRMC_vrm_animation の humanBones がありません");
    const JsonValue* nodes = root.Get("nodes");
    if (nodes == nullptr || nodes->array.empty())
        return Fail(error, "nodes がありません");
    const std::size_t n = nodes->array.size();
    std::vector<int> slotOf(n, -1);
    const bool thumbMetacarpal = bones->Get("leftThumbMetacarpal") || bones->Get("rightThumbMetacarpal");
    for (const auto& [name, value] : bones->object) {
        const JsonValue* nodeV = value.Get("node");
        const int node = nodeV ? nodeV->Int() : -1;
        if (node < 0 || node >= static_cast<int>(n))
            continue;
        HumanBone bone = HumanBone::Count;
        for (const NamedBone& nb : kVrmBones)
            if (name == nb.name)
                bone = nb.bone;
        if (bone == HumanBone::Count && !FingerBone(name, thumbMetacarpal, &bone))
            continue;
        slotOf[static_cast<std::size_t>(node)] = static_cast<int>(bone);
    }

    // ---- 節の初期姿勢と親子 ---------------------------------------------------------
    std::vector<int> parent(n, -1);
    std::vector<Vec3> restT(n);
    std::vector<Quat> restR(n);
    for (std::size_t i = 0; i < n; ++i) {
        const JsonValue& node = nodes->array[i];
        if (const JsonValue* c = node.Get("children"))
            for (const JsonValue& child : c->array) {
                const int k = child.Int();
                if (k >= 0 && k < static_cast<int>(n))
                    parent[static_cast<std::size_t>(k)] = static_cast<int>(i);
            }
        if (const JsonValue* m = node.Get("matrix"); m && m->array.size() == 16) {
            // 列ごとの並び。回転は 3 本の軸を長さ 1 にして取り出す（拡大は捨てる）。
            Mat3 r;
            for (int col = 0; col < 3; ++col) {
                Vec3 axis{static_cast<float>(m->array[static_cast<std::size_t>(col * 4)].Num()),
                          static_cast<float>(m->array[static_cast<std::size_t>(col * 4 + 1)].Num()),
                          static_cast<float>(m->array[static_cast<std::size_t>(col * 4 + 2)].Num())};
                axis = Normalize(axis);
                r.m[0][col] = axis.x, r.m[1][col] = axis.y, r.m[2][col] = axis.z;
            }
            restR[i] = ToQuat(r);
            restT[i] = {static_cast<float>(m->array[12].Num()), static_cast<float>(m->array[13].Num()),
                        static_cast<float>(m->array[14].Num())};
        }
        if (const JsonValue* t = node.Get("translation"); t && t->array.size() == 3)
            restT[i] = {static_cast<float>(t->array[0].Num()), static_cast<float>(t->array[1].Num()),
                        static_cast<float>(t->array[2].Num())};
        if (const JsonValue* r = node.Get("rotation"); r && r->array.size() == 4)
            restR[i] = NormalizeQ({static_cast<float>(r->array[0].Num()), static_cast<float>(r->array[1].Num()),
                                   static_cast<float>(r->array[2].Num()), static_cast<float>(r->array[3].Num())});
    }
    // 親が先に来る順（glTF は節の順番を決めていないので、根からたどる）。
    std::vector<std::size_t> order;
    {
        std::vector<std::vector<std::size_t>> kids(n);
        for (std::size_t i = 0; i < n; ++i)
            if (parent[i] >= 0)
                kids[static_cast<std::size_t>(parent[i])].push_back(i);
        std::vector<std::size_t> stack;
        for (std::size_t i = 0; i < n; ++i)
            if (parent[i] < 0)
                stack.push_back(i);
        while (!stack.empty()) {
            const std::size_t i = stack.back();
            stack.pop_back();
            order.push_back(i);
            if (order.size() > n)
                return Fail(error, "節の親子が輪になっています");
            for (std::size_t k : kids[i])
                stack.push_back(k);
        }
    }

    // ---- アニメーション ---------------------------------------------------------------
    const JsonValue* anims = root.Get("animations");
    if (anims == nullptr || anims->array.empty())
        return Fail(error, "animations がありません");
    const JsonValue& anim = anims->array[0];
    const JsonValue* channels = anim.Get("channels");
    const JsonValue* samplers = anim.Get("samplers");
    if (channels == nullptr || samplers == nullptr)
        return Fail(error, "channels か samplers がありません");
    std::vector<const Sampler*> rotationOf(n, nullptr), translationOf(n, nullptr);
    std::vector<Sampler> storage;
    storage.reserve(channels->array.size());
    float duration = 0.0f;
    for (const JsonValue& ch : channels->array) {
        const JsonValue* target = ch.Get("target");
        const JsonValue* nodeV = target ? target->Get("node") : nullptr;
        const JsonValue* pathV = target ? target->Get("path") : nullptr;
        const JsonValue* samplerV = ch.Get("sampler");
        if (!nodeV || !pathV || !samplerV)
            continue;
        const int node = nodeV->Int();
        const int si = samplerV->Int();
        const bool rotation = pathV->string == "rotation";
        if ((!rotation && pathV->string != "translation") || node < 0 || node >= static_cast<int>(n) ||
            si < 0 || si >= static_cast<int>(samplers->array.size()))
            continue;
        const JsonValue& s = samplers->array[static_cast<std::size_t>(si)];
        Sampler sampler;
        sampler.components = rotation ? 4 : 3;
        const JsonValue* interp = s.Get("interpolation");
        sampler.step = interp && interp->string == "STEP";
        sampler.cubic = interp && interp->string == "CUBICSPLINE";
        const JsonValue* in = s.Get("input");
        const JsonValue* outV = s.Get("output");
        if (!in || !outV || !gltf.Floats(in->Int(), 1, sampler.times) ||
            !gltf.Floats(outV->Int(), sampler.components, sampler.values))
            return Fail(error, "アニメーションのデータが読めません");
        if (sampler.times.empty() ||
            sampler.values.size() < sampler.times.size() * static_cast<std::size_t>(sampler.components) * (sampler.cubic ? 3 : 1))
            return Fail(error, "アニメーションのキーの数が合いません");
        duration = std::max(duration, sampler.times.back());
        storage.push_back(std::move(sampler));
        (rotation ? rotationOf : translationOf)[static_cast<std::size_t>(node)] = &storage.back();
    }

    // ---- 30 fps で読み取って、ワールドの回転と位置に ---------------------------------------
    HumanoidClip clip;
    clip.frameRate = 30.0f;
    clip.frameCount = static_cast<int>(duration * 30.0f + 1e-3f) + 1;
    std::vector<Quat> worldR(n);
    std::vector<Vec3> worldT(n);
    const auto pose = [&](float time, bool rest) {
        for (std::size_t i : order) {
            Quat r = restR[i];
            Vec3 t = restT[i];
            if (!rest) {
                float v[4];
                if (const Sampler* s = rotationOf[i]) {
                    s->At(time, v);
                    r = NormalizeQ({v[0], v[1], v[2], v[3]});
                }
                if (const Sampler* s = translationOf[i]) {
                    s->At(time, v);
                    t = {v[0], v[1], v[2]};
                }
            }
            if (parent[i] < 0) {
                worldR[i] = r;
                worldT[i] = t;
            } else {
                const std::size_t p = static_cast<std::size_t>(parent[i]);
                worldR[i] = NormalizeQ(worldR[p] * r);
                worldT[i] = worldT[p] + Rotate(worldR[p], t);
            }
        }
    };
    pose(0.0f, true);
    std::vector<int> trackOf(n, -1);
    for (std::size_t i = 0; i < n; ++i) {
        if (slotOf[i] < 0)
            continue;
        ClipTrack t;
        t.bone = static_cast<HumanBone>(slotOf[i]);
        t.restPosition = worldT[i];
        t.restRotation = worldR[i];
        trackOf[i] = static_cast<int>(clip.tracks.size());
        clip.tracks.push_back(std::move(t));
    }
    for (int f = 0; f < clip.frameCount; ++f) {
        pose(static_cast<float>(f) / 30.0f, false);
        for (std::size_t i = 0; i < n; ++i)
            if (trackOf[i] >= 0) {
                ClipTrack& t = clip.tracks[static_cast<std::size_t>(trackOf[i])];
                t.rotation.push_back(worldR[i]);
                t.position.push_back(worldT[i]);
            }
    }
    if (clip.Find(HumanBone::Hips) == nullptr)
        return Fail(error, "腰（hips）がありません");
    *out = std::move(clip);
    return true;
}

} // namespace mdsmotion
