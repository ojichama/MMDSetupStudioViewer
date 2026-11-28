// 人型モーションの読み込みと、PMX の骨への合わせ込み（port/motion）のテスト。

#include "humanoid_motion.hpp"
#include "anim_builder.hpp"
#include "fbx_builder.hpp"
#include "vrma_builder.hpp"

#include <cmath>
#include <cstdio>
#include <string>

using namespace mdsmotion;

namespace {

int g_failures = 0;

void Check(bool condition, const char* name) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", name);
        ++g_failures;
    }
}

bool Near(float a, float b, float tol = 1e-3f) { return std::fabs(a - b) <= tol; }
bool Near(const Vec3& a, float x, float y, float z, float tol = 1e-3f) {
    return Near(a.x, x, tol) && Near(a.y, y, tol) && Near(a.z, z, tol);
}

// 前置きつきの名前（rig:）の小さな BVH。腰の下に脚 1 本と、背骨→首→頭、左腕。
// 2 フレーム目は、腰が上へ 5 動いて Z まわりに 90 度回る。
const char kSmallBvh[] = R"(HIERARCHY
ROOT rig:Hips
{
	OFFSET 0.0 100.0 0.0
	CHANNELS 6 Xposition Yposition Zposition Zrotation Xrotation Yrotation
	JOINT rig:LeftUpLeg
	{
		OFFSET 10.0 0.0 0.0
		CHANNELS 3 Zrotation Xrotation Yrotation
		JOINT rig:LeftLeg
		{
			OFFSET 0.0 -45.0 0.0
			CHANNELS 3 Zrotation Xrotation Yrotation
			End Site
			{
				OFFSET 0.0 -45.0 0.0
			}
		}
	}
	JOINT rig:Spine
	{
		OFFSET 0.0 10.0 0.0
		CHANNELS 3 Zrotation Xrotation Yrotation
		JOINT rig:Neck
		{
			OFFSET 0.0 40.0 0.0
			CHANNELS 3 Zrotation Xrotation Yrotation
			JOINT rig:Head
			{
				OFFSET 0.0 10.0 0.0
				CHANNELS 3 Zrotation Xrotation Yrotation
				End Site
				{
					OFFSET 0.0 20.0 0.0
				}
			}
		}
		JOINT rig:LeftArm
		{
			OFFSET 15.0 35.0 0.0
			CHANNELS 3 Zrotation Xrotation Yrotation
			End Site
			{
				OFFSET 25.0 0.0 0.0
			}
		}
	}
}
MOTION
Frames: 2
Frame Time: 0.0333333
0 100 0 0 0 0  0 0 0  0 0 0  0 0 0  0 0 0  0 0 0  0 0 0
0 105 0 90 0 0  0 0 0  0 0 0  0 0 0  0 0 0  0 0 0  0 0 0
)";

void ReadsBvhSkeletonAndFrames() {
    HumanoidClip clip;
    std::string error;
    Check(ReadBvh(kSmallBvh, &clip, &error), "BVH: reads");
    Check(Near(clip.frameRate, 30.0f, 0.01f), "BVH: frame rate from Frame Time");
    Check(clip.frameCount == 2, "BVH: frame count");

    const ClipTrack* hips = clip.Find(HumanBone::Hips);
    const ClipTrack* thigh = clip.Find(HumanBone::LeftUpperLeg);
    const ClipTrack* shin = clip.Find(HumanBone::LeftLowerLeg);
    const ClipTrack* arm = clip.Find(HumanBone::LeftUpperArm);
    Check(hips && thigh && shin && arm, "BVH: prefixed names map to humanoid bones");
    Check(clip.Find(HumanBone::Spine) && clip.Find(HumanBone::Neck) && clip.Find(HumanBone::Head),
          "BVH: spine, neck, head");
    if (!(hips && thigh && shin && arm))
        return;

    Check(Near(hips->restPosition, 0, 100, 0), "BVH: rest of the root is its OFFSET");
    Check(Near(thigh->restPosition, 10, 100, 0), "BVH: rest adds the offsets down the chain");
    Check(Near(arm->restPosition, 15, 145, 0), "BVH: rest of the arm");
    Check(thigh->position.size() == 2 && thigh->rotation.size() == 2, "BVH: one sample per frame");

    // 1 フレーム目（初期姿勢と同じ値）
    Check(Near(thigh->position[0], 10, 100, 0), "BVH: frame 0 equals rest");
    // 2 フレーム目: 腰が (0,105,0) で Z まわり +90 度 → 脚の付け根は (0,115,0)
    Check(Near(hips->position[1], 0, 105, 0), "BVH: root position channel");
    Check(Near(thigh->position[1], 0, 115, 0), "BVH: child position follows the root rotation");
    // 子の回転も腰と同じ（Z まわり 90 度）
    const Quat q = shin->rotation[1];
    const float s = std::sqrt(0.5f);
    Check(Near(std::fabs(q.z), s) && Near(std::fabs(q.w), s) && Near(q.x, 0) && Near(q.y, 0),
          "BVH: world rotation of a child is the parent's");
}

