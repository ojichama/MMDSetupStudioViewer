// ===========================================================================
// 配色の表（組み込みの 6 種類）と、色の作り方・選んだ配色の保存
// ===========================================================================
// 色の値は Win32 版 src/main/viewer_ui.cpp の theme::kPalettes から写したもの。
// （前の版にあった 7 番目の「Blender 風」は消した。保存に残っていればグレージュとして読む）
// 形や動きはどの配色でも同じで、色だけが変わる。色は ImGui の ImU32（IM_COL32 と同じ並び:
// 下位から R, G, B, A）。ImGui には頼らない（テストから単独で使える）。
//
// 保存は 1 語（key）のテキスト。前の版（MikuDanceViewer）と同じ名前のファイル（%APPDATA%\MMDSetupStudioViewer\palette.txt）を
// 共有できる（Win32 版は知らない名前をグレージュとして読む）。
// ユーザーが作った配色は theme_store.hpp が扱う。
// ===========================================================================
#pragma once

#include <cstdint>
#include <string>

namespace mdsviewer::palette {

// 1 つの配色の 14 色。並びは Win32 版の Palette と同じ。
struct Colors {
    std::uint32_t page;        // ウィンドウの地（カードの隙間）
    std::uint32_t card;        // カードの地
    std::uint32_t well;        // 入力欄・一覧の受け皿
    std::uint32_t bar;         // 上下のバー
    std::uint32_t barItem;     // バーの中のボタン
    std::uint32_t barItemDown; // バーの中のボタン（押し込み）
    std::uint32_t onBar;       // バーの上の文字・アイコン
    std::uint32_t accent;      // 選択・主ボタン
    std::uint32_t accentDown;  // 主ボタン（押し込み）
    std::uint32_t onAccent;    // 差し色の上の文字・チェック
    std::uint32_t soft;        // 控えめなボタン
    std::uint32_t softDown;    // 控えめなボタン（押し込み）
    std::uint32_t ink;         // 本文・見出し
    std::uint32_t inkMuted;    // ラベルなど補足の文字
};
constexpr int kColorCount = 14;
// 番号で読み書きする（0〜13。上の並び）。範囲の外は page。
std::uint32_t& ColorAt(Colors& colors, int which);
std::uint32_t ColorAt(const Colors& colors, int which);
const char* ColorKey(int which);   // 保存用の名前（"page" など。上の並びの名前そのまま）
const char* ColorLabel(int which); // 設定の画面に出す名前（UTF-8）
int ColorIndex(const std::string& key); // 名前から番号（知らなければ -1）

struct Palette {
    const char* key;  // palette.txt に書く名前
    const char* name; // メニューに出す名前（UTF-8）
    Colors colors;
};

int Count();                         // 組み込みの数（6）
const Palette& Get(int index);       // 範囲の外は 0 番（グレージュ）
int IndexOf(const std::string& key); // 知らない名前は 0

// 明るく（amount > 0、白へ寄せる）／暗く（amount < 0、黒へ寄せる）。透明度はそのまま。
std::uint32_t Shade(std::uint32_t color, float amount);
// 線や枠を地から浮かせる色。輝度 (R*3+G*6+B)/10 が 110 未満の暗い色は Shade(+amount*1.3)、
// それ以外は Shade(-amount)（グレージュの見た目は今までの Shade(-amount) のまま）。
std::uint32_t Contrast(std::uint32_t color, float amount);

// 色を "RRGGBB"（16 進 6 桁、# なし）で書く・読む。読めなければ false。
std::string FormatHex(std::uint32_t color);
bool ParseHex(const std::string& text, std::uint32_t& color);

// 1 語（key）の保存。Load は読んだ語をそのまま返す（無ければ空）。
std::string LoadKey(const std::string& path);
bool SaveKey(const std::string& path, const std::string& key); // 書けなければ false
// 組み込みの番号で読む・書く（Load は知らない名前・読めないファイルで 0）。
int Load(const std::string& path);
bool Save(const std::string& path, int index);

} // namespace mdsviewer::palette
