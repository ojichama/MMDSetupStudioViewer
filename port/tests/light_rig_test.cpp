// 照明の向きの決まりを確かめる。
#include "light_rig.hpp"

#include <cmath>
#include <cstdio>

using mdsviewer::LightRig;
using mdsviewer::LightVector;

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s: %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        ++g_failed;
}
bool Near(LightVector v, float x, float y, float z) {
    return std::fabs(v.x - x) < 1e-4f && std::fabs(v.y - y) < 1e-4f && std::fabs(v.z - z) < 1e-4f;
}
} // namespace

int main() {
    LightRig rig;
    const LightVector d = rig.Direction();
    Check(d.x == -0.5f && d.y == -1.0f && d.z == 0.5f, "既定は MMD の値とぴったり同じ");
    Check(Near(rig.MmdValues(), -0.5f, -1.0f, 0.5f), "MMD に入れる値も既定と同じ");
    rig.Set(rig.Yaw(), rig.Pitch());
    Check(Near(rig.MmdValues(), -0.5f, -1.0f, 0.5f) && !rig.IsDefault(), "既定の角度を入れ直しても同じ向き");
    rig.Set(0.0f, 0.0f);
    Check(Near(rig.ToLight(), 0.0f, 0.0f, -1.0f), "0 度は、モデルの正面（-Z）から");
    rig.Set(90.0f, 0.0f);
    Check(Near(rig.ToLight(), 1.0f, 0.0f, 0.0f), "＋90 度は、画面の右（+X）から");
    rig.Set(0.0f, 200.0f);
    Check(rig.Pitch() == 89.0f && rig.ToLight().y > 0.99f, "高さは 89 度まで（真上で向きがひっくり返らない）");
    rig.Set(170.0f, 0.0f);
    rig.Rotate(20.0f, 0.0f);
    Check(std::fabs(rig.Yaw() + 170.0f) < 1e-3f, "横は -180〜180 で回り続ける");
    rig.Set(-170.0f, 0.0f);
    rig.Rotate(-380.0f, 0.0f);
    Check(std::fabs(rig.Yaw() - 170.0f) < 1e-3f, "大きく回しても -180〜180 に収まる");
    rig.Set(10.0f, 5.0f);
    rig.Advance(1.0f);
    Check(std::fabs(rig.Yaw() - 10.0f) < 1e-3f, "自動の回転は、入れなければ動かない");
    rig.spinning = true;
    rig.spinDegreesPerSecond = 30.0f;
    rig.Advance(0.5f);
    Check(std::fabs(rig.Yaw() - 25.0f) < 1e-3f && std::fabs(rig.Pitch() - 5.0f) < 1e-3f, "自動では横にだけ回る");
    rig.Reset();
    Check(rig.IsDefault() && !rig.spinning && rig.Direction().y == -1.0f, "戻すと既定になり、自動も止まる");
    std::printf(g_failed == 0 ? "全部通った\n" : "%d 件失敗\n", g_failed);
    return g_failed == 0 ? 0 : 1;
}