// ---- VRMA の読み取り（seam ①）--------------------------------------------------
// 根 → 腰 → 左上腕 → 左前腕。左上腕は初期姿勢で X まわり 30 度回っている（向きは変わらない）。
// 1 秒のアニメーション: 腰が 0.1 上がり、左上腕は 30 度の回転から Z まわり -90 度（下向き）へ。
void ReadsVrmaNodesAndAnimation() {
    const float h = std::sqrt(0.5f);
    const float s30 = std::sin(15 * 3.14159265f / 180), c30 = std::cos(15 * 3.14159265f / 180);
    vrmatest::Builder b;
    const int root = b.AddNode("Root");
    const int hips = b.AddNode("Hips", {0, 1, 0});
    const int arm = b.AddNode("UpperArm", {0.2f, 0.4f, 0}, {s30, 0, 0, c30});
    const int fore = b.AddNode("LowerArm", {0.25f, 0, 0});
    b.Child(root, hips);
    b.Child(hips, arm);
    b.Child(arm, fore);
    b.Human("hips", hips);
    b.Human("leftUpperArm", arm);
    b.Human("leftLowerArm", fore);
    b.Animate({hips, false, {0, 1}, {0, 1, 0, 0, 1.1f, 0}});
    b.Animate({arm, true, {0, 1}, {s30, 0, 0, c30, 0, 0, -h, h}});

    HumanoidClip clip;
    std::string error;
    Check(ReadVrma(b.Build(), &clip, &error), "VRMA: reads");
    Check(Near(clip.frameRate, 30.0f), "VRMA: sampled at 30 fps");
    Check(clip.frameCount == 31, "VRMA: 1 second is 31 frames");
    const ClipTrack* hipsT = clip.Find(HumanBone::Hips);
    const ClipTrack* armT = clip.Find(HumanBone::LeftUpperArm);
    const ClipTrack* foreT = clip.Find(HumanBone::LeftLowerArm);
    Check(hipsT && armT && foreT, "VRMA: humanBones map to humanoid bones");
    if (!(hipsT && armT && foreT) || foreT->position.size() != 31)
        return;
    Check(Near(armT->restPosition, 0.2f, 1.4f, 0), "VRMA: rest position from node translations");
    Check(Near(armT->restRotation.x, s30) && Near(armT->restRotation.w, c30),
          "VRMA: rest rotation from the node");
    Check(Near(foreT->restPosition, 0.45f, 1.4f, 0), "VRMA: rest of the child");
    Check(Near(hipsT->position[30], 0, 1.1f, 0), "VRMA: hips translation animated");
    Check(Near(foreT->position[30], 0.2f, 1.25f, 0), "VRMA: animated rotation replaces the node's");
    Check(Near(hipsT->position[15], 0, 1.05f, 0), "VRMA: linear between keys");
}

