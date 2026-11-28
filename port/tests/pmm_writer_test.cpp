// PMM の書き出しを確かめる。
//   引数なし: Shift-JIS の変換・ray-mmd のモーフの値の換算・小さい PMX から書いた PMM の並びを確かめる。
//   pmm_writer_test out.pmm model.pmx ... [--acc file.x ...]: その PMX を並べた PMM を書く（本物の PMM と見比べる用）。
#include "pmm_writer.hpp"
#include "ray_pmm.hpp"
#include "shift_jis.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

namespace {
int failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    failed += ok ? 0 : 1;
}
bool Near(float a, float b) { return std::fabs(a - b) < 0.0005f; }

std::string Load(const char* path) {
    std::ifstream file(path, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
}

// いちばん小さい PMX（UTF-8、ボーン 3 本: 全ての親（移動）・センター（移動・IK の的）・IK（IK）、モーフ 2 つ、表示枠 2 つ）。
std::string MakePmx() {
    std::string out;
    const auto raw = [&](const void* p, std::size_t n) { out.append(static_cast<const char*>(p), n); };
    const auto i32 = [&](std::int32_t v) { raw(&v, 4); };
    const auto f32 = [&](float v) { raw(&v, 4); };
    const auto u8 = [&](int v) { out.push_back(static_cast<char>(v)); };
    const auto text = [&](const char* s) {
        i32(static_cast<std::int32_t>(std::strlen(s)));
        raw(s, std::strlen(s));
    };
    const auto zero = [&](int n) { out.append(static_cast<std::size_t>(n), '\0'); };
    raw("PMX ", 4);
    f32(2.0f);
    u8(8);
    const int flags[8] = {1, 0, 1, 1, 1, 1, 1, 1}; // UTF-8、番号はどれも 1 バイト
    for (int f : flags)
        u8(f);
    text("テスト");
    text("test");
    text("");
    text("");
    i32(0); // 頂点
    i32(0); // 面
    i32(0); // テクスチャ
    i32(0); // 材質
    i32(3); // ボーン
    const auto bone = [&](const char* name, int flagsLow, int flagsHigh) {
        text(name);
        text("");
        zero(12);
        u8(-1 & 0xFF); // 親
        i32(0);
        u8(flagsLow);
        u8(flagsHigh);
        zero(12); // 先（位置）
    };
    bone("全ての親", 0x0E, 0x00);     // 回転・移動・表示
    bone("センター", 0x0E, 0x00);     // 移動できるが、IK の的になる
    bone("右足ＩＫ", 0x2E, 0x00);     // IK
    // IK の中身: 的 1、回数、角度、つながり 1 本（0 番、制限なし）。
    u8(1);
    i32(40);
    f32(2.0f);
    i32(1);
    u8(0);
    u8(0);
    i32(2); // モーフ
    text("まばたき");
    text("");
    u8(2); // 目
    u8(1); // 頂点
    i32(0);
    text("あ");
    text("");
    u8(3); // 口
    u8(1);
    i32(0);
    i32(2); // 表示枠
    text("Root");
    text("Root");
    u8(1);
    i32(1);
    u8(0);
    u8(0);
    text("表情");
    text("Exp");
    u8(1);
    i32(2);
    u8(1);
    u8(0);
    u8(1);
    u8(1);
    return out;
}
} // namespace

