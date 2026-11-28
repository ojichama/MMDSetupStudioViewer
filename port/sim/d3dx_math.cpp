// ===========================================================================
// D3DX の置き換え（mds_sim_own 用）
// ===========================================================================
// コアが d3dx9_43.dll から使っているのは、数学 13 個とテクスチャ読み込み 1 個だけ
// （2026-11-18、空でリンクして洗い出した）。Mac には D3DX が無いので自前で持つ。
//
// 計算は D3DX の定義どおり（行ベクトル・左手系、m[行][列]）。足し算の順序も
// 素直な左から右にしてある。本物の x64 D3DX は CPU ごとに別の SSE 実装へ
// 振り分けるので（tests/d3dx_dispatch_reference.hpp）、本物どうしでも末尾の
// ビットは一致しない。ここでの目標も「同じ回転・同じ位置」であって、ビット一致
// ではない。差は sim_probe で本物と突き合わせて数字で見る。
//
// 下半分の D3DX 名の関数は、Windows でコアのソースを変えずに差し替えるための
// 受け口。Mac では mdsmath:: の方を直接使う形にする。
// ===========================================================================
#include "d3dx_math.hpp"

#include <cmath>
#include <cstring>

namespace mdsmath {

inline void Identity(Mat& o) {
    std::memset(&o, 0, sizeof o);
    o.m[0][0] = o.m[1][1] = o.m[2][2] = o.m[3][3] = 1.0f;
}

// o = a * b（o は a, b と同じでもよい）
void Multiply(Mat& o, const Mat& a, const Mat& b) {
    Mat r;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            r.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j] +
                        a.m[i][3] * b.m[3][j];
    o = r;
}

// 余因子展開による逆行列。行列式が 0 なら false。
bool Inverse(Mat& o, float* determinant, const Mat& a) {
    const float* s = &a.m[0][0];
    float inv[16];
    inv[0] = s[5] * s[10] * s[15] - s[5] * s[11] * s[14] - s[9] * s[6] * s[15] +
             s[9] * s[7] * s[14] + s[13] * s[6] * s[11] - s[13] * s[7] * s[10];
    inv[4] = -s[4] * s[10] * s[15] + s[4] * s[11] * s[14] + s[8] * s[6] * s[15] -
             s[8] * s[7] * s[14] - s[12] * s[6] * s[11] + s[12] * s[7] * s[10];
    inv[8] = s[4] * s[9] * s[15] - s[4] * s[11] * s[13] - s[8] * s[5] * s[15] +
             s[8] * s[7] * s[13] + s[12] * s[5] * s[11] - s[12] * s[7] * s[9];
    inv[12] = -s[4] * s[9] * s[14] + s[4] * s[10] * s[13] + s[8] * s[5] * s[14] -
              s[8] * s[6] * s[13] - s[12] * s[5] * s[10] + s[12] * s[6] * s[9];
    inv[1] = -s[1] * s[10] * s[15] + s[1] * s[11] * s[14] + s[9] * s[2] * s[15] -
             s[9] * s[3] * s[14] - s[13] * s[2] * s[11] + s[13] * s[3] * s[10];
    inv[5] = s[0] * s[10] * s[15] - s[0] * s[11] * s[14] - s[8] * s[2] * s[15] +
             s[8] * s[3] * s[14] + s[12] * s[2] * s[11] - s[12] * s[3] * s[10];
    inv[9] = -s[0] * s[9] * s[15] + s[0] * s[11] * s[13] + s[8] * s[1] * s[15] -
             s[8] * s[3] * s[13] - s[12] * s[1] * s[11] + s[12] * s[3] * s[9];
    inv[13] = s[0] * s[9] * s[14] - s[0] * s[10] * s[13] - s[8] * s[1] * s[14] +
              s[8] * s[2] * s[13] + s[12] * s[1] * s[10] - s[12] * s[2] * s[9];
    inv[2] = s[1] * s[6] * s[15] - s[1] * s[7] * s[14] - s[5] * s[2] * s[15] +
             s[5] * s[3] * s[14] + s[13] * s[2] * s[7] - s[13] * s[3] * s[6];
    inv[6] = -s[0] * s[6] * s[15] + s[0] * s[7] * s[14] + s[4] * s[2] * s[15] -
             s[4] * s[3] * s[14] - s[12] * s[2] * s[7] + s[12] * s[3] * s[6];
    inv[10] = s[0] * s[5] * s[15] - s[0] * s[7] * s[13] - s[4] * s[1] * s[15] +
              s[4] * s[3] * s[13] + s[12] * s[1] * s[7] - s[12] * s[3] * s[5];
    inv[14] = -s[0] * s[5] * s[14] + s[0] * s[6] * s[13] + s[4] * s[1] * s[14] -
              s[4] * s[2] * s[13] - s[12] * s[1] * s[6] + s[12] * s[2] * s[5];
    inv[3] = -s[1] * s[6] * s[11] + s[1] * s[7] * s[10] + s[5] * s[2] * s[11] -
             s[5] * s[3] * s[10] - s[9] * s[2] * s[7] + s[9] * s[3] * s[6];
    inv[7] = s[0] * s[6] * s[11] - s[0] * s[7] * s[10] - s[4] * s[2] * s[11] +
             s[4] * s[3] * s[10] + s[8] * s[2] * s[7] - s[8] * s[3] * s[6];
    inv[11] = -s[0] * s[5] * s[11] + s[0] * s[7] * s[9] + s[4] * s[1] * s[11] -
              s[4] * s[3] * s[9] - s[8] * s[1] * s[7] + s[8] * s[3] * s[5];
    inv[15] = s[0] * s[5] * s[10] - s[0] * s[6] * s[9] - s[4] * s[1] * s[10] +
              s[4] * s[2] * s[9] + s[8] * s[1] * s[6] - s[8] * s[2] * s[5];
    const float det = s[0] * inv[0] + s[1] * inv[4] + s[2] * inv[8] + s[3] * inv[12];
    if (determinant != nullptr)
        *determinant = det;
    if (det == 0.0f)
        return false;
    const float k = 1.0f / det;
    float* d = &o.m[0][0];
    for (int i = 0; i < 16; ++i)
        d[i] = inv[i] * k;
    return true;
}

