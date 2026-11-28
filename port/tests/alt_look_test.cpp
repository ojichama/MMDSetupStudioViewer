// AlternativeFull モードの設定の読み書きと、.fx の書き出し・読み込みを確かめる。
#include "alt_look.hpp"
#include "fx_export.hpp"

#include <SDL3/SDL.h>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

namespace {
int failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    failed += ok ? 0 : 1;
}
bool Has(const std::string& text, const char* part) { return text.find(part) != std::string::npos; }
bool Near(float a, float b) { return std::fabs(a - b) < 0.0005f; }
} // namespace

// alt_look_test 一覧 出力フォルダ: 一覧の .fx を読んで、書き直したものを出す（手持ちの .fx で確かめるとき）。
int Rewrite(const char* listPath, const std::string& out) {
    std::ifstream list(listPath);
    std::string path;
    for (int n = 0; std::getline(list, path); ++n) {
        std::ifstream in(path, std::ios::binary);
        const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        mdsviewer::AltMaterial m;
        const bool ok = mdsviewer::ReadAltFx(mdsviewer::FromMmeText(bytes), m);
        std::ofstream(out + "/" + std::to_string(n) + ".fx", std::ios::binary)
            << (ok ? mdsviewer::ToMmeText(mdsviewer::BuildAltFx(m, "AlternativeFull.fxsub")) : std::string("NG"));
    }
    return 0;
}

