// ===========================================================================
// 自前の D3DX 数学（sim/d3dx_math.cpp）を本物の d3dx9_43.dll と突き合わせる
// ===========================================================================
// 乱数の入力で各関数を両方に通し、差の最大を出す。Windows でしか動かない
// （本物が Windows にしか無いので）。Mac 移植の数学が D3DX と同じ意味である
// ことの根拠にする。
//
// 合格の基準: 相対誤差 1e-5 以内（float の末尾数ビット）。本物の x64 D3DX は
// CPU ごとに別の SSE 実装を使うので、ビット一致は求めない。
// ===========================================================================
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <d3dx9.h>

#include "d3dx_math.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>

namespace {

std::mt19937 rng(12345);
float U(float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(rng); }

void RandomQuat(float q[4]) {
    for (int i = 0; i < 4; ++i)
        q[i] = U(-1, 1);
    const float n = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
    for (int i = 0; i < 4; ++i)
        q[i] /= n;
}

// 回転＋平行移動（＋少しの拡大）の行列。MMD のボーン行列はこの形。
void RandomAffine(D3DXMATRIX& m) {
    float q[4];
    RandomQuat(q);
    D3DXMatrixRotationQuaternion(&m, reinterpret_cast<D3DXQUATERNION*>(q));
    const float s = U(0.5f, 2.0f);
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            m.m[r][c] *= s;
    m.m[3][0] = U(-20, 20);
    m.m[3][1] = U(-20, 20);
    m.m[3][2] = U(-20, 20);
}

struct Stat {
    const char* name;
    double worst = 0.0;
    int bad = 0;
    long exact = 0, total = 0;
    void Add(const float* a, const float* b, int n, double scale = 1.0) {
        for (int i = 0; i < n; ++i) {
            ++total;
            if (std::memcmp(&a[i], &b[i], sizeof(float)) == 0)
                ++exact;
            const double d = std::fabs(double(a[i]) - double(b[i])) /
                             std::max(scale, std::fabs(double(b[i])));
            if (!(d <= worst))
                worst = d;
            if (!(d <= 1e-5))
                ++bad;
        }
    }
    bool Report() const {
        std::printf("%-30s worst-rel %.3e  bit-exact %6.2f%%  %s\n", name, worst,
                    total ? 100.0 * exact / total : 0.0, bad ? "FAIL" : "ok");
        return bad == 0;
    }
};

const mdsmath::Mat& M(const D3DXMATRIX& m) { return reinterpret_cast<const mdsmath::Mat&>(m); }
mdsmath::Mat& M(D3DXMATRIX& m) { return reinterpret_cast<mdsmath::Mat&>(m); }
const float* F(const D3DXMATRIX& m) { return &m.m[0][0]; }

} // namespace

