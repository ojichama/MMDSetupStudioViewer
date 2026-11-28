// 項目の値と、クリップボードの文字の行き来。
// 1 つの項目は「0.5」「0.96, 0.8, 0.72」「1」（入）のように、まとめたものは「名前=値」の行で書く。
#pragma once

#include <string>
#include <vector>

namespace mdsviewer {

// 数値 count 個を文字にする。
std::string ValuesToText(const float* values, int count);

// 文字から数値 count 個を読み、low〜high に丸めて入れる。読めなければ false で、values は変えない。
// 全角の数字、かっこ、単位（° や %）、「名前=」の付いたものも読む。3 個のときは #RRGGBB も、1 個のときは 入・切 も読む。
// 数の個数が合わないものは読まない。
bool TextToValues(const std::string& text, float* values, int count, float low, float high);

// 「名前=値」の行のうち、keys にある名前の行だけを残す。
std::string KeepLines(const std::string& text, const std::vector<std::string>& keys);
// 「名前=値」の行に、その名前があるか。
bool HasLine(const std::string& text, const std::string& key);

} // namespace mdsviewer
