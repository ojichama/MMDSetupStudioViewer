// 配色の表と、色の作り方（Shade・Contrast）、選んだ配色の保存と読み込みを確かめる。
//   palette_test <作業フォルダ>
// 作業フォルダには palette_test.txt を作って消す（ユーザーの palette.txt には触れない）。
#include "palette.hpp"

#include <SDL3/SDL_main.h>

#include <cstdio>
#include <cstring>
#include <string>

namespace pal = mdsviewer::palette;

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s: %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        ++g_failed;
}

// ImGui の IM_COL32 と同じ並び（下位から R, G, B, A）。
constexpr std::uint32_t Rgb(int r, int g, int b) {
    return 0xFF000000u | (static_cast<std::uint32_t>(b) << 16) | (static_cast<std::uint32_t>(g) << 8) |
           static_cast<std::uint32_t>(r);
}

bool WriteText(const std::string& path, const char* text) {
    FILE* f = std::fopen(path.c_str(), "wb");
    if (f == nullptr)
        return false;
    std::fputs(text, f);
    std::fclose(f);
    return true;
}

std::string ReadText(const std::string& path) {
    std::string out;
    FILE* f = std::fopen(path.c_str(), "rb");
    if (f == nullptr)
        return out;
    char buffer[256];
    const std::size_t n = std::fread(buffer, 1, sizeof buffer, f);
    std::fclose(f);
    return std::string(buffer, n);
}
} // namespace

