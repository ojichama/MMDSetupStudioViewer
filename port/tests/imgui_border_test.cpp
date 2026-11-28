// ImGui の太い縁（AddRect）が、縁の帯の中だけを塗るかを確かめる。
//
// MSVC 14.44 の /O2 は、ImGui 1.93 の ImDrawList::_AddRectTinyRounding（丸みが縁の太さに近いときの描き方）を
// 取り違えてコンパイルし、角どうしを結ぶ大きな三角形が中を縁の色で塗っていた（プリファレンスで角の丸みを
// 40〜60% にすると受け皿の中の色が崩れた）。CMakeLists.txt で imgui_draw.cpp だけ SSA 最適化を切って直した。
// このテストは、その直しが効いているかを見る（ビルドの設定を変えたら必ず流す）。
//
// 調べ方: 縁は「外側の線から縁の太さ + にじみ 1 ピクセル」の帯の中に描かれる。帯の中の三角形は、
// 長い辺 × 帯の幅より大きくなれない。番号を取り違えて遠い角どうしを結ぶと、それをはるかに超える
// （壊れたときは 1 つで約 57000 px2、帯の上限は 594 × 6 = 3564 px2）。
#include "imgui.h"
#include "imgui_internal.h"

#include <cmath>
#include <cstdio>

int main() {
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(2100.0f, 1290.0f);
    unsigned char* pixels = nullptr;
    int width = 0, height = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    ImGui::NewFrame();

    int failures = 0, cases = 0;
    const ImVec2 lo(1476.0f, 127.0f), hi(2070.0f, 327.0f); // 実際の受け皿（ボーンの一覧）と同じ大きさ
    for (int thickness = 1; thickness <= 8; ++thickness)
        for (int roundingTenths = 0; roundingTenths <= 160; roundingTenths += 5) {
            const float rounding = roundingTenths / 10.0f;
            ImDrawList list(ImGui::GetDrawListSharedData());
            list._ResetForNewFrame();
            list.Flags = ImGui::GetForegroundDrawList()->Flags; // 窓が使うのと同じ描き方の印
            list._FringeScale = list._InvFringeScale = 1.0f;
            list._FringeScaleIsInteger = true;
            list.PushClipRectFullScreen();
            list.PushTexture(io.Fonts->TexRef);
            list.AddRect(lo, hi, IM_COL32(255, 0, 0, 255), rounding, static_cast<float>(thickness));
            ++cases;

            const float band = thickness + 1.0f; // 縁の太さ + にじみ
            float biggest = 0.0f;
            for (int i = 0; i + 2 < list.IdxBuffer.Size; i += 3) {
                const ImVec2 a = list.VtxBuffer[list.IdxBuffer[i]].pos, b = list.VtxBuffer[list.IdxBuffer[i + 1]].pos,
                             c = list.VtxBuffer[list.IdxBuffer[i + 2]].pos;
                biggest = std::fmax(biggest, std::fabs((b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y)) * 0.5f);
            }
            const float longest = hi.x - lo.x; // 帯の中の三角形は、長い辺 × 帯の幅を超えない
            if (biggest > longest * band) {
                if (failures < 10)
                    std::printf("FAIL: thickness %d rounding %.1f: biggest triangle %.0f px2 (limit %.0f)\n",
                                thickness, rounding, biggest, longest * band);
                ++failures;
            }
        }

    ImGui::EndFrame();
    ImGui::DestroyContext();
    if (failures > 0) {
        std::printf("imgui_border_test: %d of %d cases broken\n", failures, cases);
        return 1;
    }
    std::printf("imgui_border_test: ALL OK (%d cases)\n", cases);
    return 0;
}
