// ray モードの設定（グループごとの材質の値）の読み書きと、ray-mmd 用の材質 .fx の書き出しを確かめる。
#include "ray_look.hpp"

#include <cmath>
#include <cstdio>
#include <string>

namespace {
int g_failed = 0;

void Check(bool ok, const char* what) {
    std::printf("%s: %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        ++g_failed;
}

bool Near(float a, float b) { return std::fabs(a - b) < 0.0006f; }
bool Has(const std::string& text, const char* part) { return text.find(part) != std::string::npos; }
} // namespace

int main() {
    using namespace mdsviewer;
    {
        const RayLook empty = ParseRayLook("");
        Check(!empty.enabled && empty.groups.empty() && Near(empty.scene.exposure, 2.0f) && empty.sky == "Helipad GoldenHour",
              "空のファイルは、使わない・既定の場面");
        RayLook look = ParseRayLook("mds_ray=1\nenabled=1\nroot=E:/ray\nsky=Sky Night\nexposure=3.5\nsun=2\n"
                                    "[group]\nsmoothness=0.8\nmetalness=1\nspecular=0.3\nkind=skin\ncustom_a=0.5\ncustom_b=1,0.3,0.2\n"
                                    "[group]\nsmoothness=9\nemissive=0.2,0.5,1\nemissive_intensity=2\nalbedo=1,0.5,0.5\nwhat=1\n");
        Check(look.enabled && look.root == "E:/ray" && look.sky == "Sky Night" && Near(look.scene.exposure, 3.5f) &&
                  Near(look.scene.sunIntensity, 2.0f) && look.groups.size() == 2,
              "場面の値と、グループの数が読める");
        Check(Near(look.groups[0].smoothness, 0.8f) && Near(look.groups[0].metalness, 1.0f) && Near(look.groups[0].specular, 0.3f) &&
                  look.groups[0].kind == 1 && Near(look.groups[0].customA, 0.5f) && Near(look.groups[0].customB[1], 0.3f),
              "材質の値と、質感の種類（名前）が読める");
        Check(Near(look.groups[1].smoothness, 1.0f) && Near(look.groups[1].emissive[2], 1.0f) &&
                  Near(look.groups[1].emissiveIntensity, 2.0f) && Near(look.groups[1].albedo[1], 0.5f),
              "範囲の外は丸める。知らない行は飛ばす");
        Check(FormatRayLook(ParseRayLook(FormatRayLook(look))) == FormatRayLook(look), "書いて読んでも同じ");
        Check(Near(look.For(4).smoothness, 0.0f) && look.groups.size() == 5, "無いグループを引くと、既定の値で足す");
        look.Remove(0);
        Check(look.groups.size() == 4 && Near(look.groups[0].emissiveIntensity, 2.0f), "グループを消すと、後ろが詰まる");
        Check(RayPathFor("C:/a/モデル.pmx") == "C:/a/モデル.ray.txt", "保存先は、モデルの隣の <名前>.ray.txt");
    }
    {
        RayMaterial m;
        const std::string plain = BuildRayMaterialFx(m, "E:/ray/Materials/material_common_2.0.fxsub");
        Check(Has(plain, "const float smoothness = 0.000;") && Has(plain, "const float metalness = 0.000;") &&
                  Has(plain, "const float3 specular = 0.500;") && Has(plain, "#define CUSTOM_ENABLE 0") &&
                  Has(plain, "#define EMISSIVE_ENABLE 0") && Has(plain, "#define ALBEDO_MAP_FROM 3") &&
                  Has(plain, "#include \"E:/ray/Materials/material_common_2.0.fxsub\""),
              "既定の材質は、ray-mmd の標準の材質と同じ値で、共通の部品を読み込む");
        m.smoothness = 0.9f;
        m.metalness = 1.0f;
        m.kind = 5;
        m.customA = 0.4f;
        m.customB[0] = 0.5f;
        m.albedo[1] = 0.25f;
        const std::string cloth = BuildRayMaterialFx(m, "x.fxsub");
        Check(Has(cloth, "const float smoothness = 0.900;") && Has(cloth, "const float metalness = 1.000;") &&
                  Has(cloth, "#define CUSTOM_ENABLE 5") && Has(cloth, "const float customA = 0.400;") &&
                  Has(cloth, "const float3 customB = float3(0.500, 0.000, 0.000);") &&
                  Has(cloth, "const float3 albedo = float3(1.000, 0.250, 1.000);") && Has(cloth, "#define ALBEDO_MAP_APPLY_SCALE 1"),
              "値と質感の種類が、.fx に入る");
        RayMaterial lit;
        lit.emissive[2] = 1.0f;
        lit.emissiveIntensity = 2.0f;
        const std::string glow = BuildRayMaterialFx(lit, "x.fxsub");
        Check(Has(glow, "#define EMISSIVE_ENABLE 1") && Has(glow, "#define CUSTOM_ENABLE 2") &&
                  Has(glow, "const float3 emissive = float3(0.000, 0.000, 1.000);") && Has(glow, "const float  emissiveIntensity = 2.000;"),
              "光る色があれば、発光の材質になる");
    }
    {
        Look look = ParseLook("[group]\nname=base\n[group]\nname=skin\n[group]\nname=metal\n[materials]\n0=1\n1=1\n4=2\n");
        RayLook ray;
        ray.root = "C:\\fx\\ray-mmd";
        ray.For(2).metalness = 1.0f;
        const std::map<std::string, std::string> files = BuildRayFiles(look, ray, {"face", "neck", "wear", "shoes", "ring"});
        Check(files.size() == 4 && files.count("ray/base.fx") && files.count("ray/skin.fx") && files.count("ray/metal.fx"),
              "グループごとの .fx と、割り当ての一覧ができる");
        const std::string metal = files.count("ray/metal.fx") ? files.at("ray/metal.fx") : std::string();
        Check(Has(metal, "const float metalness = 1.000;"), "グループの値が、その .fx に入る");
        Check(Has(metal, "#include \"material_common_2.0.fxsub\""), "読み込む部品は、.fx の隣（MME は、日本語の入った絶対の場所を読めない）");
        Check(BuildRayFiles(look, ray, {"face", "neck", "wear", "shoes", "ring"}, "x").count("ray/material_common_2.0.fxsub") == 1, "共通部品を、.fx の隣へ写す");
        std::string list;
        for (const auto& pair : files)
            if (pair.first.find(".txt") != std::string::npos)
                list = pair.second;
        Check(Has(list, "skin.fx") && Has(list, "0: face") && Has(list, "1: neck") && Has(list, "metal.fx") && Has(list, "4: ring") &&
                  Has(list, "base.fx") && Has(list, "2: wear") && Has(list, "MaterialMap"),
              "割り当ての一覧に、どの材質へどの .fx を当てるかが書いてある");
    }
    {
        // 手持ちの材質の .fx（ray-mmd の Toon の材質など）から、値を読む。
        const char* fx =
            "#define ALBEDO_MAP_FROM 3\n"
            "#define ALBEDO_MAP_APPLY_SCALE 1\n"
            "//const float3 albedo = 1.0;\n"
            "const float3 albedo = float3(0.85, 0.7, 0.7);\n"
            "const float smoothness = 0.21;\r\n"
            "const float metalness = 0.01;\n"
            "const float3 specular = 0.5;\n"
            "#define EMISSIVE_ENABLE 0\n"
            "const float3 emissive = 1.0;\n"
            "const float  emissiveIntensity = 1.00;\n"
            "#define CUSTOM_ENABLE 8\n"
            "const float customA = 0.1;\n"
            "const float3 customB = float3(0.8,0.75, 0.7); // shadow\n"
            "//const float3 customB = float3(0.1, 0.1, 0.1);\n"
            "#include \"../material_common_2.0.fxsub\"\n";
        RayMaterial m;
        Check(ReadRayMaterialFx(fx, m), "材質の .fx を読める");
        Check(Near(m.albedo[0], 0.85f) && Near(m.albedo[2], 0.7f) && Near(m.smoothness, 0.21f) && Near(m.metalness, 0.01f) &&
                  Near(m.specular, 0.5f),
              "色に掛ける値・なめらかさ・金属・反射が入る（// で消してある行は読まない）");
        Check(m.kind == 8 && Near(m.customA, 0.1f) && Near(m.customB[0], 0.8f) && Near(m.customB[1], 0.75f), "質感の種類（セル）と、値 A・B が入る");
        Check(Near(m.emissive[0], 0.0f) && Near(m.emissiveIntensity, 1.0f), "発光が切ってあれば、光る色は黒");
        RayMaterial lit;
        Check(ReadRayMaterialFx("#define EMISSIVE_ENABLE 1\nconst float3 emissive = float3(0.2, 0.5, 1.0);\nconst float emissiveIntensity = 2.0;\n"
                                "#define ALBEDO_MAP_APPLY_SCALE 1\nconst float3 albedo = 0.7;\n#define CUSTOM_ENABLE 0\n",
                                lit) &&
                  Near(lit.emissive[1], 0.5f) && Near(lit.emissiveIntensity, 2.0f) && Near(lit.albedo[1], 0.7f),
              "発光が入っていれば、光る色が入る。数 1 つの色は、3 つとも同じ値");
        RayMaterial keep;
        keep.smoothness = 0.4f;
        Check(!ReadRayMaterialFx("float4 main() : COLOR { return 1; }\n", keep) && Near(keep.smoothness, 0.4f),
              "材質の .fx でなければ読まない（値は変えない）");
        RayMaterial unused;
        Check(ReadRayMaterialFx("#define ALBEDO_MAP_FROM 3\n#define ALBEDO_MAP_APPLY_SCALE 0\nconst float3 albedo = 0.3;\n"
                                "const float smoothness = 0.5;\n",
                                unused) &&
                  Near(unused.albedo[0], 1.0f),
              "色に掛ける値を使わない設定（APPLY_SCALE 0）なら、白のまま");
        // 書いて読んでも同じ。
        RayMaterial again;
        Check(ReadRayMaterialFx(BuildRayMaterialFx(m, "x.fxsub").c_str(), again) && again.kind == 8 && Near(again.customA, 0.1f) &&
                  Near(again.albedo[1], 0.7f) && Near(again.smoothness, 0.21f),
              "書き出した .fx を読み戻すと、同じ値");
    }
    {
        // 種類を替えたら、その種類で絵が出る値が入る（0 のままだと、セルは影が出ない）。
        RayMaterial m;
        SetRayKind(m, 8);
        Check(m.kind == 8 && m.customA > 0.2f && m.customA < 0.8f && m.customB[0] > 0.2f && m.customB[0] < 0.9f,
              "セルに替えると、影の境目と影の色に、影の出る値が入る");
        SetRayKind(m, 9);
        Check(m.kind == 9 && m.customA > 0.2f && m.customB[1] > 0.2f, "トーンに替えると、影のかたさと影の色が入る");
        SetRayKind(m, 1);
        Check(m.kind == 1 && m.customA > 0.04f && m.customB[0] > m.customB[2], "肌に替えると、透ける値と赤みのある色が入る");
        SetRayKind(m, 0);
        Check(m.kind == 0 && Near(m.customA, 0.0f) && Near(m.customB[0], 0.0f), "ふつうに戻すと、値 A・B は 0");
    }
    {
        RayLook look = ParseRayLook("mds_ray=1\nshadow_color=0.5,0.25,2\n");
        Check(Near(look.scene.shadowColor[0], 0.5f) && Near(look.scene.shadowColor[1], 0.25f) && Near(look.scene.shadowColor[2], 1.0f) &&
                  FormatRayLook(look).find("shadow_color=0.500,0.250,1.000") != std::string::npos,
              "影の色（ray_controller の SunShadow）が読み書きできる");
    }
    {
        // 画像（ノーマルマップ・質感のマップ）。場所は、書き出す .fx のフォルダから見た場所。
        RayLook look = ParseRayLook("mds_ray=1\n[group]\nnormal_map=../tex/n.png\nnormal_loop=4\nnormal_scale=1.5\n"
                                    "normal_sub_map=../tex/d.png\nsmoothness_map=../tex/s.png\nsmoothness_type=1\n"
                                    "metalness_map=../tex/m.png\nocclusion_map=../tex/ao.png\nemissive_map=../tex/e.png\nemissive_loop=2\n");
        const RayMaterial& m = look.groups.at(0);
        Check(m.map[kRayMapNormal] == "../tex/n.png" && Near(m.mapLoop[kRayMapNormal], 4.0f) && Near(m.normalScale[0], 1.5f) &&
                  m.map[kRayMapNormalSub] == "../tex/d.png" && Near(m.normalScale[1], 1.0f),
              "ノーマルマップと、その繰り返し・強さが読める");
        Check(m.map[kRayMapSmoothness] == "../tex/s.png" && m.smoothnessMapType == 1 && m.map[kRayMapMetalness] == "../tex/m.png" &&
                  m.map[kRayMapOcclusion] == "../tex/ao.png" && m.map[kRayMapEmissive] == "../tex/e.png" &&
                  Near(m.mapLoop[kRayMapEmissive], 2.0f),
              "なめらかさ・金属・陰・発光のマップが読める");
        Check(FormatRayLook(ParseRayLook(FormatRayLook(look))) == FormatRayLook(look), "画像つきでも、書いて読んで同じ");

        RayMaterial fx = m;
        fx.smoothness = 0.8f;
        fx.metalness = 1.0f;
        fx.emissive[0] = fx.emissive[1] = fx.emissive[2] = 1.0f;
        const std::string text = BuildRayMaterialFx(fx, "x.fxsub");
        Check(Has(text, "#define NORMAL_MAP_FROM 1") && Has(text, "#define NORMAL_MAP_FILE \"../tex/n.png\"") &&
                  Has(text, "const float normalMapScale = 1.500;") && Has(text, "const float normalMapLoopNum = 4.000;") &&
                  Has(text, "#define NORMAL_SUB_MAP_FROM 1") && Has(text, "#define NORMAL_SUB_MAP_FILE \"../tex/d.png\""),
              "ノーマルマップが .fx に入る");
        Check(Has(text, "#define SMOOTHNESS_MAP_FROM 1") && Has(text, "#define SMOOTHNESS_MAP_TYPE 1") &&
                  Has(text, "#define SMOOTHNESS_MAP_APPLY_SCALE 1") && Has(text, "#define SMOOTHNESS_MAP_FILE \"../tex/s.png\"") &&
                  Has(text, "#define METALNESS_MAP_FROM 1") && Has(text, "#define METALNESS_MAP_APPLY_SCALE 1") &&
                  Has(text, "#define OCCLUSION_MAP_FROM 1") && Has(text, "#define OCCLUSION_MAP_FILE \"../tex/ao.png\""),
              "なめらかさ・金属（つまみは倍率）・陰のマップが .fx に入る");
        Check(Has(text, "#define EMISSIVE_ENABLE 1") && Has(text, "#define EMISSIVE_MAP_FROM 1") &&
                  Has(text, "#define EMISSIVE_MAP_APPLY_SCALE 1") && Has(text, "#define EMISSIVE_MAP_FILE \"../tex/e.png\"") &&
                  Has(text, "const float2 emissiveMapLoopNum = 2.000;"),
              "発光のマップが .fx に入る（光る色は、掛ける色）");
        const std::string plain = BuildRayMaterialFx(RayMaterial(), "x.fxsub");
        Check(Has(plain, "#define NORMAL_MAP_FROM 0") && Has(plain, "#define SMOOTHNESS_MAP_FROM 0") &&
                  Has(plain, "#define SMOOTHNESS_MAP_APPLY_SCALE 0") && Has(plain, "#define OCCLUSION_MAP_FROM 0"),
              "画像が無ければ、マップは切のまま");

        // 手持ちの .fx からも、画像の設定を読む（場所は、その .fx に書いてあるまま返す）。
        RayMaterial read;
        Check(ReadRayMaterialFx(text, read) && read.map[kRayMapNormal] == "../tex/n.png" && Near(read.mapLoop[kRayMapNormal], 4.0f) &&
                  Near(read.normalScale[0], 1.5f) && read.map[kRayMapSmoothness] == "../tex/s.png" && read.smoothnessMapType == 1 &&
                  read.map[kRayMapEmissive] == "../tex/e.png",
              "書き出した .fx を読み戻すと、画像の設定も同じ");
        RayMaterial other;
        Check(ReadRayMaterialFx("#define NORMAL_MAP_FROM 1\n#define NORMAL_MAP_FILE \"./tex/Skin.png\"\nconst float normalMapLoopNum = 4.0;\n"
                                "#define SMOOTHNESS_MAP_FROM 3\n#define SMOOTHNESS_MAP_FILE \"smoothness.png\"\nconst float smoothness = 0.2;\n"
                                "#define CUSTOM_ENABLE 8\n",
                                other) &&
                  other.map[kRayMapNormal] == "./tex/Skin.png" && other.map[kRayMapSmoothness].empty(),
              "画像の場所から読む設定（FROM 1）だけを読む。モデルのテクスチャを使う設定（FROM 3 など）は読まない");
    }
    {
        // 顔の SDF 影: 設定の読み書き。
        RayLook look;
        RayMaterial& face = look.For(0);
        face.map[kRayMapSdf] = "../tex/sdf.png";
        face.sdfSoft = 0.05f;
        face.sdfFlip = true;
        face.sdfType = 1;
        const RayLook back = ParseRayLook(FormatRayLook(look));
        Check(back.groups.size() == 1 && back.groups[0].map[kRayMapSdf] == "../tex/sdf.png" && Near(back.groups[0].sdfSoft, 0.05f) &&
                  back.groups[0].sdfFlip && back.groups[0].sdfType == 1,
              "顔の SDF 影の設定を、書いて読み戻すと同じ");
        Check(!RayMaterial().sdfFlip && RayMaterial().sdfType == 0 && Near(RayMaterial().sdfSoft, 0.02f), "SDF の既定: 赤だけ・反転なし・やわらかさ 0.02");

        // .fx: SDF を使う材質は、SDF を足した共通部品（同じフォルダの写し）を読み込む。使わない材質は、元の共通部品のまま。
        const std::string text = BuildRayMaterialFx(back.groups[0], "E:/ray/Materials/material_common_2.0.fxsub");
        Check(Has(text, "#define SDF_MAP_FROM 1") && Has(text, "#define SDF_MAP_FILE \"../tex/sdf.png\"") &&
                  Has(text, "#define SDF_BONE \"頭\"") && Has(text, "const float sdfSoft = 0.050;") &&
                  Has(text, "const float sdfFlip = 1.000;") && Has(text, "const float sdfType = 1.000;"),
              "SDF の画像・ボーン・値が .fx に入る");
        Check(Has(text, "#include \"material_common_sdf.fxsub\"") && !Has(text, "E:/ray/Materials/material_common_2.0.fxsub"),
              "SDF を使う材質は、同じフォルダの SDF つきの共通部品を読み込む");
        const std::string plain = BuildRayMaterialFx(RayMaterial(), "E:/ray/Materials/material_common_2.0.fxsub");
        Check(!Has(plain, "SDF_MAP_FROM") && Has(plain, "#include \"E:/ray/Materials/material_common_2.0.fxsub\""),
              "SDF を使わない材質は、元の共通部品のまま");
        RayMaterial read;
        Check(ReadRayMaterialFx(text, read) && read.map[kRayMapSdf] == "../tex/sdf.png" && Near(read.sdfSoft, 0.05f) && read.sdfFlip &&
                  read.sdfType == 1,
              "書き出した .fx を読み戻すと、SDF の設定も同じ");

        // 共通部品に SDF を足す: 陰を決めている行の後ろに、SDF の影を掛ける行を入れる。
        const std::string common = "float4x4 matView : VIEW;\nfloat GetOcclusion(float2 coord)\n{\n\treturn 1;\n}\n"
                                   "void A()\n{\n#if X\n\tmaterial.visibility = GetOcclusion(coord1);\n#else\n\tmaterial.visibility = GetOcclusion(coord0);\n#endif\n}\n"
                                   "void B()\n{\n\tmaterial.visibility = GetOcclusion(coord0);\n}\n";
        std::string patched;
        Check(PatchRayCommonForSdf(common, patched), "共通部品に SDF を足せる");
        Check(Has(patched, "float SdfShade(float2 coord)") && Has(patched, "CONTROLOBJECT") && Has(patched, "SDF_BONE") &&
                  Has(patched, "MIT License"),
              "SDF の計算と、頭のボーンを読む宣言と、ライセンスの断りが入る");
        std::size_t count = 0;
        for (std::size_t at = patched.find("material.visibility *= SdfShade(coord0);"); at != std::string::npos;
             at = patched.find("material.visibility *= SdfShade(coord0);", at + 1))
            ++count;
        Check(count == 3, "陰を決めている行の全部（3 か所）に、SDF の影を掛ける");
        Check(patched.find("float SdfShade") < patched.find("void A()") && patched.find("float4x4 matView : VIEW;") != std::string::npos,
              "SDF の計算は、使う所より前に入る。元の中身は残る");
        std::string none;
        Check(!PatchRayCommonForSdf("float x;\n", none), "陰を決めている行が見つからなければ、失敗を返す");

        // 書き出すファイル: SDF を使うグループがあるときだけ、SDF つきの共通部品が入る。
        mdsviewer::Look groups = mdsviewer::ParseLook("mds_look=1\nenabled=0\n[group]\nname=顔\n[materials]\n");
        RayLook ray;
        ray.root = "E:/ray";
        ray.For(0) = back.groups[0];
        const auto files = BuildRayFiles(groups, ray, {"面"}, common);
        Check(files.count("ray/material_common_sdf.fxsub") == 1 && Has(files.at("ray/material_common_sdf.fxsub"), "float SdfShade"),
              "SDF を使うグループがあると、SDF つきの共通部品も書き出す");
        ray.For(0).map[kRayMapSdf].clear();
        Check(BuildRayFiles(groups, ray, {"面"}, common).count("ray/material_common_sdf.fxsub") == 0, "使うグループが無ければ、書き出さない");
    }
    {
        // 影を落とさないグループ（MMD では、PSSM1〜4 タブでチェックを外す）。
        Check(RayMaterial().castShadow, "既定は、影を落とす");
        mdsviewer::Look groups = mdsviewer::ParseLook("mds_look=1\nenabled=0\n[group]\nname=体\n[group]\nname=顔\n[materials]\n0=1\n2=1\n");
        RayLook ray;
        ray.root = "E:/ray";
        ray.For(1).castShadow = false;
        const RayLook back = ParseRayLook(FormatRayLook(ray));
        Check(back.groups.size() == 2 && back.groups[0].castShadow && !back.groups[1].castShadow, "影を落とすかを、書いて読み戻すと同じ");
        const std::string list = BuildRayFiles(groups, ray, {"面", "Body", "口内"}).at("ray/割り当て.txt");
        const std::size_t at = list.find("PSSM1");
        Check(at != std::string::npos && Has(list, "PSSM4") && list.find("0: 面", at) != std::string::npos &&
                  list.find("2: 口内", at) != std::string::npos && list.find("1: Body", at) == std::string::npos,
              "影を落とさないグループの材質が、PSSM タブで外すものとして一覧に出る");
        ray.For(1).castShadow = true;
        Check(!Has(BuildRayFiles(groups, ray, {"面", "Body", "口内"}).at("ray/割り当て.txt"), "PSSM"), "全部が影を落とすなら、PSSM の説明は出ない");
    }
    {
        // Main タブの .fx（ray-mmd の Main フォルダの 5 種類）。
        Check(RayMaterial().mainFx == 0 && std::string(kRayMains[0].file) == "main.fx", "既定は main.fx");
        Check(std::string(kRayMains[1].file) == "main_ex_alpha.fx" && std::string(kRayMains[2].file) == "main_ex_mask.fx" &&
                  std::string(kRayMains[3].file) == "main_ex_noalpha.fx" && std::string(kRayMains[4].file) == "main_ex_with_sphmap.fx",
              "Main の .fx の並び");
        RayLook ray;
        ray.For(1).mainFx = 2;
        const RayLook back = ParseRayLook(FormatRayLook(ray));
        Check(back.groups.size() == 2 && back.groups[0].mainFx == 0 && back.groups[1].mainFx == 2, "Main の種類を、書いて読み戻すと同じ");
        Check(ParseRayLook("mds_ray=1\n[group]\nmain=99\n").groups[0].mainFx == kRayMainCount - 1, "範囲の外は端に丸める");
    }
    std::printf(g_failed == 0 ? "\n全部通った\n" : "\n%d 件失敗\n", g_failed);
    return g_failed == 0 ? 0 : 1;
}
