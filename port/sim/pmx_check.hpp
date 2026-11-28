// ===========================================================================
// PMX ファイルが最後まで書かれているかを、読み込む前に確かめる
// ===========================================================================
// コアの PMX 読み込み（src/model/pmx_load.cpp）は、途中で切れたファイルを渡すと
// 範囲外を読んで落ちる（本家の動きをそのまま移したもの）。Blender が書き出している
// 最中のファイルを踏むと起きるので、コアに渡す前にここで構造をたどる。
//
// 確かめるのは「全部の区画（頂点・面・テクスチャ・材質・ボーン・モーフ・表示枠・
// 剛体・ジョイント）を、ファイルの長さを越えずに最後まで読めるか」だけ。
// 中身の正しさ（番号の範囲など）は見ない。
// ===========================================================================
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace mdssim {

enum class PmxCheck {
    Complete,  // PMX で、最後までたどれた
    Truncated, // PMX だが、途中で切れている（または数が異常）
    NotPmx,    // 先頭が "PMX " でない（PMD など。この検査の対象外）
};

PmxCheck CheckPmx(const std::uint8_t* data, std::size_t size);
// ファイルを読んで調べる。開けなければ Truncated。path は UTF-8。
PmxCheck CheckPmxFile(const std::string& path);

// 表示枠が 2 つ（Root と 表情）に満たない PMX に、中身の無い特殊枠を足して 2 つにする。
// コアの PMX 読み込みは、表示枠の名前の表に「Root と 表情 が必ずある」として 2 つ目（表情の
// 枠があれば 3 つ目）まで書く（pmx_load.cpp）。0 個・1 個の PMX では、確保した表の外に書いて
// ヒープを壊す（閉じるときに 0xC0000374 で落ちる）。PMX Editor の書くモデルには 2 つとも必ず
// あるので、ふつうのモデルでは何もしない。足すのは今ある枠のうしろ（1 つ目の枠はそのまま）。
// 直したら true。PMX でない・最後までたどれない・もう 2 つ以上あるときは false で、中身はそのまま。
bool PadPmxDisplayFrames(std::vector<char>& data);

} // namespace mdssim
