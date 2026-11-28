// ===========================================================================
// CardDock: カードを左右の列に積み、ドラッグで動かせるようにする画面の部品
// ===========================================================================
// 置き方の決まりは DockLayout（データ）にある。ここはそれを画面に出して、
// マウスの操作を DockLayout に伝えるだけ。
//
// 1 フレームの使い方（この順で呼ぶ）:
//   Arrange(本体の位置, 大きさ)  … ImGui のフレームの外でもよい。3D ビューの矩形が決まる
//   DrawSplitters()             … 列と 3D ビューの境目（ドラッグで幅、ダブルクリックで既定）
//   BeginCard(番号) … EndCard() … 全部のカードについて。順番は自由。
//                                 BeginCard が true のときだけ中身を書き、EndCard は必ず呼ぶ
//   Finish()                    … ドラッグ中の目印を描き、離されたら動かす。
//                                 配置が変わったフレームに true（保存の合図）
//
// 操作: カードの見出しをつかんで、窓の左半分か右半分へ落とすと、その側の列の、
// 落とした高さの位置に入る（Win32 版と同じ）。
// ===========================================================================
#pragma once
#include "dock_layout.hpp"
#include "imgui.h"

#include <string>
#include <vector>

namespace mdsui {

class CardDock {
public:
    // titles は layout のカードと同じ順。
    CardDock(DockLayout layout, std::vector<std::string> titles);

    DockLayout& Layout() { return layout_; }

    void Arrange(ImVec2 bodyPosition, ImVec2 bodySize);
    ImVec2 ViewPosition() const { return viewPosition_; }
    ImVec2 ViewSize() const { return viewSize_; }

    void DrawSplitters();
    bool BeginCard(int card);
    void EndCard();
    bool Finish();

    bool Dragging() const { return dragging_ >= 0; }

    // カードを出す・しまう。その列にほかのカードが無ければ、列ごと端からスライドする
    //（出す 220ms、しまう 180ms。Win32 版の VMD リストと同じ）。
    void SetShown(int card, bool shown);
    bool Shown(int card) const { return layout_.Shown(card) && !(sliding_ == card && !slideIn_); }

private:
    struct Rect {
        ImVec2 position, size;
    };
    void DropTarget(DockLayout::Side& side, int& position, Rect& slot) const;

    DockLayout layout_;
    std::vector<std::string> titles_;
    ImVec2 bodyPosition_{}, bodySize_{};
    ImVec2 viewPosition_{}, viewSize_{};
    float columnX_[2] = {0, 0}, columnWidth_[2] = {0, 0}; // 画素。列が無ければ幅 0
    std::vector<Rect> cardRects_;                         // カードごと（置かれていなければ大きさ 0）
    int dragging_ = -1;   // つかんでいるカード（-1 = なし）
    int pressed_ = -1;    // 見出しを押しているカード（まだ動かしていない）
    double hintStart_ = 0.0; // 目印が出はじめた時刻
    bool changed_ = false;
    bool began_ = false; // 直前の BeginCard が ImGui の窓を開いたか
    int sliding_ = -1;       // 出し入れの途中のカード（-1 = なし）
    bool slideIn_ = true;    // 出している途中か（false = しまっている途中）
    double slideStart_ = 0.0;
};

} // namespace mdsui