int main() {
    constexpr int kTrials = 20000;
    Stat mul{"MatrixMultiply"}, inv{"MatrixInverse"}, persp{"MatrixPerspectiveFovLH"},
        rotq{"MatrixRotationQuaternion"}, rx{"MatrixRotationX"}, ry{"MatrixRotationY"},
        rz{"MatrixRotationZ"}, tr{"MatrixTranslation"}, qmul{"QuaternionMultiply"},
        qnorm{"QuaternionNormalize"}, qfm{"QuaternionRotationMatrix"},
        qaa{"QuaternionToAxisAngle"}, v3n{"Vec3Normalize"};
    for (int t = 0; t < kTrials; ++t) {
        D3DXMATRIX a, b, ref, own;
        RandomAffine(a);
        RandomAffine(b);
        D3DXMatrixMultiply(&ref, &a, &b);
        mdsmath::Multiply(M(own), M(a), M(b));
        mul.Add(F(own), F(ref), 16, 1.0);

        float dr = 0, dn = 0;
        D3DXMatrixInverse(&ref, &dr, &a);
        mdsmath::Inverse(M(own), &dn, M(a));
        inv.Add(F(own), F(ref), 16, 1.0);

        const float fov = U(0.2f, 2.5f), asp = U(0.5f, 2.5f), zn = U(0.1f, 5), zf = zn + U(1, 5000);
        D3DXMatrixPerspectiveFovLH(&ref, fov, asp, zn, zf);
        mdsmath::PerspectiveFovLH(M(own), fov, asp, zn, zf);
        persp.Add(F(own), F(ref), 16, 1.0);

        float q[4], q2[4], qr[4], qo[4];
        RandomQuat(q);
        RandomQuat(q2);
        D3DXMatrixRotationQuaternion(&ref, reinterpret_cast<D3DXQUATERNION*>(q));
        mdsmath::RotationQuaternion(M(own), q);
        rotq.Add(F(own), F(ref), 16, 1.0);

        const float ang = U(-7, 7);
        D3DXMatrixRotationX(&ref, ang);
        mdsmath::RotationX(M(own), ang);
        rx.Add(F(own), F(ref), 16, 1.0);
        D3DXMatrixRotationY(&ref, ang);
        mdsmath::RotationY(M(own), ang);
        ry.Add(F(own), F(ref), 16, 1.0);
        D3DXMatrixRotationZ(&ref, ang);
        mdsmath::RotationZ(M(own), ang);
        rz.Add(F(own), F(ref), 16, 1.0);

        const float x = U(-50, 50), y = U(-50, 50), z = U(-50, 50);
        D3DXMatrixTranslation(&ref, x, y, z);
        mdsmath::Translation(M(own), x, y, z);
        tr.Add(F(own), F(ref), 16, 1.0);

        D3DXQuaternionMultiply(reinterpret_cast<D3DXQUATERNION*>(qr),
                               reinterpret_cast<D3DXQUATERNION*>(q),
                               reinterpret_cast<D3DXQUATERNION*>(q2));
        mdsmath::QuatMultiply(qo, q, q2);
        qmul.Add(qo, qr, 4, 1.0);

        float raw[4] = {U(-3, 3), U(-3, 3), U(-3, 3), U(-3, 3)};
        D3DXQuaternionNormalize(reinterpret_cast<D3DXQUATERNION*>(qr),
                                reinterpret_cast<D3DXQUATERNION*>(raw));
        mdsmath::QuatNormalize(qo, raw);
        qnorm.Add(qo, qr, 4, 1.0);

        // 純粋な回転行列（ボーンや剛体の姿勢）から四元数へ。
        D3DXMATRIX rot;
        D3DXMatrixRotationQuaternion(&rot, reinterpret_cast<D3DXQUATERNION*>(q));
        D3DXQuaternionRotationMatrix(reinterpret_cast<D3DXQUATERNION*>(qr), &rot);
        mdsmath::QuatFromMatrix(qo, M(rot));
        qfm.Add(qo, qr, 4, 1.0);

        float axr[3], axo[3], anr = 0, ano = 0;
        D3DXQuaternionToAxisAngle(reinterpret_cast<D3DXQUATERNION*>(q),
                                  reinterpret_cast<D3DXVECTOR3*>(axr), &anr);
        mdsmath::QuatToAxisAngle(q, axo, &ano);
        qaa.Add(axo, axr, 3, 1.0);
        qaa.Add(&ano, &anr, 1, 1.0);

        float v[3] = {U(-30, 30), U(-30, 30), U(-30, 30)}, vr[3], vo[3];
        D3DXVec3Normalize(reinterpret_cast<D3DXVECTOR3*>(vr), reinterpret_cast<D3DXVECTOR3*>(v));
        mdsmath::Vec3Normalize(vo, v);
        v3n.Add(vo, vr, 3, 1.0);
    }
    // ---- 乱数では出にくい入力 -------------------------------------------
    // VMD のキーや補間の途中には、長さ 1 でない四元数がそのまま来ることがある。
    Stat rotqRaw{"RotationQuaternion(non-unit)"}, qfmScaled{"QuatRotationMatrix(scaled)"},
        qfm180{"QuatRotationMatrix(180deg)"}, v3zero{"Vec3Normalize(zero/tiny)"},
        qnZero{"QuatNormalize(zero)"}, invSing{"MatrixInverse(singular)"};
    for (int t = 0; t < kTrials; ++t) {
        float q[4] = {U(-2, 2), U(-2, 2), U(-2, 2), U(-2, 2)};
        D3DXMATRIX ref, own;
        D3DXMatrixRotationQuaternion(&ref, reinterpret_cast<D3DXQUATERNION*>(q));
        mdsmath::RotationQuaternion(M(own), q);
        rotqRaw.Add(F(own), F(ref), 16, 1.0);

        D3DXMATRIX sc;
        RandomAffine(sc);
        float qr[4], qo[4];
        D3DXQuaternionRotationMatrix(reinterpret_cast<D3DXQUATERNION*>(qr), &sc);
        mdsmath::QuatFromMatrix(qo, M(sc));
        qfmScaled.Add(qo, qr, 4, 1.0);

        // 180 度回転（trace = -1）: 軸ごとの分岐に入る
        float ax[3] = {U(-1, 1), U(-1, 1), U(-1, 1)};
        const float n = std::sqrt(ax[0] * ax[0] + ax[1] * ax[1] + ax[2] * ax[2]);
        float q180[4] = {ax[0] / n, ax[1] / n, ax[2] / n, 0.0f};
        D3DXMATRIX r180;
        D3DXMatrixRotationQuaternion(&r180, reinterpret_cast<D3DXQUATERNION*>(q180));
        D3DXQuaternionRotationMatrix(reinterpret_cast<D3DXQUATERNION*>(qr), &r180);
        mdsmath::QuatFromMatrix(qo, M(r180));
        qfm180.Add(qo, qr, 4, 1.0);
    }
    {
        const float vs[][3] = {{0, 0, 0}, {1e-20f, 0, 0}, {0, -1e-30f, 0}, {1e-38f, 1e-38f, 0}};
        for (const auto& v : vs) {
            float vr[3] = {7, 7, 7}, vo[3] = {7, 7, 7};
            D3DXVec3Normalize(reinterpret_cast<D3DXVECTOR3*>(vr),
                              reinterpret_cast<const D3DXVECTOR3*>(v));
            mdsmath::Vec3Normalize(vo, v);
            std::printf("  Vec3Normalize(%g,%g,%g): d3dx (%g,%g,%g) own (%g,%g,%g)\n", v[0], v[1],
                        v[2], vr[0], vr[1], vr[2], vo[0], vo[1], vo[2]);
            v3zero.Add(vo, vr, 3, 1.0);
        }
        float z[4]{}, qr[4] = {7, 7, 7, 7}, qo[4] = {7, 7, 7, 7};
        D3DXQuaternionNormalize(reinterpret_cast<D3DXQUATERNION*>(qr),
                                reinterpret_cast<D3DXQUATERNION*>(z));
        mdsmath::QuatNormalize(qo, z);
        std::printf("  QuatNormalize(0): d3dx (%g,%g,%g,%g) own (%g,%g,%g,%g)\n", qr[0], qr[1],
                    qr[2], qr[3], qo[0], qo[1], qo[2], qo[3]);
        qnZero.Add(qo, qr, 4, 1.0);
        D3DXMATRIX s{}, ref, own;
        std::memset(&s, 0, sizeof s);
        for (float* p = &ref.m[0][0]; p != &ref.m[0][0] + 16; ++p)
            *p = 7.0f;
        own = ref;
        float dr = 1, dn = 1;
        const bool okr = D3DXMatrixInverse(&ref, &dr, &s) != nullptr;
        const bool okn = mdsmath::Inverse(M(own), &dn, M(s));
        std::printf("  MatrixInverse(zero): d3dx %s det %g out[0]=%g / own %s det %g out[0]=%g\n",
                    okr ? "ok" : "NULL", dr, ref.m[0][0], okn ? "ok" : "NULL", dn, own.m[0][0]);
        invSing.Add(F(own), F(ref), 16, 1.0);
    }

    bool ok = true;
    for (const Stat* s : {&mul, &inv, &persp, &rotq, &rx, &ry, &rz, &tr, &qmul, &qnorm, &qfm,
                          &qaa, &v3n, &rotqRaw, &qfmScaled, &qfm180, &v3zero, &qnZero, &invSing})
        ok = s->Report() && ok;
    std::printf(ok ? "ALL OK\n" : "SOME FAILED\n");
    return ok ? 0 : 1;
}
