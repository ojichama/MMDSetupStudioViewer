#pragma once

// port/motion の中だけで使う、回転と行列の小さな道具。
// 回転は数学のふつうの決まり（列ベクトルを回す。a * b は「b のあとに a」）。

#include "humanoid_motion.hpp"

#include <cmath>

namespace mdsmotion {

inline Vec3 operator+(const Vec3& a, const Vec3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(const Vec3& a, const Vec3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator*(const Vec3& a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float Dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 Cross(const Vec3& a, const Vec3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline float Length(const Vec3& a) { return std::sqrt(Dot(a, a)); }
inline Vec3 Normalize(const Vec3& a) {
    const float l = Length(a);
    return l > 1e-12f ? a * (1.0f / l) : Vec3{};
}

inline Quat operator*(const Quat& a, const Quat& b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
            a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline Quat Conjugate(const Quat& q) { return {-q.x, -q.y, -q.z, q.w}; }
inline Quat NormalizeQ(const Quat& q) {
    const float l = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return l > 1e-12f ? Quat{q.x / l, q.y / l, q.z / l, q.w / l} : Quat{};
}
inline Quat AxisAngle(const Vec3& axis, float radians) {
    const Vec3 n = Normalize(axis);
    const float s = std::sin(radians * 0.5f);
    return {n.x * s, n.y * s, n.z * s, std::cos(radians * 0.5f)};
}
inline Vec3 Rotate(const Quat& q, const Vec3& v) {
    const Vec3 u{q.x, q.y, q.z};
    const Vec3 t = Cross(u, v) * 2.0f;
    return v + t * q.w + Cross(u, t);
}

// 3x3 行列（行ごとに並べる。m[r][c]）。
struct Mat3 {
    float m[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
};

inline Mat3 operator*(const Mat3& a, const Mat3& b) {
    Mat3 r;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j];
    return r;
}
inline Mat3 Transpose(const Mat3& a) {
    Mat3 r;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r.m[i][j] = a.m[j][i];
    return r;
}
inline Vec3 operator*(const Mat3& a, const Vec3& v) {
    return {a.m[0][0] * v.x + a.m[0][1] * v.y + a.m[0][2] * v.z,
            a.m[1][0] * v.x + a.m[1][1] * v.y + a.m[1][2] * v.z,
            a.m[2][0] * v.x + a.m[2][1] * v.y + a.m[2][2] * v.z};
}

inline Mat3 ToMatrix(const Quat& qIn) {
    const Quat q = NormalizeQ(qIn);
    const float x = q.x, y = q.y, z = q.z, w = q.w;
    Mat3 r;
    r.m[0][0] = 1 - 2 * (y * y + z * z);
    r.m[0][1] = 2 * (x * y - z * w);
    r.m[0][2] = 2 * (x * z + y * w);
    r.m[1][0] = 2 * (x * y + z * w);
    r.m[1][1] = 1 - 2 * (x * x + z * z);
    r.m[1][2] = 2 * (y * z - x * w);
    r.m[2][0] = 2 * (x * z - y * w);
    r.m[2][1] = 2 * (y * z + x * w);
    r.m[2][2] = 1 - 2 * (x * x + y * y);
    return r;
}

inline Quat ToQuat(const Mat3& a) {
    const float t = a.m[0][0] + a.m[1][1] + a.m[2][2];
    Quat q;
    if (t > 0.0f) {
        const float s = std::sqrt(t + 1.0f) * 2.0f;
        q = {(a.m[2][1] - a.m[1][2]) / s, (a.m[0][2] - a.m[2][0]) / s, (a.m[1][0] - a.m[0][1]) / s,
             0.25f * s};
    } else if (a.m[0][0] > a.m[1][1] && a.m[0][0] > a.m[2][2]) {
        const float s = std::sqrt(1.0f + a.m[0][0] - a.m[1][1] - a.m[2][2]) * 2.0f;
        q = {0.25f * s, (a.m[0][1] + a.m[1][0]) / s, (a.m[0][2] + a.m[2][0]) / s,
             (a.m[2][1] - a.m[1][2]) / s};
    } else if (a.m[1][1] > a.m[2][2]) {
        const float s = std::sqrt(1.0f + a.m[1][1] - a.m[0][0] - a.m[2][2]) * 2.0f;
        q = {(a.m[0][1] + a.m[1][0]) / s, 0.25f * s, (a.m[1][2] + a.m[2][1]) / s,
             (a.m[0][2] - a.m[2][0]) / s};
    } else {
        const float s = std::sqrt(1.0f + a.m[2][2] - a.m[0][0] - a.m[1][1]) * 2.0f;
        q = {(a.m[0][2] + a.m[2][0]) / s, (a.m[1][2] + a.m[2][1]) / s, 0.25f * s,
             (a.m[1][0] - a.m[0][1]) / s};
    }
    return NormalizeQ(q);
}

inline Quat Slerp(const Quat& a, Quat b, float t) {
    float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    if (d < 0.0f) {
        b = {-b.x, -b.y, -b.z, -b.w};
        d = -d;
    }
    if (d > 0.9995f)
        return NormalizeQ({a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t,
                           a.w + (b.w - a.w) * t});
    const float th = std::acos(d);
    const float s = std::sin(th);
    const float wa = std::sin((1 - t) * th) / s, wb = std::sin(t * th) / s;
    return {a.x * wa + b.x * wb, a.y * wa + b.y * wb, a.z * wa + b.z * wb, a.w * wa + b.w * wb};
}

// a の向きを b の向きへ回す、いちばん小さい回転。
inline Quat FromTo(const Vec3& aIn, const Vec3& bIn) {
    const Vec3 a = Normalize(aIn), b = Normalize(bIn);
    const float d = Dot(a, b);
    if (d > 0.999999f)
        return Quat{};
    if (d < -0.999999f) {
        Vec3 axis = Cross({1, 0, 0}, a);
        if (Length(axis) < 1e-6f)
            axis = Cross({0, 1, 0}, a);
        return AxisAngle(axis, 3.14159265f);
    }
    const Vec3 c = Cross(a, b);
    return NormalizeQ({c.x, c.y, c.z, 1.0f + d});
}

constexpr float kDegToRad = 3.14159265358979f / 180.0f;

// 関節の名前と親から、人型の骨を決める（BVH・FBX で共通）。当てはまらない関節は -1。
std::vector<int> MapHumanoidJoints(const std::vector<std::string>& names,
                                   const std::vector<int>& parents);

} // namespace mdsmotion
