#include "shift_jis.hpp"

#include <algorithm>
#include <cstdint>

namespace mdsviewer {

namespace {
#include "cp932_table.inc"

// UTF-8 の 1 字を読む。壊れていれば 0xFFFD。
std::uint32_t NextCodePoint(const std::string& s, std::size_t& at) {
    const unsigned char c = static_cast<unsigned char>(s[at++]);
    if (c < 0x80)
        return c;
    int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : -1;
    if (extra < 0)
        return 0xFFFD;
    std::uint32_t code = c & (0x3F >> extra);
    for (; extra > 0; --extra) {
        if (at >= s.size() || (static_cast<unsigned char>(s[at]) & 0xC0) != 0x80)
            return 0xFFFD;
        code = (code << 6) | (static_cast<unsigned char>(s[at++]) & 0x3F);
    }
    return code;
}
} // namespace

std::string ToShiftJis(const std::string& utf8, bool* lossless) {
    std::string out;
    bool all = true;
    for (std::size_t at = 0; at < utf8.size();) {
        const std::uint32_t code = NextCodePoint(utf8, at);
        if (code < 0x80) {
            out.push_back(static_cast<char>(code));
            continue;
        }
        const auto* end = kCp932 + kCp932Count;
        const auto* hit = std::lower_bound(kCp932, end, code, [](const unsigned short* pair, std::uint32_t value) { return pair[0] < value; });
        if (code > 0xFFFF || hit == end || (*hit)[0] != code) {
            out.push_back('?');
            all = false;
            continue;
        }
        const unsigned short sjis = (*hit)[1];
        if (sjis > 0xFF)
            out.push_back(static_cast<char>(sjis >> 8));
        out.push_back(static_cast<char>(sjis & 0xFF));
    }
    if (lossless != nullptr)
        *lossless = all;
    return out;
}

std::string TruncateBytes(const std::string& sjis, std::size_t maxBytes) {
    return sjis.size() <= maxBytes ? sjis : sjis.substr(0, maxBytes);
}

} // namespace mdsviewer
