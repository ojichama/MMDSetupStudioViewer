// MSVC の <intrin.h> の代わり。コアは中身を使っていない。
#pragma once
#if defined(__MINGW32__)
#include_next <intrin.h>
#endif
