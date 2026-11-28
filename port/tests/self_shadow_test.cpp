// セルフシャドウの設定と、影の行列の決まりを確かめる。
// 行列の期待値は、本家の RenderShadowMap（src/render/model_renderers.cpp）の手順を別に計算したもの。
#include "self_shadow.hpp"

#include <cmath>
#include <cstdio>

namespace {
int failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    failed += ok ? 0 : 1;
}
bool Near(float a, float b) { return std::fabs(a - b) < 0.0005f; }

struct Seen {
    float x, y, z, w;
};
Seen Apply(const float m[4][4], float px, float py, float pz) {
    const float p[4] = {px, py, pz, 1.0f};
    float o[4] = {};
    for (int j = 0; j < 4; ++j)
        for (int k = 0; k < 4; ++k)
            o[j] += p[k] * m[k][j];
    return {o[0] / o[3], o[1] / o[3], o[2] / o[3], o[3]};
}
} // namespace

int main() {
    using mdsviewer::SelfShadow;
    {
        SelfShadow s;
        Check(!s.On() && s.range == 8875, "初めは影なし、影範囲は MMD の既定");
        s.Toggle();
        Check(s.mode == 1, "入れるとモード 1");
        s.SetMode(2);
        s.Toggle();
        s.Toggle();
        Check(s.mode == 2, "切って入れ直すと、前のモードに戻る");
        s.SetRange(20000);
        Check(s.range == 9999, "影範囲は 0〜9999 に収める");
        s.SetMode(0);
        const SelfShadow back = SelfShadow::Parse(s.Format());
        Check(back.mode == 0 && back.lastMode == 2 && back.range == 9999, "書いて読み戻せる");
        const SelfShadow odd = SelfShadow::Parse("mode=9\nrange=abc\n");
        Check(odd.mode == 2 && odd.range == 8875, "おかしな値は範囲に収めるか、既定のまま");
        Check(SelfShadow::Parse("").mode == 0, "空なら既定");
    }
    const float light[3] = {-0.5f, -1.0f, 0.5f};
    const float eye[3] = {0.0f, 10.0f, -45.0f};
    const float forward[3] = {0.0f, 0.0f, 1.0f};
    {
        SelfShadow s;
        s.SetMode(1);
        float m[4][4];
        mdsviewer::SelfShadowMatrix(s, light, eye, forward, m);
        const Seen foot = Apply(m, 0.0f, 0.0f, 0.0f), head = Apply(m, 0.0f, 18.0f, 0.0f), side = Apply(m, 3.0f, 12.0f, -1.0f);
        Check(Near(foot.x, 0.070808f) && Near(foot.y, -0.111098f) && Near(foot.z, 0.252381f), "モード 1 の足元（本家の値）");
        Check(Near(head.x, -0.053845f) && Near(head.y, -0.006683f) && Near(head.z, 0.248039f), "モード 1 の頭（本家の値）");
        Check(Near(side.x, 0.027450f) && Near(side.y, -0.046037f) && Near(side.z, 0.246856f), "モード 1 の横（本家の値）");
        s.SetMode(2);
        mdsviewer::SelfShadowMatrix(s, light, eye, forward, m);
        const Seen head2 = Apply(m, 0.0f, 18.0f, 0.0f);
        Check(Near(head2.x, -0.048590f) && Near(head2.y, 0.195175f) && Near(head2.z, 0.348418f), "モード 2 の頭（本家の値）");
    }
    {
        // 光がカメラと同じ向き（真正面から）でも、値がおかしくならない。
        SelfShadow s;
        s.SetMode(1);
        const float straight[3] = {0.0f, 0.0f, 1.0f};
        float m[4][4];
        mdsviewer::SelfShadowMatrix(s, straight, eye, forward, m);
        const Seen head = Apply(m, 0.0f, 18.0f, 0.0f);
        Check(std::isfinite(head.x) && std::isfinite(head.y) && std::isfinite(head.z), "光と視線が同じ向きでも計算できる");
    }
    {
        // ray モード: 影の画像を、カメラに写っている所に合わせる。
        // 頂点は、高さ 0〜20 の柱（x・z は ±1）。カメラは高さ 18 を、前（+z の向き）から 4 だけ離れて見る。画角は上下左右 ±1（tan）の半分。
        float points[8][3];
        for (int i = 0; i < 8; ++i) {
            points[i][0] = (i & 1) ? 1.0f : -1.0f;
            points[i][1] = (i & 2) ? 20.0f : ((i & 4) ? 18.0f : 0.0f);
            points[i][2] = (i & 4) ? 1.0f : -1.0f;
        }
        // i=4,5 が高さ 18（写る）。i=2,3,6,7 が高さ 20、i=0,1 が高さ 0（どちらも写らない）。
        mdsviewer::ShadowCamera camera{{0.0f, 18.0f, -4.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, 0.5f, 0.3f};
        const float light[3] = {0.0f, -1.0f, 1.0f}; // 斜め上の手前から
        float m[4][4];
        const float perUnit = mdsviewer::FitShadowMatrix(light, reinterpret_cast<const std::uint8_t*>(points), sizeof points[0], 8, camera, m);
        Check(perUnit > 0.0f, "合わせた行列を作れる");
        const Seen a = Apply(m, -1.0f, 18.0f, 1.0f), b = Apply(m, 1.0f, 18.0f, 1.0f);
        Check(std::fabs(a.x) <= 1.0f && std::fabs(a.y) <= 1.0f && std::fabs(b.x) <= 1.0f && std::fabs(b.y) <= 1.0f, "写っている頂点は、影の画像の中に入る");
        Check(std::fabs(a.x - b.x) > 1.5f, "写っている所が、影の画像いっぱいに広がる（全体に合わせると 0.2 ほどにしかならない）");
        bool depthOk = true;
        for (int i = 0; i < 8; ++i) {
            const Seen s = Apply(m, points[i][0], points[i][1], points[i][2]);
            depthOk = depthOk && s.z >= 0.0f && s.z <= 1.0f && Near(s.w, 1.0f);
        }
        Check(depthOk, "写っていない頂点も、奥行きは 0〜1 に入る（外から影を落とせる）");
        // 光の向きに 1 だけ進むと、奥行きは perUnit だけ増える。
        const float step = 1.0f / std::sqrt(2.0f);
        const Seen p0 = Apply(m, 0.0f, 10.0f, 0.0f), p1 = Apply(m, 0.0f, 10.0f - step, step);
        Check(Near(p1.z - p0.z, perUnit) && Near(p1.x, p0.x) && Near(p1.y, p0.y), "光の向きに進むと、奥行きだけが決まった割合で増える");
        // 写っている頂点が無いときは、全部の頂点に合わせる。
        camera.eye[1] = 500.0f;
        Check(mdsviewer::FitShadowMatrix(light, reinterpret_cast<const std::uint8_t*>(points), sizeof points[0], 8, camera, m) > 0.0f,
              "何も写っていなくても作れる");
        const Seen low = Apply(m, 1.0f, 0.0f, -1.0f), high = Apply(m, -1.0f, 20.0f, 1.0f);
        Check(std::fabs(low.x) <= 1.0f && std::fabs(low.y) <= 1.0f && std::fabs(high.x) <= 1.0f && std::fabs(high.y) <= 1.0f,
              "そのときは、全部の頂点が入る");
        Check(mdsviewer::FitShadowMatrix(light, nullptr, 12, 0, camera, m) == 0.0f, "頂点が無ければ 0 を返す");
    }
    std::printf(failed ? "\n%d 件失敗\n" : "\n全部通った\n", failed);
    return failed ? 1 : 0;
}
