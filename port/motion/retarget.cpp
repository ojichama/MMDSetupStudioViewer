// 人型の動きを PMX の骨に合わせる。
//
// 1. 元の座標の向き: 初期姿勢の「左腕 − 右腕」を左、「頭 − 腰」を上とし、前は右手系として
//    左 × 上（足先があれば、足先の向きで前後を確かめる）。MMD は 左 = +X、上 = +Y、前 = -Z。
//    元のベクトル v は (v・左, v・上, -(v・前)) になる（行列 M。回転は M R Mᵀ）。
// 2. 骨ごとのオフセット O: PMX の初期姿勢の骨の向き（腕ならひじへの向き）を、元の初期姿勢の
//    骨の向きへ回す、いちばん小さい回転。T ポーズと A ポーズの違いはここで吸収する。
//    胴・首・頭は O なし（向きの違いが小さく、ねじれを持ち込まないため）。
// 3. フレームごとに、元の「初期姿勢からの回転」D = M (R Rrestᵀ) Mᵀ を求め、PMX の骨の
//    ワールドの回転 W = D O とする。キーは親（いちばん近い、動かす祖先）からの回転 Wpᵀ W。
//    MMD のボーンは初期姿勢で回転を持たないので、これでよい。
// 4. センター: 腰の動きを、脚の長さの比で拡大・縮小する。高さは「腰と床（立つ場面の足首の高さ）の差」を、脚をまっすぐ伸ばして立ったときと比べる（元のファイルの高さの取り方や、初期姿勢の脚の曲がりに
//    左右されない）。水平は最初のフレームから。
// 5. キーを打つ骨を回す IK（足 IK など）は 0 フレーム目で切る（回転のキーで動かすため）。
//    ほかの IK（腕 IK の作りで、服の骨を腕についてこさせるものなど）は効かせたまま。
// キーは 30 fps で、元のフレームの間は球面補間する。

#include "motion_math.hpp"

#include <algorithm>
#include <cstring>
#include <limits>

