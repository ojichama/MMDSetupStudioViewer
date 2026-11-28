#include "bone_filter.hpp"

namespace mdsviewer {

std::vector<std::uint8_t> ThinBoneMask(const std::vector<mdssim::BoneInfo>& bones) {
    std::vector<std::uint8_t> mask(bones.size(), 0);
    bool any = false;
    for (std::size_t i = 0; i < bones.size(); ++i) {
        // 物理で動くボーン（髪・裾・アクセサリ）は数が多いうえ、骨格の確認には要らない。
        if (bones[i].inDisplayFrame && !bones[i].physics) {
            mask[i] = 1;
            any = true;
        }
    }
    if (!any)
        mask.clear(); // 表示枠が無いモデルで何も出ないと困る
    return mask;
}

} // namespace mdsviewer
