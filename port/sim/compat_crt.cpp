// ===========================================================================
// MSVC の CRT にしか無い関数の実体（MSVC 以外のコンパイラ用）
// ===========================================================================
// 宣言は compat/mds_prelude.hpp。ワイド文字は 2 バイト（UTF-16）として扱う。
// MSVC ではこのファイルは空になる。
// ===========================================================================
#if !defined(_MSC_VER)
#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#if !defined(_WIN32)
#include <fcntl.h>
#include <unistd.h>
#endif

namespace mdscompat {
int MultiByteToWideChar(unsigned codePage, std::uint32_t flags, const char* src, int srcLen,
                        wchar_t* dst, int dstLen);
int WideCharToMultiByte(unsigned codePage, std::uint32_t flags, const wchar_t* src, int srcLen,
                        char* dst, int dstLen, const char* defaultChar, int* usedDefault);
} // namespace mdscompat

namespace {
constexpr errno_t kTruncated = 80; // MSVC の STRUNCATE
}

// ---- 1 バイト文字 -----------------------------------------------------------
#if !defined(__MINGW32__)
int mds_vsprintf_s(char* buffer, std::size_t size, const char* format, std::va_list args) {
    if (buffer == nullptr || size == 0)
        return -1;
    const int n = std::vsnprintf(buffer, size, format, args);
    if (n < 0 || static_cast<std::size_t>(n) >= size) {
        buffer[0] = 0; // MSVC は入らないとき空にして失敗を返す
        return -1;
    }
    return n;
}
errno_t strcpy_s(char* destination, std::size_t size, const char* source) {
    if (destination == nullptr || size == 0)
        return EINVAL;
    if (source == nullptr) {
        destination[0] = 0;
        return EINVAL;
    }
    const std::size_t n = std::strlen(source);
    if (n + 1 > size) {
        destination[0] = 0;
        return ERANGE;
    }
    std::memcpy(destination, source, n + 1);
    return 0;
}
errno_t strncpy_s(char* destination, std::size_t size, const char* source, std::size_t count) {
    if (destination == nullptr || size == 0)
        return EINVAL;
    if (source == nullptr) {
        destination[0] = 0;
        return EINVAL;
    }
    std::size_t n = 0;
    while (source[n] != 0 && (count == _TRUNCATE || n < count))
        ++n;
    errno_t result = 0;
    if (n + 1 > size) {
        if (count != _TRUNCATE) {
            destination[0] = 0;
            return ERANGE;
        }
        n = size - 1; // _TRUNCATE: 入るところまで
        result = kTruncated;
    }
    std::memcpy(destination, source, n);
    destination[n] = 0;
    return result;
}
errno_t fopen_s(std::FILE** stream, const char* path, const char* mode) {
    if (stream == nullptr)
        return EINVAL;
    *stream = std::fopen(path, mode);
    return *stream != nullptr ? 0 : (errno != 0 ? errno : EINVAL);
}
#endif // !__MINGW32__

