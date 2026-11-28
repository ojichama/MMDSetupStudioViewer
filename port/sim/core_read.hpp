// コアのファイル読み込み（PMX・PMD・VMD）を速くするための、_read の代わり。
//
// コアは本家と同じく、値を 1 つずつ _read で読む（4 バイトずつなど）。_read は 1 回ごとに
// OS を呼ぶので、キーの多いモーション（人型のモーションを変換した VMD など）では数百万回になり、
// 読み込みの間（数秒）画面が止まる。ここでは、最初に読んだときにファイルの残りをまとめて
// メモリへ読み、そこから渡す。返す値と中身は _read と同じ。
//
// コアのソースは変えない。ビルドで読み込みのファイルにだけ core_read_redirect.hpp を
// 先に読ませ（/FI）、_read・_close・_tell をこちらへ差し替える。
#pragma once
#include <vector>

namespace mdscoreio {
// ファイルの先頭からまとめて読んだ中身を、コアへ渡す前に直す関数（nullptr で何もしない）。
// コアが読む中身そのものが替わる（_tell の位置も直したあとの中身で数える）。
// SimSession が PMX の読み込みの間だけ置く（表示枠の補い。pmx_check.hpp）。
using Fixup = void (*)(std::vector<char>& data);
void SetFixup(Fixup fixup);

// _read と同じ: 読んだバイト数、終わりなら 0、失敗なら -1。
int Read(int handle, void* buffer, unsigned int bytes);
// _close と同じ。まとめて読んだ中身も捨てる。
int Close(int handle);
// _tell と同じ（まとめて読んでいても、コアから見た位置を返す）。
long Tell(int handle);
} // namespace mdscoreio