int main(int argc, char** argv) {
    using namespace mdsviewer;
    if (argc > 2)
        return Rewrite(argv[1], argv[2]);
    {
        const AltMaterial m;
        Check(m.value[kAltSpecular][0] == 1.0f && m.value[kAltSphere][0] == 1.0f && m.value[kAltSelfMul][0] == 0.0f && Near(m.value[kAltEdgePower][0], 2.0f) &&
                  Near(m.value[kAltEdgeDark][0], 0.8f) && Near(m.value[kAltShadowPower][0], 1.0f) && m.value[kAltShadowColor][2] == 1.0f &&
                  Near(m.value[kAltRimSharp][0], 3.0f) && Near(m.value[kAltFill1Power][0], 0.25f) && m.value[kAltShadowKind][0] == 2.0f,
              "既定は、設定ツールの初めの値（影の種類だけは、どの ExcellentShadow でも動くもの）");
    }
    AltLook look;
    look.enabled = true;
    look.root = "E:/alt";
    look.autoExport = true;
    look.fixNormal = 0.6f;
    AltMaterial& m = look.For(1);
    m.text[kAltHint] = "../tex/hint.png";
    m.value[kAltHighlight][0] = 1.0f;
    m.value[kAltHighlightType][0] = 1.0f;
    m.value[kAltHighlightPower][0] = 0.25f;
    m.value[kAltSelfMul][0] = 1.0f;
    m.value[kAltSelfMulPower][0] = 0.7f;
    m.value[kAltShadowColor][0] = 0.5f;
    m.value[kAltSphereBoost][0] = 0.5f;
    m.value[kAltSpecular][0] = 0.0f;
    m.text[kAltNormal] = "../tex/n.png";
    m.value[kAltNormalScale][0] = 2.0f;
    m.value[kAltParallax][0] = 1.0f;
    m.value[kAltEdge][0] = 1.0f;
    m.value[kAltEdgeWidth][0] = 2.0f;
    m.text[kAltEdgeScaleTexture] = "../tex/e.png";
    m.value[kAltSoft][0] = 1.0f;
    m.value[kAltSoftPower][0] = 10.0f;
    m.value[kAltShadowKind][0] = 0.0f;
    m.value[kAltExtend][0] = 1.0f;
    m.value[kAltRim][0] = 1.0f;
    m.value[kAltFixNormal][0] = 1.0f;
    m.value[kAltCastDrop][0] = 1.0f;
    const AltLook back = ParseAltLook(FormatAltLook(look));
    Check(back.enabled && back.root == "E:/alt" && back.autoExport && Near(back.fixNormal, 0.6f) && back.groups.size() == 2, "場面の値を、書いて読み戻すと同じ");
    Check(FormatAltLook(back) == FormatAltLook(look) && back.groups[1].text[kAltHint] == "../tex/hint.png" && Near(back.groups[1].value[kAltSelfMulPower][0], 0.7f) &&
              Near(back.groups[1].value[kAltShadowColor][0], 0.5f) && back.groups[1].value[kAltCastDrop][0] == 1.0f,
          "材質の値も同じ");

    const std::string fx = BuildAltFx(back.groups[1], "E:/alt/AlternativeFull.fxsub");
    Check(Has(fx, "#define TEXTURE_THRESHOLD \"../tex/hint.png\"") && Has(fx, "#define USE_MATERIAL_TEXTURE") && Has(fx, "#define USE_SELFSHADOW_MODE") &&
              Has(fx, "#define USE_NONE_SELFSHADOW_MODE") && Has(fx, "#define MAX_ANISOTROPY 16") && Has(fx, "#include \"E:/alt/AlternativeFull.fxsub\""),
          ".fx に、いつも要るものが入る");
    Check(Has(fx, "#define USE_HIGHLIGHT_CHEET") && Has(fx, "float HighlightPower = 0.25;") && Has(fx, "#define USE_HIGHLIGHT_COLOR_TYPE2") &&
              !Has(fx, "USE_HIGHLIGHT_COLOR_TYPE1"),
          "ハイライトの強調");
    Check(Has(fx, "#define USE_SHADOWCOLOR_SELFPOWER_MODE") && Has(fx, "float SelfPowerShadowStrength = 0.7;") && !Has(fx, "SELFPOWER_MODE_IGNORE") &&
              Has(fx, "float3 DefaultModeShadowColor = {0.5,1,1};"),
          "影の色");
    Check(!Has(fx, "USE_MATERIAL_SPECULAR") && Has(fx, "#define USE_MATERIAL_SPHERE") && Has(fx, "#define USE_SPHERE_CHEET") && Has(fx, "float SphereBoost = 0.5;"),
          "スペキュラとスフィア（1 倍なら、倍率は書かない）");
    Check(Has(fx, "#define USE_NORMALMAP\n") && Has(fx, "#define TEXTURE_NORMALMAP \"../tex/n.png\"") && Has(fx, "float NormalMapResolution = 2;") &&
              Has(fx, "#define USE_PARALLAXMAP") && Has(fx, "float ParallaxHeightRate = 0.001;"),
          "法線マップと視差");
    Check(Has(fx, "#define USE_EDGE_TWEAK") && Has(fx, "float EdgeTickness = 0.002;") && Has(fx, "float EdgePower = 2;") && Has(fx, "float EdgeDarkness = 0.8;") &&
              Has(fx, "#define TEXTURE_EDGE_SCALE \"../tex/e.png\"") && !Has(fx, "#define TEXTURE_EDGE \""),
          "エッジ");
    Check(Has(fx, "#define USE_SOFT_SHADOW") && Has(fx, "float SoftShadowParam = 10;") && !Has(fx, "EXCELLENT") && Has(fx, "#define USE_EXTRA_LIGHT_DIRECTION") &&
              Has(fx, "#define USE_RIM_LIGHT") && Has(fx, "float RimLightThreshold = 3;") && Has(fx, "#define USE_LIGHT_FIXED_NORMAL") && !Has(fx, "USE_LAMBERT"),
          "セルフシャドウと照明");
    AltMaterial read;
    Check(ReadAltFx(fx, read), "書き出した .fx を読める");
    Check(BuildAltFx(read, "E:/alt/AlternativeFull.fxsub") == fx, "読み戻して書くと、同じ .fx になる");
    AltMaterial es;
    es.value[kAltShadowKind][0] = 3.0f;
    const std::string esFx = BuildAltFx(es, "x");
    Check(Has(esFx, "#define USE_EXCELLENT_SHADOW_SYSTEM") && Has(esFx, "#define USE_EXTRA_EXCELLENT_SHADOW_SYSTEM"), "拡張 ExcellentShadow");
    AltMaterial shadowTexture;
    shadowTexture.text[kAltShadowTexture] = "s.png";
    Check(!Has(BuildAltFx(shadowTexture, "x"), "USE_MATERIAL_TEXTURE") && Has(BuildAltFx(shadowTexture, "x"), "#define TEXTURE_SHADOW \"s.png\""),
          "シャドウテクスチャがあれば、材質のテクスチャの代わりに使う");
    AltMaterial tool;
    Check(ReadAltFx("/* AlternativeFull */\r\n#define TEXTURE_THRESHOLD \"huku.png\"\r\n#define USE_MATERIAL_TEXTURE\r\n#define USE_EXCELLENT_SHADOW_SYSTEM\r\n"
                    "#define USE_HIGHLIGHT_CHEET\r\nfloat HighlightPower = 4.5;\r\n#define USE_HIGHLIGHT_COLOR_TYPE1\r\nfloat SelfShadowPower = 0.4;\r\n"
                    "//#define USE_LAMBERT\r\nfloat3 DefaultModeShadowColor = {0.5019608,0.25,1};\r\n#include \"AlternativeFull.fxsub\"\r\n",
                    tool) &&
              tool.text[kAltHint] == "huku.png" && Near(tool.value[kAltHighlightPower][0], 4.5f) && tool.value[kAltHighlightType][0] == 0.0f &&
              Near(tool.value[kAltShadowPower][0], 0.4f) && tool.value[kAltShadowKind][0] == 2.0f && tool.value[kAltLightKind][0] == 0.0f &&
              Near(tool.value[kAltShadowColor][1], 0.25f) && tool.value[kAltSpecular][0] == 0.0f && tool.value[kAltSphere][0] == 0.0f,
          "設定ツールが書いた .fx を読める（書いていないものは切）");
    AltMaterial none;
    Check(!ReadAltFx("float a;\n", none), "AlternativeFull の .fx でなければ、読まない");

    {
        AltMaterial face;
        face.text[kAltHint] = "h.png";
        Check(!Has(BuildAltFx(face, "x"), "Sdf"), "SDF マップが無ければ、SDF のことは書かない");
        face.text[kAltSdf] = "../textures/sdf.png";
        face.text[kAltSdfBone] = "顔";
        face.value[kAltSdfMode][0] = 5.0f;
        face.value[kAltSdfFlip][0] = 1.0f;
        const std::string sdfFx = BuildAltFx(face, "AlternativeFull_sdf.fxsub");
        Check(Has(sdfFx, "#define SDF_MAP_FILE \"../textures/sdf.png\"") && Has(sdfFx, "#define SDF_BONE \"顔\"") && Has(sdfFx, "#define USE_SDF_ONLY") &&
                  Has(sdfFx, "float SdfMode = 5;") && Has(sdfFx, "float SdfFlip = 1;") && Has(sdfFx, "float SdfSoft = 0.02;"),
              "SDF の値が .fx に入る");
        AltMaterial again;
        Check(ReadAltFx(sdfFx, again) && BuildAltFx(again, "AlternativeFull_sdf.fxsub") == sdfFx, "SDF の値を読み戻せる");
        std::string patched;
        const std::string fxsub = "a\r\n\tfloat d = saturate(dot(N,-LightDirection));\r\n#endif\r\nb\r\n\tfloat d = saturate(dot(N,-LightDirection));\r\n#endif\r\n"
                                  "#ifndef SELFSHADOW_AFTER_SHADING\r\n\td *= ds;\r\n#endif\r\n";
        Check(PatchAltForSdf(fxsub, patched) && Has(patched, "d = lerp(d, sdfLight.x, sdfLight.y);") && Has(patched, "SdfShade(IN.Tex, CameraPosition - IN.Eye, -SdfLightDirection)") &&
                  Has(patched, "float3 SdfLightDirection : DIRECTION") && Has(patched, "ds = lerp(ds, sdfDrop, sdfLight.y);") &&
                  !PatchAltForSdf("a\n", patched),
              "本体に SDF を足す（足す場所が無ければ、足さない）");
        AltLook sdfLook;
        sdfLook.root = "E:/alt";
        sdfLook.For(1) = face;
        auto sdfFiles = BuildAltFiles(ParseLook("mds_look=1\n[group]\nname=体\n[group]\nname=顔\n[materials]\n0=1\n"), sdfLook, 2, "m");
        Check(Has(sdfFiles["alt/顔.fx"], "#include \"AlternativeFull_sdf.fxsub\"") && Has(sdfFiles["alt/体.fx"], "#include \"AlternativeFull.fxsub\""),
              "SDF を使うグループだけ、足した本体を読む");
    }
    const Look groups = ParseLook("mds_look=1\nenabled=0\n[group]\nname=体\n[group]\nname=顔\n[materials]\n0=1\n");
    AltLook two;
    two.root = "E:\\alt\\";
    two.For(1).text[kAltHint] = "../tex/h.png";
    auto files = BuildAltFiles(groups, two, 3, "m");
    Check(files.count("alt/体.fx") == 1 && files.count("alt/顔.fx") == 1 && Has(files["m.emd"], "Obj = alt\\体.fx") && Has(files["m.emd"], "Obj[0] = alt\\顔.fx"),
          "グループごとの .fx と、.emd が出る");
    Check(Has(files["alt/体.fx"], "#include \"AlternativeFull.fxsub\"") && Has(files["alt/体.fx"], "#define TEXTURE_THRESHOLD \"E:/alt/shading_hint.png\"") &&
              Has(files["alt/顔.fx"], "#define TEXTURE_THRESHOLD \"../tex/h.png\""),
          "シェーディングヒントが空なら、AlternativeFull の標準の画像を使う");
    Check(Has(FormatAltLook(two), "mds_alt=1") && AltPathFor("D:/a/b.pmx") == "D:/a/b.alt.txt", "保存する場所は、モデルの隣");
    {
        // 2D ドロップシャドウ: 影を落とす材質と位置を、MMD に読み込むだけで出る形で書き出す。
        AltLook dropLook;
        dropLook.root = "E:/alt";
        dropLook.For(1).value[kAltDrop2D][0] = 1.0f;
        auto noCaster = BuildAltFiles(groups, dropLook, 4, "m");
        Check(noCaster.count("alt/DropHair.x") == 0, "影を落とす材質が無ければ、DropHair.x は書かない");
        dropLook.dropMaterials = {1, 3};
        dropLook.dropOffset[0] = 0.25f;
        dropLook.dropOffset[2] = -1.0f;
        dropLook.dropRate = 2.0f;
        auto drops = BuildAltFiles(groups, dropLook, 4, "m", "m.pmx");
        Check(drops.count("alt/DropHair.x") == 1 && Has(drops["alt/DropHair.fx"], "m.pmx = DropMask.fx; * = DropBlack.fx;") &&
                  Has(drops["alt/DropHair.fx"], "shared texture DropShadowRT"),
              "DropHair.x が、モデルに影の形を当てる");
        Check(Has(drops["alt/DropMask.fx"], "string Subset = \"1,3\"") && Has(drops["alt/DropMask.fx"], "float3(0.25, 0, -1)") &&
                  Has(drops["alt/DropMask.fx"], "LightShift = 1;") && Has(drops["alt/DropBlack.fx"], "float3(0.25, 0, -1)"),
              "材質・位置・光でずらす量が入る");
        dropLook.dropLight = false;
        dropLook.dropSpace = 1;
        const AltLook backDrop = ParseAltLook(FormatAltLook(dropLook));
        Check(backDrop.dropMaterials == dropLook.dropMaterials && !backDrop.dropLight && backDrop.dropSpace == 1 && Near(backDrop.dropOffset[2], -1.0f),
              "ドロップシャドウの値を、書いて読み戻すと同じ");
        drops = BuildAltFiles(groups, dropLook, 4, "m", "m.pmx");
        Check(Has(drops["alt/DropMask.fx"], "LightShift = 0;") && Has(drops["alt/DropMask.fx"], "ViewMatrix._11_21_31"), "光を使わない・カメラから見た向き");
        dropLook.esRotation[1] = 40.0f;
        dropLook.esSize = 2.0f;
        dropLook.esBundled = true;
        dropLook.ssao = true;
        dropLook.ssaoOffset[1] = 0.5f;
        const AltLook backEs = ParseAltLook(FormatAltLook(dropLook));
        Check(Near(backEs.esRotation[1], 40.0f) && Near(backEs.esSize, 2.0f) && backEs.esBundled && backEs.ssao && Near(backEs.ssaoOffset[1], 0.5f),
              "ExcellentShadow.x と ExShadowSSAO.x の値を、書いて読み戻すと同じ");
        // MMD の実物で測った向き（アクセサリは Z、X、Y の順に回る）。
        const float turned[3] = {-50.0f, 30.0f, 40.0f};
        float light[3];
        AltSecondLight(turned, light);
        Check(std::fabs(light[0] + 0.850f) < 0.002f && std::fabs(light[1] - 0.492f) < 0.002f && std::fabs(light[2] + 0.187f) < 0.002f, "拡張ExcellentShadow の光の向き");
        AltLook oldMark;
        oldMark.For(0).value[kAltCastDrop][0] = 1.0f;
        Check(oldMark.DropsShadow(5, 0) && !oldMark.DropsShadow(5, 1), "前の版の、グループごとの印も読む");
    }
    {
        // MME が開けない場所の画像は、開ける名前で .fx の隣に写す（中国語の名前のモデルで、.fx が読めなかった）。
        const std::string root = "alt_test_tmp/";
        SDL_CreateDirectory((root + "画达").c_str());
        SDL_CreateDirectory((root + "m").c_str());
        SDL_SaveFile((root + "画达/粗达.png").c_str(), "x", 1);
        Look l = ParseLook("mds_look=1\nenabled=1\n[group]\nname=体\nnormal_strength=1\nnormal_texture=../../画达/粗达.png\nmask_texture=../../尔/a.png\n");
        const FxWriteResult wrote = WriteFxFiles(l, root + "m/m.pmx");
        std::size_t size = 0;
        void* data = SDL_LoadFile((root + "m/fx/体.fx").c_str(), &size);
        const std::string fx2(static_cast<const char*>(data), size);
        SDL_free(data);
        Check(wrote.ok && SDL_GetPathInfo((root + "m/fx/img_粗_.png").c_str(), nullptr) && Has(FromMmeText(fx2), "\"img_粗_.png\"") && !Has(fx2, "a.png"),
              "MME が開けない場所の画像は、開ける名前で写す");
        AltLook al;
        al.root = root + "af";
        SDL_CreateDirectory(al.root.c_str());
        SDL_SaveFile((al.root + "/AlternativeFull.fxsub").c_str(), "x", 1);
        al.For(0).text[kAltNormal] = "../../画达/粗达.png";
        const AltWriteResult altWrote = WriteAltFiles(l, al, {"a"}, root + "m/m.pmx");
        Check(wrote.message.find("見つかりません") == std::string::npos && altWrote.ok && SDL_GetPathInfo((root + "m/alt/img_粗_.png").c_str(), nullptr) && SDL_GetPathInfo((root + "m/alt/AlternativeFull.fxsub").c_str(), nullptr),
              "AlternativeFull の書き出しでも写す");
    }
    Check(MmeCanOpen("D:/モデル/m.pmx") && !MmeCanOpen("D:/达尔.pmx") && MmeNameNote("D:/m.pmx").empty(), "MME が読めない字を見分ける");
    std::printf(failed ? "\n%d 件失敗\n" : "\n全部通った\n", failed);
    return failed ? 1 : 0;
}
