#include "light_rig.hpp"

#include <algorithm>
#include <cmath>

namespace mdsviewer {

namespace {
constexpr float kRadian = 3.14159265f / 180.0f;
constexpr LightVector kMmdDefault{-0.5f, -1.0f, 0.5f};
} // namespace

void LightRig::Set(float yaw, float pitch) {
    yaw = std::fmod(yaw, 360.0f);
    yaw_ = yaw > 180.0f ? yaw - 360.0f : (yaw < -180.0f ? yaw + 360.0f : yaw);
    pitch_ = std::clamp(pitch, -89.0f, 89.0f);
    default_ = false;
}

void LightRig::Reset() {
    yaw_ = kDefaultYaw;
    pitch_ = kDefaultPitch;
    default_ = true;
    spinning = false;
}

void LightRig::Advance(float seconds) {
    if (spinning)
        Rotate(spinDegreesPerSecond * seconds, 0.0f);
}

LightVector LightRig::ToLight() const {
    const LightVector d = Direction();
    const float length = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    return {-d.x / length, -d.y / length, -d.z / length};
}

LightVector LightRig::Direction() const {
    if (default_)
        return kMmdDefault; // 既定の絵が、角度の丸めで少しも変わらないように
    const float flat = std::cos(pitch_ * kRadian);
    return {-std::sin(yaw_ * kRadian) * flat, -std::sin(pitch_ * kRadian), std::cos(yaw_ * kRadian) * flat};
}

LightVector LightRig::MmdValues() const {
    const LightVector d = Direction();
    const float largest = std::max({std::fabs(d.x), std::fabs(d.y), std::fabs(d.z)});
    return {d.x / largest, d.y / largest, d.z / largest};
}

} // namespace mdsviewer