// ---- FBX の読み取り（seam ①）---------------------------------------------------
// 骨: 腰 → 左上腕 → 左前腕。骨ではない節（メッシュ）も 1 つ。cm。
// 1 秒のアニメーション: 腰が 10 上がり、左上腕が Z まわり 0 → -90 度（下向き）。
void ReadsFbxBonesAndAnimation() {
    fbxtest::Builder b;
    b.AddMeshNode("Body", -1);
    const int hips = b.AddBone("Hips", -1, 0, 100, 0);
    const int arm = b.AddBone("LeftArm", hips, 20, 40, 0);
    b.AddBone("LeftForeArm", arm, 25, 0, 0);
    b.Animate(hips, 'T', 1, {0, 1}, {100, 110});
    b.Animate(arm, 'R', 2, {0, 1}, {0, -90});
    const std::string text = b.Build();

    HumanoidClip clip;
    std::string error;
    Check(ReadFbx(std::vector<std::uint8_t>(text.begin(), text.end()), &clip, &error), "FBX: reads");
    if (!error.empty())
        std::fprintf(stderr, "  (%s)\n", error.c_str());
    Check(Near(clip.frameRate, 30.0f), "FBX: sampled at 30 fps");
    Check(clip.frameCount == 31, "FBX: 1 second is 31 frames");
    const ClipTrack* hipsT = clip.Find(HumanBone::Hips);
    const ClipTrack* armT = clip.Find(HumanBone::LeftUpperArm);
    const ClipTrack* foreT = clip.Find(HumanBone::LeftLowerArm);
    Check(hipsT && armT && foreT, "FBX: bone names map to humanoid bones");
    if (!(hipsT && armT && foreT) || foreT->position.size() != 31)
        return;
    Check(Near(foreT->restPosition, 45, 140, 0), "FBX: rest from the default transforms");
    Check(Near(hipsT->position[30], 0, 110, 0), "FBX: hips translation animated");
    Check(Near(foreT->position[30], 20, 125, 0, 0.01f), "FBX: arm rotation carries the forearm");
    Check(Near(hipsT->position[15], 0, 105, 0, 0.01f), "FBX: linear between keys");
}

// ---- マッスルのクリップ（.anim）の読み取り（seam ①）--------------------------------
Vec3 DirOf(const ClipTrack& from, const ClipTrack& to, int frame) {
    const Vec3 a = from.position[static_cast<std::size_t>(frame)], b = to.position[static_cast<std::size_t>(frame)];
    const float l = std::sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y) + (b.z - a.z) * (b.z - a.z));
    return {(b.x - a.x) / l, (b.y - a.y) * 1 / l, (b.z - a.z) / l};
}

// 正解は、同じマッスルで人型の骨を実際に動かして測った骨の向き（右が +X・上が +Y・前が +Z）。
//   0 フレーム目: 全部 0（基準の姿勢）
//   1 フレーム目: 左腕の上げ下げ +1、右すねの伸ばし -1
//   2 フレーム目: 左腕のねじれ +1、体が Y まわり +90 度、体の位置が 0.2 上がる
void ReadsMuscleClip() {
    const float h = std::sqrt(0.5f);
    const std::string text = animtest::MakeAnim({
        {"Left Arm Down-Up", {0, 1, 0}},
        {"Right Lower Leg Stretch", {0, -1, 0}},
        {"Left Arm Twist In-Out", {0, 0, 1}},
        {"LeftHand.Index.1 Stretched", {0, 0, 0}},
        {"RootQ.x", {0, 0, 0}}, {"RootQ.y", {0, 0, h}}, {"RootQ.z", {0, 0, 0}}, {"RootQ.w", {1, 1, h}},
        {"RootT.x", {0, 0, 0}}, {"RootT.y", {1, 1, 1.2f}}, {"RootT.z", {0, 0, 0}},
    });
    HumanoidClip clip;
    std::string error;
    Check(ReadAnim(text, &clip, &error), "anim: reads");
    if (!error.empty())
        std::fprintf(stderr, "  (%s)\n", error.c_str());
    Check(clip.frameCount == 3, "anim: 3 frames at 30 fps");
    const ClipTrack* ua = clip.Find(HumanBone::LeftUpperArm);
    const ClipTrack* la = clip.Find(HumanBone::LeftLowerArm);
    const ClipTrack* hand = clip.Find(HumanBone::LeftHand);
    const ClipTrack* shin = clip.Find(HumanBone::RightLowerLeg);
    const ClipTrack* foot = clip.Find(HumanBone::RightFoot);
    const ClipTrack* hips = clip.Find(HumanBone::Hips);
    Check(ua && la && hand && shin && foot && hips && clip.Find(HumanBone::LeftIndexDistal),
          "anim: body and finger bones");
    if (!(ua && la && hand && shin && foot && hips) || ua->position.size() != 3)
        return;
    const float tol = 0.01f;
    Check(Near(DirOf(*ua, *la, 0), -0.6607f, -0.6045f, 0.4451f, tol), "anim: zero pose arm");
    Check(Near(DirOf(*shin, *foot, 0), 0, -0.5891f, -0.8081f, tol), "anim: zero pose shin");
    Check(Near(DirOf(*ua, *la, 1), -0.4806f, 0.8731f, 0.0823f, tol), "anim: arm down-up +1");
    Check(Near(DirOf(*shin, *foot, 1), 0, 0.6935f, -0.7205f, tol), "anim: lower leg stretch -1");
    // ねじれ: 前腕の向きが変わる（ねじれの半分は前腕へ渡る）。体が 90 度回っているので戻して比べる。
    const Vec3 f2 = DirOf(*la, *hand, 2);
    const Vec3 unturned{-f2.z, f2.y, f2.x}; // Y まわり -90 度
    Check(Near(unturned, -0.7101f, 0.6631f, 0.2369f, tol), "anim: arm twist moves the forearm");
    Check(hips->position[2].y > hips->position[0].y + 0.15f, "anim: body position raises the hips");
}

