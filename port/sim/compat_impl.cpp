// ===========================================================================
// compat/windows.h の関数の実体（mds_sim_compat 用）
// ===========================================================================
// できるだけ C++ 標準だけで書く。OS ごとに分かれるのは文字コード変換（CP932）と
// アトミック操作だけ。この翻訳単位は compat/windows.h を取り込まない
// （Windows では本物の kernel32 の関数を同じ名前で手で宣言するため）。
//
// 注意: Windows 以外の枝（iconv）は、まだどの環境でもコンパイルしていない。
// ===========================================================================
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <filesystem>
#include <string>
#include <system_error>
#include <thread>

#ifdef _WIN32
extern "C" {
__declspec(dllimport) int __stdcall MultiByteToWideChar(unsigned codePage, unsigned long flags,
                                                        const char* src, int srcLen,
                                                        wchar_t* dst, int dstLen);
__declspec(dllimport) int __stdcall WideCharToMultiByte(unsigned codePage, unsigned long flags,
                                                        const wchar_t* src, int srcLen,
                                                        char* dst, int dstLen,
                                                        const char* defaultChar,
                                                        int* usedDefault);
}
#else
#include <iconv.h>
#endif

namespace mdscompat {

using DWORD = std::uint32_t;
using LONG = std::int32_t;
using LONGLONG = std::int64_t;
using UINT = unsigned int;
using BOOL = int;
using HANDLE = void*;

// ---- 環境変数 -------------------------------------------------------------
// Win32 と同じ返り値: 無ければ 0、入れば文字数、入らなければ必要な大きさ（終端込み）。
DWORD GetEnvironmentVariableA(const char* name, char* buffer, DWORD size) {
    const char* v = std::getenv(name);
    if (v == nullptr)
        return 0;
    const std::size_t n = std::strlen(v);
    if (buffer == nullptr || n + 1 > size)
        return static_cast<DWORD>(n + 1);
    std::memcpy(buffer, v, n + 1);
    return static_cast<DWORD>(n);
}

int MultiByteToWideChar(UINT codePage, DWORD flags, const char* src, int srcLen, wchar_t* dst,
                        int dstLen);
int WideCharToMultiByte(UINT codePage, DWORD flags, const wchar_t* src, int srcLen, char* dst,
                        int dstLen, const char* defaultChar, BOOL* usedDefault);

DWORD GetEnvironmentVariableW(const wchar_t* name, wchar_t* buffer, DWORD size) {
#ifdef _WIN32
    const wchar_t* v = _wgetenv(name);
    if (v == nullptr)
        return 0;
    const std::size_t n = std::wcslen(v);
    if (buffer == nullptr || n + 1 > size)
        return static_cast<DWORD>(n + 1);
    std::memcpy(buffer, v, (n + 1) * sizeof(wchar_t));
    return static_cast<DWORD>(n);
#else
    // 環境変数は UTF-8 として扱う。
    char narrowName[512];
    if (WideCharToMultiByte(65001, 0, name, -1, narrowName, sizeof narrowName, nullptr,
                            nullptr) == 0)
        return 0;
    const char* v = std::getenv(narrowName);
    if (v == nullptr)
        return 0;
    const int need = MultiByteToWideChar(65001, 0, v, -1, nullptr, 0);
    if (need <= 0)
        return 0;
    if (buffer == nullptr || static_cast<DWORD>(need) > size)
        return static_cast<DWORD>(need);
    MultiByteToWideChar(65001, 0, v, -1, buffer, need);
    return static_cast<DWORD>(need - 1);
#endif
}

// ---- 文字コード変換 -------------------------------------------------------
// モデル内の名前は Shift_JIS（CP932）。CP_ACP(0) も 932 として扱う（MMD の前提）。
#ifdef _WIN32
int MultiByteToWideChar(UINT codePage, DWORD flags, const char* src, int srcLen, wchar_t* dst,
                        int dstLen) {
    return ::MultiByteToWideChar(codePage == 0 ? 932 : codePage, flags, src, srcLen, dst, dstLen);
}
int WideCharToMultiByte(UINT codePage, DWORD flags, const wchar_t* src, int srcLen, char* dst,
                        int dstLen, const char* defaultChar, BOOL* usedDefault) {
    return ::WideCharToMultiByte(codePage == 0 ? 932 : codePage, flags, src, srcLen, dst, dstLen,
                                 defaultChar, usedDefault);
}
#else
namespace {
const char* CodePageName(UINT cp) {
    return cp == 65001 ? "UTF-8" : "CP932";
}
// wchar_t は -fshort-wchar で 2 バイト（UTF-16）。付けていなければ 4 バイト（UTF-32）。
const char* WideName() {
    const std::uint16_t probe = 1;
    const bool little = *reinterpret_cast<const std::uint8_t*>(&probe) != 0;
    if (sizeof(wchar_t) == 2)
        return little ? "UTF-16LE" : "UTF-16BE";
    return little ? "UTF-32LE" : "UTF-32BE";
}
// 変換して std::string（バイト列）で返す。失敗したら ok = false。
std::string Convert(const char* to, const char* from, const char* data, std::size_t bytes,
                    bool& ok) {
    std::string out;
    ok = false;
    iconv_t cd = iconv_open(to, from);
    if (cd == reinterpret_cast<iconv_t>(-1))
        return out;
    out.resize(bytes * 4 + 16);
    char* in = const_cast<char*>(data);
    std::size_t inLeft = bytes;
    char* dst = out.data();
    std::size_t outLeft = out.size();
    ok = iconv(cd, &in, &inLeft, &dst, &outLeft) != static_cast<std::size_t>(-1);
    iconv_close(cd);
    out.resize(out.size() - outLeft);
    return out;
}
} // namespace
int MultiByteToWideChar(UINT codePage, DWORD, const char* src, int srcLen, wchar_t* dst,
                        int dstLen) {
    const std::size_t bytes = srcLen < 0 ? std::strlen(src) + 1 : static_cast<std::size_t>(srcLen);
    bool ok = false;
    const std::string wide = Convert(WideName(), CodePageName(codePage), src, bytes, ok);
    if (!ok)
        return 0;
    const int count = static_cast<int>(wide.size() / sizeof(wchar_t));
    if (dst == nullptr || dstLen == 0)
        return count;
    if (count > dstLen)
        return 0;
    std::memcpy(dst, wide.data(), wide.size());
    return count;
}
int WideCharToMultiByte(UINT codePage, DWORD, const wchar_t* src, int srcLen, char* dst,
                        int dstLen, const char*, BOOL* usedDefault) {
    const std::size_t chars = srcLen < 0 ? std::wcslen(src) + 1 : static_cast<std::size_t>(srcLen);
    bool ok = false;
    const std::string narrow =
        Convert(CodePageName(codePage), WideName(), reinterpret_cast<const char*>(src),
                chars * sizeof(wchar_t), ok);
    if (usedDefault != nullptr)
        *usedDefault = ok ? 0 : 1;
    if (!ok)
        return 0;
    const int count = static_cast<int>(narrow.size());
    if (dst == nullptr || dstLen == 0)
        return count;
    if (count > dstLen)
        return 0;
    std::memcpy(dst, narrow.data(), narrow.size());
    return count;
}
#endif

// ---- 時計 -----------------------------------------------------------------
namespace {
const auto kStart = std::chrono::steady_clock::now();
}
DWORD TickMilliseconds() {
    return static_cast<DWORD>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                  std::chrono::steady_clock::now() - kStart)
                                  .count());
}
LONGLONG PerformanceCounter() {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
               std::chrono::steady_clock::now() - kStart)
        .count();
}
LONGLONG PerformanceFrequency() { return 1000000000LL; }
void SleepMilliseconds(DWORD ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }

