// AlternativeFull モードの設定: グループ（shader_look のグループと同じ並び）ごとの、AlternativeFull の材質の値。
// 保存はモデルの隣の <モデル名>.alt.txt。書き出しは、AlternativeFull の設定ツールと同じ形の .fx
//（値と #define を並べて、AlternativeFull.fxsub を読み込む。fxsub そのものは、ユーザーの手元のものを使う）。
#pragma once

#include "shader_look.hpp"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace mdsviewer {

enum AltFieldId {
#define ALT_FIELD(name, ...) kAlt##name,
#define ALT_TEXT(...)
#include "alt_fields.inc"
#undef ALT_FIELD
#undef ALT_TEXT
    kAltFieldCount,
    kAltNone = -1,
};
enum AltTextId {
#define ALT_FIELD(...)
#define ALT_TEXT(name, ...) kAlt##name,
#include "alt_fields.inc"
#undef ALT_FIELD
#undef ALT_TEXT
    kAltTextCount,
};
constexpr int kAltTabCount = 8;
extern const char* const kAltTabs[kAltTabCount];

struct AltFieldInfo {
    const char *key, *label;
    char kind; // 'f' 数値、'b' 入切、'i' 番号、'c' 色
    float initial, min, max;
    int tab;
    const char* choices;
    int parent; // この項目が入（0 より大きい）のときだけ使う。無ければ kAltNone
    const char* tip;
};
struct AltTextInfo {
    const char *key, *label;
    int tab;
    const char* define; // .fx の #define の名前。空なら画像ではない文字
    const char* tip;
};
const AltFieldInfo& AltFieldAt(int field);
const AltTextInfo& AltTextAt(int text);

struct AltMaterial {
    float value[kAltFieldCount][3];
    std::string text[kAltTextCount];
    AltMaterial();
    bool On(int field) const { return value[field][0] > 0.5f; }
};

struct AltLook {
    bool enabled = false;
    std::string root;          // AlternativeFull のフォルダ（AlternativeFull.fxsub のある所）
    bool autoExport = false;   // 値を変えたら、自動で書き出す
    bool copyTextures = false; // 書き出すとき、画像を .fx と同じ場所にコピーする
    // MMD では、モデルのモーフと DropHair.x で決まる値（ビューアの絵だけに使う）。
    float fixNormal = 1.0f;         // モーフ「光源法線傾向」
    float biasGain = 0.0f;          // モーフ「影傾向強さ」
    // 2D ドロップシャドウ（書き出す alt/DropHair.x にも入る）。
    std::set<int> dropMaterials;              // 影を落とす材質
    float dropOffset[3] = {0.0f, 0.0f, 0.0f}; // 影の位置
    float dropRate = 1.0f;                    // 光でずらす量（1 で、光の向きの成分の 0.5 倍）
    bool dropLight = true;                    // 光の向きでずらす
    int dropSpace = 0;                        // ずらす向き: 0 世界の XY（DropHair と同じ）、1 カメラから見た向き
    bool dropShow = false;                    // 影の形を絵に出す（保存しない）
    // ExcellentShadow.x の値（ビューアの絵だけに使う。MMD では、アクセサリ操作で同じ値を入れる）。
    float esRotation[3] = {0.0f, 0.0f, 0.0f}; // Rx・Ry・Rz（度）。Rx は影のぼかし。拡張ExcellentShadow では、3 つで光の向き
    float esSize = 1.0f;                      // Si
    bool esBundled = false;                   // AlternativeFull に付いている ExcellentShadow.x を使う（拡張では、いつもこちら）
    // ExShadowSSAO.x の値（ビューアの絵だけに使う）。
    bool ssao = false;                        // 読み込んでいることにする
    float ssaoSize = 1.0f;                    // Si（濃さ）
    float ssaoOffset[2] = {0.0f, 0.0f};       // X（判定強度）・Y（判定減衰度）
    std::vector<AltMaterial> groups;

    // その材質が、2D ドロップシャドウを落とすか（前の版の、グループごとの印も見る）。
    bool DropsShadow(int material, int group) const;
    AltMaterial& For(int group);
    AltMaterial Get(int group) const;
    void Remove(int group);
};

// 拡張ExcellentShadow の、光源へ向かう向き（ExcellentShadow.x の上向き。MMD のアクセサリは Z・X・Y の順に回す）。
void AltSecondLight(const float rotation[3], float out[3]);
AltLook ParseAltLook(const std::string& text);
std::string FormatAltLook(const AltLook& look);
std::string AltPathFor(const std::string& modelPath);
// シェーディングヒントが空のときに使う画像（AlternativeFull の標準）。root が空なら空。
std::string AltDefaultHint(const std::string& root);

// 顔の向きを読むボーンの名前。
std::string AltSdfBone(const AltMaterial& material);
// AlternativeFull.fxsub の中身（MME が読む形のまま）に、顔の SDF 影を足す。足す場所が見つからなければ false。
bool PatchAltForSdf(const std::string& fxsub, std::string& out);
// AlternativeFull の材質の .fx の中身（UTF-8・LF）。include は AlternativeFull.fxsub の場所（.fx から見た場所。
// MME のコンパイラは、ドライブ名から始まる場所の include を読めない）。
std::string BuildAltFx(const AltMaterial& material, const std::string& include);
// 設定ツールが書いた .fx から値を読む。AlternativeFull の .fx でなければ false（out は変えない）。画像の場所は書いてあるまま。
bool ReadAltFx(const std::string& text, AltMaterial& out);
// {モデルのフォルダから見た場所: 中身（UTF-8・LF）}。alt/<グループ>.fx、<stem>.emd、（ドロップシャドウを使うとき）alt/DropHair.x と、
// その影の形を描く .fx。modelFile はモデルのファイル名（空なら <stem>.pmx）。
std::map<std::string, std::string> BuildAltFiles(const Look& look, const AltLook& alt, int materialCount, const std::string& stem,
                                                 const std::string& modelFile = {});
struct AltWriteResult {
    bool ok = false;
    std::string message;
};
// modelPath の隣へ書き出す。AlternativeFull.fxsub と、それが読む .fx は、root から alt フォルダへ写す。
AltWriteResult WriteAltFiles(const Look& look, const AltLook& alt, const std::vector<std::string>& materialNames, const std::string& modelPath);

} // namespace mdsviewer
