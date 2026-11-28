// PMX の材質名の読み取りを確かめる。
// 使い方: pmx_names_test [model.pmx]（渡すと、その材質名を 1 行ずつ書く。tools/pmx_materials.py と見比べる）
#include "pmx_names.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s: %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        ++g_failed;
}

// いちばん小さい PMX を作る。encoding 0 = UTF-16、1 = UTF-8。
struct Writer {
    std::string out;
    int encoding;
    void Raw(const void* p, std::size_t n) { out.append(static_cast<const char*>(p), n); }
    void Byte(int v) { out.push_back(static_cast<char>(v)); }
    void Int(std::int32_t v) { Raw(&v, 4); }
    void Float(float v) { Raw(&v, 4); }
    void Zero(int n) { out.append(static_cast<std::size_t>(n), '\0'); }
    void Text(const std::u16string& wide, const char* utf8) {
        if (encoding == 0) {
            Int(static_cast<std::int32_t>(wide.size() * 2));
            Raw(wide.data(), wide.size() * 2);
        } else {
            Int(static_cast<std::int32_t>(std::strlen(utf8)));
            Raw(utf8, std::strlen(utf8));
        }
    }
};

std::string MakePmx(int encoding) {
    Writer w{"", encoding};
    w.Raw("PMX ", 4);
    w.Float(2.0f);
    w.Byte(8);
    const int flags[8] = {encoding, 1, 2, 1, 1, 2, 1, 1}; // 追加 UV 1、頂点 2、テクスチャ 1、ボーン 2 バイト
    for (int f : flags)
        w.Byte(f);
    for (int i = 0; i < 4; ++i)
        w.Text(u"", "");
    // 頂点 4 つ（変形の方式 BDEF1・BDEF2・SDEF・BDEF4）。ボーンの番号は 2 バイト。
    //   0: BDEF1 ボーン 3
    //   1: BDEF2 ボーン 3（0.25）と 5
    //   2: SDEF  ボーン 5（0.6）と 3
    //   3: BDEF4 ボーン 3・-1・5・3（0.1・0.2・0.3・0.4。同じボーンが 2 回）
    w.Int(4);
    const auto bone = [&w](int index) {
        const std::int16_t v = static_cast<std::int16_t>(index);
        w.Raw(&v, 2);
    };
    for (int i = 0; i < 4; ++i) {
        w.Zero(12 + 12 + 8 + 16);
        w.Byte(i == 0 ? 0 : i == 1 ? 1 : i == 2 ? 3 : 2);
        if (i == 0) {
            bone(3);
        } else if (i == 1) {
            bone(3), bone(5), w.Float(0.25f);
        } else if (i == 2) {
            bone(5), bone(3), w.Float(0.6f), w.Zero(36);
        } else {
            bone(3), bone(-1), bone(5), bone(3);
            w.Float(0.1f), w.Float(0.2f), w.Float(0.3f), w.Float(0.4f);
        }
        w.Zero(4);
    }
    w.Int(3); // 面の頂点の数
    w.Zero(3 * 2);
    w.Int(1); // テクスチャ
    w.Text(u"a.png", "a.png");
    w.Int(2); // 材質
    const std::u16string wide[2] = {u"眉", u"\xD83D\xDE00髪"}; // 2 つめは基本多言語面の外の字
    const char* utf8[2] = {"眉", "😀髪"};
    for (int i = 0; i < 2; ++i) {
        w.Text(wide[i], utf8[i]);
        w.Text(u"en", "en");
        w.Zero(16 + 12 + 4 + 12 + 1 + 16 + 4);
        w.Zero(1 + 1 + 1);     // テクスチャ・スフィア・スフィアの方式
        w.Byte(i);             // 共有トゥーンか
        w.Zero(1);             // トゥーンの番号（どちらも 1 バイト）
        w.Text(u"memo", "memo");
        w.Int(3);
    }
    return w.out;
}

// いちばん小さい PMD（頂点 2 つ。ボーン 1・2、重み 30 と、ボーン 2・2、重み 100）。
std::string MakePmd() {
    Writer w{"", 1};
    w.Raw("Pmd", 3);
    w.Float(1.0f);
    w.Zero(20 + 256); // 名前とコメント
    w.Int(2);
    const std::uint16_t bones[2][2] = {{1, 2}, {2, 2}};
    const int weights[2] = {30, 100};
    for (int i = 0; i < 2; ++i) {
        w.Zero(12 + 12 + 8);
        w.Raw(bones[i], 4);
        w.Byte(weights[i]);
        w.Byte(0); // 輪郭線
    }
    return w.out;
}

bool Near(float a, float b) { return a > b - 0.0005f && a < b + 0.0005f; }
} // namespace

