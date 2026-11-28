// ===========================================================================
// 見た目の部品（配色・角丸カード・バー・押下とホバーのアニメーション）
// ===========================================================================
// 元は Win32 版の src/main/viewer_ui.cpp の theme 名前空間とオーナードロー。
// 色・角の丸み・アニメーションの長さは、そこから数値をそのまま写している。
// 寸法はすべて 96dpi を基準にした論理値で、Scale() を掛けて使う。
//
// 使う側が知っていればよいこと:
//   - 起動時に Setup(scale) を 1 回呼ぶ（スタイルとフォント）。
//   - BeginBar / BeginCard は Begin が true のときだけ中身を書き、必ず End を呼ぶ。
//   - PillButton は ImGui::Button と同じ使い方（押されたフレームに true）。
// ===========================================================================
#pragma once
#include "imgui.h"
#include "palette.hpp"
#include "ui_settings.hpp"

namespace mdsui {

// いまの配色の色（UsePalette が書き換える。既定はグレージュ）。値は palette.hpp の表のもの。
namespace color {
inline ImU32 kPage;        // ウィンドウの地（カードの隙間）
inline ImU32 kCard;        // カードの地
inline ImU32 kWell;        // 入力欄・一覧の受け皿
inline ImU32 kBar;         // 上下のバー
inline ImU32 kBarItem;     // バーの中のボタン
inline ImU32 kBarItemDown; // バーの中のボタン（押し込み）
inline ImU32 kOnBar;       // バーの上の文字
inline ImU32 kAccent;      // 選択・主ボタン
inline ImU32 kAccentDown;  // 主ボタン（押し込み）
inline ImU32 kOnAccent;    // 差し色の上の文字・チェックの印
inline ImU32 kSoft;        // 控えめなボタン
inline ImU32 kSoftDown;    // 控えめなボタン（押し込み）
inline ImU32 kInk;         // 本文・見出し
inline ImU32 kInkMuted;    // ラベルなど補足の文字
// 明るいグループ色の上の文字（配色に関係なく、グレージュの本文の色）。
constexpr ImU32 kInkOnGroup = IM_COL32(0x2E, 0x2E, 0x35, 255);
} // namespace color

// 配色を切り替える。color::k* と ImGui のスタイルの色がその場で変わる。
// Setup の前に呼んでもよい（Setup はいまの色でスタイルを作る）。
void UseColors(const mdsviewer::palette::Colors& colors);
// 大きさ・文字・角の丸み・グラデーションの強さをその場で変える（Setup のあとに呼ぶ）。
void ApplySettings(const mdsviewer::UiSettings& settings);
const mdsviewer::UiSettings& Settings();

// 角の半径（Win32 版は RoundRect の楕円径 32 / 12 / 16 なので、その半分）。論理値で、
// 設定の「角の丸み」を掛けた値（ApplySettings が書き換える。丸み 1 で 16 / 6 / 8）。
inline float kCardRadius = 16.0f;
inline float kWellRadius = 6.0f;
inline float kPillRadius = 8.0f;

void Setup(float scale);
float Scale();              // 論理値 → 画素（画面の DPI × 設定の「UI の大きさ」）
float Sc(float logical);    // 論理値に Scale() を掛けたもの
ImFont* TitleFont();        // カードの見出し（太字 13）
ImFont* SmallFont();        // 補足（10）

ImU32 Mix(ImU32 a, ImU32 b, float t);
ImU32 Shade(ImU32 base, float amount); // 明るく（+）／暗く（-）
// 線や枠を地から浮かせる色（明るい地では暗く、暗い地では明るく）。palette::Contrast と同じ。
ImU32 Contrast(ImU32 base, float amount);

// 縦のグラデーションで塗る（上が top、下が bottom）。角丸も使える。
void FillGradient(ImDrawList* list, ImVec2 lo, ImVec2 hi, ImU32 top, ImU32 bottom,
                  float rounding = 0.0f);
// 地（カードの隙間）を塗る。色は窓の上から下へのグラデーションで、どこを塗っても続いて見える
// （4 画面のすき間や、3D ビューの角も、これで塗ると全体の地とつながる）。
void FillPage(ImDrawList* list, ImVec2 lo, ImVec2 hi);
// グラデーションの上下の色（どの配色でも同じ強さ）。
ImU32 GradientTop(ImU32 base, float strength);
ImU32 GradientBottom(ImU32 base, float strength);

// 角丸の帯。上下のバーに使う。
bool BeginBar(const char* id, ImVec2 position, ImVec2 size);
void EndBar();

// 角丸のカード（うっすら影つき）。見出しと、右上のつまみの点を描く。
bool BeginCard(const char* title, ImVec2 position, ImVec2 size);
void EndCard();

// 一覧などの受け皿（カードの中に置く、少し沈んだ角丸）。
bool BeginWell(const char* id, ImVec2 size);
void EndWell();

enum class Pill {
    Bar,     // バーの中のボタン。on のときは生成りに抜く
    Soft,    // 控えめなボタン
    Primary, // 主ボタン
};
// 平らなボタン。触れると塗りが変わって 1px 浮き、押すと少し縮んで沈む。
bool PillButton(const char* label, ImVec2 size, Pill kind, bool on = false);

// バーのアイコン（Win32 版の enum Glyph と同じ並び）。
enum class Glyph {
    Focus,
    Physics,
    Play,
    Reset,
    List,
    Save,
    Single,
    Box,
    Circle,
    Vertex,
    Face,
    Bone,
    Rigid,
    Joint,
    Move,
    Rotate,
    Projection,
    Background,
    Quad,
    FaceCam,
    MeshClash,
    RigidContact,
    Theme,       // 配色の切り替え
    Preferences, // プリファレンス（歯車）
};
// center を中心に、半幅 half の箱へ描く。state は形が状態で変わるもの用
//（Projection: パースなら true、Background: 黒背景なら true）。
void DrawGlyph(ImDrawList* list, Glyph glyph, ImVec2 center, float half, ImU32 ink,
               bool state = false);

// アイコンだけのボタン（幅 30・高さ 28）。名前はツールチップで出す。バーの中で使う。
bool IconButton(const char* id, Glyph glyph, const char* tooltip, bool on = false,
                bool state = false);

// チェックボックス（角丸の枠。入れると差し色で塗って、差し色の上の文字の色で印）。値が変わったフレームに true。
// 押したときに替わり、押したまま引くと、同じカード（受け皿）の通ったチェックも同じ値になる。
bool Check(const char* label, bool* value);

// 入り切りの部品の共通（直前に置いた InvisibleButton などに使う）。押したフレームなら反転し、
// ほかの部品から押したまま引いてきたら、その引きの値にする（Blender のアウトライナーと同じ）。
// family が同じで、同じ窓の部品どうしだけが 1 回の引きでつながる。allowStart が false なら、
// この部品から引きは始めない（Shift・Alt で別の働きをするとき）。値を替えたフレームに true。
bool StrokeToggle(const char* family, bool allowStart, bool* value);

// 0〜1 のスライダー（細い線と丸いつまみ。済んだ側はスレート）。動かしたフレームに true。
bool Slider(const char* id, float* value, float width);

// 数値などを見せる受け皿（読むだけ）。文字は右寄せ。
void ValueWell(const char* text, float width);

// 一覧の 1 行。選択中はスレートの帯、触れると薄く沈む。
// dim なら、文字を薄く出す（隠してある物など）。
bool ListRow(const char* label, bool selected, bool dim = false);

// 目の印のボタン（見せる・隠す。開いた目なら見えている）。値が変わったフレームに true。
// 押したまま引くと、通った目の印も同じ値になる。Alt を押しながら押したときは引きを始めない。
bool EyeToggle(const char* id, bool* shown);

} // namespace mdsui
