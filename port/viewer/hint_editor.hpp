// シェーディングヒントを作る画面（帯と点）。帯を押すと点が増え、点を引くと動く。
#pragma once

#include "hint_ramp.hpp"

namespace mdsui {

struct HintEditState {
    int track = 0, index = 0; // 選んでいる点（0 明暗、1 ハイライト）
    bool dragging = false;
};

// 変えたら true。grey なら、明暗は白黒だけ・ハイライトなし（調整した見た目の、影のなりやすさマップ）。
bool HintEditor(mdsviewer::HintRamp& ramp, HintEditState& state, float width, float labelWidth, bool grey);

} // namespace mdsui