// ---- ワイド文字 -------------------------------------------------------------
#if !defined(__MINGW32__) || defined(MDS_OWN_WIDE_CRT)
std::size_t mds_wcslen(const wchar_t* text) {
    std::size_t n = 0;
    while (text[n] != 0)
        ++n;
    return n;
}
int mds_wcscmp(const wchar_t* a, const wchar_t* b) {
    for (;; ++a, ++b) {
        const unsigned x = static_cast<std::uint16_t>(*a), y = static_cast<std::uint16_t>(*b);
        if (x != y)
            return x < y ? -1 : 1;
        if (x == 0)
            return 0;
    }
}
const wchar_t* mds_wcsstr(const wchar_t* text, const wchar_t* find) {
    if (*find == 0)
        return text;
    for (; *text != 0; ++text) {
        std::size_t i = 0;
        while (find[i] != 0 && text[i] == find[i])
            ++i;
        if (find[i] == 0)
            return text;
    }
    return nullptr;
}
errno_t mds_wcsncpy_s(wchar_t* destination, std::size_t size, const wchar_t* source,
                      std::size_t count) {
    if (destination == nullptr || size == 0)
        return EINVAL;
    if (source == nullptr) {
        destination[0] = 0;
        return EINVAL;
    }
    std::size_t n = 0;
    while (source[n] != 0 && (count == _TRUNCATE || n < count))
        ++n;
    errno_t result = 0;
    if (n + 1 > size) {
        if (count != _TRUNCATE) {
            destination[0] = 0;
            return ERANGE;
        }
        n = size - 1;
        result = kTruncated;
    }
    std::memmove(destination, source, n * sizeof(wchar_t));
    destination[n] = 0;
    return result;
}
errno_t mds_wcscpy_s(wchar_t* destination, std::size_t size, const wchar_t* source) {
    if (destination == nullptr || size == 0)
        return EINVAL;
    if (source == nullptr || mds_wcslen(source) + 1 > size) {
        destination[0] = 0;
        return source == nullptr ? EINVAL : ERANGE;
    }
    std::memmove(destination, source, (mds_wcslen(source) + 1) * sizeof(wchar_t));
    return 0;
}
int mds_wtoi(const wchar_t* text) {
    while (*text == L' ' || *text == L'\t')
        ++text;
    bool negative = false;
    if (*text == L'-' || *text == L'+')
        negative = *text++ == L'-';
    long long value = 0;
    while (*text >= L'0' && *text <= L'9' && value < 0x100000000LL)
        value = value * 10 + (*text++ - L'0');
    return static_cast<int>(negative ? -value : value);
}

