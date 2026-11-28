// 人型のモーション（BVH・VRMA・FBX）を実際の PMX に読ませ、コアが計算したボーンの向きが BVH の向きと
// 合うかを確かめる（seam ③）。
//   humanoid_session_test <model.pmx>
// モデルは読むだけ。BVH は一時フォルダに書いて消す。

#include "sim_session.hpp"
#include "anim_builder.hpp"
#include "fbx_builder.hpp"
#include "vrma_builder.hpp"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {

int g_failures = 0;

void Check(bool condition, const std::string& name) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", name.c_str());
        ++g_failures;
    }
}

// 前置きつきの名前（rig:）・cm・右手系・+Z が前・T ポーズ。
// フレーム 0: 初期姿勢 / 1: 左上腕を 60 度下ろし、右ひざを 60 度曲げる /
// 2: 体ごと左へ 90 度回り、腰が 10 上がる。
const char kBvh[] = R"(HIERARCHY
ROOT rig:Hips
{
OFFSET 0 100 0
CHANNELS 6 Xposition Yposition Zposition Zrotation Xrotation Yrotation
JOINT rig:Spine
{
OFFSET 0 10 0
CHANNELS 3 Zrotation Xrotation Yrotation
JOINT rig:Spine1
{
OFFSET 0 15 0
CHANNELS 3 Zrotation Xrotation Yrotation
JOINT rig:Spine2
{
OFFSET 0 15 0
CHANNELS 3 Zrotation Xrotation Yrotation
JOINT rig:Neck
{
OFFSET 0 10 0
CHANNELS 3 Zrotation Xrotation Yrotation
JOINT rig:Head
{
OFFSET 0 10 0
CHANNELS 3 Zrotation Xrotation Yrotation
End Site
{
OFFSET 0 15 0
}
}
}
JOINT rig:LeftShoulder
{
OFFSET 5 5 0
CHANNELS 3 Zrotation Xrotation Yrotation
JOINT rig:LeftArm
{
OFFSET 10 0 0
CHANNELS 3 Zrotation Xrotation Yrotation
JOINT rig:LeftForeArm
{
OFFSET 25 0 0
CHANNELS 3 Zrotation Xrotation Yrotation
JOINT rig:LeftHand
{
OFFSET 25 0 0
CHANNELS 3 Zrotation Xrotation Yrotation
End Site
{
OFFSET 10 0 0
}
}
}
}
}
JOINT rig:RightShoulder
{
OFFSET -5 5 0
CHANNELS 3 Zrotation Xrotation Yrotation
JOINT rig:RightArm
{
OFFSET -10 0 0
CHANNELS 3 Zrotation Xrotation Yrotation
JOINT rig:RightForeArm
{
OFFSET -25 0 0
CHANNELS 3 Zrotation Xrotation Yrotation
JOINT rig:RightHand
{
OFFSET -25 0 0
CHANNELS 3 Zrotation Xrotation Yrotation
End Site
{
OFFSET -10 0 0
}
}
}
}
}
}
}
}
JOINT rig:LeftUpLeg
{
OFFSET 10 -5 0
CHANNELS 3 Zrotation Xrotation Yrotation
JOINT rig:LeftLeg
{
OFFSET 0 -45 0
CHANNELS 3 Zrotation Xrotation Yrotation
JOINT rig:LeftFoot
{
OFFSET 0 -45 0
CHANNELS 3 Zrotation Xrotation Yrotation
JOINT rig:LeftToeBase
{
OFFSET 0 -5 10
CHANNELS 3 Zrotation Xrotation Yrotation
End Site
{
OFFSET 0 0 5
}
}
}
}
}
JOINT rig:RightUpLeg
{
OFFSET -10 -5 0
CHANNELS 3 Zrotation Xrotation Yrotation
JOINT rig:RightLeg
{
OFFSET 0 -45 0
CHANNELS 3 Zrotation Xrotation Yrotation
JOINT rig:RightFoot
{
OFFSET 0 -45 0
CHANNELS 3 Zrotation Xrotation Yrotation
JOINT rig:RightToeBase
{
OFFSET 0 -5 10
CHANNELS 3 Zrotation Xrotation Yrotation
End Site
{
OFFSET 0 0 5
}
}
}
}
}
}
MOTION
Frames: 3
Frame Time: 0.0333333
)";

