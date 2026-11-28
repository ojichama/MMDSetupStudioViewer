// MSVC の <process.h> の代わり（Windows 以外）。_beginthread を std::thread で。
#pragma once
#if defined(__MINGW32__)
#include_next <process.h>
#else
#include <cstdint>
#include <thread>

inline std::uintptr_t _beginthread(void (*entry)(void*), unsigned, void* argument) {
    std::thread(entry, argument).detach();
    return 1;
}
// 本物はここでスレッドを終わらせる。コアは関数の最後でしか呼ばないので何もしない。
inline void _endthread() {}
#endif
