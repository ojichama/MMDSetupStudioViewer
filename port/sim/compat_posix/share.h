// MSVC の <share.h> の代わり。定数は io.h に置いてある。
#pragma once
#if defined(__MINGW32__)
#include_next <share.h>
#else
#include <io.h>
#endif
