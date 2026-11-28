#include "file_watch.hpp"

#include <SDL3/SDL.h>

#include <string>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace mdsviewer {

namespace {
bool StatRealFile(const std::string& path, FileStamp& stamp) {
    SDL_PathInfo info{};
    if (!SDL_GetPathInfo(path.c_str(), &info) || info.type != SDL_PATHTYPE_FILE)
        return false;
    stamp.modified = static_cast<std::int64_t>(info.modify_time);
    stamp.size = info.size;
    return true;
}
// 読み込み用に、書き込みを許さずに開いてみる。ほかのプログラムが書き込み用に開いていれば、
// Windows は「共有違反」で断る。
bool OpenForWritingElsewhere(const std::string& path) {
#if defined(_WIN32)
    const int length = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, nullptr, 0);
    if (length <= 0)
        return false;
    std::wstring wide(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, wide.data(), length);
    HANDLE file = CreateFileW(wide.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return GetLastError() == ERROR_SHARING_VIOLATION;
    CloseHandle(file);
#else
    (void)path; // POSIX には、ほかのプログラムが開いているかを知る簡単な手段が無い
#endif
    return false;
}
} // namespace

FileWatch::FileWatch(std::string path, int intervalMs, Stat stat, Busy busy)
    : path_(std::move(path)),
      intervalMs_(intervalMs >= 50 && intervalMs <= 10000 ? intervalMs : kDefaultIntervalMs),
      stat_(stat ? std::move(stat) : Stat(StatRealFile)),
      busy_(busy ? std::move(busy) : Busy(OpenForWritingElsewhere)) {}

void FileWatch::Acknowledge() {
    FileStamp stamp{};
    if (stat_(path_, stamp) && stamp.size != 0)
        loaded_ = stamp;
    havePending_ = false;
}

bool FileWatch::Poll(std::uint64_t nowMs) {
    if (nowMs < nextPoll_)
        return false;
    nextPoll_ = nowMs + static_cast<std::uint64_t>(intervalMs_);

    FileStamp stamp{};
    if (!stat_(path_, stamp) || stamp.size == 0) {
        havePending_ = false; // 書き込みの途中。終わるのを待つ
        return false;
    }
    if (stamp == loaded_) {
        havePending_ = false;
        return false;
    }
    // 2 回続けて同じ値になるまで待つ。
    if (!havePending_ || !(pending_ == stamp)) {
        havePending_ = true;
        pending_ = stamp;
        return false;
    }
    if (busy_(path_))
        return false; // まだ書き込み用に開かれている。この版のまま、閉じられるのを待つ
    havePending_ = false;
    loaded_ = stamp; // 読み込みに失敗しても、この版は二度と知らせない
    return true;
}

} // namespace mdsviewer
