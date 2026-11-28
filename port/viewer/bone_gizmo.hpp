// ===========================================================================
// BoneGizmoTool: 選んだボーンを動かすハンドル（移動の矢印 3 本と、回転の輪 3 つ）
// ===========================================================================
// 形・掴みやすさの決まり・色は Win32 版（viewer_main.cpp の BuildGizmo / HitTestGizmo /
// DrawGizmo）から写した:
//   - 大きさは画面の上で一定（輪の半径 70。ビューが小さければ、その短い辺の 27.5% まで）
//   - 移動の矢印は輪の外まで伸ばす（輪の半径の 1.4 倍）
//   - 輪の奥の側は薄く描き、手前の側を優先して掴む
//   - 真横から見えて線になった輪や、こちらを向いて点になった矢印は掴めない
//   - マウスの下で掴めるものを黄色く光らせる（押す前に分かる）
//   - 軸制限のあるボーン（腕の捩りなど）は、その軸の輪 1 つだけを出す
//   - 動かす量は、マウスの上下の動きで決まる（MMD と同じ）。Shift で大きく、Ctrl で細かく
//
// 1 フレームの使い方（3D ビューの窓の中で）:
//   Update(…) … マウスの下の部分を調べ、押されたら掴む。掴んでいる間は、動かす量を返す
//   Draw(…)   … 描く（4 画面なら、ビューごとに呼ぶ）
// Update が掴んでいる間（Busy）は、呼ぶ側はカメラの回転や選択をしないこと。
// ===========================================================================
#pragma once
#include "imgui.h"
#include "sim_session.hpp"

namespace mdsviewer {

// 3D ビュー 1 つぶんの、絵の作り方（位置は画面の画素、行列は行ベクトル式）。
struct GizmoView {
    const float (*viewProjection)[4] = nullptr;
    float right[3] = {1, 0, 0}, up[3] = {0, 1, 0}; // カメラの右と上（モデルの座標）
    ImVec2 position, size;
};

class BoneGizmoTool {
public:
    // 掴む部分の番号（Win32 版と同じ）: 0 = なし、4〜6 = X・Y・Z の輪、10〜12 = X・Y・Z の矢印。
    struct Result {
        bool started = false; // このフレームに掴んだ（元に戻す用の控えを取る合図）
        int moveAxis = -1;    // 0〜2 なら、その軸に沿って distance だけ動かす
        float distance = 0.0f;
        int rotateAxis = -1; // 0〜2 なら、その軸のまわりに radians だけ回す
        float radians = 0.0f;
    };
    // gizmo が nullptr（選んだボーンが無い）なら何もしない。hovered は、マウスがこのビューの上に
    // あって、ほかの操作（カードのドラッグなど）の最中でないこと。
    Result Update(const mdssim::BoneGizmo* gizmo, const GizmoView& view, bool hovered);
    void Draw(ImDrawList* list, const mdssim::BoneGizmo& gizmo, const GizmoView& view) const;

    bool Busy() const { return grabbed_ != 0; }
    int Hot() const { return grabbed_ != 0 ? grabbed_ : hover_; } // 光らせる部分

private:
    int hover_ = 0;
    int grabbed_ = 0;
};

} // namespace mdsviewer
