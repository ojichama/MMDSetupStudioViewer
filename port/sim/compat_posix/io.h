// MSVC の <io.h> の代わり（Windows 以外）。書き込みはモーションの保存（vmd_save.cpp）だけが使う。
#pragma once
#if defined(__MINGW32__)
#include_next <io.h>
#else
#include <fcntl.h>
#include <unistd.h>

#define _O_RDONLY 0x0000
#define _O_BINARY 0x8000
#define _SH_DENYNO 0x40
#define _S_IREAD 0x0100
#define _S_IWRITE 0x0080

inline int _read(int handle, void* buffer, unsigned int bytes) {
    return static_cast<int>(::read(handle, buffer, bytes));
}
inline int _write(int handle, const void* buffer, unsigned int bytes) {
    return static_cast<int>(::write(handle, buffer, bytes));
}
inline int _close(int handle) { return ::close(handle); }
inline long _tell(int handle) { return static_cast<long>(::lseek(handle, 0, SEEK_CUR)); }
inline long _lseek(int handle, long offset, int origin) {
    return static_cast<long>(::lseek(handle, offset, origin));
}
#endif