// ---- ファイル（診断用の書き出しが使う）-----------------------------------
// HANDLE の中身は FILE*。
HANDLE CreateFileA(const char* path, DWORD access, DWORD, DWORD creation) {
    const bool write = (access & 0x40000000u) != 0;
    const char* mode = !write ? "rb" : (creation == 2 /*CREATE_ALWAYS*/ ? "wb" : "r+b");
    std::FILE* f = std::fopen(path, mode);
    return f != nullptr ? static_cast<HANDLE>(f) : reinterpret_cast<HANDLE>(std::intptr_t(-1));
}
namespace {
std::FILE* AsFile(HANDLE h) {
    return (h == nullptr || h == reinterpret_cast<HANDLE>(std::intptr_t(-1)))
               ? nullptr
               : static_cast<std::FILE*>(h);
}
} // namespace
BOOL WriteFile(HANDLE file, const void* data, DWORD size, DWORD* written) {
    std::FILE* f = AsFile(file);
    const std::size_t n = f ? std::fwrite(data, 1, size, f) : 0;
    if (written)
        *written = static_cast<DWORD>(n);
    return n == size;
}
BOOL ReadFile(HANDLE file, void* data, DWORD size, DWORD* read) {
    std::FILE* f = AsFile(file);
    const std::size_t n = f ? std::fread(data, 1, size, f) : 0;
    if (read)
        *read = static_cast<DWORD>(n);
    return f != nullptr;
}
DWORD SetFilePointer(HANDLE file, LONG distance, LONG*, DWORD method) {
    std::FILE* f = AsFile(file);
    if (f == nullptr || std::fseek(f, distance, method == 0 ? SEEK_SET : method == 1 ? SEEK_CUR : SEEK_END) != 0)
        return static_cast<DWORD>(-1);
    return static_cast<DWORD>(std::ftell(f));
}
BOOL CloseHandle(HANDLE handle) {
    std::FILE* f = AsFile(handle);
    return f != nullptr && std::fclose(f) == 0;
}
BOOL DeleteFileA(const char* path) { return std::remove(path) == 0; }
DWORD GetFileAttributesA(const char* path) {
    std::error_code ec;
    const auto status = std::filesystem::status(path, ec);
    if (ec || !std::filesystem::exists(status))
        return static_cast<DWORD>(-1);
    return std::filesystem::is_directory(status) ? 0x10u : 0x80u;
}
BOOL CreateDirectoryA(const char* path) {
    std::error_code ec;
    return std::filesystem::create_directory(path, ec) ? 1 : 0;
}
BOOL SetCurrentDirectoryW(const wchar_t* path) {
    std::error_code ec;
#ifdef _MSC_VER
    std::filesystem::current_path(std::filesystem::path(path), ec);
#else
    std::filesystem::current_path(std::filesystem::path(mds_utf8_path(path)), ec);
#endif
    return ec ? 0 : 1;
}
DWORD GetModuleFileNameW(wchar_t* buffer, DWORD size) {
    if (buffer != nullptr && size > 0)
        buffer[0] = L'\0';
    return 0;
}

