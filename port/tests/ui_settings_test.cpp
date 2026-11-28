// UI の設定（大きさ・文字・角の丸み・グラデーション）の範囲・保存の形を確かめる。
#include "ui_settings.hpp"

#include <SDL3/SDL_main.h>

#include <cmath>
#include <cstdio>
#include <cstring>

using mdsviewer::UiSettings;

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s: %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        ++g_failed;
}
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }
} // namespace

int main(int, char**) {
    const UiSettings defaults;
    Check(defaults.scale == 1.0f && defaults.font == 1.0f && defaults.round == 1.0f && defaults.gradient == 1.0f,
          "既定はどれも 1（今までの見た目）");
    Check(defaults.glass == 0.0f, "すりガラスの既定は 0（今までの不透明なカード）");
    Check(std::strcmp(mdsviewer::UiSettingAt(0).key, "scale") == 0 &&
              std::strcmp(mdsviewer::UiSettingAt(3).key, "gradient") == 0 &&
              std::strcmp(mdsviewer::UiSettingAt(4).key, "glass") == 0 &&
              std::strcmp(mdsviewer::UiSettingAt(4).label, "すりガラス") == 0 &&
              std::strcmp(mdsviewer::UiSettingAt(1).label, "文字の大きさ") == 0,
          "5 つの設定に名前と表示名がある");
    Check(mdsviewer::UiSettingAt(4).min == 0.0f && mdsviewer::UiSettingAt(4).max == 1.0f,
          "すりガラスは 0〜100%");
    Check(defaults.scrollbar == 1.0f, "スクロールバーの幅の既定は 1（今までの 8）");
    Check(mdsviewer::kUiSettingCount == 6 && std::strcmp(mdsviewer::UiSettingAt(5).key, "scrollbar") == 0 &&
              std::strcmp(mdsviewer::UiSettingAt(5).label, "スクロールバーの幅") == 0,
          "6 つ目はスクロールバーの幅");
    Check(mdsviewer::UiSettingAt(5).min > 0.0f && mdsviewer::UiSettingAt(5).min <= 0.5f &&
              mdsviewer::UiSettingAt(5).max >= 3.0f,
          "スクロールバーの幅は 0 にならず、細く（半分）も太く（3 倍）もできる");
    {
        UiSettings s;
        mdsviewer::UiSettingValue(s, 5) = 2.0f;
        Check(s.scrollbar == 2.0f, "スクロールバーの幅も番号で読み書きできる");
    }
    {
        UiSettings s;
        mdsviewer::UiSettingValue(s, 2) = 0.25f;
        Check(s.round == 0.25f && mdsviewer::UiSettingValue(s, 2) == 0.25f, "番号で読み書きできる");
    }
    {
        UiSettings wild;
        wild.scale = 9.0f;
        wild.font = 0.1f;
        wild.round = -1.0f;
        wild.gradient = 5.0f;
        wild.glass = 3.0f;
        const UiSettings c = mdsviewer::Clamp(wild);
        Check(c.scale == mdsviewer::UiSettingAt(0).max && c.font == mdsviewer::UiSettingAt(1).min &&
                  c.round == 0.0f && c.gradient == mdsviewer::UiSettingAt(3).max && c.glass == 1.0f,
              "範囲の外は端に寄せる（角の丸みは 0 まで、すりガラスは 1 まで）");
        Check(mdsviewer::UiSettingAt(0).min > 0.0f && mdsviewer::UiSettingAt(1).min > 0.0f,
              "大きさと文字は 0 にならない");
    }
    {
        UiSettings s;
        s.scale = 1.5f;
        s.font = 0.9f;
        s.round = 0.0f;
        s.gradient = 0.35f;
        s.glass = 0.7f;
        s.scrollbar = 1.75f;
        const std::string text = mdsviewer::Format(s);
        Check(text == "scale=1.50\nfont=0.90\nround=0.00\ngradient=0.35\nglass=0.70\nscrollbar=1.75\n",
              "保存は 1 行 1 つ（小数 2 桁）");
        const UiSettings back = mdsviewer::ParseUiSettings(text);
        Check(Near(back.scale, 1.5f) && Near(back.font, 0.9f) && back.round == 0.0f &&
                  Near(back.gradient, 0.35f) && Near(back.glass, 0.7f) && Near(back.scrollbar, 1.75f),
              "保存したものを読み直すと同じ");
        const UiSettings old = mdsviewer::ParseUiSettings("scale=1.50\nfont=0.90\nround=0.00\ngradient=0.35\n");
        Check(old.glass == 0.0f && old.scrollbar == 1.0f,
              "すりガラス・スクロールバーの行が無い前の保存は、すりガラスなし・今までの幅で読む");
        const UiSettings thin = mdsviewer::ParseUiSettings("scrollbar=0\n");
        Check(thin.scrollbar == mdsviewer::UiSettingAt(5).min, "幅 0 は細い端に寄せる（消えない）");
    }
    {
        const UiSettings s = mdsviewer::ParseUiSettings("font=1.2\r\nfoo=3\nscale=abc\nround = 0.5 \ngradient=99\n");
        Check(Near(s.font, 1.2f) && s.scale == 1.0f && Near(s.round, 0.5f) &&
                  s.gradient == mdsviewer::UiSettingAt(3).max,
              "知らない行・読めない値は飛ばし、範囲の外は寄せる（CRLF・空白も読む）");
        const UiSettings empty = mdsviewer::ParseUiSettings("");
        Check(empty.scale == 1.0f && empty.gradient == 1.0f, "空なら既定");
    }

    std::printf(g_failed == 0 ? "ui_settings_test: ALL OK\n" : "ui_settings_test: %d FAILED\n", g_failed);
    return g_failed == 0 ? 0 : 1;
}
