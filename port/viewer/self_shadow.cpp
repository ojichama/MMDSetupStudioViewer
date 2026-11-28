#include "self_shadow.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace mdsviewer {
namespace {

float Dot(const float a[3], const float b[3]) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

void Cross(const float a[3], const float b[3], float out[3]) {
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

bool Normalize(float v[3]) {
    const float size = std::sqrt(Dot(v, v));
    if (!(size > 1.0e-6f))
        return false;
    for (int c = 0; c < 3; ++c)
        v[c] /= size;
    return true;
}

void Multiply(float m[4][4], const float right[4][4]) {
    float out[4][4];
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) {
            out[i][j] = 0.0f;
            for (int k = 0; k < 4; ++k)
                out[i][j] += m[i][k] * right[k][j];
        }
    std::memcpy(m, out, sizeof out);
}

// 光の向きと視線の重なり（slope）から、倍率と奥行きの付け方を決める（本家の RenderShadowMap）。
// 光が横や後ろから来るほど、カメラの近くを大きく写す（パースの付いた影）。真正面・真後ろでは付けない。
struct Shape {
    float scale, positive, negative;
};
Shape ShapeOf(int mode, float slope, float base) {
    const bool one = mode == 1;
    const float edge = 1.0f - std::fabs(slope);
    if (slope < -0.9f || slope > 0.9f)
        return {base, edge, -edge};
    if (slope < -0.8f)
        return {one ? ((slope - 0.1f) * 10.0f + 10.0f) * base + base : (slope * 20.0f + 19.0f) * base,
                one ? 4.0f * slope + 3.7f : 9.0f * slope + 8.2f, -9.0f * slope - 8.2f};
    if (slope > 0.8f)
        return {one ? (10.0f - (slope + 0.1f) * 10.0f) * base + base : (19.0f - slope * 20.0f) * base,
                one ? 3.7f - 4.0f * slope : 8.2f - 9.0f * slope, 9.0f * slope - 8.2f};
    return {one ? base + base : base * 3.0f, one ? 0.5f : 1.0f, -1.0f};
}

} // namespace

void SelfShadow::SetMode(int value) {
    mode = std::clamp(value, 0, 2);
    if (mode != 0)
        lastMode = mode;
}

void SelfShadow::SetRange(int value) { range = std::clamp(value, 0, kMaxRange); }

std::string SelfShadow::Format() const {
    char text[96];
    std::snprintf(text, sizeof text, "mode=%d\nlast=%d\nrange=%d\n", mode, lastMode, range);
    return text;
}

SelfShadow SelfShadow::Parse(const std::string& text) {
    SelfShadow shadow;
    const auto read = [&text](const char* key, int initial) {
        const std::size_t at = text.find(key);
        int value = initial;
        if (at != std::string::npos && (at == 0 || text[at - 1] == '\n'))
            std::sscanf(text.c_str() + at + std::strlen(key), "%d", &value);
        return value;
    };
    shadow.SetMode(read("last=", 1));
    shadow.SetMode(read("mode=", 0));
    shadow.SetRange(read("range=", shadow.range));
    return shadow;
}

void SelfShadowMatrix(const SelfShadow& shadow, const float light[3], const float eye[3], const float forward[3],
                      float out[4][4]) {
    // 光から見た行列: カメラの位置を見る。50 手前から（光の値の長さのまま）、カメラの前を上にして。
    float z[3] = {light[0], light[1], light[2]};
    if (!Normalize(z)) {
        z[0] = z[2] = 0.0f;
        z[1] = -1.0f;
    }
    float x[3];
    Cross(forward, z, x);
    if (!Normalize(x)) { // 光と視線が同じ向き。上の向きが決まらないので、代わりを使う
        const float spare[3] = {0.0f, std::fabs(z[1]) < 0.9f ? 1.0f : 0.0f, std::fabs(z[1]) < 0.9f ? 0.0f : 1.0f};
        Cross(spare, z, x);
        Normalize(x);
    }
    float y[3];
    Cross(z, x, y);
    const float from[3] = {eye[0] - light[0] * 50.0f, eye[1] - light[1] * 50.0f, eye[2] - light[2] * 50.0f};
    for (int r = 0; r < 3; ++r) {
        out[r][0] = x[r];
        out[r][1] = y[r];
        out[r][2] = z[r];
        out[r][3] = 0.0f;
    }
    out[3][0] = -Dot(x, from);
    out[3][1] = -Dot(y, from);
    out[3][2] = -Dot(z, from);
    out[3][3] = 1.0f;

    const float base = (10000.0f - static_cast<float>(shadow.range)) / 100000.0f;
    const Shape shape = ShapeOf(shadow.mode, -Dot(z, forward), base);
    // 大きさを合わせ、奥行きを -1〜1 の範囲に写し（×0.15×2、-1）、パースを付けて 0〜1 へ戻す。
    const float fit[4][4] = {{shape.scale, 0.0f, 0.0f, 0.0f},
                             {0.0f, shape.scale, 0.0f, 0.0f},
                             {0.0f, 0.0f, base * 0.15f * 2.0f, 0.0f},
                             {0.0f, 0.0f, -1.0f, 1.0f}};
    const float slant[4][4] = {{1.0f, 0.0f, 0.0f, 0.0f},
                               {0.0f, 1.0f, 0.0f, shape.positive},
                               {0.0f, 0.0f, 1.0f, 0.0f},
                               {0.0f, shape.negative, 0.0f, 1.0f}};
    const float half[4][4] = {{1.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.5f, 0.0f}, {0.0f, 0.0f, 0.5f, 1.0f}};
    Multiply(out, fit);
    Multiply(out, slant);
    Multiply(out, half);
}