// 書式つき出力。数値は 1 バイトの snprintf に任せ、文字列だけ自分で入れる。
int mds_vswprintf_s(wchar_t* buffer, std::size_t size, const wchar_t* format,
                    std::va_list args) {
    if (buffer == nullptr || size == 0)
        return -1;
    std::vector<wchar_t> out;
    const auto pad = [&out](std::size_t length, int width, bool left, std::size_t at) {
        if (width > 0 && length < static_cast<std::size_t>(width))
            out.insert(left ? out.end() : out.begin() + at, width - length, L' ');
    };
    for (const wchar_t* p = format; *p != 0; ++p) {
        if (*p != L'%') {
            out.push_back(*p);
            continue;
        }
        if (p[1] == L'%') {
            out.push_back(L'%');
            ++p;
            continue;
        }
        // %[フラグ][幅][.精度][長さ]型 を切り出す
        std::string spec = "%";
        bool left = false;
        for (++p; *p == L'-' || *p == L'+' || *p == L' ' || *p == L'#' || *p == L'0'; ++p) {
            left = left || *p == L'-';
            spec += static_cast<char>(*p);
        }
        int width = -1, precision = -1;
        if (*p == L'*') {
            width = va_arg(args, int);
            spec += std::to_string(width);
            ++p;
        } else if (*p >= L'0' && *p <= L'9') {
            width = 0;
            for (; *p >= L'0' && *p <= L'9'; ++p) {
                width = width * 10 + (*p - L'0');
                spec += static_cast<char>(*p);
            }
        }
        if (*p == L'.') {
            precision = 0;
            spec += '.';
            ++p;
            if (*p == L'*') {
                precision = va_arg(args, int);
                spec += std::to_string(precision);
                ++p;
            } else
                for (; *p >= L'0' && *p <= L'9'; ++p) {
                    precision = precision * 10 + (*p - L'0');
                    spec += static_cast<char>(*p);
                }
        }
        int longs = 0; // l の数（I64 は 2 として扱う）
        bool half = false, sizeType = false;
        for (;; ++p) {
            if (*p == L'l')
                ++longs;
            else if (*p == L'h')
                half = true;
            else if (*p == L'z' || *p == L'j' || *p == L't')
                sizeType = true;
            else if (p[0] == L'I' && p[1] == L'6' && p[2] == L'4') {
                longs = 2;
                p += 2;
            } else
                break;
        }
        const wchar_t type = *p;
        if (type == 0)
            break;
        const std::size_t at = out.size();
        if (type == L's' || type == L'S') {
            // ワイド版の書式では、%s がワイド、%S と %hs が 1 バイト
            const bool wide = type == L's' ? !half : (longs > 0);
            std::size_t length = 0;
            if (wide) {
                const wchar_t* s = va_arg(args, const wchar_t*);
                if (s == nullptr)
                    s = L"(null)";
                while (s[length] != 0 && (precision < 0 || length < std::size_t(precision)))
                    ++length;
                out.insert(out.end(), s, s + length);
            } else {
                const char* s = va_arg(args, const char*);
                if (s == nullptr)
                    s = "(null)";
                while (s[length] != 0 && (precision < 0 || length < std::size_t(precision)))
                    ++length;
                for (std::size_t i = 0; i < length; ++i)
                    out.push_back(static_cast<unsigned char>(s[i]));
            }
            pad(length, width, left, at);
        } else if (type == L'c' || type == L'C') {
            out.push_back(static_cast<wchar_t>(va_arg(args, int)));
            pad(1, width, left, at);
        } else {
            char text[128];
            int n = 0;
            const char t = static_cast<char>(type);
            if (std::strchr("diouxX", t) != nullptr) {
                if (longs >= 2 || sizeType) { // 64 ビット
                    spec += "ll";
                    spec += t;
                    n = std::snprintf(text, sizeof text, spec.c_str(), va_arg(args, long long));
                } else { // %ld も Windows と同じ 32 ビット
                    spec += t;
                    n = std::snprintf(text, sizeof text, spec.c_str(), va_arg(args, int));
                }
            } else if (std::strchr("eEfFgGaA", t) != nullptr) {
                spec += t;
                n = std::snprintf(text, sizeof text, spec.c_str(), va_arg(args, double));
            } else if (t == 'p') {
                spec += t;
                n = std::snprintf(text, sizeof text, spec.c_str(), va_arg(args, void*));
            } else {
                buffer[0] = 0; // 知らない書式
                return -1;
            }
            for (int i = 0; i < n && i < static_cast<int>(sizeof text) - 1; ++i)
                out.push_back(static_cast<unsigned char>(text[i]));
        }
    }
    if (out.size() + 1 > size) {
        buffer[0] = 0; // MSVC は入らないとき空にして失敗を返す
        return -1;
    }
    std::copy(out.begin(), out.end(), buffer);
    buffer[out.size()] = 0;
    return static_cast<int>(out.size());
}
int mds_swprintf_s(wchar_t* buffer, std::size_t size, const wchar_t* format, ...) {
    std::va_list args;
    va_start(args, format);
    const int n = mds_vswprintf_s(buffer, size, format, args);
    va_end(args);
    return n;
}

