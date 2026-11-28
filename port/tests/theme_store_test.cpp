// ユーザーの配色の一覧（複製・名前・色・削除・保存の形）を確かめる。
#include "theme_store.hpp"

#include <SDL3/SDL_main.h>

#include <cstdio>

using mdsviewer::Theme;
using mdsviewer::ThemeStore;
namespace pal = mdsviewer::palette;

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s: %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        ++g_failed;
}
constexpr std::uint32_t Rgb(int r, int g, int b) {
    return 0xFF000000u | (static_cast<std::uint32_t>(b) << 16) | (static_cast<std::uint32_t>(g) << 8) |
           static_cast<std::uint32_t>(r);
}
} // namespace

int main(int, char**) {
    {
        ThemeStore store;
        const int n = pal::Count(); // 組み込みの数（ユーザーの配色はこの番号から後ろ）
        Check(store.Count() == n && n == 6 && store.At(0).key == "greige" && store.At(0).builtIn &&
                  store.At(5).key == "orange" && store.IndexOf("blender") == -1,
              "初めは組み込みの 6 種類だけ（Blender 風は無い）");
        Check(store.IndexOf("dusk") == 1 && store.IndexOf("user1") == -1, "key から番号を引ける");
        Check(!store.SetColor(0, 0, Rgb(1, 2, 3)) && store.At(0).colors.page == pal::Get(0).colors.page,
              "組み込みの色は変えられない");
        Check(!store.Rename(0, "x") && !store.Remove(0), "組み込みは名前も変えられず、消せない");

        const int copy = store.Duplicate(1);
        Check(copy == n && store.At(copy).key == "user1" && store.At(copy).name == "ダスクブルー のコピー" &&
                  !store.At(copy).builtIn,
              "複製は末尾に足され、key は user1、名前は「… のコピー」");
        Check(store.At(copy).colors.accent == pal::Get(1).colors.accent, "複製は元の色を持つ");
        const int copy2 = store.Duplicate(1);
        Check(store.At(copy2).key == "user2" && store.At(copy2).name == "ダスクブルー のコピー 2",
              "同じ名前にならないよう番号を付ける");

        Check(store.SetColor(copy, 7, Rgb(10, 20, 30)) && store.At(copy).colors.accent == Rgb(10, 20, 30),
              "ユーザーの配色は色を変えられる");
        Check(store.At(1).colors.accent == pal::Get(1).colors.accent, "コピーの色を変えても、元は変わらない");
        Check(!store.SetColor(copy, 14, Rgb(1, 1, 1)) && !store.SetColor(copy, -1, Rgb(1, 1, 1)),
              "色の番号が範囲の外なら変えない");

        Check(store.Rename(copy, "わたしの配色") && store.At(copy).name == "わたしの配色" &&
                  store.At(copy).key == "user1",
              "名前を変えても key は変わらない");
        Check(!store.Rename(copy2, "わたしの配色") && !store.Rename(copy2, "グレージュ") && !store.Rename(copy2, ""),
              "ほかと重なる名前・空の名前にはしない");

        Check(store.ResetColors(copy) && store.At(copy).colors.accent == pal::Get(1).colors.accent,
              "組み込みの色に戻すと、複製元の色になる");
        store.SetColor(copy, 7, Rgb(10, 20, 30));

        const std::string text = store.FormatUser();
        Check(text.find("[user1]\nname=わたしの配色\npage=") == 0 && text.find("accent=0A141E\n") != std::string::npos &&
                  text.find("[user2]") != std::string::npos && text.find("greige") == std::string::npos,
              "保存はユーザーの配色だけ（key・名前・14 色）");

        ThemeStore loaded;
        loaded.ParseUser(text);
        Check(loaded.Count() == n + 2 && loaded.At(n).key == "user1" && loaded.At(n).name == "わたしの配色" &&
                  loaded.At(n).colors.accent == Rgb(10, 20, 30) &&
                  loaded.At(n).colors.page == pal::Get(1).colors.page,
              "保存したものを読み直すと同じ");
        Check(loaded.Duplicate(0) == n + 2 && loaded.At(n + 2).key == "user3", "読み直したあとの複製は、続きの番号");
        Check(loaded.ResetColors(n) && loaded.At(n).colors.accent == pal::Get(1).colors.accent,
              "読み直したあとも、複製元の色に戻せる");

        Check(store.Remove(copy) && store.Count() == n + 1 && store.IndexOf("user1") == -1 &&
                  store.IndexOf("user2") == n,
              "ユーザーの配色は消せる（ほかの key はそのまま）");
    }
    {
        ThemeStore store;
        const int n = pal::Count();
        store.ParseUser("[user5]\nname=壊れ\naccent=ZZZZZZ\nink=112233\nfoo=bar\n\n[user6]\npage=000000\n"
                        "[user7]\nname=壊れ\n");
        Check(store.Count() == n + 3, "3 つとも読む");
        Check(store.At(n).colors.accent == pal::Get(0).colors.accent && store.At(n).colors.ink == Rgb(0x11, 0x22, 0x33),
              "読めない色はグレージュの色のまま、読める色は入る");
        Check(!store.At(n + 1).name.empty() && store.At(n + 1).colors.page == Rgb(0, 0, 0),
              "名前の無い配色にも名前を付ける");
        Check(store.At(n + 2).name != store.At(n).name, "重なる名前は読むときに直す");
        Check(store.Duplicate(0) == n + 3 && store.At(n + 3).key == "user8", "番号は読んだものより後から");
        store.ParseUser("");
        Check(store.Count() == n, "空を読むと、組み込みだけに戻る");
    }
    {
        // 前の版で Blender 風から複製した配色（base=blender）は、元の色に戻すとグレージュになる。
        ThemeStore store;
        store.ParseUser("[user1]\nname=前の配色\nbase=blender\naccent=0A141E\n");
        const int mine = store.IndexOf("user1");
        Check(mine == pal::Count() && store.ResetColors(mine) &&
                  store.At(mine).colors.accent == pal::Get(0).colors.accent,
              "消した配色を元にした自作の配色は、元に戻すとグレージュの色");
    }

    std::printf(g_failed == 0 ? "theme_store_test: ALL OK\n" : "theme_store_test: %d FAILED\n", g_failed);
    return g_failed == 0 ? 0 : 1;
}
