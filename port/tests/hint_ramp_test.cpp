// シェーディングヒントを作る部品を確かめる。
#include "hint_ramp.hpp"
#include "texture_cache.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {
int failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    failed += ok ? 0 : 1;
}
bool Near(float a, float b, float by = 0.004f) { return std::fabs(a - b) < by; }
} // namespace

int main() {
    using namespace mdsviewer;
    const HintRamp plain = DefaultHint();
    Check(Near(EvalHint(plain, 0.25f)[0], 0.25f) && Near(EvalHint(plain, 1.0f)[2], 1.0f) && Near(EvalHint(plain, 0.5f)[3], 1.0f), "はじめは、黒から白へまっすぐ（ハイライトなし）");
    HintRamp ramp;
    ramp.shade = {{0.2f, {0.1f, 0.0f, 0.0f}, kHintStep}, {0.5f, {0.6f, 0.5f, 0.4f}, kHintSmooth}, {0.7f, {1.0f, 1.0f, 1.0f}, kHintLinear}};
    ramp.light = {{0.8f, {0.0f}, kHintLinear}, {1.0f, {1.0f}, kHintLinear}};
    Check(Near(EvalHint(ramp, 0.0f)[0], 0.1f) && Near(EvalHint(ramp, 0.49f)[0], 0.1f), "くっきり: 右の点まで同じ色。端の外は、端の色");
    Check(Near(EvalHint(ramp, 0.6f)[0], 0.8f) && Near(EvalHint(ramp, 0.55f)[0], 0.6f + 0.4f * 0.15625f) && Near(EvalHint(ramp, 0.9f)[0], 1.0f), "なめらか");
    Check(Near(EvalHint(ramp, 0.9f)[3], 0.5f) && Near(EvalHint(ramp, 0.5f)[3], 1.0f) && Near(EvalHint(ramp, 1.0f)[3], 0.0f), "ハイライトが強いほど、アルファは小さい");
    const auto image = RenderHint(ramp, 100, 4);
    Check(image.size() == 1600 && image[0] == 26 && image[99 * 4] == 255 && image[99 * 4 + 3] < 10 && image[3 * 400] == image[0], "画像にする（どの行も同じ）");
    HintRamp soft = ramp;
    soft.blur = 0.1f;
    const auto blurred = RenderHint(soft, 100, 1);
    Check(blurred[50 * 4] > 40 && blurred[50 * 4] < 160 && blurred[0] == 26 && image[49 * 4] == 26 && image[50 * 4] > 150, "ぼかすと、くっきりの境目がなだらかになる");
    HintRamp back;
    Check(HintFromText(HintToText(soft), back) && HintToText(back) == HintToText(soft) && back.shade.size() == 3 && back.light.size() == 2 && Near(back.blur, 0.1f),
          "文字にして、読み戻せる");
    HintRamp keep = ramp;
    Check(!HintFromText("ただの文", keep) && keep.shade.size() == 3, "読めない文字では変えない");
    const HintRamp flipped = FlipHint(ramp);
    Check(Near(EvalHint(flipped, 0.4f)[0], 0.8f) && Near(EvalHint(flipped, 0.9f)[0], 0.1f) && Near(EvalHint(flipped, 0.1f)[3], 0.5f), "左右を入れ替える");

    SDL_CreateDirectory("hint_test_tmp");
    std::string error;
    const std::string path = "hint_test_tmp/hint_顔.png";
    Check(SaveHintPng(path, soft, error), "PNG に書く");
    HintRamp loaded;
    Check(LoadHintPng(path, loaded) && HintToText(loaded) == HintToText(soft), "PNG から、点を読み戻せる");
    const DecodedImage decoded = DecodeImageFile(path, error);
    const auto full = RenderHint(soft);
    Check(decoded.width == kHintWidth && decoded.height == kHintHeight && decoded.rgba.size() == full.size() &&
              std::equal(full.begin(), full.end(), decoded.rgba.begin()),
          "書いた画像は、ほかの物でも普通の PNG として読める（同じ画素）");
    Check(SaveHintPng(path, ramp, error), "自分で作った画像は、書き直せる");
    SDL_CopyFile(path.c_str(), "hint_test_tmp/x.png");
    const char junk[] = "png";
    SDL_SaveFile("hint_test_tmp/other.png", junk, sizeof junk);
    Check(!SaveHintPng("hint_test_tmp/other.png", ramp, error) && !LoadHintPng("hint_test_tmp/other.png", loaded) && !error.empty(), "ほかで作った画像は、上書きしない");
    Check(FreeHintPath("hint_test_tmp/", "hint_顔") == "hint_test_tmp/hint_顔_2.png" && FreeHintPath("hint_test_tmp/", "new") == "hint_test_tmp/new.png", "まだ無い名前を選ぶ");

    std::vector<std::array<float, 4>> row;
    for (int i = 0; i < 256; ++i) {
        const float u = (static_cast<float>(i) + 0.5f) / 256.0f, g = u < 0.4f ? 0.0f : u < 0.6f ? (u - 0.4f) * 5.0f : 1.0f;
        row.push_back({g, g, g, u > 0.9f ? 0.2f : 1.0f});
    }
    const HintRamp fitted = HintFromRow(row);
    float worst = 0.0f;
    for (int i = 0; i < 256; ++i) {
        const auto e = EvalHint(fitted, (static_cast<float>(i) + 0.5f) / 256.0f);
        for (int c = 0; c < 4; ++c)
            worst = std::max(worst, std::fabs(e[c] - row[static_cast<std::size_t>(i)][c]));
    }
    Check(worst < 0.03f && fitted.shade.size() <= 8 && fitted.light.size() <= 6, "画像から、近い点を作る");
    bool presets = HintPresets().size() >= 5;
    for (const HintPreset& preset : HintPresets())
        presets = presets && !preset.ramp.shade.empty() && HintFromText(HintToText(preset.ramp), back);
    Check(presets, "ひな形");
    // ランプ画像（色に直接掛ける）: 影の側も真っ黒にしない・光の側は材質の色のまま・ハイライトは無い。
    const auto rampOk = [](const HintRamp& r) {
        const auto dark = EvalHint(r, 0.0f), lit = EvalHint(r, 1.0f);
        return r.light.empty() && !r.shade.empty() && std::min({dark[0], dark[1], dark[2]}) > 0.3f &&
               Near(lit[0], 1.0f) && Near(lit[1], 1.0f) && Near(lit[2], 1.0f);
    };
    bool ramps = rampOk(DefaultRamp()) && RampPresets().size() >= 5;
    for (const HintPreset& preset : RampPresets())
        ramps = ramps && rampOk(preset.ramp) && HintFromText(HintToText(preset.ramp), back);
    Check(ramps, "ランプ画像のひな形（影も黒くしない・光は材質の色・ハイライトなし）");
    std::printf(failed ? "\n%d 件失敗\n" : "\n全部通った\n", failed);
    return failed ? 1 : 0;
}
