// ray モード（ray-mmd と同じ見え方で描く）の、空の画像と材質の値。
// 空の画像は、ray-mmd の Skybox のフォルダにあるもの（skybox.dds・skydiff_hdr.dds・skyspec_hdr.dds）と、
// shader/textures/BRDF.tga をそのまま読む。ビューアには入れて配らない（ray-mmd の置き場所を指してもらう）。
#pragma once

#include <SDL3/SDL.h>

#include <cstdint>
#include <string>
#include <vector>

namespace mdsviewer {

// 絵を、横が limit 以下になるまで半分ずつに縮める（2×2 の平均）。大きさは width・height に入る。
// 8k の空の画像は、そのままだと GPU のメモリを 100 MB 以上使うので縮める。
std::vector<std::uint8_t> ShrinkRgba(const std::vector<std::uint8_t>& rgba, std::uint32_t& width, std::uint32_t& height,
                                     std::uint32_t limit);

// DDS（圧縮なし・1 画素 4 バイト）の中身。levels[0] がいちばん大きい絵で、後ろほど半分ずつ小さい。
struct DdsImage {
    std::uint32_t width = 0, height = 0;
    std::vector<std::vector<std::uint8_t>> levels; // RGBA（上の行から）
};
// 読めなければ levels が空で、error に理由。
DdsImage ParseDds(const void* bytes, std::size_t size, std::string& error);

// 材質で使える画像（ノーマルマップと、質感のマップ）。
enum RayMapSlot {
    kRayMapNormal,     // ノーマルマップ
    kRayMapNormalSub,  // 細部のノーマルマップ（重ねる）
    kRayMapSmoothness, // なめらかさ（赤を読む）
    kRayMapMetalness,  // 金属らしさ（赤を読む）
    kRayMapOcclusion,  // 陰（白で陰なし、黒で陰。赤を読む）
    kRayMapEmissive,   // 光る所（色）
    kRayMapSdf,        // 顔の SDF 影（光の向きごとの、影の境目を描いた画像。ray-mmd には無い枠）
    kRayMapCount,
};

// ray-mmd の材質の値（材質の .fx に書く値と同じ意味）。
struct RayMaterial {
    // 画像の場所（書き出す .fx のフォルダから見た場所。空なら使わない）と、繰り返しの数。
    std::string map[kRayMapCount];
    float mapLoop[kRayMapCount] = {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
    float normalScale[2] = {1.0f, 1.0f}; // ノーマルマップの強さ（主・細部）
    int smoothnessMapType = 0;           // なめらかさの画像の中身: 0 なめらかさ、1 粗さ（平方根で直す）、2 粗さ（1 から引く）
    // 顔の SDF 影。光が顔の横へ回るほど、画像の値が小さい所から影になる。結果は「陰」に掛かる
    //（質感の種類をトーンにして影のかたさを 0 にすると、影の形が SDF だけで決まる）。
    float sdfSoft = 0.02f; // 境目のやわらかさ
    bool sdfFlip = false;  // 左右を入れ替える（画像が逆向きに描いてあるとき）
    int sdfType = 0;       // 画像の中身: 0 赤（左右は鏡写しで読む）、1 赤と緑の平均（値を 2 つに分けて入れた画像）

    float albedo[3] = {1.0f, 1.0f, 1.0f}; // 色に掛ける値
    float smoothness = 0.0f;              // なめらかさ
    float metalness = 0.0f;               // 金属らしさ
    float specular = 0.5f;                // 反射の強さ（0.5 がふつう）
    int kind = 0;                         // 質感の種類（CUSTOM_ENABLE の番号。1 肌、5 布、6 クリアコート…）
    float customA = 0.0f;                 // 種類ごとの値 A
    float customB[3] = {0.0f, 0.0f, 0.0f}; // 種類ごとの値 B
    float emissive[3] = {0.0f, 0.0f, 0.0f}; // 光る色
    float emissiveIntensity = 1.0f;
    // 影を落とすか。ray-mmd では、材質の .fx ではなく、MME の PSSM1〜PSSM4 タブのチェックで決まる
    //（切ったグループは、割り当て.txt に「外すもの」として出る）。顔を SDF の影だけにするときは、顔と前髪で切る。
    bool castShadow = true;
    // MME の Main タブに当てる .fx（ray-mmd の Main フォルダの kRayMains の番号）。透明な所の扱いが変わる。
    int mainFx = 0;
};

// 場面の値（ray_controller の既定と同じ）。
struct RayScene {
    float exposure = 2.0f;     // 露出（Exposure の既定）
    float sunIntensity = 1.0f; // 照明の強さ（SunLight の既定）
    float envDiffuse = 1.0f;   // 空の明かりの強さ（EnvDiffLight の既定）
    float envSpecular = 1.0f;  // 空の映り込みの強さ（EnvSpecLight の既定）
    float envSss = 1.0f;       // 肌へ透ける空の光の強さ（EnvSSSLight の既定）
    float shadowColor[3] = {0.0f, 0.0f, 0.0f}; // 影に足す色（ray_controller の SunShadowR+・G+・B+。黒で足さない）
};

// 空の画像（GPU のテクスチャ）。
struct RayEnv {
    SDL_GPUTexture* skybox = nullptr;
    SDL_GPUTexture* diffuse = nullptr;
    SDL_GPUTexture* specular = nullptr;
    SDL_GPUTexture* brdf = nullptr;
    int specularLevels = 1; // 映り込みの画像の、縮小版の数
    bool skyRgbt = true;    // 空の画像が RGBT で入っているか（skybox.dds）。skybox.hdr は、そのままの色
    bool Ready() const { return skybox != nullptr && diffuse != nullptr && specular != nullptr && brdf != nullptr; }
};
// rayRoot は ray-mmd のフォルダ、sky はその Skybox の中のフォルダの名前。読めなければ false で、error に理由。
bool LoadRayEnv(SDL_GPUDevice* device, const std::string& rayRoot, const std::string& sky, RayEnv& env, std::string& error);
void ReleaseRayEnv(SDL_GPUDevice* device, RayEnv& env);

} // namespace mdsviewer
