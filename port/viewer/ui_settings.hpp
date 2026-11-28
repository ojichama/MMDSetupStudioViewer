// ===========================================================================
// UiSettings: UI の大きさ・文字・角の丸み・グラデーションの強さ・すりガラス（プリファレンスで変える数値）
// ===========================================================================
// すりガラス以外は倍率で、1 が今までの見た目。すりガラスは 0〜1 の割合で、0 が今までの
// 不透明なカード。範囲の外の値は、読むときと Clamp で範囲の中へ寄せる。
// 保存は 1 行 1 つの「名前=値」（ui_settings.txt）。知らない行・読めない値は飛ばして既定のまま。
// ===========================================================================
#pragma once

#include <string>

namespace mdsviewer {

struct UiSettings {
    float scale = 1.0f;    // UI 全体の大きさ（Blender の「解像度スケール」。画面の DPI に掛ける）
    float font = 1.0f;     // 文字の大きさ（UI の大きさに、さらに掛ける）
    float round = 1.0f;    // 角の丸み（0 で四角）
    float gradient = 1.0f; // グラデーションの強さ（0 で平ら）
    float glass = 0.0f;    // すりガラス（0 で不透明なカード、1 でいちばん透ける）
    float scrollbar = 1.0f; // スクロールバーの幅（1 で今までの 8。UI の大きさにさらに掛ける）
};

struct UiSettingInfo {
    const char* key;   // 保存用の名前
    const char* label; // 設定の画面に出す名前（UTF-8）
    float min, max;
};
constexpr int kUiSettingCount = 6;
const UiSettingInfo& UiSettingAt(int which); // 0〜5（scale, font, round, gradient, glass, scrollbar の順）
float& UiSettingValue(UiSettings& settings, int which);
float UiSettingValue(const UiSettings& settings, int which);

UiSettings Clamp(UiSettings settings);

std::string Format(const UiSettings& settings);
UiSettings ParseUiSettings(const std::string& text);

} // namespace mdsviewer
