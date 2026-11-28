// core_read.hpp の説明を見ること。このファイルには core_read_redirect.hpp を読ませない
// （ここでは本物の _read などを呼ぶ）。
#include "core_read.hpp"

#include <io.h> // Windows 以外は sim/compat_posix/io.h（_read・_close・_tell）

#if !defined(_WIN32)
#include <sys/stat.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace mdscoreio {
namespace {
struct Cached {
    std::vector<char> data; // 最初に読んだ位置から、ファイルの終わりまで
    std::size_t at = 0;     // data の中の、次に渡す位置
    long long start = 0;    // data の先頭の、ファイルの中の位置
};
std::mutex g_lock;
std::unordered_map<int, Cached> g_files;
Fixup g_fixup = nullptr;

// ファイルの位置と長さ（Windows は 64 ビットの版、ほかは lseek と fstat）。
#if defined(_WIN32)
long long TellAt(int handle) { return _telli64(handle); }
long long LengthOf(int handle) { return _filelengthi64(handle); }
void SeekTo(int handle, long long at) { _lseeki64(handle, at, SEEK_SET); }
#else
long long TellAt(int handle) { return static_cast<long long>(::lseek(handle, 0, SEEK_CUR)); }
long long LengthOf(int handle) {
    struct stat info;
    return ::fstat(handle, &info) == 0 ? static_cast<long long>(info.st_size) : -1;
}
void SeekTo(int handle, long long at) { ::lseek(handle, static_cast<off_t>(at), SEEK_SET); }
#endif

// これより大きいファイルは、まとめて読まずにそのまま _read を使う（メモリを使いすぎない）。
constexpr long long kMaxCached = 1024LL * 1024 * 1024;

// handle の、いまの位置から終わりまでを読む。読めなければ false（そのときは位置を戻す）。
bool Fill(int handle, Cached& out) {
    const long long start = TellAt(handle);
    const long long size = LengthOf(handle);
    if (start < 0 || size < 0 || size - start > kMaxCached)
        return false;
    out.start = start;
    out.at = 0;
    out.data.resize(static_cast<std::size_t>(size - start));
    std::size_t done = 0;
    while (done < out.data.size()) {
        const std::size_t want = std::min<std::size_t>(out.data.size() - done, 64u * 1024 * 1024);
        const int got = _read(handle, out.data.data() + done, static_cast<unsigned int>(want));
        if (got < 0) {
            SeekTo(handle, start);
            return false;
        }
        if (got == 0)
            break; // 測った大きさより短かった（読んでいる間に縮んだ）
        done += static_cast<std::size_t>(got);
    }
    out.data.resize(done);
    if (start == 0 && g_fixup != nullptr)
        g_fixup(out.data);
    return true;
}
} // namespace

void SetFixup(Fixup fixup) {
    std::lock_guard<std::mutex> guard(g_lock);
    g_fixup = fixup;
}

int Read(int handle, void* buffer, unsigned int bytes) {
    if (handle < 0)
        return _read(handle, buffer, bytes); // 失敗のしかた（-1・errno）も本物に任せる
    std::lock_guard<std::mutex> guard(g_lock);
    auto found = g_files.find(handle);
    if (found == g_files.end()) {
        Cached cached;
        if (!Fill(handle, cached))
            return _read(handle, buffer, bytes);
        found = g_files.emplace(handle, std::move(cached)).first;
    }
    Cached& file = found->second;
    const std::size_t left = file.data.size() - file.at;
    const std::size_t n = std::min<std::size_t>(left, bytes);
    if (n > 0)
        std::memcpy(buffer, file.data.data() + file.at, n);
    file.at += n;
    return static_cast<int>(n);
}

int Close(int handle) {
    {
        std::lock_guard<std::mutex> guard(g_lock);
        g_files.erase(handle);
    }
    return _close(handle);
}

long Tell(int handle) {
    {
        std::lock_guard<std::mutex> guard(g_lock);
        const auto found = g_files.find(handle);
        if (found != g_files.end())
            return static_cast<long>(found->second.start + static_cast<long long>(found->second.at));
    }
    return _tell(handle);
}
} // namespace mdscoreio