void PerspectiveFovLH(Mat& o, float fovy, float aspect, float zn, float zf) {
    std::memset(&o, 0, sizeof o);
    const float ys = 1.0f / std::tan(fovy * 0.5f);
    o.m[0][0] = ys / aspect;
    o.m[1][1] = ys;
    o.m[2][2] = zf / (zf - zn);
    o.m[2][3] = 1.0f;
    o.m[3][2] = -zn * zf / (zf - zn);
}

void RotationX(Mat& o, float a) {
    Identity(o);
    const float c = std::cos(a), s = std::sin(a);
    o.m[1][1] = c;
    o.m[1][2] = s;
    o.m[2][1] = -s;
    o.m[2][2] = c;
}

void RotationY(Mat& o, float a) {
    Identity(o);
    const float c = std::cos(a), s = std::sin(a);
    o.m[0][0] = c;
    o.m[0][2] = -s;
    o.m[2][0] = s;
    o.m[2][2] = c;
}

void RotationZ(Mat& o, float a) {
    Identity(o);
    const float c = std::cos(a), s = std::sin(a);
    o.m[0][0] = c;
    o.m[0][1] = s;
    o.m[1][0] = -s;
    o.m[1][1] = c;
}

void Translation(Mat& o, float x, float y, float z) {
    Identity(o);
    o.m[3][0] = x;
    o.m[3][1] = y;
    o.m[3][2] = z;
}

// 四元数は D3DX と同じ (x, y, z, w)。
void RotationQuaternion(Mat& o, const float q[4]) {
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    Identity(o);
    o.m[0][0] = 1.0f - 2.0f * (y * y + z * z);
    o.m[0][1] = 2.0f * (x * y + z * w);
    o.m[0][2] = 2.0f * (x * z - y * w);
    o.m[1][0] = 2.0f * (x * y - z * w);
    o.m[1][1] = 1.0f - 2.0f * (x * x + z * z);
    o.m[1][2] = 2.0f * (y * z + x * w);
    o.m[2][0] = 2.0f * (x * z + y * w);
    o.m[2][1] = 2.0f * (y * z - x * w);
    o.m[2][2] = 1.0f - 2.0f * (x * x + y * y);
}

