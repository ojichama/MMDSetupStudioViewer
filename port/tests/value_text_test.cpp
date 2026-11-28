// 項目のコピー・貼り付けの文字と、調整した見た目・AlternativeFull・ray の値のまとめての貼り付けを確かめる。
#include "look_clip.hpp"

#include "alt_look.hpp"
#include "ray_look.hpp"
#include "shader_look.hpp"
#include "value_text.hpp"

#include <cmath>
#include <cstdio>

namespace {
int failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    failed += ok ? 0 : 1;
}
bool Near(float a, float b) { return std::fabs(a - b) < 0.0005f; }
} // namespace

int main() {
    using namespace mdsviewer;
    float v[3] = {0.0f, 0.0f, 0.0f};
    const float one[] = {0.5f}, three[] = {0.96f, 0.8f, 0.72f};
    Check(ValuesToText(one, 1) == "0.5" && ValuesToText(three, 3) == "0.96, 0.8, 0.72", "数値を文字にする");
    Check(TextToValues("0.25", v, 1, 0.0f, 1.0f) && Near(v[0], 0.25f), "数値を読む");
    Check(TextToValues("  -3 \r\n", v, 1, -1.0f, 1.0f) && Near(v[0], -1.0f), "範囲に丸める");
    Check(TextToValues("０．７５", v, 1, 0.0f, 1.0f) && Near(v[0], 0.75f), "全角の数字");
    Check(TextToValues("shade_pos=0.4", v, 1, 0.0f, 1.0f) && Near(v[0], 0.4f), "名前の付いたもの");
    Check(TextToValues("45°", v, 1, -180.0f, 180.0f) && Near(v[0], 45.0f) && TextToValues("30%", v, 1, 0.0f, 100.0f) && Near(v[0], 30.0f), "単位の付いたもの");
    Check(TextToValues("入", v, 1, 0.0f, 1.0f) && v[0] == 1.0f && TextToValues("off", v, 1, 0.0f, 1.0f) && v[0] == 0.0f, "入・切");
    Check(TextToValues("{0.1, 0.2, 0.3}", v, 3, 0.0f, 1.0f) && Near(v[2], 0.3f), "3 つの数値");
    Check(TextToValues("#FF8000", v, 3, 0.0f, 1.0f) && Near(v[0], 1.0f) && Near(v[1], 128.0f / 255.0f) && v[2] == 0.0f, "#RRGGBB");
    v[0] = 0.5f;
    Check(!TextToValues("0.1, 0.2, 0.3", v, 1, 0.0f, 1.0f) && !TextToValues("あいう", v, 1, 0.0f, 1.0f) && !TextToValues("", v, 1, 0.0f, 1.0f) &&
              !TextToValues("nan", v, 1, 0.0f, 1.0f) && !TextToValues("0.1 abc", v, 1, 0.0f, 1.0f) && v[0] == 0.5f,
          "読めないものでは変えない");
    Check(!TextToValues("0.5", v, 3, 0.0f, 1.0f), "色に、数値 1 つは入れない");
    Check(KeepLines("a=1\nb=2\r\nc=3\n", {"a", "b"}) == "a=1\nb=2\n" && HasLine("a=1\nb=2", "b") && !HasLine("ab=1", "b"), "行を選ぶ");

    {
        LookGroup from = DefaultLookGroup("体"), to = DefaultLookGroup("顔");
        from.value[kLookFakeOffset][0] = 1.2f;
        from.value[kLookShadowColor][1] = 0.3f;
        from.text[kTextSdfTexture] = "../tex/a.png";
        const std::vector<int> some{kLookFakeOffset, kLookShadowColor, ~kTextSdfTexture};
        const std::string text = LookToText(from, some);
        Check(HasLine(text, "fake_offset") && !HasLine(text, "shade_pos"), "見出しの値を文字にする");
        Check(LookFromText(to, text, some) && Near(to.value[kLookFakeOffset][0], 1.2f) && Near(to.value[kLookShadowColor][1], 0.3f) &&
                  to.text[kTextSdfTexture] == "../tex/a.png" && to.name == "顔",
              "文字から、見出しの値を入れる");
        Check(!LookFromText(to, text, some), "同じ値を貼っても、変わったとは言わない");
        Check(!LookFromText(to, text, {kLookShadePos}) && !LookFromText(to, "ただの文", some), "関係ないものは入れない");
        Check(LookToText(from, {kLookFakeOffset}) == "1.2" && LookToText(from, {~kTextSdfTexture}) == "../tex/a.png", "項目 1 つは、値だけ");
        Check(LookFromText(to, "0.7", {kLookFakeSoft}) && Near(to.value[kLookFakeSoft][0], 0.7f), "項目 1 つは、値だけで入る");
        Check(LookFromText(to, "0.2, 0.4, 0.6", {kLookSssColor}) && Near(to.value[kLookSssColor][2], 0.6f) && !LookFromText(to, "0.2, 0.4, 0.6", {kLookShadePos}),
              "色は、色の項目に入る");
        Check(LookFromText(to, "../tex/b.png\n", {~kTextMaskTexture}) && to.text[kTextMaskTexture] == "../tex/b.png", "画像の場所も入る");
        Check(LookCanPaste(text, some) && !LookCanPaste("ただの文", some), "貼れるかどうか");
    }
    {
        AltMaterial from, to;
        from.value[kAltEdge][0] = 1.0f;
        from.value[kAltEdgeWidth][0] = 4.0f;
        from.value[kAltRim][0] = 1.0f;
        const std::string tab = AltToText(from, 3), all = AltToText(from, -1);
        Check(AltFromText(to, tab, 3) && Near(to.value[kAltEdgeWidth][0], 4.0f) && !to.On(kAltRim), "AlternativeFull: タブの値を貼る");
        Check(AltFromText(to, all, -1) && to.On(kAltRim) && !AltFromText(to, all, -1), "AlternativeFull: 全部の値を貼る");
        Check(!AltFromText(to, "ただの文", -1), "AlternativeFull: 関係ないものは入れない");
    }
    {
        RayMaterial from, to;
        from.smoothness = 0.7f;
        from.map[kRayMapNormal] = "../tex/n.png";
        const std::string text = RayToText(from);
        Check(RayFromText(to, text) && Near(to.smoothness, 0.7f) && to.map[kRayMapNormal] == "../tex/n.png" && !RayFromText(to, "ただの文"), "ray: 材質の値を貼る");
    }
    std::printf(failed ? "\n%d 件失敗\n" : "\n全部通った\n", failed);
    return failed ? 1 : 0;
}