// ---- 合わせ込み（seam ②）-----------------------------------------------------
// テスト専用の小さな回転の計算（実装とは別に書く）。列ベクトルを回す決まり。
struct M3 {
    float m[3][3];
};
M3 QM(const Quat& q) {
    const float x = q.x, y = q.y, z = q.z, w = q.w;
    return {{{1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)},
             {2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)},
             {2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)}}};
}
M3 Mul(const M3& a, const M3& b) {
    M3 r{};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            for (int k = 0; k < 3; ++k)
                r.m[i][j] += a.m[i][k] * b.m[k][j];
    return r;
}
Vec3 Apply(const M3& a, const Vec3& v) {
    return {a.m[0][0] * v.x + a.m[0][1] * v.y + a.m[0][2] * v.z,
            a.m[1][0] * v.x + a.m[1][1] * v.y + a.m[1][2] * v.z,
            a.m[2][0] * v.x + a.m[2][1] * v.y + a.m[2][2] * v.z};
}
Vec3 Dir(const Vec3& a, const Vec3& b) {
    Vec3 d{b.x - a.x, b.y - a.y, b.z - a.z};
    const float l = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    return {d.x / l, d.y / l, d.z / l};
}

// 元: 右手系・Y が上・+Z が前・cm（BVH と同じ）。T ポーズ。
struct SourceRig {
    struct J {
        HumanBone bone;
        Vec3 pos;
    };
    std::vector<J> joints = {
        {HumanBone::Hips, {0, 100, 0}},          {HumanBone::Spine, {0, 110, 0}},
        {HumanBone::Neck, {0, 150, 0}},          {HumanBone::Head, {0, 160, 0}},
        {HumanBone::LeftShoulder, {5, 145, 0}},  {HumanBone::LeftUpperArm, {15, 145, 0}},
        {HumanBone::LeftLowerArm, {40, 145, 0}}, {HumanBone::LeftHand, {65, 145, 0}},
        {HumanBone::RightShoulder, {-5, 145, 0}}, {HumanBone::RightUpperArm, {-15, 145, 0}},
        {HumanBone::RightLowerArm, {-40, 145, 0}}, {HumanBone::RightHand, {-65, 145, 0}},
        {HumanBone::LeftUpperLeg, {10, 95, 0}},  {HumanBone::LeftLowerLeg, {10, 50, 0}},
        {HumanBone::LeftFoot, {10, 5, 0}},       {HumanBone::LeftToes, {10, 0, 10}},
        {HumanBone::RightUpperLeg, {-10, 95, 0}}, {HumanBone::RightLowerLeg, {-10, 50, 0}},
        {HumanBone::RightFoot, {-10, 5, 0}},     {HumanBone::RightToes, {-10, 0, 10}},
    };
};

// フレームごとの元の姿勢: 0 = 初期姿勢、1 = 左上腕を 90 度下ろす、2 = 体ごと左へ 90 度回り、
// 腰が上へ 10・前へ 20 動く。
HumanoidClip MakeClip() {
    SourceRig rig;
    HumanoidClip clip;
    clip.frameRate = 30.0f;
    clip.frameCount = 3;
    const float h = std::sqrt(0.5f);
    const Quat armDown{0, 0, -h, h}; // Z まわり -90 度: +X → -Y
    const Quat turnLeft{0, h, 0, h}; // Y まわり +90 度: +Z（前）→ +X（左）
    for (const SourceRig::J& j : rig.joints) {
        ClipTrack t;
        t.bone = j.bone;
        t.restPosition = j.pos;
        for (int f = 0; f < 3; ++f) {
            Quat q{};
            Vec3 p = j.pos;
            if (f == 1 && (j.bone == HumanBone::LeftUpperArm || j.bone == HumanBone::LeftLowerArm ||
                           j.bone == HumanBone::LeftHand))
                q = armDown; // 位置はこのテストでは使わない（回転で向きを見る）
            if (f == 2) {
                q = turnLeft;
                if (j.bone == HumanBone::Hips)
                    p = {0, 110, 20};
            }
            t.rotation.push_back(q);
            t.position.push_back(p);
        }
        clip.tracks.push_back(t);
    }
    return clip;
}