int main(int argc, char** argv) {
    for (int encoding = 0; encoding < 2; ++encoding) {
        const std::string pmx = MakePmx(encoding);
        const std::vector<std::string> names = mdsviewer::ReadPmxMaterialNames(pmx.data(), pmx.size());
        Check(names.size() == 2 && names[0] == "眉" && names[1] == "😀髪",
              encoding == 0 ? "UTF-16 の材質名が読める" : "UTF-8 の材質名が読める");
        bool safe = true;
        for (std::size_t cut = 0; cut < pmx.size(); ++cut)
            safe = safe && mdsviewer::ReadPmxMaterialNames(pmx.data(), cut).empty();
        Check(safe, "どこで切れていても、落ちずに空を返す");
    }
    Check(mdsviewer::ReadPmxMaterialNames("Pmd", 3).empty(), "PMX でなければ空");
    {
        std::string broken = MakePmx(0);
        const std::int32_t huge = 0x7FFFFFFF;
        std::memcpy(&broken[17], &huge, 4); // モデル名の長さを壊す
        Check(mdsviewer::ReadPmxMaterialNames(broken.data(), broken.size()).empty(), "長さが壊れていても空");
    }
    {
        // 頂点ごとのボーンと重み（ウェイト表示の元）。
        const std::string pmx = MakePmx(1);
        const mdsviewer::PmxSkin skin = mdsviewer::ReadPmxSkin(pmx.data(), pmx.size());
        Check(skin.vertexCount == 4, "PMX の頂点の数");
        const std::vector<float> three = mdsviewer::BoneWeights(skin, 3), five = mdsviewer::BoneWeights(skin, 5);
        Check(three.size() == 4 && Near(three[0], 1.0f) && Near(three[1], 0.25f) && Near(three[2], 0.4f) && Near(three[3], 0.5f),
              "ボーン 3 の重み（BDEF1・BDEF2・SDEF・BDEF4 で同じボーンが 2 回）");
        Check(five.size() == 4 && Near(five[0], 0.0f) && Near(five[1], 0.75f) && Near(five[2], 0.6f) && Near(five[3], 0.3f),
              "ボーン 5 の重み");
        const std::vector<float> none = mdsviewer::BoneWeights(skin, 7);
        Check(none.size() == 4 && none[0] == 0.0f && none[3] == 0.0f, "使われていないボーンは 0");
        Check(mdsviewer::BoneWeights(skin, -1)[3] == 0.0f, "ボーンなし（-1）は数えない");
        const std::vector<int> used = mdsviewer::WeightedBones(skin);
        Check(used.size() == 2 && used[0] == 3 && used[1] == 5, "重みのあるボーンの一覧");
        // 重みは頂点の所だけを読む。そこより前で切れていれば空、後ろなら全部読める（どちらでも落ちない）。
        bool safe = true;
        for (std::size_t cut = 0; cut < pmx.size(); ++cut) {
            const int n = mdsviewer::ReadPmxSkin(pmx.data(), cut).vertexCount;
            safe = safe && (n == 0 || n == 4);
        }
        Check(safe && mdsviewer::ReadPmxSkin(pmx.data(), 100).vertexCount == 0, "重み: 頂点の途中で切れていたら空、どこで切れても落ちない");

        const std::string pmd = MakePmd();
        const mdsviewer::PmxSkin old = mdsviewer::ReadPmxSkin(pmd.data(), pmd.size());
        const std::vector<float> one = mdsviewer::BoneWeights(old, 1), two = mdsviewer::BoneWeights(old, 2);
        Check(old.vertexCount == 2 && Near(one[0], 0.3f) && Near(two[0], 0.7f) && Near(two[1], 1.0f), "PMD の重み");
    }
    {
        // 重みの色: 0 が青、1 が赤（間は緑・黄）。
        float c[3];
        mdsviewer::WeightColor(0.0f, c);
        Check(c[2] > 0.9f && c[0] < 0.1f && c[1] < 0.1f, "重み 0 は青");
        mdsviewer::WeightColor(1.0f, c);
        Check(c[0] > 0.9f && c[1] < 0.1f && c[2] < 0.1f, "重み 1 は赤");
        mdsviewer::WeightColor(0.5f, c);
        Check(c[1] > 0.9f && c[0] < 0.1f && c[2] < 0.1f, "重み 0.5 は緑");
        mdsviewer::WeightColor(0.75f, c);
        Check(c[0] > 0.9f && c[1] > 0.9f && c[2] < 0.1f, "重み 0.75 は黄");
        mdsviewer::WeightColor(2.0f, c);
        Check(c[0] > 0.9f && c[1] < 0.1f, "範囲の外は端の色");
    }
    if (argc > 1) {
        std::ifstream file(argv[1], std::ios::binary);
        const std::string all((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        for (const std::string& name : mdsviewer::ReadPmxMaterialNames(all.data(), all.size()))
            std::printf("name %s\n", name.c_str());
        const mdsviewer::PmxSkin skin = mdsviewer::ReadPmxSkin(all.data(), all.size());
        std::printf("skin vertices %d, weighted bones %d\n", skin.vertexCount, static_cast<int>(mdsviewer::WeightedBones(skin).size()));
    }
    std::printf(g_failed == 0 ? "全部通った\n" : "%d 件失敗\n", g_failed);
    return g_failed == 0 ? 0 : 1;
}
