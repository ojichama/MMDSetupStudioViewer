#pragma once

// ===========================================================================
// 人型（Humanoid）のモーションを PMX の骨に合わせて VMD のキーにする
// ===========================================================================
// 流れは 2 段だけ:
//   1. 読む     ReadHumanoidMotion(path) … BVH などを「人型の骨ごとの、ワールドでの
//                回転と位置（元のファイルの座標・単位のまま）」にする。
//   2. 合わせる Retarget(clip, 骨) … PMX の骨（初期姿勢の位置と親子）に合わせて、
//                VMD のキー（MMD の座標、30 fps）にする。
// 元の骨の T ポーズと PMX の A ポーズの違い（オフセット）は、両方の初期姿勢の
// 骨の向きから骨ごとに決める。足は IK を切って、回転で動かす。
// センターの移動は、脚の長さの比で拡大・縮小する。
// コアにも OS にも依存しない（Mac でもそのまま組める）。
// ===========================================================================

#include <cstdint>
#include <string>
#include <vector>

namespace mdsmotion {

struct Vec3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;
};

// 回転（x, y, z, w）。数学のふつうの決まり（列ベクトルを回す）。
struct Quat {
    float x = 0.0f, y = 0.0f, z = 0.0f, w = 1.0f;
};

// 人型の骨（VRM の humanoid と同じ区切り）。
enum class HumanBone : int {
    Hips, Spine, Chest, UpperChest, Neck, Head,
    LeftShoulder, LeftUpperArm, LeftLowerArm, LeftHand,
    RightShoulder, RightUpperArm, RightLowerArm, RightHand,
    LeftUpperLeg, LeftLowerLeg, LeftFoot, LeftToes,
    RightUpperLeg, RightLowerLeg, RightFoot, RightToes,
    LeftThumbProximal, LeftThumbIntermediate, LeftThumbDistal,
    LeftIndexProximal, LeftIndexIntermediate, LeftIndexDistal,
    LeftMiddleProximal, LeftMiddleIntermediate, LeftMiddleDistal,
    LeftRingProximal, LeftRingIntermediate, LeftRingDistal,
    LeftLittleProximal, LeftLittleIntermediate, LeftLittleDistal,
    RightThumbProximal, RightThumbIntermediate, RightThumbDistal,
    RightIndexProximal, RightIndexIntermediate, RightIndexDistal,
    RightMiddleProximal, RightMiddleIntermediate, RightMiddleDistal,
    RightRingProximal, RightRingIntermediate, RightRingDistal,
    RightLittleProximal, RightLittleIntermediate, RightLittleDistal,
    Count
};

// 人型の骨 1 本の動き。座標と単位は元のファイルのまま（右手系・左手系どちらでもよい）。
struct ClipTrack {
    HumanBone bone = HumanBone::Hips;
    Vec3 restPosition;          // 初期姿勢でのワールドの位置
    Quat restRotation;          // 初期姿勢でのワールドの回転
    std::vector<Quat> rotation; // フレームごとのワールドの回転
    std::vector<Vec3> position; // フレームごとのワールドの位置
};

struct HumanoidClip {
    float frameRate = 30.0f; // 1 秒あたりのフレーム数
    int frameCount = 0;
    std::vector<ClipTrack> tracks; // 人型の骨に当てはまったものだけ
    // 元の座標の向きが形式で決まっているとき（左・上・前、長さ 1）。無ければ合わせ込みが初期姿勢から決める。
    bool hasAxes = false;
    Vec3 axisLeft, axisUp, axisFront;
    const ClipTrack* Find(HumanBone bone) const;
};

// 形式を見分けて読む（.bvh・.vrma・.fbx・.anim）。読めなければ false と、理由を error に。
bool ReadHumanoidMotion(const std::string& path, HumanoidClip* out, std::string* error);
// BVH の中身（文字列）から読む。
bool ReadBvh(const std::string& text, HumanoidClip* out, std::string* error);
// VRMA（VRM のアニメーション。glTF のバイナリ）の中身から読む。30 fps で読み取る。
bool ReadVrma(const std::vector<std::uint8_t>& glb, HumanoidClip* out, std::string* error);
// FBX（バイナリ・文字のどちらも）の中身から読む。最初のアニメーションを 30 fps で読み取る。
bool ReadFbx(const std::vector<std::uint8_t>& bytes, HumanoidClip* out, std::string* error);
// 人型のマッスルのクリップ（.anim。YAML の文字）から読む。マッスルを骨の回転に換算し、30 fps で読み取る。
// 初期姿勢は「マッスルが全部 0・体がまっすぐ」の姿勢（座標は右が +X・上が +Y・前が +Z、m）。
bool ReadAnim(const std::string& text, HumanoidClip* out, std::string* error);
// 拡張子が、この読み込みで扱う形式か（VMD は含まない）。
bool IsHumanoidMotionPath(const std::string& path);

// PMX の骨 1 本（初期姿勢）。
struct TargetBone {
    std::string name;    // UTF-8（役割を名前で決める）
    std::string rawName; // モデルのとおりのバイト列（VMD にはこれを書く。Shift_JIS）
    int parent = -1;
    Vec3 position; // 初期姿勢の位置（MMD の座標）
};

struct VmdBoneKey {
    std::string rawName;
    std::uint32_t frame = 0;
    Vec3 position;
    Quat rotation;
};

struct VmdMotion {
    std::vector<VmdBoneKey> bones;
    std::vector<std::string> ikOff; // 0 フレーム目で切る IK のボーン名（rawName）
};

// モデルの IK 1 本（IK ボーンの rawName と、IK が回す骨＝リンクの番号）。
struct TargetIk {
    std::string rawName;
    std::vector<int> links;
};

// iks は、モデルの IK の全部。キーを打つ骨をリンクに含む IK（足 IK など）だけを 0 フレーム目で切る。
// ほかの IK（ほかの骨を腕についてこさせるものなど）はそのまま効かせる。
VmdMotion Retarget(const HumanoidClip& clip, const std::vector<TargetBone>& bones,
                   const std::vector<TargetIk>& iks);

// VMD のファイルの中身にする（モデル名は modelRawName、20 バイトまで）。
std::vector<std::uint8_t> WriteVmd(const VmdMotion& motion, const std::string& modelRawName);

} // namespace mdsmotion
