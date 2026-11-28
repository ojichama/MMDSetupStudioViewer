// ===========================================================================
// ViewTools: 3D ビューの上での操作（カメラ・選択）と、重ねて描くもの（ボーン・剛体・選択）
// ===========================================================================
// 3D の絵（モデル）は GPU で描いたものを貼っている。その上に、ボーンの印・剛体の枠・
// 選んだ頂点を ImGui の線で重ね、マウスの操作を受ける。
//
// 1 フレームの使い方（3D ビューの窓の中で、この順に呼ぶ）:
//   CameraInput(…)        … ドラッグとホイールを、カメラの動かす量にして返す
//   （呼ぶ側がカメラを動かし、新しい行列を作る）
//   Select(行列, 場面, …)  … クリック・範囲の選択をする。選択が変わったら true
//   Draw(行列, 場面, …)    … 重ねて描く
//
// マウスの決まり:
//   - 左ドラッグ: 回転。ただし「頂点」か「面」を「ボックス」か「サークル」で選ぶときは範囲の指定。
//   - 右ドラッグ: 回転（いつでも）。中ドラッグ: 上下左右。ホイール: 寄る・引く。
//   - 左クリック（動かさずに離す）: いまの対象（頂点・面・ボーン・剛体・ジョイント）を 1 つ選ぶ。
//     面は、選んだ面の 3 つの頂点を選ぶ（Win32 版と同じ。範囲なら、3 頂点とも入っている面）。
//   - Shift を押していれば足す、Ctrl なら外す。どちらも無ければ選び直す。
//     何も無い所をクリックすると、その対象の選択を全部外す。
//
// 頂点は、奥に隠れているものも選ばれる（手前だけに絞る処理はまだ無い）。
// ===========================================================================
#pragma once
#include "bone_filter.hpp"
#include "imgui.h"
#include "sim_session.hpp"

#include <array>
#include <cstdint>
#include <vector>

namespace mdsviewer {

// 重ねて描く・選ぶ相手（いまの姿勢）。
struct ViewScene {
    const mdssim::MeshView* mesh = nullptr;
    const std::vector<mdssim::BoneInfo>* bones = nullptr;
    const std::vector<std::array<float, 3>>* bonePositions = nullptr;
    const std::vector<mdssim::RigidInfo>* rigids = nullptr;
    const std::vector<mdssim::JointInfo>* joints = nullptr;
    // ボーンの間引き（ThinBoneMask の結果）。nullptr なら全部出す。選んでいるボーンはいつも出す。
    const std::vector<std::uint8_t>* boneMask = nullptr;
    // 干渉の印（交差した面・接している剛体と面）。nullptr なら描かない。
    const mdssim::ClashResult* clash = nullptr;
};


class ViewTools {
public:
    enum class Target { Vertex, Face, Bone, Rigid, Joint };
    enum class Shape { Single, Box, Circle };

    Target target = Target::Bone;
    Shape shape = Shape::Single;
    bool showBones = true;
    bool showRigids = false;
    bool showJoints = false;
    std::uint16_t groupMask = 0xFFFF; // 表示する剛体グループ（ビット i = グループ i）

    // モデルを読んだ・読み直したときに呼ぶ（選択は全部外れる）。
    void Reset(std::size_t vertexCount, std::size_t boneCount, std::size_t rigidCount,
               std::size_t jointCount);
    void ClearSelection();
    int SelectionCount() const;
    mdssim::Selection ToSelection() const;
    // 最後に選んだボーン（無ければ -1）。画面の一覧と合わせるのに使う。
    int PrimaryBone() const { return primaryBone_; }
    // 一覧から 1 本だけ選ぶ（-1 で外す）。
    void SelectOnlyBone(int bone);

    struct CameraDelta {
        float rotateX = 0.0f, rotateY = 0.0f; // 画素
        float panX = 0.0f, panY = 0.0f;       // 画素
        float wheel = 0.0f;                   // ホイールの段数
    };
    CameraDelta CameraInput(bool hovered, bool active);
    // 選んでいるものの中心（モデルの座標）。ボーンと剛体があればその平均、無ければ頂点の平均。
    // 何も選んでいなければ false。
    bool SelectionCenter(const ViewScene& scene, float out[3]) const;
    bool Select(const float viewProjection[4][4], const ViewScene& scene, ImVec2 viewPosition,
                ImVec2 viewSize, bool hovered, bool active);
    void Draw(ImDrawList* list, const float viewProjection[4][4], const ViewScene& scene,
              ImVec2 viewPosition, ImVec2 viewSize) const;

private:
    bool RegionMode() const {
        return (target == Target::Vertex || target == Target::Face) && shape != Shape::Single;
    }
    bool BoneShown(const ViewScene& scene, std::size_t index) const;

    std::vector<std::uint8_t> vertices_, bones_, rigids_, joints_; // 選ばれていれば 1
    bool facePicked_ = false; // 頂点の選択が、面を選ぶ道具で作られたものか
    int primaryBone_ = -1;
    bool pressed_ = false;      // 左ボタンを押している
    bool moved_ = false;        // 押してから動かした（クリックではない）
    ImVec2 pressPosition_{};
};

// 剛体グループの色（PMXE の既定の色。Win32 版と同じ表）。
ImU32 RigidGroupColor(int group);

} // namespace mdsviewer
