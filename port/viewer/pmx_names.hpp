// PMX のファイルから材質の名前だけを読む。コアは材質名を持たないので、「シェーダー」カードで
// どの材質かを見分けるために使う。
#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace mdsviewer {

// data は PMX のファイルの中身。材質の順の名前（UTF-8）を返す。
// PMX でない・途中で切れている・形が合わないときは空（部分的な名前は返さない）。
std::vector<std::string> ReadPmxMaterialNames(const void* data, std::size_t size);

// 頂点ごとのボーンと重み（ウェイト表示に使う）。1 頂点に 4 つ分の枠があり、使わない枠はボーン -1・重み 0。
// SDEF は BDEF2 と同じ重みとして読む。頂点の並びは、ファイルの並び（ビューアの頂点の並びと同じ）。
struct PmxSkin {
    int vertexCount = 0;      // 読めなければ 0
    std::vector<int> bone;    // vertexCount × 4
    std::vector<float> weight; // vertexCount × 4
};
// data は PMX か PMD のファイルの中身。読めなければ vertexCount が 0。
PmxSkin ReadPmxSkin(const void* data, std::size_t size);
// 頂点ごとの、そのボーンの重み（同じボーンが複数の枠にあれば足す）。
std::vector<float> BoneWeights(const PmxSkin& skin, int bone);
// 重みが 0 より大きい頂点を持つボーンの番号（小さい順）。
std::vector<int> WeightedBones(const PmxSkin& skin);
// 重みの色（0 青・0.25 水色・0.5 緑・0.75 黄・1 赤）。範囲の外は端の色。
void WeightColor(float weight, float rgb[3]);

// PMM（MMD の場面のファイル）に書くための、モデルの中身（名前は UTF-8）。MMD の PMX の読み込みと同じ決まりで作る。
struct PmxForPmm {
    bool ok = false;
    std::string name, nameEn;
    std::vector<std::string> bones;  // ボーンの名前
    std::vector<std::string> morphs; // モーフの名前
    std::vector<int> morphPanel;     // モーフの種類（0 システム・1 眉・2 目・3 口・4 その他）
    std::vector<int> ik;             // IK ボーンの番号（ボーンの順）
    std::vector<int> selectors;      // 外部親の候補: 先頭は -1、続いて「移動」か「IK」のボーンの番号
    int groupCount = 0;              // 表示枠の数（表情の枠があれば 1 足す。1 バイトに切る）
};
// data は PMX のファイルの中身。PMX でない・壊れているときは ok が false。
PmxForPmm ReadPmxForPmm(const void* data, std::size_t size);

} // namespace mdsviewer