// 関節の並び（チャンネルの順）: Hips(6) Spine Spine1 Spine2 Neck Head LShoulder LArm LForeArm
// LHand RShoulder RArm RForeArm RHand LUpLeg LLeg LFoot LToe RUpLeg RLeg RFoot RToe（各 3）
constexpr int kJoints = 22;
std::string FrameLine(float hipsY, float hipsYaw, float leftArmZ, float rightLegX) {
    std::vector<float> v(6 + 3 * (kJoints - 1), 0.0f);
    v[1] = hipsY;
    v[5] = hipsYaw;              // Hips の Yrotation（Zrot Xrot Yrot の 3 つ目）
    v[6 + 3 * 6 + 0] = leftArmZ; // LeftArm の Zrotation（Spine から数えて 7 番目）
    v[6 + 3 * 18 + 1] = rightLegX; // RightLeg の Xrotation（19 番目）
    std::string line;
    for (float x : v)
        line += std::to_string(x) + " ";
    return line + "\n";
}

int FindBone(const std::vector<std::string>& names, const char* name) {
    for (std::size_t i = 0; i < names.size(); ++i)
        if (names[i] == name)
            return static_cast<int>(i);
    return -1;
}

struct V {
    float x, y, z;
};

V DirBetween(const mdssim::SimSession& s, int a, int b) {
    float p[3], q[3];
    s.BonePosition(a, p);
    s.BonePosition(b, q);
    V d{q[0] - p[0], q[1] - p[1], q[2] - p[2]};
    const float l = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    return {d.x / l, d.y / l, d.z / l};
}

void ExpectDir(const mdssim::SimSession& s, const std::vector<std::string>& names, const char* from,
               const char* to, V want, const std::string& what) {
    const int a = FindBone(names, from), b = FindBone(names, to);
    if (a < 0 || b < 0) {
        Check(false, what + ": bone missing");
        return;
    }
    const V d = DirBetween(s, a, b);
    const float dot = d.x * want.x + d.y * want.y + d.z * want.z;
    char buf[160];
    std::snprintf(buf, sizeof buf, "%s (got %.3f %.3f %.3f, dot %.4f)", what.c_str(), d.x, d.y, d.z, dot);
    Check(dot > 0.999f, buf);
}