// 先: MMD の座標（左手系・Y が上・-Z が前）。A ポーズ（腕が 35 度下がる）。
std::vector<TargetBone> MakeTarget() {
    const float c = std::cos(35 * 3.14159265f / 180), s = std::sin(35 * 3.14159265f / 180);
    std::vector<TargetBone> b;
    const auto add = [&](const char* name, int parent, Vec3 p) {
        TargetBone t;
        t.name = name;
        t.rawName = name;
        t.parent = parent;
        t.position = p;
        b.push_back(t);
        return static_cast<int>(b.size()) - 1;
    };
    const int center = add("センター", -1, {0, 8, 0});
    const int lower = add("下半身", center, {0, 11, 0});
    const int upper = add("上半身", center, {0, 11.5f, 0});
    const int neck = add("首", upper, {0, 17, 0});
    add("頭", neck, {0, 18, 0});
    for (int side = 0; side < 2; ++side) {
        const float k = side == 0 ? 1.0f : -1.0f;
        const std::string pre = side == 0 ? "左" : "右";
        const int sh = add((pre + "肩").c_str(), upper, {0.5f * k, 16.5f, 0});
        const int arm = add((pre + "腕").c_str(), sh, {1.5f * k, 16.3f, 0});
        const int elbow = add((pre + "ひじ").c_str(), arm, {(1.5f + 2.5f * c) * k, 16.3f - 2.5f * s, 0});
        add((pre + "手首").c_str(), elbow, {(1.5f + 5.0f * c) * k, 16.3f - 5.0f * s, 0});
        const int leg = add((pre + "足").c_str(), lower, {1.0f * k, 10.5f, 0});
        const int knee = add((pre + "ひざ").c_str(), leg, {1.0f * k, 6, 0});
        const int ankle = add((pre + "足首").c_str(), knee, {1.0f * k, 1, 0});
        add((pre + "つま先").c_str(), ankle, {1.0f * k, 0, -1});
        // 腕についてくる別の骨（腕 IK の作り）。キーは打たない。
        add((pre + "腕+").c_str(), sh, {1.5f * k, 16.3f, 0});
    }
    return b;
}

int IndexOf(const std::vector<TargetBone>& b, const char* name) {
    for (std::size_t i = 0; i < b.size(); ++i)
        if (b[i].name == name)
            return static_cast<int>(i);
    return -1;
}

// キーを掛けたときの、ボーン i のワールドの回転（親から順に掛ける）。
M3 WorldOf(const std::vector<TargetBone>& b, const VmdMotion& m, int i, std::uint32_t frame) {
    M3 local = QM(Quat{});
    for (const VmdBoneKey& k : m.bones)
        if (k.rawName == b[static_cast<std::size_t>(i)].rawName && k.frame == frame)
            local = QM(k.rotation);
    const int p = b[static_cast<std::size_t>(i)].parent;
    return p < 0 ? local : Mul(WorldOf(b, m, p, frame), local);
}

Vec3 PosedDir(const std::vector<TargetBone>& b, const VmdMotion& m, const char* from, const char* to,
              std::uint32_t frame) {
    const int i = IndexOf(b, from), j = IndexOf(b, to);
    return Apply(WorldOf(b, m, i, frame), Dir(b[static_cast<std::size_t>(i)].position,
                                              b[static_cast<std::size_t>(j)].position));
}

bool NearDir(const Vec3& a, float x, float y, float z) { return Near(a, x, y, z, 0.02f); }

