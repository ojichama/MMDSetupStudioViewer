// セルフシャドウ（物どうしの落ち影）の決まり。MMD の「セルフ影操作」と同じ:
//   モード（影なし・モード 1・モード 2）と、影範囲（0〜9999。大きいほど近くだけを細かく）。
// 影の画像の大きさと、世界から影の画像への行列も本家と同じにする（書き出した .fx が MME から
// 受け取る LightWorldViewProjMatrix と同じ値になる）。
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace mdsviewer {

struct SelfShadow {
    int mode = 0;     // 0 影なし、1 モード 1、2 モード 2
    int lastMode = 1; // 切ったときに覚えておくモード（入切のボタンで戻す）
    int range = 8875; // 影範囲（MMD の既定）

    static constexpr int kImageSize = 2048; // 影の画像の一辺（本家の上限）
    static constexpr int kMaxRange = 9999;

    bool On() const { return mode != 0; }
    void Toggle() { SetMode(On() ? 0 : lastMode); }
    void SetMode(int value); // 範囲に収め、入っているモードを覚える
    void SetRange(int value);

    std::string Format() const;
    static SelfShadow Parse(const std::string& text); // 読めない所は既定
};

// 世界の座標から影の画像への行列（行ベクトル × 行列）。light は光の進む向き（MMD の照明の値のまま。
// 長さは 1 でなくてよい）、eye と forward はカメラの位置と前の向き。
void SelfShadowMatrix(const SelfShadow& shadow, const float light[3], const float eye[3], const float forward[3],
                      float out[4][4]);

// カメラの写す範囲。right・up・forward は長さ 1。tanX・tanY は、横・縦の画角の半分の tan。
struct ShadowCamera {
    float eye[3], right[3], up[3], forward[3];
    float tanX, tanY;
};

// ray モード用: 影の画像を、カメラに写っている頂点に合わせる行列（SelfShadowMatrix と同じ向きの決まり。パースなし）。
// MMD の影は場面全体を 1 枚に写すので、顔に寄ると 1 画素が大きく見えて縁が階段になる。ray-mmd の影は自前で
// 近くを細かく写すので、ビューアでも写っている所だけを画像いっぱいに写す。
// vertices は stride バイトごとの頂点で、先頭が位置（float 3 個）。写っている頂点が無ければ、全部に合わせる。
// 奥行きは全部の頂点が 0〜1 に入る（写っていない所からも影が落ちる）。
// 戻り値: 光の向きに 1 進んだときの、奥行きの増え方（影の濃さを決める係数に使う）。作れなければ 0。
float FitShadowMatrix(const float light[3], const std::uint8_t* vertices, std::size_t stride, std::size_t count,
                      const ShadowCamera& camera, float out[4][4]);

} // namespace mdsviewer
