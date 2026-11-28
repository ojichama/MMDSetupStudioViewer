// ボーンの表示の間引き（PMXE 風）。画面（ImGui）に依らないので、単体で試せる。
#pragma once
#include "sim_session.hpp"

#include <cstdint>
#include <vector>

namespace mdsviewer {

// 表示枠に載っていて、物理で動かないボーンだけを 1 にする（Win32 版と同じ決まり）。
// そういうボーンが 1 本も無いモデルでは、空の列を返す（＝全部出す、の意味）。
std::vector<std::uint8_t> ThinBoneMask(const std::vector<mdssim::BoneInfo>& bones);

} // namespace mdsviewer