int main(int argc, char** argv) {
    // ---- 表 ----
    Check(pal::Count() == 6, "組み込みの配色は 6 種類（Win32 版と同じ。Blender 風は消した）");
    const char* keys[] = {"greige", "dusk", "pinkgray", "pink", "lightblue", "orange"};
    bool keysOk = true;
    for (int i = 0; i < 6; ++i)
        keysOk = keysOk && std::strcmp(pal::Get(i).key, keys[i]) == 0;
    Check(keysOk, "保存用の名前は Windows 版と同じ並び（greige〜orange）");
    Check(pal::IndexOf("blender") == 0, "前の版で選んでいた Blender 風は、グレージュとして読む");
    Check(std::strcmp(pal::Get(0).name, "グレージュ") == 0 &&
              std::strcmp(pal::Get(2).name, "ピンクグレー（暗）") == 0 &&
              std::strcmp(pal::Get(5).name, "オレンジ（暗）") == 0,
          "表示名は Windows 版と同じ");
    const pal::Palette& greige = pal::Get(0);
    Check(greige.colors.page == Rgb(0xD7, 0xCC, 0xC8) && greige.colors.card == Rgb(0xF3, 0xEB, 0xE7) &&
              greige.colors.well == Rgb(0xE5, 0xDA, 0xD4) && greige.colors.bar == Rgb(0x36, 0x36, 0x3E) &&
              greige.colors.barItem == Rgb(0x4A, 0x4A, 0x53) && greige.colors.barItemDown == Rgb(0x2B, 0x2C, 0x31) &&
              greige.colors.onBar == Rgb(0xE6, 0xDC, 0xD7) && greige.colors.accent == Rgb(0x3C, 0x40, 0x4C) &&
              greige.colors.accentDown == Rgb(0x29, 0x2C, 0x35) && greige.colors.onAccent == Rgb(0xF3, 0xEB, 0xE7) &&
              greige.colors.soft == Rgb(0xDD, 0xCF, 0xC6) && greige.colors.softDown == Rgb(0xC9, 0xBB, 0xB2) &&
              greige.colors.ink == Rgb(0x2E, 0x2E, 0x35) && greige.colors.inkMuted == Rgb(0x6B, 0x65, 0x67),
          "グレージュの 14 色は、今までの SDL 版の色と同じ（差し色の上の文字はカードの色）");
    const pal::Palette& orange = pal::Get(5);
    Check(orange.colors.page == Rgb(0x10, 0x1D, 0x26) && orange.colors.accent == Rgb(0xF8, 0x50, 0x0A) &&
              orange.colors.onAccent == Rgb(0xFF, 0xFF, 0xFF) && orange.colors.inkMuted == Rgb(0x8E, 0x9A, 0xA5),
          "オレンジ（暗）の地・差し色・差し色の上の文字・補足の文字が正本どおり");
    const pal::Palette& pink = pal::Get(3);
    Check(pink.colors.onAccent == Rgb(0x0D, 0x22, 0x2F) && pink.colors.accent == Rgb(0xF1, 0x78, 0xA1),
          "ピンクは、差し色の上の文字が紺（白ではない）");
    Check(&pal::Get(-1) == &pal::Get(0) && &pal::Get(6) == &pal::Get(0), "範囲の外は既定（グレージュ）");


    // ---- 色の番号・名前 ----
    {
        pal::Colors colors = greige.colors;
        Check(pal::ColorAt(colors, 0) == colors.page && pal::ColorAt(colors, 9) == colors.onAccent &&
                  pal::ColorAt(colors, 13) == colors.inkMuted,
              "番号で色を読める（0 = 地、9 = 差し色の上の文字、13 = 補足の文字）");
        pal::ColorAt(colors, 7) = Rgb(1, 2, 3);
        Check(colors.accent == Rgb(1, 2, 3), "番号で色を書ける");
        Check(std::strcmp(pal::ColorKey(3), "bar") == 0 && pal::ColorIndex("onAccent") == 9 &&
                  pal::ColorIndex("glass") == -1,
              "保存用の色の名前と番号を行き来できる");
        bool labels = true;
        for (int i = 0; i < pal::kColorCount; ++i)
            labels = labels && pal::ColorLabel(i)[0] != 0;
        Check(labels && std::strcmp(pal::ColorLabel(0), "地（カードの隙間）") == 0, "14 色すべてに表示名がある");
    }

    // ---- 16 進の色 ----
    {
        std::uint32_t c = 0;
        Check(pal::FormatHex(Rgb(0xD7, 0xCC, 0xC8)) == "D7CCC8", "16 進 6 桁で書く（R, G, B の順）");
        Check(pal::ParseHex("D7CCC8", c) && c == Rgb(0xD7, 0xCC, 0xC8), "16 進 6 桁を読む");
        Check(pal::ParseHex("#4772b3", c) && c == Rgb(0x47, 0x72, 0xB3), "# 付き・小文字も読む");
        c = 5;
        Check(!pal::ParseHex("12345", c) && !pal::ParseHex("GG0000", c) && !pal::ParseHex("", c) && c == 5,
              "読めないものは false で、色はそのまま");
    }

    // ---- 名前から番号 ----
    Check(pal::IndexOf("dusk") == 1 && pal::IndexOf("orange") == 5, "名前から番号を引ける");
    Check(pal::IndexOf("") == 0 && pal::IndexOf("glass") == 0 && pal::IndexOf("Dusk") == 0,
          "知らない名前（空・ガラス・大文字違い）は既定");

    // ---- 色の作り方 ----
    Check(pal::Shade(Rgb(100, 200, 0), 0.5f) == Rgb(178, 228, 128), "Shade(+): 白へ寄せる");
    Check(pal::Shade(Rgb(100, 200, 0), -0.5f) == Rgb(50, 100, 0), "Shade(-): 黒へ寄せる");
    Check((pal::Shade(0x80FFFFFFu, -0.5f) >> 24) == 0x80u, "Shade は透明度を変えない");
    Check(pal::Contrast(greige.colors.well, 0.30f) == pal::Shade(greige.colors.well, -0.30f) &&
              pal::Contrast(greige.colors.page, 0.14f) == pal::Shade(greige.colors.page, -0.14f),
          "明るい色の Contrast は暗くする（グレージュは今までと同じ見た目）");
    const pal::Palette& pinkgray = pal::Get(2);
    Check(pal::Contrast(pinkgray.colors.well, 0.30f) == pal::Shade(pinkgray.colors.well, 0.30f * 1.3f),
          "暗い色の Contrast は 1.3 倍の強さで明るくする");
    // 輝度 (R*3+G*6+B)/10 の境目は 110。
    Check(pal::Contrast(Rgb(110, 110, 110), 0.2f) == pal::Shade(Rgb(110, 110, 110), -0.2f) &&
              pal::Contrast(Rgb(109, 109, 109), 0.2f) == pal::Shade(Rgb(109, 109, 109), 0.2f * 1.3f),
          "輝度 110 からは明るい色として扱う（109 は暗い色）");

    // ---- 保存と読み込み ----
    const std::string folder = argc > 1 ? std::string(argv[1]) + "/" : std::string();
    const std::string path = folder + "palette_test.txt";
    std::remove(path.c_str());
    Check(pal::Load(path) == 0, "ファイルが無ければ既定");
    Check(pal::Save(path, 4) && ReadText(path) == "lightblue\n", "保存は名前を 1 語（改行つき）");
    Check(pal::Load(path) == 4, "保存したものを読める");
    Check(WriteText(path, "orange\r\n") && pal::Load(path) == 5, "Windows 版が書いた形（CRLF）も読める");
    Check(WriteText(path, "dusk  \n") && pal::Load(path) == 1, "後ろの空白は無視する");
    Check(WriteText(path, "glass\n") && pal::Load(path) == 0, "知らない名前は既定");
    Check(WriteText(path, "") && pal::Load(path) == 0, "空のファイルは既定");
    Check(pal::SaveKey(path, "user3") && pal::LoadKey(path) == "user3" && pal::Load(path) == 0,
          "組み込みに無い名前（ユーザーの配色）もそのまま書いて読める。番号で読むと既定");
    Check(!pal::Save("", 1) && !pal::Save(folder + "no_such_folder/x.txt", 1),
          "書けない場所には書かずに false");
    std::remove(path.c_str());

    std::printf(g_failed == 0 ? "palette_test: ALL OK\n" : "palette_test: %d FAILED\n", g_failed);
    return g_failed == 0 ? 0 : 1;
}
