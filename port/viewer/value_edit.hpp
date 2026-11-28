// 数値の欄と、項目の右クリックのメニュー（コピー・貼り付け・既定に戻す）。
//
// - SliderFloat / SliderInt: 引いて動かすほかに、ダブルクリック（または Ctrl+クリック、メニューの「数値を入力」）で
//   数字を打てる。
// - Menu: 直前に描いた物に、右クリックのメニューと、重ねて Ctrl+C・Ctrl+V を付ける。値は文字でクリップボードに入るので、
//   ほかのグループ・ほかのモード・ほかのアプリとも行き来できる。
#pragma once

#include <functional>
#include <string>

namespace mdsui {

bool SliderFloat(const char* id, float* value, float low, float high, const char* format);
bool SliderInt(const char* id, int* value, int low, int high, const char* format);

// 直前に描いた物のメニュー。値が変わったら true。initial があれば「既定に戻す」も出る。
bool ValueMenu(const char* id, float* values, int count, float low, float high, const float* initial = nullptr, bool slider = true);
bool ValueMenu(const char* id, bool* value, const bool* initial = nullptr);
bool TextMenu(const char* id, std::string* value);

// 上のものの元。sliderId が空でなければ「数値を入力」を出す（その名前のスライダーが、同じ ID の場所にあること）。
struct MenuItems {
    std::function<std::string()> copy;
    std::function<bool(const std::string&)> canPaste;
    std::function<bool(const std::string&)> paste; // 値が変わったら true
    std::function<bool()> reset;                   // 無ければ出さない
    const char* copyLabel = "コピー";
    const char* pasteLabel = "貼り付け";
    const char* sliderId = "";
};
bool Menu(const char* id, const MenuItems& items);

// 確認用: 実際のクリップボードの代わりに、この窓の中だけの文字を使う。
void UsePrivateClipboard();

} // namespace mdsui
