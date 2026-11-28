// 瞳の材質の UV から、「瞳」の項目（中心・半径・瞳の数）の値を決める。
#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace mdsviewer {

struct EyeFit {
    int count = 0;           // 見つかった瞳の数（0 なら決められない）
    float center[2][2] = {}; // 中心（画像の左上が 0、右下が 1）。count が 1 なら [0] だけ
    float radius = 0.0f;     // 半径（瞳の絵からはみ出さないように、いちばん短い向きに合わせる）
};

// uv は頂点ごとに 2 つ、corners は三角形の頂点番号（3 つずつ）。つながった面のかたまりを作り、
// 重なる所にあるかたまりは 1 つにまとめて（左右で同じ絵を使う瞳・重ねた面）、大きい 2 つを瞳とみなす。
EyeFit FitEyes(const std::vector<float>& uv, const std::vector<std::size_t>& corners);

// グループの材質の中から、瞳らしいものを選ぶ（名前で選び、無ければ面の多いもの。1 つも無ければ -1）。
// members は候補の材質の番号、names は全部の材質の名前、sizes は全部の材質の面の数。
int PickEyeMaterial(const std::vector<int>& members, const std::vector<std::string>& names,
                    const std::vector<std::size_t>& sizes);

} // namespace mdsviewer