void RetargetsTPoseClipOntoAPoseModel() {
    const std::vector<TargetBone> target = MakeTarget();
    // 足 IK はキーを打つ骨（ひざ・足）を回すので切る。腕 IK は「腕+」を回すだけなので切らない。
    const VmdMotion m = Retarget(MakeClip(), target,
                                 {{"左足ＩＫ", {IndexOf(target, "左ひざ"), IndexOf(target, "左足")}},
                                  {"左腕IK", {IndexOf(target, "左腕+")}},
                                  {"右足ＩＫ", {IndexOf(target, "右ひざ"), IndexOf(target, "右足")}}});

    // 0 フレーム目: 元は T ポーズなので、A ポーズの腕は水平まで上がる（オフセット）。
    Check(NearDir(PosedDir(target, m, "左腕", "左ひじ", 0), 1, 0, 0), "retarget: left arm level at rest");
    Check(NearDir(PosedDir(target, m, "右腕", "右ひじ", 0), -1, 0, 0), "retarget: right arm level at rest");
    Check(NearDir(PosedDir(target, m, "左ひざ", "左足首", 0), 0, -1, 0), "retarget: shin straight down");
    // 足先は元の向き（下へ 5・前へ 10）にそろう。前は MMD では -Z。
    Check(NearDir(PosedDir(target, m, "左足首", "左つま先", 0), 0, -0.447f, -0.894f),
          "retarget: toes point forward (-Z in MMD)");

    // 1 フレーム目: 左上腕を下ろした → 左腕と左ひじが真下
    Check(NearDir(PosedDir(target, m, "左腕", "左ひじ", 1), 0, -1, 0), "retarget: lowered arm points down");
    Check(NearDir(PosedDir(target, m, "左ひじ", "左手首", 1), 0, -1, 0), "retarget: forearm follows");
    Check(NearDir(PosedDir(target, m, "右腕", "右ひじ", 1), -1, 0, 0), "retarget: other arm unchanged");

    // 2 フレーム目: 体ごと左へ 90 度 → 左腕は後ろ（MMD の +Z）を指す
    Check(NearDir(PosedDir(target, m, "左腕", "左ひじ", 2), 0, 0, 1), "retarget: turning carries the arm");
    Check(NearDir(PosedDir(target, m, "左足首", "左つま先", 2), 0.894f, -0.447f, 0),
          "retarget: turning carries the feet");

    // センター: 脚の長さの比（先 9.5 / 元 90）で、上へ 10・前へ 20
    const float scale = 9.5f / 90.0f;
    bool found = false;
    for (const VmdBoneKey& k : m.bones)
        if (k.rawName == "センター" && k.frame == 2) {
            found = true;
            Check(Near(k.position, 0, 10 * scale, -20 * scale, 0.01f), "retarget: center moves scaled");
        }
    Check(found, "retarget: center has a key");
    Check(m.ikOff.size() == 2 && m.ikOff[0] == "左足ＩＫ" && m.ikOff[1] == "右足ＩＫ",
          "retarget: leg IK is turned off, the follower arm IK stays on");
}

// 初期姿勢で脚が曲がっているクリップ（マッスルの .anim の基準の姿勢がそう）でも、まっすぐ立った
// フレームのセンターの高さは 0（PMX の初期姿勢の立ち姿と同じ）になる。
void StandingHeightIgnoresBentRestLegs() {
    HumanoidClip clip;
    clip.frameRate = 30.0f;
    clip.frameCount = 1;
    clip.hasAxes = true;
    clip.axisLeft = {1, 0, 0};
    clip.axisUp = {0, 1, 0};
    clip.axisFront = {0, 0, 1};
    // 太もも 0.43・すね 0.44。初期姿勢はひざが曲がり、腰は足首の 0.71 上。立つと 0.92 上。
    const auto track = [&](HumanBone b, Vec3 rest, Vec3 now) {
        ClipTrack t;
        t.bone = b;
        t.restPosition = rest;
        t.rotation.push_back(Quat{});
        t.position.push_back(now);
        clip.tracks.push_back(t);
    };
    track(HumanBone::Hips, {0, 0.71f, 0}, {0, 1.0f, 0});
    track(HumanBone::Head, {0, 1.4f, 0}, {0, 1.7f, 0});
    for (int side = 0; side < 2; ++side) {
        const float k = side == 0 ? 1.0f : -1.0f;
        track(side == 0 ? HumanBone::LeftUpperLeg : HumanBone::RightUpperLeg, {0.1f * k, 0.66f, 0}, {0.1f * k, 0.95f, 0});
        track(side == 0 ? HumanBone::LeftLowerLeg : HumanBone::RightLowerLeg, {0.1f * k, 0.289f, 0.218f}, {0.1f * k, 0.52f, 0});
        track(side == 0 ? HumanBone::LeftFoot : HumanBone::RightFoot, {0.1f * k, 0.030f, -0.138f}, {0.1f * k, 0.08f, 0});
    }
    const VmdMotion m = Retarget(clip, MakeTarget(), {});
    bool found = false;
    for (const VmdBoneKey& k : m.bones)
        if (k.rawName == "センター") {
            found = true;
            char buf[96];
            std::snprintf(buf, sizeof buf, "retarget: standing frame is not lifted (center y %.3f)", k.position.y);
            Check(Near(k.position.y, 0.0f, 0.05f), buf);
        }
    Check(found, "retarget: center key exists");
}

