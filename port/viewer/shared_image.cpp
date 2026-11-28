#include "shared_image.hpp"

#include <algorithm>

namespace mdsviewer {

namespace {

// 役目ごとの、各モードの欄（-1 はそのモードに無い）。
struct RoleSlots {
    int look, ray, alt;
};
// 金属度は、ray-mmd が赤を読むのに対して、調整した見た目は読む色を選べる。同じ画像を入れて、色は欄の設定で決める。
const RoleSlots kRoles[] = {
    {kTextSdfTexture, kRayMapSdf, kAltSdf},          // SDF マップ
    {kTextNormalTexture, kRayMapNormal, kAltNormal}, // ノーマルマップ
    {kTextDetailTexture, kRayMapNormalSub, -1},      // 細部のノーマルマップ
    {kTextHintTexture, -1, kAltHint},                // ヒント画像（左が影、右が光）
    {kTextShadowTexture, -1, kAltShadowTexture},     // 影色のテクスチャ
    {kTextMetalTexture, kRayMapMetalness, -1},       // 金属度のマップ
};
constexpr int kRoleCount = static_cast<int>(sizeof kRoles / sizeof kRoles[0]);

int SlotOf(const RoleSlots& role, ShadeMode mode) {
    return mode == ShadeMode::Look ? role.look : mode == ShadeMode::Ray ? role.ray : role.alt;
}

// group の、そのモードの欄の画像。グループや欄が無ければ空。
std::string ImageOf(const Look& look, const RayLook& ray, const AltLook& alt, int group, ShadeMode mode, int slot) {
    if (slot < 0 || group < 0)
        return std::string();
    const std::size_t at = static_cast<std::size_t>(group);
    switch (mode) {
    case ShadeMode::Look:
        return at < look.groups.size() ? look.groups[at].text[slot] : std::string();
    case ShadeMode::Ray:
        return at < ray.groups.size() ? ray.groups[at].map[slot] : std::string();
    case ShadeMode::Alt:
        return at < alt.groups.size() ? alt.groups[at].text[slot] : std::string();
    }
    return std::string();
}

} // namespace

int SharedRole(ShadeMode mode, int slot) {
    if (slot < 0)
        return -1;
    for (int i = 0; i < kRoleCount; ++i)
        if (SlotOf(kRoles[i], mode) == slot)
            return i;
    return -1;
}

std::vector<SharedPick> SharedPicks(const Look& look, const RayLook& ray, const AltLook& alt, int group, ShadeMode mode,
                                    int role, const std::string& current) {
    std::vector<SharedPick> picks;
    if (role < 0 || role >= kRoleCount)
        return picks;
    for (ShadeMode other : {ShadeMode::Look, ShadeMode::Ray, ShadeMode::Alt}) {
        if (other == mode)
            continue;
        const std::string path = ImageOf(look, ray, alt, group, other, SlotOf(kRoles[role], other));
        if (path.empty() || path == current ||
            std::any_of(picks.begin(), picks.end(), [&](const SharedPick& p) { return p.path == path; }))
            continue;
        picks.push_back({other, path});
    }
    return picks;
}

const char* ShadeModeName(ShadeMode mode) {
    return mode == ShadeMode::Look ? "調整した見た目" : mode == ShadeMode::Ray ? "ray-mmd モード" : "AlternativeFull モード";
}

} // namespace mdsviewer
