// UTF-8 → Shift-JIS（CP932）。PMM（MMD の場面のファイル）に書く名前と場所に使う。
// Windows の WideCharToMultiByte(932) と同じ表（tools/gen_cp932.py が Python の cp932 から作る）を、Mac でも使う。
#pragma once

#include <string>

namespace mdsviewer {

// 表に無い字は '?' にする。lossless が nullptr でなければ、全部の字を写せたかを入れる。
std::string ToShiftJis(const std::string& utf8, bool* lossless = nullptr);
// Shift-JIS の文字列を、最大 maxBytes バイトに切る（MMD と同じく、バイトの数で切る。2 バイト字の途中でも切る）。
std::string TruncateBytes(const std::string& sjis, std::size_t maxBytes);

} // namespace mdsviewer
