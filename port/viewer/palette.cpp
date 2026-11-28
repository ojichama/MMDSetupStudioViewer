#include "palette.hpp"

#include <cstdio>
#include <cstring>

namespace mdsviewer::palette {
namespace {

// IM_COL32 と同じ並び（下位から R, G, B, A）。
constexpr std::uint32_t C(int r, int g, int b) {
    return 0xFF000000u | (static_cast<std::uint32_t>(b) << 16) | (static_cast<std::uint32_t>(g) << 8) |
           static_cast<std::uint32_t>(r);
}

// 6 番目まで（グレージュ〜オレンジ）は Win32 版 src/main/viewer_ui.cpp の theme::kPalettes を
// そのまま写したもの（並びも同じ）。
// page, card, well, bar, barItem, barItemDown, onBar, accent, accentDown, onAccent, soft,
// softDown, ink, inkMuted の順。
const Palette kPalettes[] = {
    // グレージュの地に生成りのカード、バーはチャコール、選択はスレート。
    {"greige", "グレージュ", {C(0xD7, 0xCC, 0xC8), C(0xF3, 0xEB, 0xE7), C(0xE5, 0xDA, 0xD4),
     C(0x36, 0x36, 0x3E), C(0x4A, 0x4A, 0x53), C(0x2B, 0x2C, 0x31), C(0xE6, 0xDC, 0xD7),
     C(0x3C, 0x40, 0x4C), C(0x29, 0x2C, 0x35), C(0xF3, 0xEB, 0xE7), C(0xDD, 0xCF, 0xC6),
     C(0xC9, 0xBB, 0xB2), C(0x2E, 0x2E, 0x35), C(0x6B, 0x65, 0x67)}},
    // 夕暮れの青い山：地は #174871、カードは #F2F3F4、バーは #0F2D4D、差し色は藤色 #A77693。
    {"dusk", "ダスクブルー", {C(0x17, 0x48, 0x71), C(0xF2, 0xF3, 0xF4), C(0xE4, 0xDC, 0xD6),
     C(0x0F, 0x2D, 0x4D), C(0x1F, 0x41, 0x66), C(0x0A, 0x20, 0x38), C(0xDE, 0xD1, 0xC6),
     C(0xA7, 0x76, 0x93), C(0x8A, 0x5F, 0x7A), C(0xFF, 0xFF, 0xFF), C(0xDE, 0xD1, 0xC6),
     C(0xCD, 0xBD, 0xB0), C(0x0F, 0x2D, 0x4D), C(0x5A, 0x6B, 0x80)}},
    // 暗いスレートにビビッドなピンク #FF096C。カードは #2A3843、地は #192731。
    {"pinkgray", "ピンクグレー（暗）", {C(0x19, 0x27, 0x31), C(0x2A, 0x38, 0x43),
     C(0x22, 0x2F, 0x39), C(0x12, 0x1C, 0x24), C(0x2A, 0x38, 0x43), C(0x0E, 0x16, 0x1D),
     C(0xD5, 0xDC, 0xE3), C(0xFF, 0x09, 0x6C), C(0xD1, 0x00, 0x58), C(0xFF, 0xFF, 0xFF),
     C(0x3A, 0x4A, 0x57), C(0x4F, 0x61, 0x72), C(0xE8, 0xED, 0xF1), C(0x8B, 0x9A, 0xA8)}},
    // 紺 #0D222F の地に白いカード、差し色はピンク #F178A1、受け皿は淡いピンク。
    {"pink", "ピンク", {C(0x0D, 0x22, 0x2F), C(0xFB, 0xF8, 0xF9), C(0xF6, 0xE3, 0xEA),
     C(0x15, 0x30, 0x3F), C(0x24, 0x40, 0x4F), C(0x0A, 0x1A, 0x24), C(0xF1, 0xC8, 0xD6),
     C(0xF1, 0x78, 0xA1), C(0xD9, 0x64, 0x8B), C(0x0D, 0x22, 0x2F), C(0xF1, 0xC8, 0xD6),
     C(0xE3, 0xAF, 0xC1), C(0x0D, 0x22, 0x2F), C(0x4D, 0x59, 0x63)}},
    // 水色 #B6DCEF の地に白いカード、差し色は赤みのピンク #E94D71。
    {"lightblue", "ライトブルー", {C(0xB6, 0xDC, 0xEF), C(0xF2, 0xF5, 0xFD),
     C(0xCB, 0xE0, 0xEB), C(0x4A, 0x7C, 0x99), C(0x5B, 0x8D, 0xAA), C(0x3B, 0x6A, 0x85),
     C(0xF2, 0xF5, 0xFD), C(0xE9, 0x4D, 0x71), C(0xCC, 0x3A, 0x5E), C(0xFF, 0xFF, 0xFF),
     C(0xDC, 0xEA, 0xF3), C(0xC2, 0xD9, 0xE6), C(0x1F, 0x3B, 0x4D), C(0x64, 0x87, 0xA0)}},
    // 黒に近い紺 #101D26 と #1F2F40 のカード、差し色はオレンジ #F8500A。
    {"orange", "オレンジ（暗）", {C(0x10, 0x1D, 0x26), C(0x1F, 0x2F, 0x40), C(0x17, 0x24, 0x33),
     C(0x0B, 0x14, 0x1B), C(0x1F, 0x2F, 0x40), C(0x07, 0x0D, 0x12), C(0xDD, 0xE2, 0xE5),
     C(0xF8, 0x50, 0x0A), C(0xD4, 0x40, 0x00), C(0xFF, 0xFF, 0xFF), C(0x2B, 0x3D, 0x50),
     C(0x34, 0x49, 0x5E), C(0xDD, 0xE2, 0xE5), C(0x8E, 0x9A, 0xA5)}},
};
constexpr int kCount = static_cast<int>(sizeof(kPalettes) / sizeof(kPalettes[0]));

const char* const kKeys[kColorCount] = {"page", "card", "well", "bar", "barItem", "barItemDown", "onBar",
                                        "accent", "accentDown", "onAccent", "soft", "softDown", "ink",
                                        "inkMuted"};
const char* const kLabels[kColorCount] = {
    "地（カードの隙間）", "カード", "受け皿（入力欄・一覧）", "上下のバー", "バーのボタン",
    "バーのボタン（押したとき）", "バーの文字・アイコン", "差し色（選択・主ボタン）",
    "差し色（押したとき）", "差し色の上の文字・チェック", "控えめなボタン",
    "控えめなボタン（押したとき）", "文字", "補足の文字"};

} // namespace

std::uint32_t& ColorAt(Colors& colors, int which) {
    std::uint32_t* const all[kColorCount] = {
        &colors.page,   &colors.card,       &colors.well,     &colors.bar,  &colors.barItem,
        &colors.barItemDown, &colors.onBar, &colors.accent,   &colors.accentDown, &colors.onAccent,
        &colors.soft,   &colors.softDown,   &colors.ink,      &colors.inkMuted};
    return *all[which >= 0 && which < kColorCount ? which : 0];
}

std::uint32_t ColorAt(const Colors& colors, int which) {
    return ColorAt(const_cast<Colors&>(colors), which);
}

const char* ColorKey(int which) { return kKeys[which >= 0 && which < kColorCount ? which : 0]; }
const char* ColorLabel(int which) { return kLabels[which >= 0 && which < kColorCount ? which : 0]; }

int ColorIndex(const std::string& key) {
    for (int i = 0; i < kColorCount; ++i)
        if (key == kKeys[i])
            return i;
    return -1;
}

int Count() { return kCount; }

const Palette& Get(int index) { return kPalettes[index >= 0 && index < kCount ? index : 0]; }

int IndexOf(const std::string& key) {
    for (int i = 0; i < kCount; ++i)
        if (key == kPalettes[i].key)
            return i;
    return 0;
}

std::uint32_t Shade(std::uint32_t color, float amount) {
    std::uint32_t out = color & 0xFF000000u;
    for (int shift = 0; shift < 24; shift += 8) {
        const float v = static_cast<float>((color >> shift) & 0xFF);
        float f = v + (amount >= 0.0f ? (255.0f - v) * amount : v * amount);
        f = f < 0.0f ? 0.0f : (f > 255.0f ? 255.0f : f);
        out |= static_cast<std::uint32_t>(f + 0.5f) << shift;
    }
    return out;
}

std::uint32_t Contrast(std::uint32_t color, float amount) {
    const int r = color & 0xFF, g = (color >> 8) & 0xFF, b = (color >> 16) & 0xFF;
    const int luma = (r * 3 + g * 6 + b) / 10;
    return luma < 110 ? Shade(color, amount * 1.3f) : Shade(color, -amount);
}

std::string FormatHex(std::uint32_t color) {
    char text[8];
    std::snprintf(text, sizeof text, "%02X%02X%02X", static_cast<unsigned>(color & 0xFF),
                  static_cast<unsigned>((color >> 8) & 0xFF), static_cast<unsigned>((color >> 16) & 0xFF));
    return text;
}

bool ParseHex(const std::string& text, std::uint32_t& color) {
    std::string digits = text;
    if (!digits.empty() && digits[0] == '#')
        digits.erase(0, 1);
    if (digits.size() != 6)
        return false;
    unsigned value = 0;
    for (const char c : digits) {
        int d = -1;
        if (c >= '0' && c <= '9')
            d = c - '0';
        else if (c >= 'a' && c <= 'f')
            d = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F')
            d = c - 'A' + 10;
        if (d < 0)
            return false;
        value = value * 16 + static_cast<unsigned>(d);
    }
    color = C(static_cast<int>((value >> 16) & 0xFF), static_cast<int>((value >> 8) & 0xFF),
              static_cast<int>(value & 0xFF));
    return true;
}

std::string LoadKey(const std::string& path) {
    if (path.empty())
        return std::string();
    FILE* f = std::fopen(path.c_str(), "rb");
    if (f == nullptr)
        return std::string();
    char word[128] = {};
    const bool got = std::fgets(word, sizeof word, f) != nullptr;
    std::fclose(f);
    if (!got)
        return std::string();
    word[std::strcspn(word, "\r\n \t")] = 0;
    return word;
}

bool SaveKey(const std::string& path, const std::string& key) {
    if (path.empty() || key.empty())
        return false;
    FILE* f = std::fopen(path.c_str(), "wb");
    if (f == nullptr)
        return false;
    const bool ok = std::fprintf(f, "%s\n", key.c_str()) > 0;
    return std::fclose(f) == 0 && ok;
}

int Load(const std::string& path) { return IndexOf(LoadKey(path)); }

bool Save(const std::string& path, int index) { return SaveKey(path, Get(index).key); }

} // namespace mdsviewer::palette
