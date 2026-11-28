// ===========================================================================
// 4 画面の「上」「左」「後」のビューに出す方眼（その面に平行。PMXE と同じ見た目）
// ===========================================================================
// 決まりは Win32 版（viewer_main.cpp の DrawOrthoGrid）から写した:
//   - 間隔は 5（MMD の地面の格子と同じ）。画面の幅に 60 本より多く入るなら、5 倍ずつ広げる
//   - 0 を通る線は、その軸の色（X 赤・Y 緑・Z 青）。ほかは灰色。色は背景が黒か白かで変える
//   - 方眼は注視点より 300 奥に置く（モデルの後ろへ回す）
// 画面（ImGui）にも GPU にも依らない。返すのは三角形の列で、輪郭線と同じ頂点の形
// （位置 3 つ＋青・緑・赤・アルファの 4 バイト）なので、輪郭線の描き方でそのまま描ける。
// ===========================================================================
#pragma once
#include <cstdint>
#include <vector>

namespace mdsviewer {

struct GridVertex {
    float position[3];
    std::uint8_t bgra[4];
};

struct OrthoGridRequest {
    int view = 1;            // 1 = 上、2 = 左、3 = 後
    float focus[3] = {};     // 注視点
    float offsetRight = 0.0f, offsetUp = 0.0f; // 画面の右・上への平行移動
    float halfWidth = 10.0f, halfHeight = 10.0f; // 見えている範囲の半分（モデルの長さ）
    float lineWidth = 0.05f;  // 線の太さ（モデルの長さ。呼ぶ側が 1 画素ぶんを渡す）
    bool blackBackground = true;
};

// 方眼の線の間隔。
float OrthoGridSpacing(float halfWidth);

// 方眼の三角形の列。1 本の線は 12 頂点（表裏どちらを捨てる設定でも描けるよう、四角を 2 回）。
// lines が nullptr でなければ、縦と横の線の本数を入れる。
std::vector<GridVertex> BuildOrthoGrid(const OrthoGridRequest& request, int* verticalLines = nullptr,
                                       int* horizontalLines = nullptr);

// 自由視点のビューの、地面の格子と軸（MMD 本体と同じ 45 本。コアの MakeLineGeometry から写した）:
//   - 高さ 0.1 の面に、±50 の範囲で 5 ごとの灰色の線（縦横 21 本ずつ。原点を通る線は、
//     軸の色の線と重ならない側の半分だけ）
//   - 原点から、X 軸（赤）を +65、Y 軸（緑）を +65、Z 軸（青）を -65（モデルの正面の向き）
// 線は、カメラの方を向いた細い四角にする。太さは画面の上でほぼ pixels 画素になるよう、
// 点ごとにカメラからの距離で決める（正投影なら一定）。
struct GroundGridRequest {
    float eye[3] = {0.0f, 10.0f, -45.0f}; // カメラの位置
    float forward[3] = {0.0f, 0.0f, 1.0f}; // カメラの奥の向き（長さ 1）
    // 距離 1 の所で、画面の 1 画素が何になるか（透視）。正投影なら、1 画素の長さそのもの。
    float unitsPerPixel = 0.001f;
    bool ortho = false;
    float pixels = 1.0f; // 線の太さ（画素）
};
std::vector<GridVertex> BuildGroundGrid(const GroundGridRequest& request);
constexpr int kGroundGridLines = 45;
// 線は 5 ごとの短い帯に分けて作る（長い 1 本の帯だと、途中がカメラに近いとき太く見える）。
constexpr int kGroundGridSegments = 13 * 3 + 10 * 2 + 20 * 40;

// そのビューの、画面の右・上・手前（モデルの座標）。view は 1〜3。
void OrthoGridAxes(int view, const float** right, const float** up, const float** toward);

} // namespace mdsviewer
