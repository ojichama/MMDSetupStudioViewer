// シェーディングヒント用テクスチャ（左が影、右が光の横長の画像。rgb が明暗、アルファがハイライト）を、
// 点と、そのつなぎ方で作る。
//
// 作った画像（PNG）には、元の点を一緒に入れておく（画像 1 枚を持っていけば、あとで直せる）。
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace mdsviewer {

enum HintJoin { kHintLinear = 0, kHintSmooth = 1, kHintStep = 2 }; // その点から、右の点まで: 直線、なめらか、くっきり
extern const char* const kHintJoins[3];

struct HintStop {
    float at = 0.0f;                      // 0 影の側、1 光の側
    float value[3] = {0.0f, 0.0f, 0.0f};  // 明暗: 色。ハイライト: [0] が強さ（0〜1）
    int join = kHintLinear;
};

struct HintRamp {
    std::vector<HintStop> shade; // 明暗（1 つ以上、at の順）
    std::vector<HintStop> light; // ハイライト（空なら、無し）
    float blur = 0.0f;           // 全体のぼかし（幅に対する割合）
};

constexpr int kHintWidth = 1024, kHintHeight = 8;

HintRamp DefaultHint(); // 黒から白へ、まっすぐ
struct HintPreset {
    const char* name;
    HintRamp ramp;
};
const std::vector<HintPreset>& HintPresets();
// ランプ画像（調整した見た目の「ランプ画像」。色をそのまま材質の色に掛ける）のはじめの形と、ひな形。
// ヒント画像と違い、値 0 は真っ黒になるので、影の側も明るめの色にしてある。ハイライトは無い。
HintRamp DefaultRamp();
const std::vector<HintPreset>& RampPresets();

// その場所の値（ぼかしは入らない）。rgb と、アルファ（1 - ハイライトの強さ）。
std::array<float, 4> EvalHint(const HintRamp& ramp, float at);
// 画像（RGBA、width × height。どの行も同じ）。
std::vector<std::uint8_t> RenderHint(const HintRamp& ramp, int width = kHintWidth, int height = kHintHeight);
// 左右を入れ替える。
HintRamp FlipHint(const HintRamp& ramp);

// 文字にする・文字から読む（読めなければ false で、ramp は変えない）。
std::string HintToText(const HintRamp& ramp);
bool HintFromText(const std::string& text, HintRamp& ramp);

// 画像の 1 行（RGBA、0〜1）から、近い点を作る。
HintRamp HintFromRow(const std::vector<std::array<float, 4>>& row);

// 画像を書く。作ったものではない画像がもうあれば、上書きせずに false。
bool SaveHintPng(const std::string& path, const HintRamp& ramp, std::string& error);
// この画像が、ここで作ったものなら、その点を読む。
bool LoadHintPng(const std::string& path, HintRamp& ramp);
// まだ無い名前（<folder><stem>.png、あれば _2、_3…）。
std::string FreeHintPath(const std::string& folder, const std::string& stem);

} // namespace mdsviewer
