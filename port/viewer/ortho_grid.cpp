#include "ortho_grid.hpp"

#include <algorithm>
#include <cmath>

namespace mdsviewer {

namespace {
// 添字はビュー番号 - 1（上・左・後）。Win32 版の表と同じ。
const float kRight[3][3] = {{1, 0, 0}, {0, 0, 1}, {-1, 0, 0}};
const float kUp[3][3] = {{0, 0, 1}, {0, 1, 0}, {0, 1, 0}};
const float kToward[3][3] = {{0, 1, 0}, {1, 0, 0}, {0, 0, 1}};

float Dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

// 0xAARRGGBB → 頂点の 4 バイト（青・緑・赤・アルファ）。
void Pack(std::uint32_t argb, std::uint8_t out[4]) {
    out[0] = static_cast<std::uint8_t>(argb & 0xFF);
    out[1] = static_cast<std::uint8_t>((argb >> 8) & 0xFF);
    out[2] = static_cast<std::uint8_t>((argb >> 16) & 0xFF);
    out[3] = static_cast<std::uint8_t>((argb >> 24) & 0xFF);
}
} // namespace

void OrthoGridAxes(int view, const float** right, const float** up, const float** toward) {
    const int index = std::clamp(view, 1, 3) - 1;
    *right = kRight[index];
    *up = kUp[index];
    *toward = kToward[index];
}

float OrthoGridSpacing(float halfWidth) {
    float spacing = 5.0f; // MMD の地面の格子と同じ間隔
    while (halfWidth * 2.0f / spacing > 60.0f)
        spacing *= 5.0f;
    return spacing;
}

std::vector<GridVertex> BuildOrthoGrid(const OrthoGridRequest& request, int* verticalLines,
                                       int* horizontalLines) {
    std::vector<GridVertex> vertices;
    if (verticalLines != nullptr)
        *verticalLines = 0;
    if (horizontalLines != nullptr)
        *horizontalLines = 0;
    if (request.view < 1 || request.view > 3 || !(request.halfWidth > 0.0f) ||
        !(request.halfHeight > 0.0f))
        return vertices;
    const float *right, *up, *toward;
    OrthoGridAxes(request.view, &right, &up, &toward);
    const float centerU = Dot(request.focus, right) + request.offsetRight;
    const float centerV = Dot(request.focus, up) + request.offsetUp;
    const float depth = Dot(request.focus, toward) - 300.0f;
    const float spacing = OrthoGridSpacing(request.halfWidth);
    const bool black = request.blackBackground;
    const std::uint32_t lineColor = black ? 0xFF505050u : 0xFF8C8C8Cu;
    const auto axisColor = [&](const float* direction) -> std::uint32_t {
        if (direction[0] != 0.0f)
            return black ? 0xFFC04848u : 0xFFD03030u; // X
        if (direction[1] != 0.0f)
            return black ? 0xFF48A048u : 0xFF209020u; // Y
        return black ? 0xFF4868C8u : 0xFF3050D0u;     // Z
    };
    const auto corner = [&](float a, float b, std::uint32_t color) {
        GridVertex v{};
        for (int c = 0; c < 3; ++c)
            v.position[c] = a * right[c] + b * up[c] + depth * toward[c];
        Pack(color, v.bgra);
        vertices.push_back(v);
    };
    // (a0,b0)-(a1,b1) の細い四角。
    const auto quad = [&](float a0, float b0, float a1, float b1, std::uint32_t color) {
        for (int pass = 0; pass < 2; ++pass) { // 2 回目は逆回り
            corner(a0, b0, color);
            corner(pass == 0 ? a1 : a0, pass == 0 ? b0 : b1, color);
            corner(a1, b1, color);
            corner(a0, b0, color);
            corner(a1, b1, color);
            corner(pass == 0 ? a0 : a1, pass == 0 ? b1 : b0, color);
        }
    };
    const float u0 = centerU - request.halfWidth, u1 = centerU + request.halfWidth;
    const float v0 = centerV - request.halfHeight, v1 = centerV + request.halfHeight;
    const float half = request.lineWidth * 0.5f;
    for (int k = static_cast<int>(std::ceil(u0 / spacing)); k * spacing <= u1; ++k) {
        const float a = static_cast<float>(k) * spacing;
        quad(a - half, v0, a + half, v1, k == 0 ? axisColor(up) : lineColor);
        if (verticalLines != nullptr)
            ++*verticalLines;
    }
    for (int k = static_cast<int>(std::ceil(v0 / spacing)); k * spacing <= v1; ++k) {
        const float b = static_cast<float>(k) * spacing;
        quad(u0, b - half, u1, b + half, k == 0 ? axisColor(right) : lineColor);
        if (horizontalLines != nullptr)
            ++*horizontalLines;
    }
    return vertices;
}

std::vector<GridVertex> BuildGroundGrid(const GroundGridRequest& request) {
    constexpr std::uint32_t kBlue = 0xFF0000FFu, kRed = 0xFFFF0000u, kGreen = 0xFF00FF00u;
    constexpr std::uint32_t kGray = 0xFFB4B4B4u;
    std::vector<GridVertex> vertices;
    vertices.reserve(kGroundGridSegments * 12);
    const auto widthAt = [&](const float p[3]) {
        if (request.ortho)
            return request.unitsPerPixel * request.pixels;
        const float d[3] = {p[0] - request.eye[0], p[1] - request.eye[1], p[2] - request.eye[2]};
        return std::sqrt(Dot(d, d)) * request.unitsPerPixel * request.pixels;
    };
    const auto piece = [&](float ax, float ay, float az, float bx, float by, float bz,
                          std::uint32_t color) {
        const float a[3] = {ax, ay, az}, b[3] = {bx, by, bz};
        const float along[3] = {bx - ax, by - ay, bz - az};
        // 線にも、カメラへの向きにも直角な向きへ広げる（カメラの方を向いた帯になる）。
        const float mid[3] = {(ax + bx) * 0.5f, (ay + by) * 0.5f, (az + bz) * 0.5f};
        float toward[3] = {request.forward[0], request.forward[1], request.forward[2]};
        if (!request.ortho)
            for (int c = 0; c < 3; ++c)
                toward[c] = mid[c] - request.eye[c];
        float side[3] = {along[1] * toward[2] - along[2] * toward[1],
                         along[2] * toward[0] - along[0] * toward[2],
                         along[0] * toward[1] - along[1] * toward[0]};
        const float length = std::sqrt(Dot(side, side));
        if (length < 1e-6f) { // 線がカメラをまっすぐ向いている: どちらへ広げても見えない
            side[0] = 1.0f;
            side[1] = side[2] = 0.0f;
        } else {
            for (float& v : side)
                v /= length;
        }
        const float wa = widthAt(a) * 0.5f, wb = widthAt(b) * 0.5f;
        float corner[4][3];
        for (int c = 0; c < 3; ++c) {
            corner[0][c] = a[c] - side[c] * wa;
            corner[1][c] = a[c] + side[c] * wa;
            corner[2][c] = b[c] + side[c] * wb;
            corner[3][c] = b[c] - side[c] * wb;
        }
        static const int kOrder[12] = {0, 1, 2, 0, 2, 3, 0, 2, 1, 0, 3, 2}; // 表と裏
        for (int index : kOrder) {
            GridVertex v{};
            for (int c = 0; c < 3; ++c)
                v.position[c] = corner[index][c];
            Pack(color, v.bgra);
            vertices.push_back(v);
        }
    };
    // 1 本の線を、5 ごとの短い帯に分ける。
    const auto line = [&](float ax, float ay, float az, float bx, float by, float bz,
                          std::uint32_t color) {
        const float dx = bx - ax, dy = by - ay, dz = bz - az;
        const int count = std::max(1, static_cast<int>(std::lround(std::sqrt(dx * dx + dy * dy + dz * dz) / 5.0f)));
        for (int i = 0; i < count; ++i) {
            const float t0 = static_cast<float>(i) / count, t1 = static_cast<float>(i + 1) / count;
            piece(ax + dx * t0, ay + dy * t0, az + dz * t0, ax + dx * t1, ay + dy * t1, az + dz * t1, color);
        }
    };
    const float y = 0.10000000149011612f;
    line(0, y, 0, 0, y, -65, kBlue);
    line(0, y, 0, 65, y, 0, kRed);
    line(0, y, 0, 0, 65, 0, kGreen);
    line(0, y, 0, 0, y, 50, kGray);
    line(0, y, 0, -50, y, 0, kGray);
    for (int t = 1; t <= 10; ++t) {
        const float p = static_cast<float>(t) * 5.0f, n = -p;
        line(p, y, -50, p, y, 50, kGray);
        line(n, y, -50, n, y, 50, kGray);
        line(-50, y, p, 50, y, p, kGray);
        line(-50, y, n, 50, y, n, kGray);
    }
    return vertices;
}

} // namespace mdsviewer
