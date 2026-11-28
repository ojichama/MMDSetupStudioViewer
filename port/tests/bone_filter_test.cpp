// ボーンの間引きの決まり（ThinBoneMask）を確かめる。画面もモデルも要らない。
#include "bone_filter.hpp"

#include <cstdio>

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what);
        ++g_failed;
    }
}
mdssim::BoneInfo Bone(bool listed, bool physics) {
    mdssim::BoneInfo bone{};
    bone.parent = -1;
    bone.visible = true;
    bone.inDisplayFrame = listed;
    bone.physics = physics;
    return bone;
}
} // namespace

int main() {
    using mdsviewer::ThinBoneMask;
    {
        // 載っている・物理なし / 載っている・物理あり / 載っていない・物理なし / 載っていない・物理あり
        const std::vector<std::uint8_t> mask =
            ThinBoneMask({Bone(true, false), Bone(true, true), Bone(false, false), Bone(false, true)});
        Check(mask.size() == 4, "印はボーンごとに 1 つ");
        Check(mask.size() == 4 && mask[0] == 1, "表示枠に載っていて物理で動かないボーンは出す");
        Check(mask.size() == 4 && mask[1] == 0, "物理で動くボーンは、表示枠に載っていても出さない");
        Check(mask.size() == 4 && mask[2] == 0 && mask[3] == 0, "表示枠に載っていないボーンは出さない");
    }
    Check(ThinBoneMask({Bone(false, false), Bone(false, true)}).empty(),
          "表示枠に載っているボーンが無いモデルでは、空（全部出す）を返す");
    Check(ThinBoneMask({Bone(true, true), Bone(true, true)}).empty(),
          "出すボーンが 1 本も残らないときも、空（全部出す）を返す");
    Check(ThinBoneMask({}).empty(), "ボーンが無くても壊れない");
    {
        // 表示するかどうか（PMX のフラグ）は、この決まりでは見ない（描く側が別に見る）。
        mdssim::BoneInfo hidden = Bone(true, false);
        hidden.visible = false;
        const std::vector<std::uint8_t> mask = ThinBoneMask({hidden, Bone(true, false)});
        Check(mask.size() == 2 && mask[0] == 1 && mask[1] == 1, "非表示のフラグは、間引きの決まりに入らない");
    }
    std::printf(g_failed == 0 ? "bone_filter_test: ALL OK\n" : "bone_filter_test: %d FAILED\n",
                g_failed);
    return g_failed == 0 ? 0 : 1;
}