namespace mdsmotion {
namespace {

using HB = HumanBone;

// 人型の骨 → PMX のボーン名（UTF-8）。上から順に、モデルにあるものを使う。
struct Role {
    HB bone;
    const char* names[2];
};
const Role kRoles[] = {
    {HB::Hips, {"下半身", nullptr}},
    {HB::Spine, {"上半身", nullptr}},
    {HB::Neck, {"首", nullptr}},
    {HB::Head, {"頭", nullptr}},
    {HB::LeftShoulder, {"左肩", nullptr}},
    {HB::LeftUpperArm, {"左腕", nullptr}},
    {HB::LeftLowerArm, {"左ひじ", nullptr}},
    {HB::LeftHand, {"左手首", nullptr}},
    {HB::RightShoulder, {"右肩", nullptr}},
    {HB::RightUpperArm, {"右腕", nullptr}},
    {HB::RightLowerArm, {"右ひじ", nullptr}},
    {HB::RightHand, {"右手首", nullptr}},
    {HB::LeftUpperLeg, {"左足", nullptr}},
    {HB::LeftLowerLeg, {"左ひざ", nullptr}},
    {HB::LeftFoot, {"左足首", nullptr}},
    {HB::RightUpperLeg, {"右足", nullptr}},
    {HB::RightLowerLeg, {"右ひざ", nullptr}},
    {HB::RightFoot, {"右足首", nullptr}},
};

// 指: 種類ごとの PMX の名前（人指 = 人差し指）。
const char* const kFingerNames[5] = {"親指", "人指", "中指", "薬指", "小指"};
const char* const kDigits[4] = {"０", "１", "２", "３"};

// オフセットの向きを決める「次の骨」（元と先の両方で使う）。
struct Link {
    HB from, to;
};
const Link kLinks[] = {
    {HB::LeftShoulder, HB::LeftUpperArm},   {HB::LeftUpperArm, HB::LeftLowerArm},
    {HB::LeftLowerArm, HB::LeftHand},       {HB::LeftHand, HB::LeftMiddleProximal},
    {HB::RightShoulder, HB::RightUpperArm}, {HB::RightUpperArm, HB::RightLowerArm},
    {HB::RightLowerArm, HB::RightHand},     {HB::RightHand, HB::RightMiddleProximal},
    {HB::LeftUpperLeg, HB::LeftLowerLeg},   {HB::LeftLowerLeg, HB::LeftFoot},
    {HB::LeftFoot, HB::LeftToes},           {HB::RightUpperLeg, HB::RightLowerLeg},
    {HB::RightLowerLeg, HB::RightFoot},     {HB::RightFoot, HB::RightToes},
};

bool IsTorso(HB b) {
    return b == HB::Hips || b == HB::Spine || b == HB::Chest || b == HB::UpperChest ||
           b == HB::Neck || b == HB::Head;
}

int FindBone(const std::vector<TargetBone>& bones, const std::string& name) {
    for (std::size_t i = 0; i < bones.size(); ++i)
        if (bones[i].name == name)
            return static_cast<int>(i);
    return -1;
}

// 元のクリップを、時刻 t（元のフレーム番号、小数あり）で読む。
Quat SampleRotation(const ClipTrack& t, float frame) {
    const int last = static_cast<int>(t.rotation.size()) - 1;
    if (last < 0)
        return Quat{};
    const float f = std::clamp(frame, 0.0f, static_cast<float>(last));
    const int i = std::min(static_cast<int>(f), last);
    const int j = std::min(i + 1, last);
    return Slerp(t.rotation[static_cast<std::size_t>(i)], t.rotation[static_cast<std::size_t>(j)],
                 f - static_cast<float>(i));
}
Vec3 SamplePosition(const ClipTrack& t, float frame) {
    const int last = static_cast<int>(t.position.size()) - 1;
    if (last < 0)
        return t.restPosition;
    const float f = std::clamp(frame, 0.0f, static_cast<float>(last));
    const int i = std::min(static_cast<int>(f), last);
    const int j = std::min(i + 1, last);
    const float a = f - static_cast<float>(i);
    const Vec3& p = t.position[static_cast<std::size_t>(i)];
    const Vec3& q = t.position[static_cast<std::size_t>(j)];
    return p + (q - p) * a;
}

} // namespace

VmdMotion Retarget(const HumanoidClip& clip, const std::vector<TargetBone>& bones,
                   const std::vector<TargetIk>& iks) {
    VmdMotion out;
    if (clip.frameCount <= 0 || clip.frameRate <= 0.0f || bones.empty())
        return out;

    // ---- 人型の骨 → PMX のボーン ------------------------------------------------
    int target[static_cast<int>(HB::Count)];
    std::fill(std::begin(target), std::end(target), -1);
    for (const Role& r : kRoles)
        for (const char* name : r.names)
            if (name != nullptr && target[static_cast<int>(r.bone)] < 0)
                target[static_cast<int>(r.bone)] = FindBone(bones, name);
    // 胸: 上半身2 があれば、元のいちばん上の胸（UpperChest、無ければ Chest）をそこへ。
    if (const int chest2 = FindBone(bones, "上半身2"); chest2 >= 0)
        target[static_cast<int>(clip.Find(HB::UpperChest) ? HB::UpperChest : HB::Chest)] = chest2;
    // 指: 親指は「０」があれば ０・１・２、無ければ １・２。ほかは １・２・３。
    for (int side = 0; side < 2; ++side) {
        const std::string pre = side == 0 ? "左" : "右";
        const int base = static_cast<int>(side == 0 ? HB::LeftThumbProximal : HB::RightThumbProximal);
        for (int kind = 0; kind < 5; ++kind) {
            int first = 1;
            if (kind == 0 && FindBone(bones, pre + kFingerNames[0] + kDigits[0]) >= 0)
                first = 0;
            for (int seg = 0; seg < 3; ++seg) {
                const int digit = first + seg;
                if (digit > 3)
                    break;
                target[base + kind * 3 + seg] = FindBone(bones, pre + kFingerNames[kind] + kDigits[digit]);
            }
        }
    }
    const int center = FindBone(bones, "センター");
    // 向きを測るだけの骨（キーは打たない）: 足首の向きは つま先 で決める。
    int reference[static_cast<int>(HB::Count)];
    std::copy(std::begin(target), std::end(target), std::begin(reference));
    reference[static_cast<int>(HB::LeftToes)] = FindBone(bones, "左つま先");
    reference[static_cast<int>(HB::RightToes)] = FindBone(bones, "右つま先");

    // ---- 元の座標の向き ---------------------------------------------------------
    const auto rest = [&](HB b, Vec3& p) {
        const ClipTrack* t = clip.Find(b);
        if (t != nullptr)
            p = t->restPosition;
        return t != nullptr;
    };
    Vec3 a, b2, hips, top;
    Vec3 left{1, 0, 0}, up{0, 1, 0};
    if ((rest(HB::LeftUpperArm, a) && rest(HB::RightUpperArm, b2)) ||
        (rest(HB::LeftUpperLeg, a) && rest(HB::RightUpperLeg, b2)))
        left = Normalize(a - b2);
    if (rest(HB::Hips, hips) && (rest(HB::Head, top) || rest(HB::Neck, top) || rest(HB::Spine, top)))
        up = Normalize(top - hips);
    left = Normalize(left - up * Dot(left, up));
    Vec3 front = Cross(left, up); // 右手系なら前
    {
        Vec3 foot, toes;
        if ((rest(HB::LeftFoot, foot) && rest(HB::LeftToes, toes)) ||
            (rest(HB::RightFoot, foot) && rest(HB::RightToes, toes)))
            if (Dot(toes - foot, front) < 0.0f)
                front = front * -1.0f;
    }
    if (clip.hasAxes) {
        left = clip.axisLeft;
        up = clip.axisUp;
        front = clip.axisFront;
    }
    Mat3 M; // 元 → MMD
    const Vec3 rows[3] = {left, up, front * -1.0f};
    for (int r = 0; r < 3; ++r) {
        M.m[r][0] = rows[r].x;
        M.m[r][1] = rows[r].y;
        M.m[r][2] = rows[r].z;
    }
    const Mat3 Mt = Transpose(M);

    // ---- 骨ごとのオフセット -----------------------------------------------------
    Quat offset[static_cast<int>(HB::Count)];
    bool hasOffset[static_cast<int>(HB::Count)] = {};
    const auto setOffset = [&](HB from, HB to) {
        const int tf = reference[static_cast<int>(from)], tt = reference[static_cast<int>(to)];
        Vec3 sf, st;
        if (tf < 0 || tt < 0 || !rest(from, sf) || !rest(to, st))
            return;
        const Vec3 srcDir = M * (st - sf);
        const Vec3 dstDir = bones[static_cast<std::size_t>(tt)].position - bones[static_cast<std::size_t>(tf)].position;
        if (Length(srcDir) < 1e-6f || Length(dstDir) < 1e-6f)
            return;
        offset[static_cast<int>(from)] = FromTo(dstDir, srcDir);
        hasOffset[static_cast<int>(from)] = true;
    };
    for (const Link& l : kLinks)
        setOffset(l.from, l.to);
    for (int side = 0; side < 2; ++side) {
        const int base = static_cast<int>(side == 0 ? HB::LeftThumbProximal : HB::RightThumbProximal);
        for (int kind = 0; kind < 5; ++kind)
            for (int seg = 0; seg < 2; ++seg)
                setOffset(static_cast<HB>(base + kind * 3 + seg), static_cast<HB>(base + kind * 3 + seg + 1));
    }
    // 向きの決まらない骨（指先・指の無い手など）は、親の骨のオフセットを引き継ぐ。
    const auto parentHuman = [&](HB b) -> HB {
        const int i = static_cast<int>(b);
        if (i >= static_cast<int>(HB::LeftThumbProximal)) {
            const int base = static_cast<int>(i >= static_cast<int>(HB::RightThumbProximal)
                                                  ? HB::RightThumbProximal
                                                  : HB::LeftThumbProximal);
            const int seg = (i - base) % 3;
            if (seg > 0)
                return static_cast<HB>(i - 1);
            return base == static_cast<int>(HB::LeftThumbProximal) ? HB::LeftHand : HB::RightHand;
        }
        switch (b) {
        case HB::LeftHand: return HB::LeftLowerArm;
        case HB::RightHand: return HB::RightLowerArm;
        case HB::LeftFoot: return HB::LeftLowerLeg;
        case HB::RightFoot: return HB::RightLowerLeg;
        default: return HB::Count;
        }
    };
    for (int i = 0; i < static_cast<int>(HB::Count); ++i) {
        const HB b = static_cast<HB>(i);
        if (hasOffset[i] || IsTorso(b))
            continue;
        for (HB p = parentHuman(b); p != HB::Count; p = parentHuman(p))
            if (hasOffset[static_cast<int>(p)]) {
                offset[i] = offset[static_cast<int>(p)];
                break;
            }
    }

    // ---- 動かす PMX のボーンと、いちばん近い動かす祖先 ----------------------------
    struct Driven {
        int bone;          // PMX の番号
        const ClipTrack* track;
        Quat offset;
        Mat3 restInverse;  // Rrestᵀ
    };
    std::vector<Driven> driven;
    std::vector<int> drivenOf(bones.size(), -1);
    for (int i = 0; i < static_cast<int>(HB::Count); ++i) {
        const int t = target[i];
        const ClipTrack* track = clip.Find(static_cast<HB>(i));
        if (t < 0 || track == nullptr || drivenOf[static_cast<std::size_t>(t)] >= 0)
            continue;
        drivenOf[static_cast<std::size_t>(t)] = static_cast<int>(driven.size());
        driven.push_back({t, track, offset[i], Transpose(ToMatrix(track->restRotation))});
    }
    // IK: キーを打つ骨をリンクに含むもの（足 IK など）だけを切る。ほかの IK（腕 IK の作りで、
    // 別の骨を腕についてこさせるものなど）は効かせたままにする。
    for (const TargetIk& ik : iks) {
        bool fights = false;
        for (int link : ik.links)
            fights = fights || (link >= 0 && static_cast<std::size_t>(link) < drivenOf.size() &&
                                drivenOf[static_cast<std::size_t>(link)] >= 0);
        if (fights)
            out.ikOff.push_back(ik.rawName);
    }
    std::vector<int> drivenParent(driven.size(), -1);
    for (std::size_t d = 0; d < driven.size(); ++d)
        for (int p = bones[static_cast<std::size_t>(driven[d].bone)].parent; p >= 0;
             p = bones[static_cast<std::size_t>(p)].parent)
            if (drivenOf[static_cast<std::size_t>(p)] >= 0) {
                drivenParent[d] = drivenOf[static_cast<std::size_t>(p)];
                break;
            }

    // ---- センターの拡大率と高さの基準 ---------------------------------------------
    const auto len = [](const Vec3& p, const Vec3& q) { return Length(q - p); };
    float scale = 0.0f;
    {
        Vec3 u, l, f;
        float srcLeg = 0.0f;
        if ((rest(HB::LeftUpperLeg, u) && rest(HB::LeftLowerLeg, l) && rest(HB::LeftFoot, f)) ||
            (rest(HB::RightUpperLeg, u) && rest(HB::RightLowerLeg, l) && rest(HB::RightFoot, f)))
            srcLeg = len(u, l) + len(l, f);
        float dstLeg = 0.0f;
        for (const char* pre : {"左", "右"}) {
            const int tu = FindBone(bones, std::string(pre) + "足");
            const int tl = FindBone(bones, std::string(pre) + "ひざ");
            const int tf = FindBone(bones, std::string(pre) + "足首");
            if (tu >= 0 && tl >= 0 && tf >= 0) {
                dstLeg = len(bones[static_cast<std::size_t>(tu)].position, bones[static_cast<std::size_t>(tl)].position) +
                         len(bones[static_cast<std::size_t>(tl)].position, bones[static_cast<std::size_t>(tf)].position);
                break;
            }
        }
        if (srcLeg > 1e-6f && dstLeg > 1e-6f)
            scale = dstLeg / srcLeg;
    }
    const ClipTrack* hipsTrack = clip.Find(HB::Hips);
    float floorHeight = std::numeric_limits<float>::max(); // 立つ場面の、低いほうの足首の高さ
    float restHipsAboveAnkle = 0.0f;
    {
        Vec3 h, f;
        // 基準は「脚をまっすぐ伸ばして立ったときの、腰の足首からの高さ」（腰から脚の付け根までの高さ
        // ＋ 太もも ＋ すね）。初期姿勢の脚が曲がっていても（マッスルの基準の姿勢など）立ち姿が浮かない。
        Vec3 u, l;
        if (rest(HB::Hips, h) && ((rest(HB::LeftUpperLeg, u) && rest(HB::LeftLowerLeg, l) && rest(HB::LeftFoot, f)) ||
                                  (rest(HB::RightUpperLeg, u) && rest(HB::RightLowerLeg, l) && rest(HB::RightFoot, f))))
            restHipsAboveAnkle = Dot(h - u, up) + len(u, l) + len(l, f);
        else if (rest(HB::Hips, h) && (rest(HB::LeftFoot, f) || rest(HB::RightFoot, f)))
            restHipsAboveAnkle = Dot(h - f, up);

        // 床の高さ: 立つ場面（腰が足首から、まっすぐ立ったときの 7 割以上の高さにあるフレーム）の、
        // 低いほうの足首の高さの、下から 25% の値（足をひねった一瞬などの外れ値や、足が床に着いたことを
        // 記録しないモーションキャプチャの、足の高さの揺れに引っ張られない）。
        // 寝転ぶ・しゃがむ場面は足首が立つときより低くなるので数えない。
        // 立つ場面が無いクリップ（座りポーズだけなど）は、全部のフレームのいちばん低い足首。
        const ClipTrack* feet[2] = {clip.Find(HB::LeftFoot), clip.Find(HB::RightFoot)};
        float lowestAll = std::numeric_limits<float>::max();
        std::vector<float> standingLowest;
        for (int frame = 0; frame < clip.frameCount; ++frame) {
            float lowest = std::numeric_limits<float>::max();
            for (const ClipTrack* t : feet)
                if (t != nullptr && static_cast<std::size_t>(frame) < t->position.size())
                    lowest = std::min(lowest, Dot(t->position[static_cast<std::size_t>(frame)], up));
            if (lowest == std::numeric_limits<float>::max())
                continue;
            lowestAll = std::min(lowestAll, lowest);
            const bool standing =
                hipsTrack != nullptr && static_cast<std::size_t>(frame) < hipsTrack->position.size() &&
                Dot(hipsTrack->position[static_cast<std::size_t>(frame)], up) - lowest >= 0.7f * restHipsAboveAnkle;
            if (standing)
                standingLowest.push_back(lowest);
        }
        if (!standingLowest.empty()) {
            const std::size_t k = standingLowest.size() / 4; // 下から 25%
            std::nth_element(standingLowest.begin(), standingLowest.begin() + static_cast<std::ptrdiff_t>(k),
                             standingLowest.end());
            floorHeight = standingLowest[k];
        }
        if (floorHeight == std::numeric_limits<float>::max())
            floorHeight = lowestAll;
        if (floorHeight == std::numeric_limits<float>::max())
            floorHeight = 0.0f;
    }

    // ---- キー -----------------------------------------------------------------------
    const float seconds = static_cast<float>(clip.frameCount - 1) / clip.frameRate;
    const int vmdFrames = static_cast<int>(seconds * 30.0f + 1e-3f) + 1;
    std::vector<Mat3> world(driven.size());
    for (int k = 0; k < vmdFrames; ++k) {
        const float srcFrame = static_cast<float>(k) / 30.0f * clip.frameRate;
        for (std::size_t d = 0; d < driven.size(); ++d) {
            const Mat3 R = ToMatrix(SampleRotation(*driven[d].track, srcFrame));
            const Mat3 D = M * (R * driven[d].restInverse) * Mt;
            world[d] = D * ToMatrix(driven[d].offset);
        }
        for (std::size_t d = 0; d < driven.size(); ++d) {
            const Mat3 local =
                drivenParent[d] >= 0 ? Transpose(world[static_cast<std::size_t>(drivenParent[d])]) * world[d] : world[d];
            VmdBoneKey key;
            key.rawName = bones[static_cast<std::size_t>(driven[d].bone)].rawName;
            key.frame = static_cast<std::uint32_t>(k);
            key.rotation = ToQuat(local);
            out.bones.push_back(key);
        }
        if (center >= 0 && hipsTrack != nullptr && scale > 0.0f) {
            const Vec3 p = SamplePosition(*hipsTrack, srcFrame);
            const Vec3 moved = M * (p - SamplePosition(*hipsTrack, 0.0f));
            VmdBoneKey key;
            key.rawName = bones[static_cast<std::size_t>(center)].rawName;
            key.frame = static_cast<std::uint32_t>(k);
            key.position = {moved.x * scale, (Dot(p, up) - floorHeight - restHipsAboveAnkle) * scale,
                            moved.z * scale};
            out.bones.push_back(key);
        }
    }
    return out;
}

} // namespace mdsmotion