// ---- CP932 ⇔ UTF-16 --------------------------------------------------------
errno_t mds_mbstowcs_s(std::size_t* converted, wchar_t* destination, std::size_t size,
                       const char* source, std::size_t count) {
    if (converted != nullptr)
        *converted = 0;
    if (destination == nullptr || size == 0 || source == nullptr)
        return EINVAL;
    std::size_t bytes = std::strlen(source);
    if (count != _TRUNCATE)
        bytes = std::min(bytes, count);
    std::vector<wchar_t> wide(bytes + 1);
    const int n = bytes == 0 ? 0
                             : mdscompat::MultiByteToWideChar(932, 0, source,
                                                              static_cast<int>(bytes),
                                                              wide.data(),
                                                              static_cast<int>(wide.size()));
    if (bytes != 0 && n <= 0) {
        destination[0] = 0;
        return EILSEQ;
    }
    std::size_t length = static_cast<std::size_t>(n);
    errno_t result = 0;
    if (length + 1 > size) {
        if (count != _TRUNCATE) {
            destination[0] = 0;
            return ERANGE;
        }
        length = size - 1;
        result = kTruncated;
    }
    std::memcpy(destination, wide.data(), length * sizeof(wchar_t));
    destination[length] = 0;
    if (converted != nullptr)
        *converted = length + 1;
    return result;
}
errno_t mds_wcstombs_s(std::size_t* converted, char* destination, std::size_t size,
                       const wchar_t* source, std::size_t count) {
    if (converted != nullptr)
        *converted = 0;
    if (destination == nullptr || size == 0 || source == nullptr)
        return EINVAL;
    const std::size_t chars = mds_wcslen(source);
    std::vector<char> narrow(chars * 3 + 1);
    const int n = chars == 0 ? 0
                             : mdscompat::WideCharToMultiByte(932, 0, source,
                                                              static_cast<int>(chars),
                                                              narrow.data(),
                                                              static_cast<int>(narrow.size()),
                                                              nullptr, nullptr);
    if (chars != 0 && n <= 0) {
        destination[0] = 0;
        return EILSEQ;
    }
    std::size_t length = static_cast<std::size_t>(n);
    if (count != _TRUNCATE)
        length = std::min(length, count);
    errno_t result = 0;
    if (length + 1 > size) {
        if (count != _TRUNCATE) {
            destination[0] = 0;
            return ERANGE;
        }
        length = size - 1;
        result = kTruncated;
    }
    std::memcpy(destination, narrow.data(), length);
    destination[length] = 0;
    if (converted != nullptr)
        *converted = length + 1;
    return result;
}

// ---- ファイル ---------------------------------------------------------------
std::string mds_utf8_path(const wchar_t* path) {
    std::string out;
    if (path == nullptr)
        return out;
    const std::size_t chars = mds_wcslen(path);
    if (chars == 0)
        return out;
    out.resize(chars * 3);
    const int n = mdscompat::WideCharToMultiByte(65001, 0, path, static_cast<int>(chars),
                                                 out.data(), static_cast<int>(out.size()),
                                                 nullptr, nullptr);
    out.resize(n > 0 ? static_cast<std::size_t>(n) : 0);
#if !defined(_WIN32)
    std::replace(out.begin(), out.end(), char(0x5C), '/'); // \ を / に
#endif
    return out;
}
errno_t mds_wfopen_s(std::FILE** stream, const wchar_t* path, const wchar_t* mode) {
    if (stream == nullptr || path == nullptr || mode == nullptr)
        return EINVAL;
    std::string narrowMode;
    for (; *mode != 0; ++mode)
        narrowMode += static_cast<char>(*mode);
    *stream = std::fopen(mds_utf8_path(path).c_str(), narrowMode.c_str());
    return *stream != nullptr ? 0 : (errno != 0 ? errno : EINVAL);
}
#if defined(_WIN32)
extern "C" int _open(const char* path, int flags, ...);
#endif
errno_t mds_wsopen_s(int* handle, const wchar_t* path, int flags, int, int) {
    if (handle == nullptr || path == nullptr)
        return EINVAL;
    // 読み込みのほか、モーションの保存（vmd_save.cpp）が「作って書く」で開く。
    // MSVC の値: _O_WRONLY 0x0001、_O_CREAT 0x0100、_O_TRUNC 0x0200。
#if defined(_WIN32)
    *handle = _open(mds_utf8_path(path).c_str(), flags, 0x0180); // 検証用。ASCII のパスのみ
#else
    int native = (flags & 0x0001) ? O_WRONLY : O_RDONLY;
    if (flags & 0x0100)
        native |= O_CREAT;
    if (flags & 0x0200)
        native |= O_TRUNC;
    *handle = ::open(mds_utf8_path(path).c_str(), native, 0644);
#endif
    return *handle >= 0 ? 0 : (errno != 0 ? errno : EINVAL);
}
#endif // ワイド文字

#endif // !_MSC_VER