// D3DX の積は順序が逆: out = q1 を回してから q2 を回す（ハミルトン積の q2 * q1）。
void QuatMultiply(float o[4], const float a[4], const float b[4]) {
    const float r[4] = {
        b[3] * a[0] + b[0] * a[3] + b[1] * a[2] - b[2] * a[1],
        b[3] * a[1] - b[0] * a[2] + b[1] * a[3] + b[2] * a[0],
        b[3] * a[2] + b[0] * a[1] - b[1] * a[0] + b[2] * a[3],
        b[3] * a[3] - b[0] * a[0] - b[1] * a[1] - b[2] * a[2],
    };
    std::memcpy(o, r, sizeof r);
}

void QuatNormalize(float o[4], const float q[4]) {
    const float n = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
    if (n == 0.0f) {
        o[0] = o[1] = o[2] = o[3] = 0.0f;
        return;
    }
    for (int i = 0; i < 4; ++i)
        o[i] = q[i] / n;
}

void QuatFromMatrix(float o[4], const Mat& a) {
    const auto& m = a.m;
    const float trace = m[0][0] + m[1][1] + m[2][2] + 1.0f;
    if (trace > 1.0f) {
        const float s = 2.0f * std::sqrt(trace);
        o[0] = (m[1][2] - m[2][1]) / s;
        o[1] = (m[2][0] - m[0][2]) / s;
        o[2] = (m[0][1] - m[1][0]) / s;
        o[3] = 0.25f * s;
        return;
    }
    int k = 0;
    if (m[1][1] > m[k][k])
        k = 1;
    if (m[2][2] > m[k][k])
        k = 2;
    if (k == 0) {
        const float s = 2.0f * std::sqrt(1.0f + m[0][0] - m[1][1] - m[2][2]);
        o[0] = 0.25f * s;
        o[1] = (m[0][1] + m[1][0]) / s;
        o[2] = (m[0][2] + m[2][0]) / s;
        o[3] = (m[1][2] - m[2][1]) / s;
    } else if (k == 1) {
        const float s = 2.0f * std::sqrt(1.0f + m[1][1] - m[0][0] - m[2][2]);
        o[0] = (m[0][1] + m[1][0]) / s;
        o[1] = 0.25f * s;
        o[2] = (m[1][2] + m[2][1]) / s;
        o[3] = (m[2][0] - m[0][2]) / s;
    } else {
        const float s = 2.0f * std::sqrt(1.0f + m[2][2] - m[0][0] - m[1][1]);
        o[0] = (m[0][2] + m[2][0]) / s;
        o[1] = (m[1][2] + m[2][1]) / s;
        o[2] = 0.25f * s;
        o[3] = (m[0][1] - m[1][0]) / s;
    }
}

// D3DX と同じく軸は正規化しない（四元数の xyz をそのまま返す）。
void QuatToAxisAngle(const float q[4], float axis[3], float* angle) {
    if (axis != nullptr) {
        axis[0] = q[0];
        axis[1] = q[1];
        axis[2] = q[2];
    }
    if (angle != nullptr)
        *angle = 2.0f * std::acos(q[3]);
}

// 本物の D3DX は「長さの逆数を掛ける」。長さの 2 乗が 0 に潰れたときは、逆数を
// FLT_MAX で頭打ちにする。そのため (0,-1e-30,0) は 0 ではなく (0,-3.4e8,0) になる
// （d3dx_math_test で確認）。MMD 本家の挙動なので同じにする。
void Vec3Normalize(float o[3], const float v[3]) {
    const float len2 = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
    float rcp = 1.0f / std::sqrt(len2);
    if (!(rcp <= 3.402823466e+38f))
        rcp = 3.402823466e+38f;
    o[0] = v[0] * rcp;
    o[1] = v[1] * rcp;
    o[2] = v[2] * rcp;
}

} // namespace mdsmath

// ---------------------------------------------------------------------------
// Windows: コアのソースが呼んでいる D3DX の名前で受ける
// ---------------------------------------------------------------------------
#if !defined(MDS_D3DX_NO_ADAPTER)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <d3dx9.h>

