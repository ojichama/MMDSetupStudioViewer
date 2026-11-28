// ray モードの場面を、MMD の場面（.pmm）と MME の割り当て（.emm）にする。
// 中身: モデル、ray_controller.pmx、選んだ空のモデル（Skybox の中）、ray.x。カメラと照明はビューアと同じにし、
// 露出・照明の強さ・空の明かりなどは、ray_controller と空のモデルのモーフの値にする。
// 割り当て: Main タブ（モデルは none、空は空の .fx）、MaterialMap（材質ごとに、書き出した ray フォルダの .fx）、
// EnvLightMap（空に、空の明かりの .fx）、PSSM1〜4（影を落とさない材質のチェックを外す）。ほかは ray-mmd の既定のまま。
#pragma once

#include "pmm_writer.hpp"
#include "ray_look.hpp"
#include "shader_look.hpp"

#include <map>
#include <string>
#include <vector>

namespace mdsviewer {

// ray-mmd のフォルダの中の、使うファイル（場所は UTF-8）。
struct RayParts {
    std::string rayX, controller;     // ray.x・ray_controller.pmx
    std::string sky, skyFx, skyLight; // 空のモデルと、その Main タブ・EnvLightMap タブの .fx
    std::string mainFolder;           // Main フォルダ（main.fx・main_ex_*.fx のある所）
    std::string message;              // 足りないものがあれば、その説明（空なら全部ある）
};
// root は ray-mmd のフォルダ、sky は Skybox の中のフォルダの名前。ファイルの有無は exists で調べる。
RayParts FindRayParts(const std::string& root, const std::string& sky,
                      const std::vector<std::string>& skyFiles, bool (*exists)(const std::string&));

struct RayEmmInput {
    std::string model;                        // モデルの場所
    RayParts parts;
    std::vector<std::string> materialFx;      // 材質ごとの .fx の場所（MaterialMap）
    std::vector<bool> castShadow;             // 材質ごとに、影を落とすか（PSSM1〜4）
    std::vector<std::string> mainFx;          // 材質ごとの Main タブの .fx の場所（空なら、モデルは none）
};
// .emm の中身（UTF-8、改行は CRLF）。オブジェクトの番号は Acs1 = ray.x、Pmd2 = モデル、Pmd3 = ray_controller、Pmd4 = 空。
std::string BuildRayEmm(const RayEmmInput& input);

struct RayPmmRequest {
    const Look* look = nullptr;
    const RayLook* ray = nullptr;
    int materialCount = 0;
    std::string modelPath;
    // カメラと照明（MMD の値。PmmScene と同じ意味）。
    float cameraTarget[3] = {0.0f, 10.0f, 0.0f};
    float cameraRotation[3] = {0.0f, 0.0f, 0.0f};
    float cameraDistance = -45.0f;
    int fov = 30;
    float lightDirection[3] = {-0.5f, -1.0f, 0.5f};
};
struct RayPmmResult {
    bool ok = false;
    std::string message;
    std::string pmmPath;
};
// モデルの隣に <モデル名>_ray.pmm と <モデル名>_ray.emm を書く。材質の .fx は、先に WriteRayFiles で書いておく。
RayPmmResult WriteRayPmm(const RayPmmRequest& request);

// ray_controller と空のモデルの、モーフの値（ray-mmd の換算の逆）。
std::vector<std::pair<std::string, float>> RayControllerMorphs(const RayScene& scene);
std::vector<std::pair<std::string, float>> RaySkyMorphs(const RayScene& scene);

} // namespace mdsviewer