// 同じ動きの VRMA（m・右手系・+Z が前・T ポーズ）。3 フレーム（0、1/30、2/30 秒）。
std::vector<std::uint8_t> MakeVrma() {
    vrmatest::Builder b;
    const int root = b.AddNode("Root");
    const auto add = [&](const char* vrm, int parent, float x, float y, float z) {
        const int i = b.AddNode(vrm, {x, y, z});
        b.Child(parent, i);
        b.Human(vrm, i);
        return i;
    };
    const int hips = add("hips", root, 0, 1.0f, 0);
    const int spine = add("spine", hips, 0, 0.1f, 0);
    const int chest = add("chest", spine, 0, 0.15f, 0);
    const int upper = add("upperChest", chest, 0, 0.15f, 0);
    const int neck = add("neck", upper, 0, 0.1f, 0);
    add("head", neck, 0, 0.1f, 0);
    int lUpperArm = -1, rLowerLeg = -1;
    for (int side = 0; side < 2; ++side) {
        const float k = side == 0 ? 1.0f : -1.0f;
        const std::string pre = side == 0 ? "left" : "right";
        const int sh = add((pre + "Shoulder").c_str(), upper, 0.05f * k, 0.05f, 0);
        const int ua = add((pre + "UpperArm").c_str(), sh, 0.1f * k, 0, 0);
        const int la = add((pre + "LowerArm").c_str(), ua, 0.25f * k, 0, 0);
        add((pre + "Hand").c_str(), la, 0.25f * k, 0, 0);
        const int ul = add((pre + "UpperLeg").c_str(), hips, 0.1f * k, -0.05f, 0);
        const int ll = add((pre + "LowerLeg").c_str(), ul, 0, -0.45f, 0);
        const int ft = add((pre + "Foot").c_str(), ll, 0, -0.45f, 0);
        add((pre + "Toes").c_str(), ft, 0, -0.05f, 0.1f);
        if (side == 0)
            lUpperArm = ua;
        else
            rLowerLeg = ll;
    }
    const float t3[3] = {0, 1.0f / 30, 2.0f / 30};
    const std::vector<float> times(t3, t3 + 3);
    const float h = std::sqrt(0.5f), s30 = 0.5f, c30 = std::sqrt(3.0f) * 0.5f;
    b.Animate({lUpperArm, true, times, {0, 0, 0, 1, 0, 0, -s30, c30, 0, 0, 0, 1}});   // Z まわり -60 度
    b.Animate({rLowerLeg, true, times, {0, 0, 0, 1, s30, 0, 0, c30, 0, 0, 0, 1}});    // X まわり +60 度
    b.Animate({hips, true, times, {0, 0, 0, 1, 0, 0, 0, 1, 0, h, 0, h}});              // Y まわり +90 度
    b.Animate({hips, false, times, {0, 1, 0, 0, 1, 0, 0, 1.1f, 0}});                   // 0.1 上がる
    return b.Build();
}

// 同じ動きの FBX（文字の形式・cm・右手系・+Z が前・T ポーズ・前置きつきの名前）。
std::string MakeFbx() {
    fbxtest::Builder b;
    b.AddMeshNode("Body", -1);
    const int hips = b.AddBone("rig:Hips", -1, 0, 100, 0);
    const int spine = b.AddBone("rig:Spine", hips, 0, 10, 0);
    const int spine1 = b.AddBone("rig:Spine1", spine, 0, 15, 0);
    const int spine2 = b.AddBone("rig:Spine2", spine1, 0, 15, 0);
    const int neck = b.AddBone("rig:Neck", spine2, 0, 10, 0);
    b.AddBone("rig:Head", neck, 0, 10, 0);
    int lArm = -1, rLeg = -1;
    for (int side = 0; side < 2; ++side) {
        const float k = side == 0 ? 1.0f : -1.0f;
        const std::string pre = side == 0 ? "rig:Left" : "rig:Right";
        const int sh = b.AddBone(pre + "Shoulder", spine2, 5 * k, 5, 0);
        const int arm = b.AddBone(pre + "Arm", sh, 10 * k, 0, 0);
        const int fore = b.AddBone(pre + "ForeArm", arm, 25 * k, 0, 0);
        b.AddBone(pre + "Hand", fore, 25 * k, 0, 0);
        const int up = b.AddBone(pre + "UpLeg", hips, 10 * k, -5, 0);
        const int leg = b.AddBone(pre + "Leg", up, 0, -45, 0);
        const int foot = b.AddBone(pre + "Foot", leg, 0, -45, 0);
        b.AddBone(pre + "ToeBase", foot, 0, -5, 10);
        if (side == 0)
            lArm = arm;
        else
            rLeg = leg;
    }
    const std::vector<float> times = {0, 1.0f / 30, 2.0f / 30};
    b.Animate(lArm, 'R', 2, times, {0, -60, 0});
    b.Animate(rLeg, 'R', 0, times, {0, 60, 0});
    b.Animate(hips, 'R', 1, times, {0, 0, 90});
    b.Animate(hips, 'T', 1, times, {100, 100, 110});
    return b.Build();
}

