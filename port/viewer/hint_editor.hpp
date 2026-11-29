// シェーディングヒントを作る画面（帯と点）。帯を押すと点が増え、点を引くと動く。
#pragma once

#include "hint_ramp.hpp"

namespace mdsui {

struct HintEditState {
    int track = 0, index = 0; // 選んでいる点（0 明暗、1 ハイライト）
    bool dragging = false;
};

// 作る画像の種類。
enum class HintKind {
    Alt,  // AlternativeFull のシェーディングヒント（色＋ハイライト）
    Grey, // 調整した見た目の、影のなりやすさマップ（白黒だけ・ハイライトなし）
    Ramp, // 調整した見た目の、ランプ画像（色をそのまま掛ける・ハイライトなし）
};

// 変えたら true。
bool HintEditor(mdsviewer::HintRamp& ramp, HintEditState& state, float width, float labelWidth, HintKind kind);

} // namespace mdsui