// 立つ場面と寝転ぶ場面があるクリップ: 寝転ぶと足首は立っているときより低くなるが、床の高さは
// 立つ場面から決めるので、立つフレームは浮かない（0）。寝転ぶフレームはセンターが下がる。
void LyingFramesDoNotLiftStanding() {
    HumanoidClip clip;
    clip.frameRate = 30.0f;
    clip.frameCount = 2;
    clip.hasAxes = true;
    clip.axisLeft = {1, 0, 0};
    clip.axisUp = {0, 1, 0};
    clip.axisFront = {0, 0, 1};
    // 太もも 0.43・すね 0.44。0 フレーム目は立つ（足首は床から 0.08）、1 フレーム目は仰向けに寝る（足首 0.0）。
    const auto track = [&](HumanBone b, Vec3 rest, Vec3 stand, Vec3 lie) {
        ClipTrack t;
        t.bone = b;
        t.restPosition = rest;
        t.rotation = {Quat{}, Quat{}};
        t.position = {stand, lie};
        clip.tracks.push_back(t);
    };
    track(HumanBone::Hips, {0, 1.0f, 0}, {0, 1.0f, 0}, {0, 0.15f, 0});
    track(HumanBone::Head, {0, 1.7f, 0}, {0, 1.7f, 0}, {0, 0.1f, 0.7f});
    for (int side = 0; side < 2; ++side) {
        const float k = side == 0 ? 1.0f : -1.0f;
        track(side == 0 ? HumanBone::LeftUpperLeg : HumanBone::RightUpperLeg, {0.1f * k, 0.95f, 0},
              {0.1f * k, 0.95f, 0}, {0.1f * k, 0.1f, 0.05f});
        track(side == 0 ? HumanBone::LeftLowerLeg : HumanBone::RightLowerLeg, {0.1f * k, 0.52f, 0},
              {0.1f * k, 0.52f, 0}, {0.1f * k, 0.05f, -0.38f});
        track(side == 0 ? HumanBone::LeftFoot : HumanBone::RightFoot, {0.1f * k, 0.08f, 0},
              {0.1f * k, 0.08f, 0}, {0.1f * k, 0.0f, -0.82f});
    }
    const VmdMotion m = Retarget(clip, MakeTarget(), {});
    float stand = 99.0f, lie = 99.0f;
    for (const VmdBoneKey& k : m.bones)
        if (k.rawName == "センター")
            (k.frame == 0 ? stand : lie) = k.position.y;
    char buf[128];
    std::snprintf(buf, sizeof buf, "retarget: lying frames do not lift standing ones (stand %.3f, lie %.3f)", stand, lie);
    Check(Near(stand, 0.0f, 0.05f) && lie < -5.0f, buf);
}

