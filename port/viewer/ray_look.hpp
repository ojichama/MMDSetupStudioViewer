// ray モードの設定: 場面の値と、グループ（shader_look のグループと同じ並び）ごとの ray-mmd の材質の値。
// 保存はモデルの隣の <モデル名>.ray.txt。書き出しは、ray-mmd の MaterialMap に当てる材質の .fx。
#pragma once

#include "ray_env.hpp"
#include "shader_look.hpp"

#include <map>
#include <string>
#include <vector>

namespace mdsviewer {

// 質感の種類（ray-mmd の CUSTOM_ENABLE）。画面に出す名前と、保存する名前、番号。
struct RayKind {
    const char* label;
    const char* key;
    int id;
};
extern const RayKind kRayKinds[];
extern const int kRayKindCount;

// 画像の項目の、画面に出す名前・保存する名前・.fx の #define の名前・繰り返しの定数の名前と型。
struct RayMapInfo {
    const char* label;
    const char* key;
    const char* define; // 「NORMAL」なら NORMAL_MAP_FROM・NORMAL_MAP_FILE
    const char* loop;   // 「normalMapLoopNum」
    bool loop2;         // 繰り返しの定数が float2 か
    const char* tip;
};
extern const RayMapInfo kRayMaps[kRayMapCount];

// Main タブの .fx（ray-mmd の Main フォルダ）。ray では、透明かどうかは MaterialMap の .fx が決め、
// Main は「透けた所の奥に見える絵」（MMD がふつうに描く絵。空など）にこの材質を描くかだけを決める。
// なので、ビューアの絵は main.fx の前提のまま変えない。
struct RayMainInfo {
    const char* file;
    const char* tip;
};
constexpr int kRayMainCount = 5;
extern const RayMainInfo kRayMains[kRayMainCount];

struct RayLook {
    bool enabled = false;                    // ray モードで描くか
    std::string root;                        // ray-mmd のフォルダ
    std::string sky = "Helipad GoldenHour";  // その Skybox の中のフォルダの名前
    RayScene scene;
    std::vector<RayMaterial> groups;         // shader_look のグループと同じ番号

    RayMaterial& For(int group);             // 無ければ、既定の値で足す
    RayMaterial Get(int group) const;        // 無ければ、既定の値
    void Remove(int group);                  // グループを消したとき（後ろを詰める）
};

RayLook ParseRayLook(const std::string& text);
std::string FormatRayLook(const RayLook& look);
std::string RayPathFor(const std::string& modelPath);

// 質感の種類を替える。値 A・B は、種類ごとに意味が違うので、その種類で絵が出る値にする
//（0 のままだと、セルは影が出ず、肌は透けない）。「ふつう」と「発光」では 0 に戻す。
void SetRayKind(RayMaterial& material, int kind);

// ray-mmd の材質の .fx（手持ちの Toon の材質など）から、値を読む。材質の .fx でなければ false（out は変えない）。
// 読むのは、色に掛ける値・なめらかさ・金属・反射・質感の種類・値 A・B・発光と、画像（場所を書いてある設定だけ）。
// 画像の場所は、その .fx に書いてあるまま入る（その .fx のフォルダから見た場所）。
bool ReadRayMaterialFx(const std::string& text, RayMaterial& out);

// ray-mmd の材質の .fx の中身（値と #define を並べて、最後に共通の部品 include を読み込む）。
// 顔の SDF 影を使う材質は、include の代わりに、同じフォルダの material_common_sdf.fxsub を読み込む。
std::string BuildRayMaterialFx(const RayMaterial& material, const std::string& include);
// ray-mmd の共通の部品（Materials/material_common_2.0.fxsub の中身。MME が読む形のまま）に、顔の SDF 影を足す。
// 陰を決めている行が見つからなければ false（ray-mmd の版が違う）。
bool PatchRayCommonForSdf(const std::string& common, std::string& out);
// {モデルのフォルダから見た場所: 中身}。ray/<グループ>.fx と ray/割り当て.txt（UTF-8・LF）。
// 顔の SDF 影を使うグループがあって、common（ray-mmd の共通の部品の中身）に足せたときは、
// ray/material_common_sdf.fxsub（MME が読む形のまま）も入る。
std::map<std::string, std::string> BuildRayFiles(const Look& look, const RayLook& ray, const std::vector<std::string>& materialNames,
                                                 const std::string& common = std::string());
// グループごとの .fx の名前（拡張子なし。BuildRayFiles が ray/<名前>.fx に書くもの）。材質のあるグループと 0 番。
std::map<int, std::string> RayFxStems(const Look& look, int materialCount);

struct RayWriteResult {
    bool ok = false;
    std::string message;
};
// modelPath の隣の ray フォルダへ書き出す。
RayWriteResult WriteRayFiles(const Look& look, const RayLook& ray, const std::vector<std::string>& materialNames,
                             const std::string& modelPath);

// root の Skybox の中で、空の画像（texture の skybox.dds か skybox.hdr と、空の明かりの画像）のあるフォルダの名前。
std::vector<std::string> ListRaySkies(const std::string& root);

} // namespace mdsviewer