int main(int argc, char** argv) {
    using namespace mdsviewer;
    if (argc >= 3) {
        PmmScene scene;
        for (int i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "--acc") == 0 && i + 1 < argc) {
                scene.accessories.push_back({argv[++i]});
                continue;
            }
            const std::string bytes = Load(argv[i]);
            PmmModel model;
            model.info = ReadPmxForPmm(bytes.data(), bytes.size());
            model.path = argv[i];
            if (!model.info.ok) {
                std::fprintf(stderr, "cannot read %s\n", argv[i]);
                return 2;
            }
            scene.models.push_back(model);
        }
        const std::string pmm = WritePmm(scene);
        std::ofstream(argv[1], std::ios::binary).write(pmm.data(), static_cast<std::streamsize>(pmm.size()));
        std::printf("wrote %s (%zu bytes)\n", argv[1], pmm.size());
        return 0;
    }

    Check(ToShiftJis("ABC") == "ABC", "ASCII はそのまま");
    Check(ToShiftJis("全ての親") == "\x91\x53\x82\xc4\x82\xcc\x90\x65", "漢字・ひらがな");
    Check(ToShiftJis("ｱ") == "\xb1", "半角カナは 1 バイト");
    bool lossless = true;
    Check(ToShiftJis("达", &lossless) == "?" && !lossless, "Shift-JIS に無い字は ? で、写せなかったと分かる");
    Check(TruncateBytes(ToShiftJis("あいうえおかきくけこさ"), 19).size() == 19, "バイトの数で切る（2 バイト字の途中でも）");

    float plus = 0.0f, minus = 0.0f;
    RayMorphPair(2.0f, 2.0f, 8.0f, plus, minus);
    Check(plus == 0.0f && minus == 0.0f, "既定の値なら、どちらも 0");
    RayMorphPair(5.0f, 2.0f, 8.0f, plus, minus);
    Check(Near(plus, 0.5f) && minus == 0.0f, "大きいほうは + のモーフ");
    RayMorphPair(1.0f, 2.0f, 8.0f, plus, minus);
    Check(plus == 0.0f && Near(minus, 0.5f), "小さいほうは - のモーフ");
    RayMorphPair(20.0f, 1.0f, 10.0f, plus, minus);
    Check(plus == 1.0f, "範囲の外は端");

    const std::string pmx = MakePmx();
    const PmxForPmm info = ReadPmxForPmm(pmx.data(), pmx.size());
    Check(info.ok && info.name == "テスト" && info.bones.size() == 3 && info.morphs.size() == 2, "PMX を読める");
    Check(info.ik.size() == 1 && info.ik[0] == 2, "IK ボーン");
    // 全ての親はつながり（IK の下）、センターは的になるので、候補は IK だけ。
    Check(info.selectors.size() == 2 && info.selectors[0] == -1 && info.selectors[1] == 2, "外部親の候補（移動と IK のボーン。IK の的とつながりは外す）");
    Check(info.groupCount == 3, "表示枠の数（表情の枠があれば 1 足す）");
    Check(info.morphPanel.size() == 2 && info.morphPanel[0] == 2 && info.morphPanel[1] == 3, "モーフの種類");
    for (std::size_t cut = 0; cut < pmx.size(); cut += 7)
        if (ReadPmxForPmm(pmx.data(), cut).ok) {
            Check(false, "途中で切れた PMX は読めない");
            break;
        }

    PmmScene scene;
    PmmModel model;
    model.info = info;
    model.path = "C:/MMD/テスト.pmx";
    model.morphValues = {{"あ", 0.25f}};
    scene.models.push_back(model);
    scene.accessories.push_back({"C:/MMD/ray.x"});
    const std::string pmm = WritePmm(scene);
    Check(pmm.compare(0, 24, "Polygon Movie maker 0002") == 0, "見出し");
    Check(pmm.find("C:\\MMD\\\x83\x65\x83\x58\x83\x67.pmx") != std::string::npos, "場所は \\ の Shift-JIS");
    Check(pmm.find(std::string("ray.x") + std::string(95, '\0')) != std::string::npos, "アクセサリの名前は 100 バイトの欄");
    {
        // Shift-JIS に写せない字のある名前は、MMD と同じく空（長さ 0）にする。
        PmmScene chinese;
        PmmModel one = model;
        one.info.bones[1] = "阿达";
        chinese.models.push_back(one);
        const std::string bytes = WritePmm(chinese);
        const std::string first = std::string("\x08") + ToShiftJis("全ての親");
        const std::size_t at = bytes.find(first);
        Check(at != std::string::npos && bytes[at + first.size()] == '\0' && bytes.compare(at + first.size() + 1, 9, std::string("\x08") + ToShiftJis("右足ＩＫ")) == 0,
              "写せない字のある名前は空にする");
    }

    // ray-mmd の部品: 空のフォルダの .pmx と .fx の選び方。
    {
        const std::vector<std::string> files = {"Sky with box blur.fx", "Sky with box.fx", "Sky with box.pmx",
                                                "Sky with lighting fast.fx", "Sky with lighting with rotation.fx", "Sky with lighting.fx"};
        const RayParts parts = FindRayParts("E:/ray", "Helipad GoldenHour", files, [](const std::string&) { return true; });
        Check(parts.sky == "E:/ray/Skybox/Helipad GoldenHour/Sky with box.pmx" &&
                  parts.skyFx == "E:/ray/Skybox/Helipad GoldenHour/Sky with box.fx" &&
                  parts.skyLight == "E:/ray/Skybox/Helipad GoldenHour/Sky with lighting.fx" && parts.message.empty(),
              "空: Sky with box.pmx、Main は同じ名前の .fx、EnvLightMap は Sky with lighting.fx");
        const std::vector<std::string> night = {"Time of night.pmx", "Time of night.fx", "Time of lighting.fx", "Time of lighting with rotation.fx"};
        const RayParts other = FindRayParts("E:/ray", "Time of night", night, [](const std::string&) { return true; });
        Check(other.skyFx.find("Time of night.fx") != std::string::npos && other.skyLight.find("Time of lighting.fx") != std::string::npos,
              "名前の違う空でも、モデルと同じ名前の .fx と、lighting の .fx を選ぶ");
        const RayParts none = FindRayParts("E:/ray", "空", {}, [](const std::string&) { return false; });
        Check(none.message.find("ray.x") != std::string::npos && none.message.find("空のモデル") != std::string::npos, "足りないものを知らせる");

        RayEmmInput emm;
        emm.model = "C:/m/モデル.pmx";
        emm.parts = parts;
        emm.materialFx = {"C:/m/ray/肌.fx", "C:/m/ray/髪.fx"};
        emm.castShadow = {true, false};
        emm.mainFx = {"E:/ray/Main/main.fx", "E:/ray/Main/main_ex_mask.fx"};
        const std::string text = BuildRayEmm(emm);
        Check(text.find("[Effect]\r\nDefault = none\r\nPmd2 = E:\\ray\\Main\\main.fx\r\nPmd2.show = true\r\n"
                        "Pmd2[0] = E:\\ray\\Main\\main.fx\r\nPmd2[1] = E:\\ray\\Main\\main_ex_mask.fx\r\n") != std::string::npos,
              "Main タブに、材質ごとの main の .fx");
        Check(text.find("Acs1 = E:\\ray\\ray.x\r\nPmd2 = C:\\m\\モデル.pmx\r\nPmd3 = E:\\ray\\ray_controller.pmx\r\n") != std::string::npos,
              ".emm のオブジェクト（\\ で、CRLF）");
        Check(text.find("[Effect@MaterialMap]\r\nOwner = Acs1\r\n") != std::string::npos &&
                  text.find("Pmd2[1] = C:\\m\\ray\\髪.fx") != std::string::npos,
              "MaterialMap に材質ごとの .fx");
        Check(text.find("[Effect@EnvLightMap]\r\nOwner = Acs1\r\nAcs1.show = false\r\nPmd4 = E:\\ray\\Skybox\\Helipad GoldenHour\\Sky with lighting.fx") != std::string::npos,
              "EnvLightMap に空の明かり");
        Check(text.find("[Effect@PSSM4]") != std::string::npos && text.find("Pmd2[1].show = false") != std::string::npos &&
                  text.find("Pmd2[0].show = false") == std::string::npos,
              "影を落とさない材質だけ、PSSM のチェックを外す");
        emm.castShadow = {true, true};
        Check(BuildRayEmm(emm).find("PSSM") == std::string::npos, "全部が影を落とすなら、PSSM は ray-mmd の既定のまま");

        RayScene sceneValues;
        sceneValues.exposure = 5.0f;
        sceneValues.envDiffuse = 0.5f;
        const auto controller = RayControllerMorphs(sceneValues);
        const auto sky = RaySkyMorphs(sceneValues);
        Check(controller[0].first == "Exposure+" && Near(controller[0].second, 0.5f) && controller[2].first == "SunLight+" && controller[2].second == 0.0f,
              "ray_controller のモーフ（露出 5 は Exposure+ 0.5、照明の強さ 1 はどれも 0）");
        Check(sky[1].first == "EnvDiffLight-" && Near(sky[1].second, 0.5f), "空のモーフ（空の明かり 0.5 は EnvDiffLight- 0.5）");
    }

    std::printf(failed == 0 ? "all ok\n" : "%d failed\n", failed);
    return failed == 0 ? 0 : 1;
}