// ---- メッセージ（画面が無いので標準エラーへ）-----------------------------
int MessageBoxW(const wchar_t* text, const wchar_t* caption, UINT) {
#ifdef _MSC_VER
    std::fwprintf(stderr, L"[message] %ls: %ls\n", caption ? caption : L"", text ? text : L"");
#else
    // OS のワイド文字の出力は 4 バイト前提なので、UTF-8 に直して出す。
    std::fprintf(stderr, "[message] %s: %s\n", mds_utf8_path(caption).c_str(),
                 mds_utf8_path(text).c_str());
#endif
    return 1; // IDOK
}
int MessageBoxA(const char* text, const char* caption, UINT) {
    std::fprintf(stderr, "[message] %s: %s\n", caption ? caption : "", text ? text : "");
    return 1;
}

// ---- アトミック操作 -------------------------------------------------------
namespace {
std::atomic<LONG>& Atomic(volatile LONG* p) {
    static_assert(sizeof(std::atomic<LONG>) == sizeof(LONG), "atomic<int32> must be plain");
    return *reinterpret_cast<std::atomic<LONG>*>(const_cast<LONG*>(p));
}
} // namespace
LONG InterlockedCompareExchange(volatile LONG* target, LONG exchange, LONG comparand) {
    Atomic(target).compare_exchange_strong(comparand, exchange);
    return comparand; // 失敗時は現在値、成功時は元の値（= comparand）
}
LONG InterlockedExchange(volatile LONG* target, LONG value) {
    return Atomic(target).exchange(value);
}
LONG InterlockedIncrement(volatile LONG* target) { return Atomic(target).fetch_add(1) + 1; }
LONG InterlockedDecrement(volatile LONG* target) { return Atomic(target).fetch_sub(1) - 1; }

} // namespace mdscompat