// 立つ場面のうち 1 フレームだけ足首が低い（足をひねった瞬間など）: 床はその 1 フレームに引っ張られず、
// ふつうの立ち姿は浮かない。
void OneLowFrameDoesNotLiftStanding() {
    HumanoidClip clip;
    clip.frameRate = 30.0f;
    clip.frameCount = 40;
    clip.hasAxes = true;
    clip.axisLeft = {1, 0, 0};
    clip.axisUp = {0, 1, 0};
    clip.axisFront = {0, 0, 1};
    const auto track = [&](HumanBone b, Vec3 p, float lowDrop) {
        ClipTrack t;
        t.bone = b;
        t.restPosition = p;
        for (int f = 0; f < clip.frameCount; ++f) {
            t.rotation.push_back(Quat{});
            t.position.push_back(f == 7 ? Vec3{p.x, p.y - lowDrop, p.z} : p);
        }
        clip.tracks.push_back(t);
    };
    // 7 フレーム目だけ、体ごと 0.02 低い（足首が床から 0.06）
    track(HumanBone::Hips, {0, 1.0f, 0}, 0.02f);
    track(HumanBone::Head, {0, 1.7f, 0}, 0.02f);
    for (int side = 0; side < 2; ++side) {
        const float k = side == 0 ? 1.0f : -1.0f;
        track(side == 0 ? HumanBone::LeftUpperLeg : HumanBone::RightUpperLeg, {0.1f * k, 0.95f, 0}, 0.02f);
        track(side == 0 ? HumanBone::LeftLowerLeg : HumanBone::RightLowerLeg, {0.1f * k, 0.52f, 0}, 0.02f);
        track(side == 0 ? HumanBone::LeftFoot : HumanBone::RightFoot, {0.1f * k, 0.08f, 0}, 0.02f);
    }
    const VmdMotion m = Retarget(clip, MakeTarget(), {});
    float y = 99.0f;
    for (const VmdBoneKey& k : m.bones)
        if (k.rawName == "センター" && k.frame == 20)
            y = k.position.y;
    char buf[128];
    std::snprintf(buf, sizeof buf, "retarget: one low frame does not lift standing (center y %.3f)", y);
    Check(Near(y, 0.0f, 0.05f), buf);
}

} // namespace

// 調べもの用: humanoid_motion_test <file> で、人型の骨に当てはまった関節の一覧を出す。
int Inspect(const char* path) {
    static const char* kNames[] = {
        "Hips", "Spine", "Chest", "UpperChest", "Neck", "Head",
        "LShoulder", "LUpperArm", "LLowerArm", "LHand", "RShoulder", "RUpperArm", "RLowerArm", "RHand",
        "LUpperLeg", "LLowerLeg", "LFoot", "LToes", "RUpperLeg", "RLowerLeg", "RFoot", "RToes"};
    HumanoidClip clip;
    std::string error;
    if (!ReadHumanoidMotion(path, &clip, &error)) {
        std::printf("cannot read: %s\n", error.c_str());
        return 1;
    }
    std::printf("frames %d at %.2f fps, %zu humanoid bones\n", clip.frameCount, clip.frameRate,
                clip.tracks.size());
    for (int b = 0; b < static_cast<int>(HumanBone::Count); ++b) {
        const ClipTrack* t = clip.Find(static_cast<HumanBone>(b));
        if (b < 22)
            std::printf("  %-10s %s\n", kNames[b], t ? "ok" : "-");
    }
    int fingers = 0;
    for (int b = static_cast<int>(HumanBone::LeftThumbProximal); b < static_cast<int>(HumanBone::Count); ++b)
        fingers += clip.Find(static_cast<HumanBone>(b)) ? 1 : 0;
    std::printf("  fingers    %d / 30\n", fingers);
    return 0;
}

// 調べもの用: humanoid_motion_test --dump <file> <out.txt> で、骨ごと・フレームごとのワールドの回転を書く。
int Dump(const char* path, const char* outPath) {
    HumanoidClip clip;
    std::string error;
    if (!ReadHumanoidMotion(path, &clip, &error)) {
        std::printf("cannot read: %s\n", error.c_str());
        return 1;
    }
    FILE* f = std::fopen(outPath, "w");
    if (!f)
        return 1;
    for (const ClipTrack& t : clip.tracks)
        for (std::size_t i = 0; i < t.rotation.size(); ++i)
            std::fprintf(f, "%d %zu %.7g %.7g %.7g %.7g %.7g %.7g %.7g\n", static_cast<int>(t.bone), i, t.rotation[i].x,
                         t.rotation[i].y, t.rotation[i].z, t.rotation[i].w, t.position[i].x, t.position[i].y,
                         t.position[i].z);
    std::fclose(f);
    return 0;
}

int main(int argc, char** argv) {
    if (argc > 3 && std::string(argv[1]) == "--dump")
        return Dump(argv[2], argv[3]);
    if (argc > 1)
        return Inspect(argv[1]);
    ReadsBvhSkeletonAndFrames();
    ReadsVrmaNodesAndAnimation();
    ReadsFbxBonesAndAnimation();
    ReadsMuscleClip();
    RetargetsTPoseClipOntoAPoseModel();
    StandingHeightIgnoresBentRestLegs();
    LyingFramesDoNotLiftStanding();
    OneLowFrameDoesNotLiftStanding();
    if (g_failures == 0)
        std::printf("humanoid_motion_test: ok\n");
    return g_failures == 0 ? 0 : 1;
}
