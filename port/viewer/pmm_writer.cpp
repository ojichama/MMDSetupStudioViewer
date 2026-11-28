#include "pmm_writer.hpp"

#include "shift_jis.hpp"

#include <cstdint>
#include <cstring>

namespace mdsviewer {

namespace {

struct Bytes {
    std::string out;
    void Raw(const void* p, std::size_t n) { out.append(static_cast<const char*>(p), n); }
    void U8(int v) { out.push_back(static_cast<char>(v & 0xFF)); }
    void I32(std::int32_t v) { Raw(&v, 4); }
    void F32(float v) { Raw(&v, 4); }
    void Floats(const float* v, int n) {
        for (int i = 0; i < n; ++i)
            F32(v[i]);
    }
    // 長さ（1 バイト）つきの名前。MMD の名前の欄（bufferBytes）に入る分だけ（終わりの 0 の分を引く）。
    // Shift-JIS に写せない字が 1 つでもあれば、MMD と同じく空にする（MMD は、写せないと別の言語で写し直し、
    // 日本語の Windows ではどれも写せず、空になる）。名前が合わないと、MMD は「モデル構造が異なります」と聞いてくる。
    void Name(const std::string& utf8, std::size_t bufferBytes) {
        bool lossless = true;
        std::string sjis = TruncateBytes(ToShiftJis(utf8, &lossless), bufferBytes - 1);
        if (!lossless)
            sjis.clear();
        U8(static_cast<int>(sjis.size()));
        out += sjis;
    }
    // 決まった長さの欄（足りない分は 0）。
    void Fixed(const std::string& utf8, std::size_t bytes) {
        std::string sjis = TruncateBytes(ToShiftJis(utf8), bytes - 1);
        sjis.resize(bytes, '\0');
        out += sjis;
    }
};

// キーの補間（どのキーも、既定の直線 20・20・107・107 を 4 本ぶん）。
void Interpolation(Bytes& b, int lanes) {
    for (int i = 0; i < lanes; ++i) {
        b.U8(20);
        b.U8(20);
        b.U8(107);
        b.U8(107);
    }
}

std::string FileName(const std::string& path) {
    const std::size_t slash = path.find_last_of("/\\");
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

// Windows の場所の書き方にする（MMD・MME は \ で読む）。
std::string WindowsPath(std::string path) {
    for (char& c : path)
        if (c == '/')
            c = '\\';
    return path;
}

void WriteModel(Bytes& b, const PmmModel& model, int slot) { // slot は 0 から（MMD の保存と同じ）
    const PmxForPmm& m = model.info;
    const int bones = static_cast<int>(m.bones.size()), morphs = static_cast<int>(m.morphs.size());
    const int iks = static_cast<int>(m.ik.size()), selectors = static_cast<int>(m.selectors.size());
    std::vector<float> morphValue(static_cast<std::size_t>(morphs), 0.0f);
    for (const auto& [name, value] : model.morphValues)
        for (int i = 0; i < morphs; ++i)
            if (m.morphs[static_cast<std::size_t>(i)] == name)
                morphValue[static_cast<std::size_t>(i)] = value;

    b.U8(slot);
    b.Name(m.name, 50);
    b.Name(m.nameEn, 50);
    b.Fixed(WindowsPath(model.path), 256);
    b.U8(m.groupCount);
    b.I32(bones);
    for (const std::string& name : m.bones)
        b.Name(name, 20);
    b.I32(morphs);
    for (const std::string& name : m.morphs)
        b.Name(name, 20);
    b.I32(iks);
    for (int bone : m.ik)
        b.I32(bone);
    b.I32(selectors);
    for (int bone : m.selectors)
        b.I32(bone);
    b.U8(slot + 1); // モデルの一覧（コンボ）での番号（0 番は「カメラ・照明・アクセサリ」）
    b.U8(1);    // 表示する
    b.I32(0);   // 選んでいるボーン
    // 表情の選択: 眉・目・口・その他の、最初のモーフ（無ければ -1）。
    for (int panel = 1; panel <= 4; ++panel) {
        int first = -1;
        for (int i = 0; i < morphs && first < 0; ++i)
            if (m.morphPanel[static_cast<std::size_t>(i)] == panel)
                first = i;
        b.I32(first);
    }
    b.U8(m.groupCount);
    for (int g = 0; g < m.groupCount; ++g)
        b.U8(0); // 表示枠を開いているか
    b.I32(0); // ボーンの一覧の位置
    b.I32(0); // 最後のフレーム
    for (int i = 0; i < bones; ++i) { // ボーンの 0 フレームのキー
        b.I32(0);
        b.I32(0);
        b.I32(0);
        Interpolation(b, 4);
        const float zero[3] = {0.0f, 0.0f, 0.0f}, identity[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        b.Floats(zero, 3);
        b.Floats(identity, 4);
        b.U8(0);
        b.U8(0);
    }
    b.I32(0); // ほかのフレームのボーンのキーの数
    for (int i = 0; i < morphs; ++i) {
        b.I32(0);
        b.I32(0);
        b.I32(0);
        b.F32(morphValue[static_cast<std::size_t>(i)]);
        b.U8(0);
    }
    b.I32(0);
    // 表示・IK・外部親の 0 フレームのキー。
    b.I32(0);
    b.I32(0);
    b.I32(0);
    b.U8(1);
    for (int i = 0; i < iks; ++i)
        b.U8(1);
    for (int i = 0; i < selectors; ++i) {
        b.I32(-1);
        b.I32(0);
    }
    b.U8(0);
    b.I32(0);
    // いまの姿勢。
    for (int i = 0; i < bones; ++i) {
        const float zero[3] = {0.0f, 0.0f, 0.0f}, identity[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        b.Floats(zero, 3);
        b.Floats(identity, 4);
        b.U8(0);
        b.U8(0);
        b.U8(i == 0 ? 1 : 0); // 読み込んだときは、最初のボーンが選ばれている
    }
    for (float value : morphValue)
        b.F32(value);
    for (int i = 0; i < iks; ++i)
        b.U8(1);
    for (int i = 0; i < selectors; ++i) {
        b.I32(0);
        b.I32(0);
        b.I32(-1);
        b.I32(0);
    }
    b.U8(0);
    b.F32(1.0f); // 輪郭線の太さ
    b.U8(1);     // トゥーン
    b.U8(slot + 1); // 描く順（1 から）
}

void WriteAccessory(Bytes& b, const PmmAccessory& accessory, int slot) {
    b.U8(slot);
    b.Fixed(FileName(accessory.path), 100);
    b.Fixed(WindowsPath(accessory.path), 256);
    b.U8(slot); // 描く順
    const float zero[3] = {0.0f, 0.0f, 0.0f};
    // 0 フレームのキー: 見せる（透明度 1）、親なし、位置・回転 0、大きさ 1。
    b.I32(0);
    b.I32(0);
    b.I32(0);
    b.U8(1);
    b.I32(-1);
    b.I32(0);
    b.Floats(zero, 3);
    b.Floats(zero, 3);
    b.F32(1.0f);
    b.U8(0);
    b.U8(0);
    b.I32(0);
    // いまの状態。
    b.U8(1);
    b.I32(-1);
    b.I32(0);
    b.Floats(zero, 3);
    b.F32(1.0f);
    b.Floats(zero, 3);
    b.U8(0);
    b.U8(0);
}

} // namespace

std::string WritePmm(const PmmScene& scene) {
    Bytes b;
    // 1. 見出しと、画面の設定。
    char magic[30] = {};
    std::memcpy(magic, "Polygon Movie maker 0002", 24);
    b.Raw(magic, 30);
    b.I32(scene.renderWidth);
    b.I32(scene.renderHeight);
    b.I32(400);                             // 横の枠の幅
    b.F32(static_cast<float>(scene.fov));   // 視野角
    const int options[7] = {1, 1, 1, 1, 1, 1, 1};
    for (int option : options)
        b.U8(option);
    b.U8(0);                                // 選んでいるモデル（0 番）
    b.U8(static_cast<int>(scene.models.size()));
    // 2. モデル（番号は 0 から）。
    for (std::size_t i = 0; i < scene.models.size(); ++i)
        WriteModel(b, scene.models[i], static_cast<int>(i));
    // 3. カメラ: 0 フレームのキーと、いまの値。
    b.I32(0);
    b.I32(0);
    b.I32(0);
    b.F32(scene.cameraDistance);
    b.Floats(scene.cameraTarget, 3);
    b.Floats(scene.cameraRotation, 3);
    b.I32(-1);
    b.I32(0);
    Interpolation(b, 6);
    b.U8(0); // パース（0 で入）
    b.I32(scene.fov);
    b.U8(0);
    b.I32(0);
    b.Floats(scene.cameraTarget, 3);
    const float noOffset[2] = {0.0f, 0.0f};
    b.Floats(noOffset, 2);
    b.F32(scene.cameraDistance);
    b.Floats(scene.cameraRotation, 3);
    b.U8(0);
    // 4. 照明。
    b.I32(0);
    b.I32(0);
    b.I32(0);
    b.Floats(scene.lightColor, 3);
    b.Floats(scene.lightDirection, 3);
    b.U8(0);
    b.I32(0);
    b.Floats(scene.lightColor, 3);
    b.Floats(scene.lightDirection, 3);
    b.U8(0);  // 選んでいるアクセサリ
    b.I32(0); // 一覧の位置
    // 5. アクセサリの一覧と、6. アクセサリ。
    b.U8(static_cast<int>(scene.accessories.size()));
    for (const PmmAccessory& accessory : scene.accessories)
        b.Fixed(FileName(accessory.path), 100);
    for (std::size_t i = 0; i < scene.accessories.size(); ++i)
        WriteAccessory(b, scene.accessories[i], static_cast<int>(i));
    // 7. 再生・背景・物理などの設定。
    b.I32(0);  // いまのフレーム
    b.I32(0);  // 時間の欄の始まり
    b.I32(0);  // 最後に登録したフレーム
    b.I32(0);  // 編集の状態（なし）
    b.U8(0);   // カメラの基準
    b.U8(0);   // 繰り返し再生
    b.U8(1);   // 再生のあと始めへ戻る
    b.U8(0);   // いまのフレームから再生
    b.I32(0);  // 再生の始め
    b.I32(0);  // 再生の終わり
    b.U8(0);   // 音
    b.Fixed("", 256);
    b.I32(0);  // 背景の動画: 位置・大きさ・場所・使うか
    b.I32(0);
    b.F32(0.0f);
    b.Fixed("", 256);
    b.I32(0);
    b.I32(0);  // 背景の画像
    b.I32(0);
    b.F32(0.0f);
    b.Fixed("", 256);
    b.U8(0);
    b.U8(0);   // fps の表示
    b.U8(1);   // 床の格子
    b.U8(scene.groundShadow ? 1 : 0);
    b.F32(60.0f); // fps の上限
    b.I32(0);     // 画面の取り込み
    b.I32(1);     // アクセサリの描く順の区切り
    b.F32(1.0f);  // 地面の影の明るさ
    b.U8(1);      // 地面の影を半透明にする
    b.U8(2);      // 物理（常に演算）
    b.F32(9.8f);  // 重力
    b.I32(10);
    b.F32(0.0f);
    b.F32(-1.0f);
    b.F32(0.0f);
    b.U8(0);
    // 8. 重力のキーと、セルフ影。
    b.I32(0);
    b.I32(0);
    b.I32(0);
    b.U8(0);
    b.I32(10);
    b.F32(9.8f);
    b.F32(0.0f);
    b.F32(-1.0f);
    b.F32(0.0f);
    b.U8(0);
    b.I32(0);
    b.U8(scene.selfShadowMode != 0 ? 1 : 0);
    b.F32(scene.selfShadowDistance);
    // 9. セルフ影のキー。
    b.I32(0);
    b.I32(0);
    b.I32(0);
    b.U8(scene.selfShadowMode);
    b.F32(scene.selfShadowDistance);
    b.U8(0);
    b.I32(0);
    // 10. 輪郭線の色・背景・カメラの親など。
    const float black[3] = {0.0f, 0.0f, 0.0f};
    b.Floats(black, 3);
    b.U8(0);   // 背景を黒に
    b.I32(-1); // カメラの親（なし）
    b.I32(0);
    for (int i = 0; i < 16; ++i)
        b.F32(i % 5 == 0 ? 1.0f : 0.0f);
    b.U8(0);
    b.U8(0);
    b.U8(1);   // 床を見せる
    b.I32(0);  // 移動先のフレームの欄
    b.U8(1);
    // 11. モデルごとの、フレームの登録の選択。
    for (std::size_t i = 0; i < scene.models.size(); ++i) {
        b.U8(static_cast<int>(i));
        b.I32(3); // MMD が保存する値
    }
    return b.out;
}

void RayMorphPair(float value, float low, float high, float& plus, float& minus) {
    plus = minus = 0.0f;
    if (value >= low) {
        plus = high > low ? (value - low) / (high - low) : 0.0f;
        plus = plus > 1.0f ? 1.0f : plus;
    } else {
        minus = low > 0.0f ? 1.0f - value / low : 0.0f;
        minus = minus < 0.0f ? 0.0f : minus > 1.0f ? 1.0f : minus;
    }
}

} // namespace mdsviewer
