// コアの読み込みのファイル（pmx_load・pmd_load・vmd_load）にだけ、ビルドで先に読ませる（/FI）。
// _read・_close・_tell を、まとめて読む版（core_read.hpp）へ差し替える。コアのソースは変えない。
#pragma once
#include <io.h> // 本物の宣言を先に読んでおく（あとの #include <io.h> は何もしない）

#include "core_read.hpp"

#define _read(handle, buffer, bytes) ::mdscoreio::Read((handle), (buffer), (bytes))
#define _close(handle) ::mdscoreio::Close(handle)
#define _tell(handle) ::mdscoreio::Tell(handle)
