// 4 画面の方眼（BuildOrthoGrid）の決まりを確かめる。画面は要らない。
#include "ortho_grid.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what);
        ++g_failed;
    }
}
bool Near(float a, float b) { return std::fabs(a - b) < 1e-3f; }
bool Color(const mdsviewer::GridVertex& v, unsigned argb) {
    return v.bgra[0] == (argb & 0xFF) && v.bgra[1] == ((argb >> 8) & 0xFF) &&
           v.bgra[2] == ((argb >> 16) & 0xFF) && v.bgra[3] == ((argb >> 24) & 0xFF);
}
} // namespace

int main() {
    using namespace mdsviewer;
    Check(Near(OrthoGridSpacing(10.0f), 5.0f), "狭い範囲では、間隔は 5");
    Check(Near(OrthoGridSpacing(150.0f), 5.0f), "幅 300 ちょうど（60 本）までは 5 のまま");
    Check(Near(OrthoGridSpacing(151.0f), 25.0f), "60 本を超えたら 5 倍の 25");
    Check(Near(OrthoGridSpacing(2000.0f), 125.0f), "もっと広ければ、さらに 5 倍");

    {
        // 後のビュー: 右 = -X、上 = +Y、手前 = +Z。注視点 (0,10,0)、見える範囲 ±12 × ±12。
        OrthoGridRequest request;
        request.view = 3;
        request.focus[1] = 10.0f;
        request.halfWidth = request.halfHeight = 12.0f;
        request.lineWidth = 0.1f;
        int vertical = 0, horizontal = 0;
        const std::vector<GridVertex> grid = BuildOrthoGrid(request, &vertical, &horizontal);
        Check(vertical == 5, "横 ±12 には、縦の線が 5 本（-10・-5・0・5・10）");
        Check(horizontal == 5, "縦 -2〜22 には、横の線が 5 本（0・5・10・15・20）");
        Check(grid.size() == static_cast<std::size_t>(vertical + horizontal) * 12, "1 本の線は 12 頂点");
        bool plane = true, inside = true;
        for (const GridVertex& v : grid) {
            plane = plane && Near(v.position[2], -300.0f);
            inside = inside && std::fabs(v.position[0]) <= 12.06f && v.position[1] >= -2.06f &&
                     v.position[1] <= 22.06f;
        }
        Check(plane, "方眼は、注視点より 300 奥の面に置く（後のビューでは z = -300）");
        Check(inside, "線は、見えている範囲の中に収まる");
        // 縦の線の 3 本目（x = 0）は Y 軸の色、横の線の 1 本目（y = 0）は X 軸の色。ほかは灰色。
        Check(Color(grid[0], 0xFF505050u), "ふつうの線は灰色（黒い背景）");
        Check(Color(grid[2 * 12], 0xFF48A048u), "x = 0 の縦の線は、上の向き（Y）の色");
        Check(Color(grid[5 * 12], 0xFFC04848u), "y = 0 の横の線は、右の向き（X）の色");
        Check(Near(grid[2 * 12].position[0], 0.05f) || Near(grid[2 * 12].position[0], -0.05f),
              "線の太さは、渡した幅");
        request.blackBackground = false;
        const std::vector<GridVertex> light = BuildOrthoGrid(request);
        Check(Color(light[0], 0xFF8C8C8Cu) && Color(light[2 * 12], 0xFF209020u) &&
                  Color(light[5 * 12], 0xFFD03030u),
              "白い背景では、色を濃くする");
    }
    {
        // 上のビュー: 右 = +X、上 = +Z、手前 = +Y。平行移動のぶん、線の出る範囲も動く。
        OrthoGridRequest request;
        request.view = 1;
        request.focus[1] = 10.0f;
        request.offsetRight = 100.0f;
        request.halfWidth = request.halfHeight = 6.0f;
        int vertical = 0, horizontal = 0;
        const std::vector<GridVertex> grid = BuildOrthoGrid(request, &vertical, &horizontal);
        Check(vertical == 3 && horizontal == 3, "右へ 100 ずらすと、縦の線は 95・100・105 の 3 本");
        Check(!grid.empty() && Near(grid[0].position[1], 10.0f - 300.0f), "上のビューでは、奥は y の向き");
        Check(!grid.empty() && grid[0].position[0] > 94.0f && Color(grid[0], 0xFF505050u),
              "ずらした先に 0 の線が無ければ、軸の色の線は出ない");
        // 左のビュー: 右 = +Z、上 = +Y、手前 = +X。
        request = OrthoGridRequest();
        request.view = 2;
        request.halfWidth = request.halfHeight = 6.0f;
        const std::vector<GridVertex> left = BuildOrthoGrid(request);
        Check(!left.empty() && Near(left[0].position[0], -300.0f), "左のビューでは、奥は x の向き");
        Check(Color(left[1 * 12], 0xFF48A048u) && Color(left[4 * 12], 0xFF4868C8u),
              "左のビューの軸の色は、縦が Y、横が Z");
    }
    {
        OrthoGridRequest bad;
        bad.view = 0;
        Check(BuildOrthoGrid(bad).empty(), "自由視点（0）や範囲外のビューでは、何も作らない");
        bad.view = 2;
        bad.halfWidth = 0.0f;
        Check(BuildOrthoGrid(bad).empty(), "範囲が 0 なら、何も作らない");
    }
    {
        // 自由視点の地面の格子: 45 本（軸 3 本、原点からの半分の線 2 本、5 ごとの線 40 本）。
        // 線は 5 ごとの短い帯に分けてある（軸 13 個 × 3、半分の線 10 個 × 2、ほかは 20 個 × 40）。
        GroundGridRequest request;
        const std::vector<GridVertex> ground = BuildGroundGrid(request);
        Check(kGroundGridSegments == 13 * 3 + 10 * 2 + 20 * 40, "帯の数は 859");
        Check(ground.size() == static_cast<std::size_t>(kGroundGridSegments) * 12, "1 つの帯は 12 頂点");
        const std::size_t blue = 0, red = 13 * 12, green = 26 * 12, gray = 39 * 12;
        Check(ground.size() > gray && Color(ground[blue], 0xFF0000FFu) && Color(ground[red], 0xFFFF0000u) &&
                  Color(ground[green], 0xFF00FF00u) && Color(ground[gray], 0xFFB4B4B4u),
              "始めの 3 本は青（Z）・赤（X）・緑（Y）の軸、あとは灰色");
        bool flat = true, inside = true;
        float highest = 0.0f, frontMost = 0.0f, rightMost = 0.0f;
        for (std::size_t i = 0; i < ground.size(); ++i) {
            const GridVertex& v = ground[i];
            if (i < green || i >= gray)
                flat = flat && std::fabs(v.position[1] - 0.1f) < 0.3f;
            highest = std::max(highest, v.position[1]);
            frontMost = std::min(frontMost, v.position[2]);
            rightMost = std::max(rightMost, v.position[0]);
            if (i >= gray)
                inside = inside && std::fabs(v.position[0]) < 50.3f && std::fabs(v.position[2]) < 50.3f;
        }
        Check(flat, "緑の軸のほかは、高さ 0.1 の面の上");
        Check(inside, "灰色の線は ±50 の中");
        Check(Near(highest, 65.0f) && frontMost < -64.9f && frontMost > -65.3f && rightMost > 64.9f &&
                  rightMost < 65.3f,
              "軸は、上へ 65、正面（-Z）へ 65、右（+X）へ 65");
        const auto width = [](const GridVertex& a, const GridVertex& b) {
            float sum = 0.0f;
            for (int c = 0; c < 3; ++c)
                sum += (a.position[c] - b.position[c]) * (a.position[c] - b.position[c]);
            return std::sqrt(sum);
        };
        // 太さは、その点のカメラからの距離 × 1 画素ぶん（画面の上で同じ太さに見えるように）。
        // 灰色の 1 本目（原点 → z=+50）の始めの帯: 頂点 0・1 が原点の側の両端。
        // カメラは (0, 10, -45) なので、原点までの距離は √(10² + 45²)。
        const float toOrigin = std::sqrt(10.0f * 10.0f + 45.0f * 45.0f);
        Check(Near(width(ground[gray], ground[gray + 1]), toOrigin * request.unitsPerPixel),
              "線の太さは、その点のカメラからの距離 × 1 画素ぶん");
        // カメラのすぐそばを通る線でも、太くならない（前は、両端の奥行きから決めていて、
        // 途中がカメラに近いと太い帯に見えた）。
        GroundGridRequest low;
        low.eye[0] = 0.5f;
        low.eye[1] = 0.3f;
        low.eye[2] = -20.0f;
        const std::vector<GridVertex> close = BuildGroundGrid(low);
        float widest = 0.0f, nearest = 1e9f;
        for (std::size_t i = 0; i + 1 < close.size(); i += 12) {
            const float w = width(close[i], close[i + 1]);
            float d = 0.0f;
            for (int c = 0; c < 3; ++c) {
                const float mid = (close[i].position[c] + close[i + 1].position[c]) * 0.5f;
                d += (mid - low.eye[c]) * (mid - low.eye[c]);
            }
            d = std::sqrt(d);
            nearest = std::min(nearest, d);
            if (d < 3.0f)
                widest = std::max(widest, w);
        }
        Check(nearest < 3.0f && widest < 3.0f * low.unitsPerPixel * 1.01f,
              "カメラから 3 以内の所の線は、3 × 1 画素ぶんより太くならない");
        request.ortho = true;
        request.unitsPerPixel = 0.02f;
        const std::vector<GridVertex> orthoGround = BuildGroundGrid(request);
        Check(Near(width(orthoGround[gray], orthoGround[gray + 1]), 0.02f), "正投影では、太さは一定");
    }
    std::printf(g_failed == 0 ? "ortho_grid_test: ALL OK\n" : "ortho_grid_test: %d FAILED\n",
                g_failed);
    return g_failed == 0 ? 0 : 1;
}
