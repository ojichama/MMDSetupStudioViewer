// PMM（MMD の場面のファイル、第 2 版「Polygon Movie maker 0002」）を書く。
// 並びは MMD の保存（移植の src/io/pmm_save.cpp）と同じ。キーは 0 フレームのものだけを書く
// （モデル・アクセサリ・カメラ・照明を置いた、動きのない場面）。
// 名前と場所は Shift-JIS にする（shift_jis.hpp）。
#pragma once

#include "pmx_names.hpp"

#include <string>
#include <utility>
#include <vector>

namespace mdsviewer {

struct PmmModel {
    PmxForPmm info;   // モデルの中身（ReadPmxForPmm）
    std::string path; // モデルのファイルの場所（UTF-8）
    std::vector<std::pair<std::string, float>> morphValues; // 0 フレームのモーフの値（名前で指す。無い名前は飛ばす）
};

struct PmmAccessory {
    std::string path; // .x の場所（UTF-8）。名前は、ファイル名
};

struct PmmScene {
    std::vector<PmmModel> models;          // 描く順
    std::vector<PmmAccessory> accessories; // 描く順（0 番から）
    // カメラ（MMD の値）: 注視点、回転（ラジアン。x 上下・y 左右・z ひねり）、距離（手前が負。既定 -45）、視野角（度）。
    float cameraTarget[3] = {0.0f, 10.0f, 0.0f};
    float cameraRotation[3] = {0.0f, 0.0f, 0.0f};
    float cameraDistance = -45.0f;
    int fov = 30;
    // 照明（MMD の値）。
    float lightColor[3] = {0.602f, 0.602f, 0.602f}; // MMD の既定（154）
    float lightDirection[3] = {-0.5f, -1.0f, 0.5f};
    // セルフ影（MMD の「セルフ影操作」）: モード（0 なし・1 モード1・2 モード2）と、影の範囲の値（既定 8875 は 0.01125）。
    int selfShadowMode = 1;
    float selfShadowDistance = 0.01125f;
    bool groundShadow = true;
    int renderWidth = 1920, renderHeight = 1080;
};

// PMM のファイルの中身。
std::string WritePmm(const PmmScene& scene);
// ray_controller・空のモデルのモーフの値: ray-mmd の lerp(lerp(low, high, P), 0, M) で value になる P と M。
void RayMorphPair(float value, float low, float high, float& plus, float& minus);

} // namespace mdsviewer