namespace {
mdsmath::Mat& M(D3DXMATRIX* p) { return *reinterpret_cast<mdsmath::Mat*>(p); }
const mdsmath::Mat& M(const D3DXMATRIX* p) { return *reinterpret_cast<const mdsmath::Mat*>(p); }
float* F(D3DXQUATERNION* p) { return reinterpret_cast<float*>(p); }
const float* F(const D3DXQUATERNION* p) { return reinterpret_cast<const float*>(p); }
float* F(D3DXVECTOR3* p) { return reinterpret_cast<float*>(p); }
const float* F(const D3DXVECTOR3* p) { return reinterpret_cast<const float*>(p); }
static_assert(sizeof(D3DXMATRIX) == sizeof(mdsmath::Mat), "matrix layout");

// 診断用: 環境変数 MDS_D3DX_REAL に関数名（"D3DXMatrixInverse" など、カンマ区切り、
// "*" で全部）を書くと、その関数だけ本物の d3dx9_43.dll に回す。自前の実装と
// 本物の差がどの関数から来ているかを二分探索で絞るため。普段は空で、何もしない。
template <typename Fn> Fn Real(const char* name) {
#ifdef MDS_COMPAT
    (void)name;
    return nullptr; // 本物の D3DX が無い環境
#else
    char list[1024]{};
    const DWORD n = GetEnvironmentVariableA("MDS_D3DX_REAL", list, sizeof list);
    if (n == 0 || n >= sizeof list)
        return nullptr;
    const bool all = std::strcmp(list, "*") == 0;
    if (!all) {
        const char* hit = std::strstr(list, name);
        const std::size_t len = std::strlen(name);
        if (hit == nullptr || (hit[len] != '\0' && hit[len] != ','))
            return nullptr;
    }
    static HMODULE dll = LoadLibraryW(L"d3dx9_43.dll");
    return dll ? reinterpret_cast<Fn>(GetProcAddress(dll, name)) : nullptr;
#endif
}
#define MDS_REAL(fn, ...)                                                                      \
    static const auto real_##fn = Real<decltype(&fn)>(#fn);                                    \
    if (real_##fn != nullptr)                                                                  \
        return real_##fn(__VA_ARGS__)
} // namespace

D3DXMATRIX* WINAPI D3DXMatrixMultiply(D3DXMATRIX* o, const D3DXMATRIX* a, const D3DXMATRIX* b) {
    MDS_REAL(D3DXMatrixMultiply, o, a, b);
    mdsmath::Multiply(M(o), M(a), M(b));
    return o;
}
D3DXMATRIX* WINAPI D3DXMatrixInverse(D3DXMATRIX* o, FLOAT* det, const D3DXMATRIX* a) {
    MDS_REAL(D3DXMatrixInverse, o, det, a);
    return mdsmath::Inverse(M(o), det, M(a)) ? o : nullptr;
}
D3DXMATRIX* WINAPI D3DXMatrixPerspectiveFovLH(D3DXMATRIX* o, FLOAT fovy, FLOAT aspect, FLOAT zn,
                                              FLOAT zf) {
    MDS_REAL(D3DXMatrixPerspectiveFovLH, o, fovy, aspect, zn, zf);
    mdsmath::PerspectiveFovLH(M(o), fovy, aspect, zn, zf);
    return o;
}
D3DXMATRIX* WINAPI D3DXMatrixRotationQuaternion(D3DXMATRIX* o, const D3DXQUATERNION* q) {
    MDS_REAL(D3DXMatrixRotationQuaternion, o, q);
    mdsmath::RotationQuaternion(M(o), F(q));
    return o;
}
D3DXMATRIX* WINAPI D3DXMatrixRotationX(D3DXMATRIX* o, FLOAT a) {
    MDS_REAL(D3DXMatrixRotationX, o, a);
    mdsmath::RotationX(M(o), a);
    return o;
}
D3DXMATRIX* WINAPI D3DXMatrixRotationY(D3DXMATRIX* o, FLOAT a) {
    MDS_REAL(D3DXMatrixRotationY, o, a);
    mdsmath::RotationY(M(o), a);
    return o;
}
D3DXMATRIX* WINAPI D3DXMatrixRotationZ(D3DXMATRIX* o, FLOAT a) {
    MDS_REAL(D3DXMatrixRotationZ, o, a);
    mdsmath::RotationZ(M(o), a);
    return o;
}
D3DXMATRIX* WINAPI D3DXMatrixTranslation(D3DXMATRIX* o, FLOAT x, FLOAT y, FLOAT z) {
    MDS_REAL(D3DXMatrixTranslation, o, x, y, z);
    mdsmath::Translation(M(o), x, y, z);
    return o;
}
D3DXQUATERNION* WINAPI D3DXQuaternionMultiply(D3DXQUATERNION* o, const D3DXQUATERNION* a,
                                              const D3DXQUATERNION* b) {
    MDS_REAL(D3DXQuaternionMultiply, o, a, b);
    mdsmath::QuatMultiply(F(o), F(a), F(b));
    return o;
}
D3DXQUATERNION* WINAPI D3DXQuaternionNormalize(D3DXQUATERNION* o, const D3DXQUATERNION* q) {
    MDS_REAL(D3DXQuaternionNormalize, o, q);
    mdsmath::QuatNormalize(F(o), F(q));
    return o;
}
D3DXQUATERNION* WINAPI D3DXQuaternionRotationMatrix(D3DXQUATERNION* o, const D3DXMATRIX* m) {
    MDS_REAL(D3DXQuaternionRotationMatrix, o, m);
    mdsmath::QuatFromMatrix(F(o), M(m));
    return o;
}
void WINAPI D3DXQuaternionToAxisAngle(const D3DXQUATERNION* q, D3DXVECTOR3* axis, FLOAT* angle) {
    MDS_REAL(D3DXQuaternionToAxisAngle, q, axis, angle);
    mdsmath::QuatToAxisAngle(F(q), F(axis), angle);
}
D3DXVECTOR3* WINAPI D3DXVec3Normalize(D3DXVECTOR3* o, const D3DXVECTOR3* v) {
    MDS_REAL(D3DXVec3Normalize, o, v);
    mdsmath::Vec3Normalize(F(o), F(v));
    return o;
}

// テクスチャの画像は新しい描画側が自分で読む。sim は画像を読まない。
#ifdef MDS_COMPAT
namespace {
// コアは「読めたテクスチャだけ材質にパスを残す」ので、ファイルがあれば中身なしの
// 入れ物を返して成功にする。画素は読めない（LockRect は失敗を返す）。
class PathOnlyTexture final : public IDirect3DTexture9 {
    ULONG references_ = 1;

public:
    ULONG STDMETHODCALLTYPE AddRef() override { return ++references_; }
    ULONG STDMETHODCALLTYPE Release() override {
        const ULONG left = --references_;
        if (left == 0)
            delete this;
        return left;
    }
    D3DRESOURCETYPE STDMETHODCALLTYPE GetType() override { return D3DRTYPE_TEXTURE; }
    DWORD STDMETHODCALLTYPE GetLevelCount() override { return 0; }
    HRESULT STDMETHODCALLTYPE GetLevelDesc(UINT, D3DSURFACE_DESC*) override { return E_FAIL; }
    HRESULT STDMETHODCALLTYPE GetSurfaceLevel(UINT, IDirect3DSurface9** surface) override {
        if (surface)
            *surface = nullptr;
        return E_FAIL;
    }
    HRESULT STDMETHODCALLTYPE LockRect(UINT, D3DLOCKED_RECT*, const RECT*, DWORD) override {
        return E_FAIL;
    }
    HRESULT STDMETHODCALLTYPE UnlockRect(UINT) override { return E_FAIL; }
};
} // namespace

// 注意: ここの「ファイルがあるか」は OS の規則どおり。Mac / Linux では大文字・小文字が
// 違うと無い扱いになり、その材質はテクスチャ無しになる（描画側の TextureCache は吸収する）。
HRESULT WINAPI D3DXCreateTextureFromFileExW(LPDIRECT3DDEVICE9, LPCWSTR path, UINT, UINT, UINT,
                                            DWORD, D3DFORMAT, D3DPOOL, DWORD, DWORD, D3DCOLOR,
                                            D3DXIMAGE_INFO* info, PALETTEENTRY*,
                                            LPDIRECT3DTEXTURE9* texture) {
    if (texture)
        *texture = nullptr;
    std::FILE* file = nullptr;
    if (path == nullptr || texture == nullptr || _wfopen_s(&file, path, L"rb") != 0 ||
        file == nullptr)
        return D3DERR_NOTAVAILABLE;
    std::fclose(file);
    if (info)
        *info = D3DXIMAGE_INFO{};
    *texture = new PathOnlyTexture();
    return S_OK;
}
#else
HRESULT WINAPI D3DXCreateTextureFromFileExW(LPDIRECT3DDEVICE9, LPCWSTR, UINT, UINT, UINT, DWORD,
                                            D3DFORMAT, D3DPOOL, DWORD, DWORD, D3DCOLOR,
                                            D3DXIMAGE_INFO*, PALETTEENTRY*, LPDIRECT3DTEXTURE9*) {
    return D3DERR_NOTAVAILABLE;
}
#endif
#endif