float FitShadowMatrix(const float light[3], const std::uint8_t* vertices, std::size_t stride, std::size_t count,
                      const ShadowCamera& camera, float out[4][4]) {
    if (vertices == nullptr || count == 0 || stride < sizeof(float) * 3)
        return 0.0f;
    // 光から見た向き（SelfShadowMatrix と同じ: 光の進む向きが奥、カメラの前が上）。
    float z[3] = {light[0], light[1], light[2]};
    if (!Normalize(z)) {
        z[0] = z[2] = 0.0f;
        z[1] = -1.0f;
    }
    float x[3];
    Cross(camera.forward, z, x);
    if (!Normalize(x)) {
        const float spare[3] = {0.0f, std::fabs(z[1]) < 0.9f ? 1.0f : 0.0f, std::fabs(z[1]) < 0.9f ? 0.0f : 1.0f};
        Cross(spare, z, x);
        Normalize(x);
    }
    float y[3];
    Cross(z, x, y);

    // 範囲: [0] 写っている頂点、[1] 全部の頂点。それぞれ 横・縦・奥の 最小と最大。
    float low[2][3], high[2][3];
    for (int k = 0; k < 2; ++k)
        for (int c = 0; c < 3; ++c) {
            low[k][c] = 1.0e30f;
            high[k][c] = -1.0e30f;
        }
    bool seen = false;
    for (std::size_t i = 0; i < count; ++i) {
        float p[3];
        std::memcpy(p, vertices + i * stride, sizeof p);
        const float at[3] = {Dot(x, p), Dot(y, p), Dot(z, p)};
        const float v[3] = {p[0] - camera.eye[0], p[1] - camera.eye[1], p[2] - camera.eye[2]};
        const float depth = Dot(v, camera.forward);
        const bool inside = depth > 0.0f && std::fabs(Dot(v, camera.right)) <= depth * camera.tanX &&
                            std::fabs(Dot(v, camera.up)) <= depth * camera.tanY;
        seen = seen || inside;
        for (int k = inside ? 0 : 1; k < 2; ++k)
            for (int c = 0; c < 3; ++c) {
                low[k][c] = std::min(low[k][c], at[c]);
                high[k][c] = std::max(high[k][c], at[c]);
            }
    }
    const int use = seen ? 0 : 1;
    float center[2], scale[2];
    for (int c = 0; c < 2; ++c) {
        // 縁に少し余白を取る（影の縁をぼかす分と、画面の端の三角形の分）。小さすぎる範囲は広げる。
        const float size = std::max(high[use][c] - low[use][c], 0.2f) * 1.04f + 0.1f;
        center[c] = (high[use][c] + low[use][c]) * 0.5f;
        scale[c] = 2.0f / size;
    }
    const float nearZ = low[1][2] - 0.1f, depthSize = std::max(high[1][2] - low[1][2], 0.2f) * 1.02f + 0.2f;
    const float perUnit = 1.0f / depthSize;
    for (int r = 0; r < 3; ++r) {
        out[r][0] = x[r] * scale[0];
        out[r][1] = y[r] * scale[1];
        out[r][2] = z[r] * perUnit;
        out[r][3] = 0.0f;
    }
    out[3][0] = -center[0] * scale[0];
    out[3][1] = -center[1] * scale[1];
    out[3][2] = -nearZ * perUnit;
    out[3][3] = 1.0f;
    return perUnit;
}

} // namespace mdsviewer
