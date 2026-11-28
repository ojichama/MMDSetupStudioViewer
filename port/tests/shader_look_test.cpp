// 見た目の調整（look.txt）の読み書きと、グループの操作を確かめる。
// 使い方: shader_look_test <tests/look_sample.txt>
// look_sample.txt は、アドオンの fx_shader.py のテスト（tools/fx_shader_test.py）も同じものを読む。
// 両方が「読んで書くと同じ文字列」になることで、2 つの実装の書き方がそろっていると分かる。
#include "eye_fit.hpp"
#include "shader_look.hpp"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <vector>

using mdsviewer::Look;

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s: %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        ++g_failed;
}
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }
} // namespace

int main(int argc, char** argv) {
    {
        const Look look = mdsviewer::ParseLook("");
        Check(!look.enabled && look.groups.size() == 1, "空のファイルは、使わない・既定のグループ 1 つ");
        Check(Near(look.groups[0].value[mdsviewer::kLookShadePos][0], 0.5f), "既定の境目は 0.5");
        Check(look.groups[0].name == "既定", "先頭のグループの名前は「既定」");
    }
    {
        const Look look = mdsviewer::ParseLook("enabled=1\n[group]\nname=A\n[group]\nname=肌\r\n"
                                               "shade_pos=0.62\nshade_soft=9\n"
                                               "shadow_color=0.9,0.7,0.65\nedge_own=1\n"
                                               "rim_color=1,2\n知らない行=3\nhint_texture=hint/肌.png\n"
                                               "[materials]\n2=1\n5=1\n7=9\nx=1\n");
        Check(look.enabled && look.groups.size() == 2 && look.groups[1].name == "肌", "グループと名前が読める");
        const mdsviewer::LookGroup& skin = look.groups[1];
        Check(Near(skin.value[mdsviewer::kLookShadePos][0], 0.62f), "数値が読める");
        Check(Near(skin.value[mdsviewer::kLookShadeSoft][0], 1.0f), "範囲の外は丸める");
        Check(Near(skin.value[mdsviewer::kLookShadowColor][1], 0.7f) &&
                  Near(skin.value[mdsviewer::kLookShadowColor][2], 0.65f),
              "色が読める");
        Check(skin.value[mdsviewer::kLookEdgeOwn][0] == 1.0f, "入切が読める");
        Check(Near(skin.value[mdsviewer::kLookRimColor][1], 1.0f), "数の足りない色は既定のまま");
        Check(skin.text[mdsviewer::kTextHintTexture] == "hint/肌.png", "画像の名前が読める");
        Check(look.materials.size() == 2 && look.GroupOf(2) == 1 && look.GroupOf(5) == 1 &&
                  look.GroupOf(7) == 0 && look.GroupOf(0) == 0,
              "材質の割り当て（無いグループは既定）");
    }
    {
        Look look;
        look.groups.push_back(mdsviewer::DefaultLookGroup("A"));
        look.groups.push_back(mdsviewer::DefaultLookGroup("B"));
        look.groups.push_back(mdsviewer::DefaultLookGroup("C"));
        look.Assign(0, 1);
        look.Assign(1, 2);
        look.Assign(2, 3);
        look.Assign(3, 9); // 無いグループ
        look.Assign(4, 2);
        look.Assign(4, 0); // 既定へ戻す
        Check(look.materials.size() == 3, "割り当ては、あるグループだけ。既定へ戻すと消える");
        look.RemoveGroup(2);
        Check(look.groups.size() == 3 && look.groups[2].name == "C", "消すと後ろが前へ詰まる");
        Check(look.GroupOf(0) == 1 && look.GroupOf(1) == 0 && look.GroupOf(2) == 2,
              "消したグループの材質は既定へ、後ろのグループの材質は番号が 1 つ減る");
        look.RemoveGroup(0);
        Check(look.groups.size() == 3, "既定のグループは消せない");
    }
    {
        // 髪ごしに眉・目を見せる項目。
        const Look look = mdsviewer::ParseLook("[group]\nthrough_hair=0.6\n[group]\nthrough_show=1\n"
                                               "[materials]\n1=1\n");
        Check(Near(look.groups[0].value[mdsviewer::kLookThroughHair][0], 0.6f) &&
                  look.groups[1].value[mdsviewer::kLookThroughShow][0] == 1.0f,
              "髪ごしの項目が読める");
        using Role = mdsviewer::ThroughRole;
        Check(look.RoleOf(0) == Role::Hair && look.RoleOf(1) == Role::Shown && look.UsesThrough(3),
              "材質の役（髪・見せる側）が決まる");
        Look none;
        none.groups[0].value[mdsviewer::kLookThroughHair][0] = 0.5f;
        Check(!none.UsesThrough(3), "見せる相手がいなければ使わない（髪も普通に描く）");
        Look both;
        both.groups.push_back(mdsviewer::DefaultLookGroup("両方"));
        both.groups[1].value[mdsviewer::kLookThroughHair][0] = 0.5f;
        both.groups[1].value[mdsviewer::kLookThroughShow][0] = 1.0f;
        both.Assign(2, 1);
        Check(both.RoleOf(2) == Role::Hair && both.RoleOf(0) == Role::Occluder,
              "両方入れたグループは髪として扱う。どちらでもない材質は隠す側");
    }
    {
        const Look look = mdsviewer::ParseLook("[group]\nmatcap1_mode=7\nnormal_texture=../tex/n.png\nblush_morph=頬\n");
        Check(look.groups[0].value[mdsviewer::kLookMatcap1Mode][0] == 3.0f, "番号の項目は範囲に収める");
        Check(look.groups[0].text[mdsviewer::kTextNormalTexture] == "../tex/n.png" &&
                  look.groups[0].text[mdsviewer::kTextBlushMorph] == "頬",
              "画像とモーフの名前が読める");
        // 瞳: 2 つの三角の組が、画像の別々の場所にある（1 つ目は 0.1〜0.3、2 つ目は 0.4〜0.6）。小さい飾りは数えない。
        const std::vector<float> uv{0.1f, 0.1f, 0.3f, 0.1f, 0.3f, 0.3f, 0.1f, 0.3f, 0.4f, 0.1f, 0.6f, 0.1f,
                                    0.6f, 0.3f, 0.4f, 0.3f, 0.8f, 0.8f, 0.82f, 0.8f, 0.82f, 0.82f};
        const mdsviewer::EyeFit two = mdsviewer::FitEyes(uv, {4, 5, 6, 4, 6, 7, 0, 1, 2, 0, 2, 3, 8, 9, 10});
        const auto near = [](float a, float b) { return a - b < 0.001f && b - a < 0.001f; };
        Check(two.count == 2 && near(two.center[0][0], 0.2f) && near(two.center[1][0], 0.5f) &&
                  near(two.center[0][1], 0.2f) && near(two.radius, 0.1f),
              "別々の場所にある 2 つの瞳の中心と半径が決まる");
        const mdsviewer::EyeFit one = mdsviewer::FitEyes(
            {0.1f, 0.1f, 0.3f, 0.1f, 0.3f, 0.3f, 0.1f, 0.3f, 0.11f, 0.1f, 0.3f, 0.1f, 0.3f, 0.3f, 0.11f, 0.3f},
            {0, 1, 2, 0, 2, 3, 4, 5, 6, 4, 6, 7});
        Check(one.count == 1 && near(one.center[0][0], 0.2f), "左右で同じ絵を使う瞳は 1 つ");
        Check(near(mdsviewer::FitEyes({0.0f, 0.0f, 0.2f, 0.0f, 0.2f, 0.6f, 0.0f, 0.6f}, {0, 1, 2, 0, 2, 3}).radius, 0.1f),
              "縦長の瞳では、短いほうを半径にする");
        Check(mdsviewer::FitEyes({}, {}).count == 0, "面が無ければ決めない");
        Check(mdsviewer::PickEyeMaterial({0, 1, 2}, {"白目", "瞳", "ハイライト"}, {900, 100, 800}) == 1,
              "瞳の材質を名前で選ぶ");
        Check(mdsviewer::PickEyeMaterial({1, 2}, {"a", "b", "c"}, {900, 100, 300}) == 2, "名前で決まらなければ面の多いもの");
        const Look face = mdsviewer::ParseLook("[group]\nsdf_mode=9\nsdf_texture=../tex/s.png\n[group]\nsdf_texture=a.png\nsdf_bone=首\n[group]\nsdf_bone=首\n");
        Check(face.groups[0].value[mdsviewer::kLookSdfMode][0] == 5.0f, "SDF の入れ方は範囲に収める");
        Check(mdsviewer::HeadBone(face.groups[0]) == "頭" && mdsviewer::HeadBone(face.groups[1]) == "首" &&
                  mdsviewer::HeadBone(face.groups[2]).empty(),
              "顔の向きを読むボーンは、空なら「頭」。SDF の画像が無ければ読まない");
        Check(mdsviewer::HeadBone(mdsviewer::ParseLook("[group]\neye_parallax=0.05\n").groups[0]) == "頭",
              "瞳の奥行きでも顔の向きを読む");
        float data[mdsviewer::kLookDataVectors * 4];
        mdsviewer::FillLookData(look.groups[0], data);
        Check(data[mdsviewer::LookFieldAt(mdsviewer::kLookMatcap1Mode).slot] == 3.0f &&
                  data[mdsviewer::LookTextAt(mdsviewer::kTextNormalTexture).slot] == 1.0f &&
                  data[mdsviewer::LookTextAt(mdsviewer::kTextHintTexture).slot] == 0.0f,
              "シェーダーへ渡す並びに詰められる");
        bool fits = true, apart = true;
        std::vector<int> owner(mdsviewer::kLookDataVectors * 4, 0);
        for (int i = 0; i < mdsviewer::kLookFieldCount; ++i) {
            const mdsviewer::LookFieldInfo& info = mdsviewer::LookFieldAt(i);
            for (int c = 0; c < (info.kind == 'c' ? 3 : 1); ++c) {
                fits = fits && info.slot + c < mdsviewer::kLookDataVectors * 4;
                apart = apart && owner[info.slot + c]++ == 0;
            }
            fits = fits && (info.kind != 'c' || info.slot % 4 == 0);
        }
        Check(fits && apart, "渡す場所が、はみ出さず、重ならず、色は 4 つ組の頭にある");
    }
    Check(mdsviewer::LookImagePath("C:/m/model.pmx", "../tex/a.png") == "C:/m/tex/a.png" &&
              mdsviewer::LookImagePath("C:/m/model.pmx", "a.png") == "C:/m/fx/a.png" &&
              mdsviewer::LookImagePath("C:/m/model.pmx", "D:/x/a.png") == "D:/x/a.png" &&
              mdsviewer::LookImagePath("C:/m/model.pmx", "").empty() &&
              mdsviewer::LookImagePath("/home/m/model.pmx", "../a.png") == "/home/m/a.png",
          "画像の場所を、モデルの場所からの実際のパスにできる");
    Check(mdsviewer::LookImageFromPath("C:/m/model.pmx", "c:/M/tex/a.png") == "../tex/a.png" &&
              mdsviewer::LookImageFromPath("C:/m/model.pmx", "C:/m/fx/a.png") == "a.png" &&
              mdsviewer::LookImageFromPath("C:/m/model.pmx", "C:/other/b/a.png") == "../../other/b/a.png" &&
              mdsviewer::LookImageFromPath("C:/m/model.pmx", "D:/x/a.png") == "D:/x/a.png",
          "実際のパスを、fx フォルダから見た場所にできる");
    Check(mdsviewer::LookPathFor("C:/a.b/モデル.pmx") == "C:/a.b/モデル.look.txt" &&
              mdsviewer::LookPathFor("C:\\a.b\\model") == "C:\\a.b\\model.look.txt",
          "保存先はモデルの隣の <モデル名>.look.txt");
    {
        // 既定に戻す（コピー・貼り付けは value_text_test）。項目は LookField、文字の項目は ~LookText。
        using namespace mdsviewer;
        LookGroup to = DefaultLookGroup("帽子");
        to.value[kLookFakeOffset][0] = 1.2f;
        to.text[kTextSdfBone] = "首";
        const std::vector<int> fake{kLookFakeCast, kLookFakeOffset, kLookFakeX, ~kTextSdfBone};
        Check(ResetLook(to, fake) && Near(to.value[kLookFakeOffset][0], LookFieldAt(kLookFakeOffset).initial[0]) &&
                  to.text[kTextSdfBone].empty() && !ResetLook(to, fake),
              "既定に戻すと、数値は最初の値に、文字は空になる");
    }
    if (argc > 1) {
        std::ifstream file(argv[1], std::ios::binary);
        std::stringstream all;
        all << file.rdbuf();
        const std::string reference = all.str();
        Check(!reference.empty(), "見本が読める");
        Check(mdsviewer::FormatLook(mdsviewer::ParseLook(reference)) == reference,
              "見本を読んで書くと同じ文字列（アドオンと同じ書き方）");
    } else {
        Check(false, "見本のファイル（tests/look_sample.txt）を引数で渡す");
    }
    {
        // 金属度・粗さの画像を入れたら、絵に出る値にする。
        mdsviewer::LookGroup group = mdsviewer::DefaultLookGroup();
        mdsviewer::PrepareForImage(group, mdsviewer::kTextMetalTexture);
        Check(group.value[mdsviewer::kLookPbrMetal][0] == 1.0f && group.value[mdsviewer::kLookPbrStrength][0] == 1.0f &&
              group.value[mdsviewer::kLookEnvStrength][0] == 0.5f && group.value[mdsviewer::kLookPbrRough][0] == 0.4f,
              "金属度の画像を入れると、金属度・光沢・環境光の反射が入る（粗さは変えない）");
        mdsviewer::PrepareForImage(group, mdsviewer::kTextRoughTexture);
        Check(group.value[mdsviewer::kLookPbrRough][0] == 1.0f, "粗さの画像を入れると、粗さ（倍率）が 1 になる");
        mdsviewer::LookGroup mine = mdsviewer::DefaultLookGroup();
        mine.value[mdsviewer::kLookPbrStrength][0] = 0.3f;
        mine.value[mdsviewer::kLookPbrMetal][0] = 0.6f;
        mine.value[mdsviewer::kLookPbrRough][0] = 0.7f;
        mdsviewer::PrepareForImage(mine, mdsviewer::kTextMetalTexture);
        mdsviewer::PrepareForImage(mine, mdsviewer::kTextRoughTexture);
        Check(mine.value[mdsviewer::kLookPbrStrength][0] == 0.3f && mine.value[mdsviewer::kLookEnvStrength][0] == 0.0f &&
              mine.value[mdsviewer::kLookPbrMetal][0] == 0.6f && mine.value[mdsviewer::kLookPbrRough][0] == 0.7f, "もう決めてある値は、変えない");
        mdsviewer::LookGroup other = mdsviewer::DefaultLookGroup();
        mdsviewer::PrepareForImage(other, mdsviewer::kTextNormalTexture);
        Check(other.value[mdsviewer::kLookPbrStrength][0] == 0.0f, "ほかの画像では、何もしない");
    }
    std::printf(g_failed == 0 ? "\n全部通った\n" : "\n%d 件失敗\n", g_failed);
    return g_failed == 0 ? 0 : 1;
}
