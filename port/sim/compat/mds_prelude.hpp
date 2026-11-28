// ===========================================================================
// MSVC 以外のコンパイラで最初に読ませるヘッダ（-include で全ファイルに差し込む）
// ===========================================================================
// コアは MSVC の CRT にしか無い名前（_locale_t、*_s 関数、_M_X64 …）を使う。
// ここでそれらを C++ 標準の上に用意する。MSVC では中身が空になる。
//
// wchar_t について:
//   コアは wchar_t を「UTF-16 の 1 単位（2 バイト）」として構造体に埋め、
//   PMX の UTF-16 をそのまま読み込む。Linux / macOS の wchar_t は 4 バイトなので、
//   コンパイラに -fshort-wchar を渡して 2 バイトにする。
//   その代わり、OS の C ライブラリのワイド文字関数（wcslen、swprintf …）は
//   4 バイト前提で使えなくなる。コアが使うものを mds_ 付きで自前で用意し、
//   マクロで名前を差し替える。
//   MDS_OWN_WIDE_CRT=1 を付けると、MinGW（wchar_t が元から 2 バイト）でも自前の
//   ほうを使う。Windows 上で自前の実装を実際に動かして確かめるため。
// ===========================================================================
#pragma once
#if !defined(_MSC_VER) && defined(__cplusplus)

// コアのヘッダは _M_X64 / _WIN64 で「64 ビット版の構造体の並び」を選ぶ。
// ポインタが 8 バイトなら CPU が何であれ（arm64 でも）同じ並びになる。
#if defined(__LP64__) || defined(_WIN64)
#if !defined(_M_X64)
#define _M_X64 100
#endif
#if !defined(_WIN64)
#define _WIN64 1
#endif
#endif

// 標準ヘッダは、下の名前の差し替えより前に全部読んでおく。
#include <cerrno>
#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <string>

#if !defined(__MINGW32__)
static_assert(sizeof(wchar_t) == 2, "-fshort-wchar を付けてコンパイルすること");

using errno_t = int;
using rsize_t = std::size_t;
struct mds_locale_tag;
using _locale_t = mds_locale_tag*;
#define _TRUNCATE (static_cast<std::size_t>(-1))

// ---- 1 バイト文字の *_s -----------------------------------------------------
int mds_vsprintf_s(char* buffer, std::size_t size, const char* format, std::va_list args);
errno_t strcpy_s(char* destination, std::size_t size, const char* source);
errno_t strncpy_s(char* destination, std::size_t size, const char* source, std::size_t count);
errno_t fopen_s(std::FILE** stream, const char* path, const char* mode);

__attribute__((format(printf, 3, 4))) inline int sprintf_s(char* buffer, std::size_t size,
                                                           const char* format, ...) {
    std::va_list args;
    va_start(args, format);
    const int n = mds_vsprintf_s(buffer, size, format, args);
    va_end(args);
    return n;
}
template <std::size_t N>
__attribute__((format(printf, 2, 3))) int sprintf_s(char (&buffer)[N], const char* format, ...) {
    std::va_list args;
    va_start(args, format);
    const int n = mds_vsprintf_s(buffer, N, format, args);
    va_end(args);
    return n;
}
template <std::size_t N> errno_t strcpy_s(char (&destination)[N], const char* source) {
    return strcpy_s(destination, N, source);
}

inline int _finite(double value) { return std::isfinite(value) ? 1 : 0; }
#endif // !__MINGW32__
inline int _set_FMA3_enable(int) { return 0; } // MSVC の数学ライブラリ専用の切り替え

// ---- ワイド文字（2 バイト）の関数 -------------------------------------------
#if !defined(__MINGW32__) || defined(MDS_OWN_WIDE_CRT)
std::size_t mds_wcslen(const wchar_t* text);
int mds_wcscmp(const wchar_t* a, const wchar_t* b);
const wchar_t* mds_wcsstr(const wchar_t* text, const wchar_t* find);
inline wchar_t* mds_wcsstr(wchar_t* text, const wchar_t* find) {
    return const_cast<wchar_t*>(mds_wcsstr(static_cast<const wchar_t*>(text), find));
}
errno_t mds_wcscpy_s(wchar_t* destination, std::size_t size, const wchar_t* source);
errno_t mds_wcsncpy_s(wchar_t* destination, std::size_t size, const wchar_t* source,
                      std::size_t count);
int mds_wtoi(const wchar_t* text);
// 書式は MSVC のワイド版と同じ意味（%s はワイド文字列、%S と %hs は 1 バイト文字列）。
int mds_vswprintf_s(wchar_t* buffer, std::size_t size, const wchar_t* format, std::va_list args);
int mds_swprintf_s(wchar_t* buffer, std::size_t size, const wchar_t* format, ...);
// CP932（Shift_JIS）⇔ UTF-16。ロケールの引数は見ない（MMD のモデルは常に CP932）。
errno_t mds_mbstowcs_s(std::size_t* converted, wchar_t* destination, std::size_t size,
                       const char* source, std::size_t count);
errno_t mds_wcstombs_s(std::size_t* converted, char* destination, std::size_t size,
                       const wchar_t* source, std::size_t count);
// パスは UTF-8 に直し、Windows 以外では \ を / に替えて開く。
errno_t mds_wfopen_s(std::FILE** stream, const wchar_t* path, const wchar_t* mode);
errno_t mds_wsopen_s(int* handle, const wchar_t* path, int flags, int share, int permission);
// UTF-16 → UTF-8（パス用）。
std::string mds_utf8_path(const wchar_t* path);

template <std::size_t N>
int mds_swprintf_s(wchar_t (&buffer)[N], const wchar_t* format, ...) {
    std::va_list args;
    va_start(args, format);
    const int n = mds_vswprintf_s(buffer, N, format, args);
    va_end(args);
    return n;
}
template <std::size_t N> errno_t mds_wcscpy_s(wchar_t (&destination)[N], const wchar_t* source) {
    return mds_wcscpy_s(destination, N, source);
}
inline errno_t mds_mbstowcs_s_l(std::size_t* converted, wchar_t* destination, std::size_t size,
                                const char* source, std::size_t count, _locale_t) {
    return mds_mbstowcs_s(converted, destination, size, source, count);
}
inline errno_t mds_wcstombs_s_l(std::size_t* converted, char* destination, std::size_t size,
                                const wchar_t* source, std::size_t count, _locale_t) {
    return mds_wcstombs_s(converted, destination, size, source, count);
}

// std::wcslen のように std:: を付けた呼び出しも差し替え先に届くようにする。
namespace std {
using ::mds_wcscmp;
using ::mds_wcslen;
using ::mds_wcsstr;
} // namespace std

#define wcslen mds_wcslen
#define wcscmp mds_wcscmp
#define wcsstr mds_wcsstr
#define wcscpy_s mds_wcscpy_s
#define wcsncpy_s mds_wcsncpy_s
#define swprintf_s mds_swprintf_s
#define _wtoi mds_wtoi
#define mbstowcs_s mds_mbstowcs_s
#define _mbstowcs_s_l mds_mbstowcs_s_l
#define _wcstombs_s_l mds_wcstombs_s_l
#define _wfopen_s mds_wfopen_s
#define _wsopen_s mds_wsopen_s
#endif

#endif // !_MSC_VER && __cplusplus
