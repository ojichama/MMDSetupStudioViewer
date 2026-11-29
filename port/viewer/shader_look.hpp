// モデルの見た目の調整（「シェーダー」カードの値）。材質をグループに分け、グループごとに値を持つ。
// 保存はモデルの隣の <モデル名>.look.txt。Blender のアドオン（fx_shader.py）がこれを読んで、
// MMD＋MME 用の .fx を書き出す。
//
// look.txt の決まり（アドオンの fx_shader.py と同じ。変えるときは両方）:
//   1 行 1 つの「名前=値」。[group] でグループが始まり、[materials] のあとは「材質=グループ」。
//   数値は小数 3 桁、色は「r,g,b」。知らない行は飛ばし、範囲の外は丸める。
//   先頭のグループ（0 番）が既定で、割り当ての無い材質はここに入る。
#pragma once

#include <map>
#include <string>
#include <utility>
#include <vector>

namespace mdsviewer {

// 数値・色・入切・番号の項目。並びは look.txt に書く順（アドオンの FIELDS と同じ）。
// 表（look_fields.inc）は tools/gen_fx_templates.py がアドオンから作る。
#define LOOK_TEXT(...)
#define LOOK_FIELD(id, ...) kLook##id,
enum LookField {
#include "look_fields.inc"
    kLookFieldCount,
};
#undef LOOK_FIELD
#undef LOOK_TEXT
// 文字の項目（画像の場所・モーフの名前）。
#define LOOK_FIELD(...)
#define LOOK_TEXT(id, ...) kText##id,
enum LookText {
#include "look_fields.inc"
    kLookTextCount,
};
#undef LOOK_FIELD
#undef LOOK_TEXT
#include "look_data.inc"

struct LookFieldInfo {
    const char* key;   // look.txt に書く名前
    const char* label; // 画面に出す名前
    char kind;         // 'f' 数値、'c' 色、'b' 入切、'i' 番号
    float initial[3];
    float min, max;
    int slot;            // シェーダーへ渡す場所（float の番号。色は 3 つ続く）
    const char* choices; // 番号の項目で選ぶもの（| 区切り）。ほかは空
    bool surface;        // 質感の項目（素材のひな形で戻す）
};
const LookFieldInfo& LookFieldAt(int field);
// ビューアの絵に出ない項目（.fx にだけ効く。画面で断る）。

// 画像の数 kLookImageCount は look_data.inc にある（文字だけの項目を除いた数）

struct LookTextInfo {
    const char* key;
    const char* label;
    bool image;  // 画像の場所（fx フォルダから見た場所）。false ならただの文字
    bool repeat; // 繰り返して貼る画像か
    int slot;    // シェーダーへ渡す場所（入っていれば 1）
};
const LookTextInfo& LookTextAt(int text);

struct LookGroup {
    std::string name;
    float value[kLookFieldCount][3]; // 数値・入切・番号は [0] だけ使う
    std::string text[kLookTextCount];

    // 見せない（落とす影の形だけに使う）グループか。
    bool Hidden() const { return value[kLookFakeHide][0] > 0.5f; }
    // 落とす影を落とす側か。見せないグループは、影の形だけに使うので、いつも落とす側。
    bool Casts() const { return value[kLookFakeCast][0] > 0.5f || Hidden(); }
};
// 画像を入れたときに、その画像が絵に出る値にする（金属度・粗さの画像だけ。もう決めてある値は変えない）。
void PrepareForImage(LookGroup& group, int text);
LookGroup DefaultLookGroup(const std::string& name = "既定");

// 項目の番号は LookField、文字の項目は ~LookText。
// fields の項目を既定に戻す（文字の項目は空にする）。値が変わったら true。
bool ResetLook(LookGroup& group, const std::vector<int>& fields);

// 髪ごしに眉・目を見せる働きでの、材質の役。
enum class ThroughRole {
    Occluder, // どちらでもない（顔・手など）: 手前に来た所では、目を隠す
    Hair,     // 髪: 眉・目のマスクを混ぜて描く
    Shown,    // 見せる側（眉・目）: マスクに色を描く
};

// 顔の向きを読むボーンの名前（書いてなければ「頭」）。顔の SDF 影も瞳の奥行きも使わないグループでは空。
constexpr char kSdfBone[] = "頭";
std::string HeadBone(const LookGroup& group);
// 落とす影の画像の決まりごと（.fx の FAKE_RANGE・FAKE_SIZE と同じ）:
// 頭のボーンのまわり ±kFakeRange（MMD の長さ）を、顔の正面から平行に見た、一辺 kFakeSize 画素の絵。
constexpr float kFakeRange = 3.0f;
// 見せない材質（影の板）の形を、手前に置く長さ。顔のすぐ前の板が、受ける側の「手前とみなす距離」で消えないように。
constexpr float kFakeNear = 0.1f;
// 落とす影の形を描くとき、アルファがこれより薄い所は描かない（.fx の fake_limit と同じ。見せない材質は 0.01）。
constexpr float kFakeLimit = 0.3f, kFakeLimitHidden = 0.01f;
constexpr int kFakeSize = 4096;

ThroughRole RoleOfGroup(const LookGroup& group); // 両方入れたグループは髪として扱う

struct Look {
    bool enabled = false;            // 入れると、ビューアの絵が調整した見た目になる
    std::vector<LookGroup> groups;   // 必ず 1 つ以上（先頭が既定）
    std::map<int, int> materials;    // 材質の番号 → グループの番号（既定の 0 は持たない）

    Look() : groups{DefaultLookGroup()} {}
    int GroupOf(int material) const;
    ThroughRole RoleOf(int material) const;
    // 髪と見せる側の両方に材質があるか（無ければ、髪ごしの働きは何もしない）。
    bool UsesThrough(int materialCount) const;
    // 髪の落とす影を受けるグループのうち、番号のいちばん小さいもの（ずらす量を決める）。
    // 影を落とす側と受ける側の両方に材質があるときだけ、番号を返す。無ければ -1（fx_shader.py の _fake_source と同じ）。
    int FakeSource(int materialCount) const;
    // 落とす影の基準にするグループ（その頭のボーンを使う）: 影を落とすグループのうち、番号のいちばん小さいもの
    //（既定のグループは最後）。無ければ -1。
    int FakeFrame(int materialCount) const;
    // 材質をグループへ入れる（0 なら既定へ戻す）。無いグループなら何もしない。
    void Assign(int material, int group);
    // グループを消す。入っていた材質は既定へ戻り、後ろのグループは 1 つずつ前へ詰まる。
    // 既定（0）は消せない。
    void RemoveGroup(int group);
};

Look ParseLook(const std::string& text);
std::string FormatLook(const Look& look);

// 画像の場所（fx フォルダから見た場所）を、モデルの場所からの実際のパスにする。空なら空。
std::string LookImagePath(const std::string& modelPath, const std::string& image);
// 画像の実際のパスを、fx フォルダから見た場所にする（書き出し・look.txt に入れる形）。
std::string LookImageFromPath(const std::string& modelPath, const std::string& path);

// シェーダーへ渡す並び（float が kLookDataVectors × 4 個）に詰める。
void FillLookData(const LookGroup& group, float* out);

// <モデルのパス>.pmx → <モデルのパス>.look.txt（拡張子を取り替える）。
std::string LookPathFor(const std::string& modelPath);

} // namespace mdsviewer
