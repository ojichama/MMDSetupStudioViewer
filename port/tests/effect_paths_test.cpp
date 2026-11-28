// エフェクト（ray-mmd・AlternativeFull）の場所の設定の読み書きと、どの場所を使うかの決まりを確かめる。
#include "effect_paths.hpp"

#include <cstdio>

namespace {
int failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    failed += ok ? 0 : 1;
}
} // namespace

int main() {
    using namespace mdsviewer;
    EffectPaths paths;
    paths.ray = "C:/fx/ray-mmd-1.5.2";
    paths.alt = "C:/fx/エフェクト/AlternativeFull";
    const EffectPaths back = ParseEffectPaths(FormatEffectPaths(paths));
    Check(back.ray == paths.ray && back.alt == paths.alt, "書いて読み戻すと同じ（日本語の場所も）");
    Check(ParseEffectPaths("").ray.empty() && ParseEffectPaths("ゴミ\nray=\n").ray.empty(), "空や読めない行では空");
    Check(ParseEffectPaths("alt=C:/a\r\nray=C:/b\r\n").ray == "C:/b", "CR LF の行も読める");

    Check(CleanFolder("  \"C:\\MMD\\ray-mmd\\\"  ") == "C:\\MMD\\ray-mmd", "引用符・前後の空白・末尾の区切りを落とす");
    Check(CleanFolder("C:/MMD/ray/") == "C:/MMD/ray", "末尾の / も落とす");
    Check(CleanFolder("C:\\") == "C:\\", "ドライブだけのときは区切りを残す");
    Check(CleanFolder("   ").empty(), "空白だけは空");

    Check(ChooseRoot("B", "P", "M") == "B", "Blender から渡された場所がいちばん先");
    Check(ChooseRoot("", "P", "M") == "P", "次にビューアのプリファレンス");
    Check(ChooseRoot("", "", "M") == "M", "どちらも無ければ、モデルごとに覚えた場所");
    Check(ChooseRoot("", "", "").empty(), "何も無ければ空");

    std::printf(failed == 0 ? "all ok\n" : "%d failed\n", failed);
    return failed == 0 ? 0 : 1;
}
