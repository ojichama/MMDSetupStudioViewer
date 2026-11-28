// 照明の向き。横（yaw）と高さ（pitch）の角度で持ち、MMD の照明の値（X, Y, Z）との行き来ができる。
// 見た目を確かめるためのもので、.fx には入らない（MMD では MMD の照明が効く）。
#pragma once

namespace mdsviewer {

struct LightVector {
    float x, y, z;
};

class LightRig {
public:
    // 横: 0 でモデルの正面から、＋で画面の右（X の＋側）から。-180〜180。
    // 高さ: 0 で水平、90 で真上から。-89〜89。
    float Yaw() const { return yaw_; }
    float Pitch() const { return pitch_; }
    void Set(float yaw, float pitch);
    void Rotate(float yawDegrees, float pitchDegrees) { Set(yaw_ + yawDegrees, pitch_ + pitchDegrees); }
    void Reset(); // MMD の既定（-0.5, -1.0, +0.5）へ。自動の回転も止める
    bool IsDefault() const { return default_; }

    // 自動で横に回す。
    bool spinning = false;
    float spinDegreesPerSecond = 45.0f;
    void Advance(float seconds);

    LightVector Direction() const; // 光の進む向き（既定なら MMD の値そのもの）
    LightVector ToLight() const;   // 光源へ向かう向き（長さ 1）
    // MMD の照明の X・Y・Z の欄に入れる値（いちばん大きい成分を 1 にそろえる。範囲は -1〜1）。
    LightVector MmdValues() const;

private:
    float yaw_ = kDefaultYaw, pitch_ = kDefaultPitch;
    bool default_ = true;
    static constexpr float kDefaultYaw = 45.0f, kDefaultPitch = 54.7356f;
};

} // namespace mdsviewer
