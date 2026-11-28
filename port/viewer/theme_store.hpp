// ===========================================================================
// ThemeStore: 組み込みの配色と、ユーザーが作った配色の一覧
// ===========================================================================
// 組み込み（palette.hpp の 7 種類）は書き換えない。色を変えたいときは Duplicate でコピーを作り、
// そのコピーの色を SetColor で変える。ユーザーの配色の key は "user1"・"user2"…で、名前を変えても
// key は変わらない（palette.txt には key を書くので、名前を変えても選んだものが外れない）。
//
// 保存（ユーザーの配色だけ）は、次の形のテキスト（themes_sdl.txt）:
//     [user1]
//     name=わたしの配色
//     page=D7CCC8
//     …（palette::ColorKey の 14 色。無い色は複製元か、グレージュの色）
// 読めない行は飛ばす。名前が無い・重なるときは、読むときに直す。
// ===========================================================================
#pragma once

#include "palette.hpp"

#include <string>
#include <vector>

namespace mdsviewer {

struct Theme {
    std::string key;  // 組み込みは palette の key、ユーザーの配色は "user<番号>"
    std::string name; // 一覧に出す名前（UTF-8）
    palette::Colors colors;
    bool builtIn = false;
};

class ThemeStore {
public:
    ThemeStore(); // 組み込みだけが入った状態

    int Count() const { return static_cast<int>(themes_.size()); }
    const Theme& At(int index) const; // 範囲の外は 0 番
    int IndexOf(const std::string& key) const; // 無ければ -1

    // コピーを作って末尾に足し、その番号を返す。名前は「<元の名前> のコピー」（重なれば 2, 3…）。
    int Duplicate(int index);
    // ユーザーの配色だけ変えられる（組み込みは false）。空の名前・ほかと重なる名前も false。
    bool Rename(int index, const std::string& name);
    bool SetColor(int index, int which, std::uint32_t color);
    bool Remove(int index);
    // 組み込みの色に戻す（ユーザーの配色を、複製元の組み込みの色に戻す。元が分からなければグレージュ）。
    bool ResetColors(int index);

    std::string FormatUser() const;
    void ParseUser(const std::string& text); // ユーザーの配色を置き換える（組み込みはそのまま）

private:
    std::string UniqueName(const std::string& wanted) const;
    std::vector<Theme> themes_;
    std::vector<std::string> bases_; // ユーザーの配色ごとの複製元の key（組み込みの行は空）
    int nextUser_ = 1;
};

} // namespace mdsviewer