// フレーム 0: 初期姿勢 / 1: 左上腕を 60 度下ろし、右ひざを 60 度曲げる / 2: 左へ 90 度回り、腰が上がる。
void CheckMotion(mdssim::SimSession& session, const std::vector<std::string>& names,
                 const std::string& path, const std::string& kind) {
    const int center = FindBone(names, "センター");
    session.ResetPose();
    session.RefreshPose();
    float centerRest[3] = {};
    session.BonePosition(center, centerRest);

    Check(session.SetMotion(path), kind + ": SetMotion reads it");
    session.SetPhysicsMode(0);
    Check(session.MotionEndFrame() == 2, kind + ": motion is 3 frames long (0..2)");

    const float c = 0.5f, s = std::sqrt(3.0f) * 0.5f;
    session.Seek(0);
    ExpectDir(session, names, "左腕", "左ひじ", {1, 0, 0}, kind + " f0 left arm level (A-pose raised to T)");
    ExpectDir(session, names, "右腕", "右ひじ", {-1, 0, 0}, kind + " f0 right arm level");
    ExpectDir(session, names, "左ひざ", "左足首", {0, -1, 0}, kind + " f0 left shin straight");
    session.Seek(1);
    ExpectDir(session, names, "左腕", "左ひじ", {c, -s, 0}, kind + " f1 left arm 60 deg down");
    ExpectDir(session, names, "左ひじ", "左手首", {c, -s, 0}, kind + " f1 left forearm follows");
    ExpectDir(session, names, "右ひざ", "右足首", {0, -c, s}, kind + " f1 right knee bent, foot back (+Z)");
    ExpectDir(session, names, "右腕", "右ひじ", {-1, 0, 0}, kind + " f1 right arm unchanged");
    // 腕 IK の作りのモデル: 腕についてくる「+」の骨（服のウェイトはこちら）も、腕と同じ向きになる。
    if (FindBone(names, "左腕+") >= 0 && FindBone(names, "左ひじ+") >= 0)
        ExpectDir(session, names, "左腕+", "左ひじ+", {c, -s, 0}, kind + " f1 follower bones follow the arm");
    session.Seek(2);
    ExpectDir(session, names, "左腕", "左ひじ", {0, 0, 1}, kind + " f2 turned left: left arm points back (+Z)");
    float centerNow[3] = {};
    session.BonePosition(center, centerNow);
    Check(centerNow[1] > centerRest[1] + 0.3f, kind + " f2 center rises");
}

// マッスルのクリップ。正解は、人型の骨を同じマッスルで実際に動かして測った向き
// （右が +X・上が +Y・前が +Z）を、MMD の座標（左が +X・前が -Z）に直したもの: (x, y, z) → (-x, y, -z)。
//   0 フレーム目: 全部 0 / 1: 左腕の上げ下げ +1、右すねの伸ばし -1 / 2: 体が Y まわり +90 度、体が 0.2 上がる
std::string MakeAnimClip() {
    const float h = std::sqrt(0.5f);
    return animtest::MakeAnim({
        {"Left Arm Down-Up", {0, 1, 0}},
        {"Right Lower Leg Stretch", {0, -1, 0}},
        {"RootQ.x", {0, 0, 0}}, {"RootQ.y", {0, 0, h}}, {"RootQ.z", {0, 0, 0}}, {"RootQ.w", {1, 1, h}},
        {"RootT.x", {0, 0, 0}}, {"RootT.y", {1, 1, 1.2f}}, {"RootT.z", {0, 0, 0}},
    });
}

void CheckAnim(mdssim::SimSession& session, const std::vector<std::string>& names, const std::string& path) {
    const int center = FindBone(names, "センター");
    Check(session.SetMotion(path), "ANIM: SetMotion reads it");
    session.SetPhysicsMode(0);
    Check(session.MotionEndFrame() == 2, "ANIM: motion is 3 frames long (0..2)");
    session.Seek(0);
    ExpectDir(session, names, "左腕", "左ひじ", {0.6607f, -0.6045f, -0.4451f}, "ANIM f0 left arm in the zero pose");
    float center0[3] = {};
    session.BonePosition(center, center0);
    session.Seek(1);
    ExpectDir(session, names, "左腕", "左ひじ", {0.4806f, 0.8731f, -0.0823f}, "ANIM f1 left arm up");
    ExpectDir(session, names, "右ひざ", "右足首", {0, 0.6935f, 0.7205f}, "ANIM f1 right knee bent");
    session.Seek(2);
    ExpectDir(session, names, "左腕", "左ひじ", {-0.4451f, -0.6045f, -0.6607f}, "ANIM f2 body turned 90 degrees");
    float center2[3] = {};
    session.BonePosition(center, center2);
    Check(center2[1] > center0[1] + 0.3f, "ANIM f2 center rises");
}

} // namespace

