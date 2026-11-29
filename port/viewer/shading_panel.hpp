// 「シェーディング」の画面（メインと切り替えて使う）のカード一式。
//   左: 照明 / グループと材質 / 書き出し    右: 開いているグループの値（見出しごとに折りたためる）
// カードの並びと折りたたみは、メインとは別に覚える（Format / Parse）。
#pragma once

#include "alt_look.hpp"
#include "card_dock.hpp"
#include "hint_editor.hpp"
#include "light_rig.hpp"
#include "material_view.hpp"
#include "ray_look.hpp"
#include "self_shadow.hpp"
#include "shader_look.hpp"
#include "sim_session.hpp"

#include <array>
#include <string>
#include <vector>

namespace mdsviewer {

class ShadingPanel {
public:
    ShadingPanel();

    mdsui::CardDock& Dock() { return dock_; }
    void SelectGroup(int group) { group_ = group; } // 別のモデルを開いたときに 0 へ
    int Group() const { return group_; }

    struct Scene {
        Look& look;
        LightRig& light;
        const std::vector<mdssim::MeshMaterial>& materials;
        const std::vector<std::string>& materialNames; // 読めなければ空（テクスチャ名を出す）
        const std::string& modelPath;
        const std::string& exportMessage; // 前の書き出しの結果（無ければ空）
        const mdssim::MeshView& mesh;     // 瞳の場所を合わせるときに UV を読む
        SelfShadow& shadow;
        RayLook& ray;                   // ray モード（ray-mmd と同じ見え方）の設定
        const std::string& rayMessage;  // 空の画像の読み込みや、書き出しの結果（無ければ空）
        bool rayAvailable;              // この環境で ray モードが使えるか（シェーダーがあるか）
        MaterialView& view;             // 材質の表示・非表示（ビューアの中だけ）
        AltLook& alt;                   // AlternativeFull モードの設定
        const std::string& altMessage;  // その .fx の読み込みや、書き出しの結果（無ければ空）
        bool altAvailable;              // この環境で AlternativeFull モードが使えるか
    };
    struct Events {
        bool lookChanged = false;
        bool shadowChanged = false; // セルフシャドウのモードか影範囲が変わった
        bool layoutChanged = false; // 折りたたみが変わった
        bool exportHere = false;    // 開いているモデルの隣へ
        bool exportAs = false;      // 場所を選んで
        bool pickImage = false;     // 画像を選ぶ窓を開く（結果は SetImage へ）
        bool rayChanged = false;    // ray モードの設定が変わった
        bool rayExport = false;     // ray-mmd 用の材質 .fx を書き出す
        bool rayPmm = false;        // 材質 .fx を書き出し、MMD の場面（.pmm と .emm）も作る
        bool rayPickFx = false;     // 材質の .fx を選ぶ窓を開く（その値を、開いているグループへ読み込む）
        bool altChanged = false;    // AlternativeFull モードの設定が変わった
        bool altExport = false;     // AlternativeFull の .fx と .emd を書き出す
        bool altPickFx = false;     // .fx を選ぶ窓を開く（その値を、開いているグループへ読み込む）
        bool altPickRoot = false;   // AlternativeFull.fxsub を選ぶ窓を開く
        // 作っているヒント画像の、いまの画素（空なら、変わっていない）。絵へすぐ出すために渡す。
        std::string hintPath;
        std::vector<std::uint8_t> hintPixels;
        int altPickText = -1;       // 0 以上なら、その番号（AltTextId）の画像を選ぶ窓を開く
        int rayPickMap = -1;        // 0 以上なら、その番号（RayMapSlot）の画像を選ぶ窓を開く
    };
    // 全部のカードを描く（dock の Arrange のあとに呼ぶ）。
    Events Draw(const Scene& scene);

    // 「選ぶ...」を押した項目に、選ばれた画像の場所を入れる。
    bool SetImage(Look& look, const std::string& image);

    std::string Format() const;
    void Parse(const std::string& text);

private:
    void DrawLight(LightRig& light, SelfShadow& shadow, Events& events);
    void DrawGroups(const Scene& scene, Events& events);
    void DrawExport(const Scene& scene, Events& events);
    void DrawValues(const Scene& scene, Events& events);
    void DrawSections(const Scene& scene, LookGroup& group, Events& events);
    void DrawRay(const Scene& scene, Events& events);
    void DrawAlt(const Scene& scene, Events& events);
    void DrawGroupClip(const Scene& scene, Events& events);
    // 作っているヒント画像・ランプ画像。
    struct HintMaker {
        std::string file = "?"; // 調べた画像
        bool own = false, dirty = false; // ここで作った画像か、まだ書いていないか
        HintRamp ramp;
        mdsui::HintEditState edit;
        std::string message;
    };
    // ヒント画像・ランプ画像を作る・直す所。text は画像の場所（alt・fx フォルダから見た場所）。text が変わったら true。
    bool DrawHintMaker(const Scene& scene, std::string& text, const std::string& fallback, mdsui::HintKind kind, float full, Events& events);
    void SaveHint(HintMaker& maker, Events& events);
    void DrawAltShadowSystem(const Scene& scene, const AltMaterial& m, float full, Events& events);
    void DrawAltDrop(const Scene& scene, AltMaterial& m, float full, Events& events);
    void DrawAltHint(const Scene& scene, const AltMaterial& material, float full);
    // グループの瞳の材質の UV から、瞳の中心・半径を入れる。できなければ false。
    bool FitEye(const Scene& scene, LookGroup& group);
    void DrawField(LookGroup& group, int field, float full, float labelWidth, Events& events);
    void DrawText(LookGroup& group, int text, float full, float labelWidth, Events& events);
    void DrawPresets(const Scene& scene, LookGroup& group, Events& events);
    bool Section(int index, const char* label, bool changed, Events& events);
    void ClipMenu(const char* id, LookGroup& group, const std::vector<int>& fields, const char* copy, const char* paste,
                  Events& events);

    mdsui::CardDock dock_;
    const Scene* scene_ = nullptr; // いま描いている Draw の中身（Draw の間だけ使う）
    int group_ = 0;
    std::vector<bool> open_;         // 見出しごとに、開いているか
    std::string skyRoot_;            // 空の一覧を調べた、ray-mmd のフォルダ
    std::vector<std::string> skies_; // その Skybox の中の、空のフォルダの名前
    int imageGroup_ = 0, imageText_ = -1; // 画像を選んでいる項目
    std::string modelPath_;
    // 作っているヒント画像（AlternativeFull のヒント・影のなりやすさマップ）と、ランプ画像。
    // ランプ画像は、影のなりやすさマップと同じ見出しに並ぶので、別に持つ。
    HintMaker hintMaker_, rampMaker_;
    bool groupPasteHovered_ = false, groupCanPaste_ = false; // 「貼り付け」に重ねているか、貼れる値か
    int altTab_ = 0;                  // AlternativeFull モードの、開いているタブ
    std::string hintPath_ = "?";      // 読んであるヒント画像（下の列の元）
    std::vector<std::array<float, 4>> hint_; // いちばん上の行。読めなければ空
    bool hintLights_ = false;         // アルファが 1 より小さい所（ハイライト）があるか
    std::string eyeMessage_; // 瞳の場所を合わせた結果
    int eyeGroup_ = -1;      // その結果のグループ
};

} // namespace mdsviewer
