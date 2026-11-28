// モードをまたいで同じ意味の画像欄（SDF・ノーマルマップなど）の対応と、ほかのモードの画像の集め方を確かめる。
#include "shared_image.hpp"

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
    Check(SharedRole(ShadeMode::Look, kTextSdfTexture) == SharedRole(ShadeMode::Ray, kRayMapSdf) &&
              SharedRole(ShadeMode::Ray, kRayMapSdf) == SharedRole(ShadeMode::Alt, kAltSdf) && SharedRole(ShadeMode::Alt, kAltSdf) >= 0,
          "SDF マップは 3 つのモードで同じ役目");
    Check(SharedRole(ShadeMode::Look, kTextNormalTexture) == SharedRole(ShadeMode::Alt, kAltNormal) &&
              SharedRole(ShadeMode::Look, kTextNormalTexture) == SharedRole(ShadeMode::Ray, kRayMapNormal),
          "ノーマルマップも同じ役目");
    Check(SharedRole(ShadeMode::Look, kTextHintTexture) == SharedRole(ShadeMode::Alt, kAltHint), "ヒント画像は、調整した見た目と AlternativeFull で同じ役目");
    Check(SharedRole(ShadeMode::Alt, kAltNote) < 0 && SharedRole(ShadeMode::Ray, kRayMapSmoothness) < 0 &&
              SharedRole(ShadeMode::Look, kTextSdfBone) < 0 && SharedRole(ShadeMode::Look, kTextRoughTexture) < 0,
          "意味の違う欄・画像でない欄は、共有しない");

    Look look;
    look.groups.push_back(DefaultLookGroup());
    RayLook ray;
    AltLook alt;
    look.groups[1].text[kTextSdfTexture] = "../tex/sdf.png";
    ray.For(1).map[kRayMapSdf] = "../tex/sdf.png";
    ray.For(1).map[kRayMapNormal] = "../tex/n_ray.png";
    alt.For(1).text[kAltNormal] = "../tex/n_alt.png";
    const int sdf = SharedRole(ShadeMode::Look, kTextSdfTexture), normal = SharedRole(ShadeMode::Look, kTextNormalTexture);

    std::vector<SharedPick> picks = SharedPicks(look, ray, alt, 1, ShadeMode::Alt, sdf, "");
    Check(picks.size() == 1 && picks[0].mode == ShadeMode::Look && picks[0].path == "../tex/sdf.png", "同じ画像は 1 つにまとめる（先のモードの名前で）");
    picks = SharedPicks(look, ray, alt, 1, ShadeMode::Look, normal, "");
    Check(picks.size() == 2 && picks[0].mode == ShadeMode::Ray && picks[1].mode == ShadeMode::Alt, "違う画像は、モードの順にどちらも出す");
    picks = SharedPicks(look, ray, alt, 1, ShadeMode::Alt, normal, "../tex/n_alt.png");
    Check(picks.size() == 1 && picks[0].path == "../tex/n_ray.png", "自分のモードと、今入っている画像は出さない");
    Check(SharedPicks(look, ray, alt, 0, ShadeMode::Alt, sdf, "").empty(), "ほかのグループの画像は出さない");
    Check(SharedPicks(look, ray, alt, 5, ShadeMode::Look, sdf, "").empty() && ray.groups.size() == 2 && alt.groups.size() == 2,
          "無いグループでは何も出さず、グループも足さない");
    Check(SharedPicks(look, ray, alt, 1, ShadeMode::Look, -1, "").empty(), "役目の無い欄では何も出さない");
    Check(std::string(ShadeModeName(ShadeMode::Ray)) == "ray-mmd モード", "モードの名前");

    std::printf(failed == 0 ? "all ok\n" : "%d failed\n", failed);
    return failed == 0 ? 0 : 1;
}
