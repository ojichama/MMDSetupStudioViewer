// 自前の D3DX 数学（sim/d3dx_math.cpp）。並びは D3DX と同じ（行ベクトル、m[行][列]、
// 四元数は x, y, z, w）。
#pragma once

namespace mdsmath {

struct Mat {
    float m[4][4];
};

void Multiply(Mat& o, const Mat& a, const Mat& b);
bool Inverse(Mat& o, float* determinant, const Mat& a);
void PerspectiveFovLH(Mat& o, float fovy, float aspect, float zn, float zf);
void RotationX(Mat& o, float a);
void RotationY(Mat& o, float a);
void RotationZ(Mat& o, float a);
void Translation(Mat& o, float x, float y, float z);
void RotationQuaternion(Mat& o, const float q[4]);
void QuatMultiply(float o[4], const float a[4], const float b[4]);
void QuatNormalize(float o[4], const float q[4]);
void QuatFromMatrix(float o[4], const Mat& a);
void QuatToAxisAngle(const float q[4], float axis[3], float* angle);
void Vec3Normalize(float o[3], const float v[3]);

} // namespace mdsmath