// 調べもの用: humanoid_session_test <model.pmx> --probe <motion> で、初期姿勢と、10 フレームごとの
// 足首・つま先・センターの高さを出す（足が床から浮いていないかを見る）。
int Probe(const char* pmx, const char* motion) {
    auto session = mdssim::SimSession::Create();
    if (!session || !session->LoadModel(pmx))
        return 2;
    session->SetPhysicsMode(0);
    const std::vector<std::string> names = session->BoneNames();
    const char* watch[] = {"センター", "左足", "左ひざ", "左足首", "右足首", "左つま先", "右つま先"};
    const auto heights = [&]() {
        std::string line;
        for (const char* n : watch) {
            const int b = FindBone(names, n);
            float p[3] = {};
            if (b >= 0)
                session->BonePosition(b, p);
            char buf[48];
            std::snprintf(buf, sizeof buf, " %s=%.2f", n, b >= 0 ? p[1] : -999.0f);
            line += buf;
        }
        return line;
    };
    std::printf("rest  %s\n", heights().c_str());
    if (!session->SetMotion(motion))
        return 3;
    session->SetPhysicsMode(0);
    for (int f = 0; f <= session->MotionEndFrame(); f += 10) {
        session->Seek(f);
        std::printf("f%-4d %s\n", f, heights().c_str());
    }
    return 0;
}

int main(int argc, char** argv) {
    if (argc > 3 && std::string(argv[2]) == "--probe")
        return Probe(argv[1], argv[3]);
    if (argc < 2) {
        std::fprintf(stderr, "usage: humanoid_session_test <model.pmx>\n");
        return 2;
    }
    const std::filesystem::path dir = std::filesystem::temp_directory_path();
    const std::filesystem::path bvh = dir / "mds_humanoid_session_test.bvh";
    const std::filesystem::path vrma = dir / "mds_humanoid_session_test.vrma";
    const std::filesystem::path fbx = dir / "mds_humanoid_session_test.fbx";
    const std::filesystem::path anim = dir / "mds_humanoid_session_test.anim";
    {
        std::ofstream out(anim, std::ios::binary);
        out << MakeAnimClip();
    }
    {
        std::ofstream out(fbx, std::ios::binary);
        out << MakeFbx();
    }
    {
        std::ofstream out(bvh, std::ios::binary);
        out << kBvh << FrameLine(100, 0, 0, 0) << FrameLine(100, 0, -60, 60) << FrameLine(110, 90, 0, 0);
    }
    {
        const std::vector<std::uint8_t> glb = MakeVrma();
        std::ofstream out(vrma, std::ios::binary);
        out.write(reinterpret_cast<const char*>(glb.data()), static_cast<std::streamsize>(glb.size()));
    }
    auto session = mdssim::SimSession::Create();
    if (!session || !session->LoadModel(argv[1])) {
        std::fprintf(stderr, "cannot load model\n");
        return 2;
    }
    session->SetPhysicsMode(0);
    const std::vector<std::string> names = session->BoneNames();
    CheckMotion(*session, names, bvh.u8string(), "BVH");
    CheckMotion(*session, names, vrma.u8string(), "VRMA");
    CheckMotion(*session, names, fbx.u8string(), "FBX");
    CheckAnim(*session, names, anim.u8string());

    std::filesystem::remove(bvh);
    std::filesystem::remove(vrma);
    std::filesystem::remove(fbx);
    std::filesystem::remove(anim);
    if (g_failures == 0)
        std::printf("humanoid_session_test: ok\n");
    return g_failures == 0 ? 0 : 1;
}
