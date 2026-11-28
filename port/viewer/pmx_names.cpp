#include "pmx_names.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace mdsviewer {

namespace {
// 範囲を外れて読もうとしたら ok を落とし、以後は 0 を返す。
struct Reader {
    const std::uint8_t* data;
    std::size_t size;
    std::size_t at = 0;
    bool ok = true;

    bool Skip(std::uint64_t n) {
        if (!ok || n > size - at) {
            ok = false;
            return false;
        }
        at += static_cast<std::size_t>(n);
        return true;
    }
    int Byte() {
        const std::size_t from = at;
        return Skip(1) ? data[from] : 0;
    }
    std::int32_t Int() {
        std::int32_t v = 0;
        const std::size_t from = at;
        if (Skip(4))
            std::memcpy(&v, data + from, 4);
        return v;
    }
    // 個数（負の値は壊れたファイル）。
    std::int32_t Count() {
        const std::int32_t v = Int();
        if (v < 0)
            ok = false;
        return ok ? v : 0;
    }
    // 長さつきの文字。中身の範囲を返す。
    bool Text(std::size_t& from, std::size_t& length) {
        const std::int32_t n = Count();
        from = at;
        length = static_cast<std::size_t>(n);
        return Skip(static_cast<std::uint64_t>(n));
    }
    void SkipText() {
        std::size_t from = 0, length = 0;
        Text(from, length);
    }
    float Float() {
        float v = 0.0f;
        const std::size_t from = at;
        if (Skip(4))
            std::memcpy(&v, data + from, 4);
        return v;
    }
    // 符号つきの番号（1・2・4 バイト。-1 は「なし」）。
    int Index(int bytes) {
        const std::size_t from = at;
        if (!Skip(static_cast<std::uint64_t>(bytes)))
            return -1;
        if (bytes == 1)
            return static_cast<std::int8_t>(data[from]);
        if (bytes == 2) {
            std::int16_t v;
            std::memcpy(&v, data + from, 2);
            return v;
        }
        std::int32_t v;
        std::memcpy(&v, data + from, 4);
        return v;
    }
    int Word() {
        const std::size_t from = at;
        return Skip(2) ? data[from] | (data[from + 1] << 8) : 0;
    }
};

void AppendUtf8(std::string& out, std::uint32_t c) {
    if (c < 0x80) {
        out.push_back(static_cast<char>(c));
    } else if (c < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (c >> 6)));
        out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
    } else if (c < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | (c >> 12)));
        out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (c >> 18)));
        out.push_back(static_cast<char>(0x80 | ((c >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
    }
}

std::string FromUtf16(const std::uint8_t* bytes, std::size_t length) {
    std::string out;
    for (std::size_t i = 0; i + 1 < length; i += 2) {
        std::uint32_t c = bytes[i] | (bytes[i + 1] << 8);
        if (c >= 0xD800 && c < 0xDC00 && i + 3 < length) {
            const std::uint32_t low = bytes[i + 2] | (bytes[i + 3] << 8);
            if (low >= 0xDC00 && low < 0xE000) {
                c = 0x10000 + ((c - 0xD800) << 10) + (low - 0xDC00);
                i += 2;
            }
        }
        if (c >= 0xD800 && c < 0xE000)
            c = 0xFFFD; // 片割れのサロゲート
        AppendUtf8(out, c);
    }
    return out;
}
} // namespace

std::vector<std::string> ReadPmxMaterialNames(const void* data, std::size_t size) {
    Reader r{static_cast<const std::uint8_t*>(data), size};
    if (size < 4 || std::memcmp(data, "PMX ", 4) != 0)
        return {};
    r.Skip(8); // 印と版
    const int flagCount = r.Byte();
    if (flagCount < 8)
        return {};
    int flags[8];
    for (int& flag : flags)
        flag = r.Byte();
    r.Skip(static_cast<std::uint64_t>(flagCount - 8));
    const bool utf16 = flags[0] == 0;
    const int extraUv = flags[1], vertexSize = flags[2], textureSize = flags[3], boneSize = flags[5];
    for (int i = 0; i < 4; ++i) // モデル名とコメント（日・英）
        r.SkipText();

    const std::int32_t vertexCount = r.Count();
    for (std::int32_t i = 0; i < vertexCount && r.ok; ++i) {
        r.Skip(12 + 12 + 8 + 16 * static_cast<std::uint64_t>(extraUv));
        switch (r.Byte()) { // 変形の方式
        case 0: r.Skip(boneSize); break;
        case 1: r.Skip(boneSize * 2 + 4); break;
        case 2:
        case 4: r.Skip(boneSize * 4 + 16); break;
        case 3: r.Skip(boneSize * 2 + 4 + 36); break;
        default: return {};
        }
        r.Skip(4); // 輪郭線の倍率
    }
    const std::int32_t faceIndexCount = r.Count();
    r.Skip(static_cast<std::uint64_t>(faceIndexCount) * vertexSize);
    const std::int32_t textureCount = r.Count();
    for (std::int32_t i = 0; i < textureCount && r.ok; ++i)
        r.SkipText();

    std::vector<std::string> names;
    const std::int32_t materialCount = r.Count();
    for (std::int32_t i = 0; i < materialCount && r.ok; ++i) {
        std::size_t from = 0, length = 0;
        if (!r.Text(from, length))
            break;
        names.push_back(utf16 ? FromUtf16(r.data + from, length)
                              : std::string(reinterpret_cast<const char*>(r.data + from), length));
        r.SkipText();                          // 英語名
        r.Skip(16 + 12 + 4 + 12 + 1 + 16 + 4); // 色・描画の旗・輪郭線
        r.Skip(static_cast<std::uint64_t>(textureSize) * 2 + 1);
        const int shared = r.Byte(); // 共有トゥーンなら番号は 1 バイト
        r.Skip(shared != 0 ? 1 : textureSize);
        r.SkipText(); // メモ
        r.Skip(4);    // 面の頂点の数
    }
    return r.ok ? names : std::vector<std::string>();
}

namespace {
PmxSkin ReadPmdSkin(Reader& r) {
    PmxSkin skin;
    r.Skip(3 + 4 + 20 + 256); // 印・版・名前・コメント
    const std::int32_t count = r.Count();
    if (!r.ok || static_cast<std::uint64_t>(count) * 38 > r.size - r.at)
        return {};
    skin.bone.assign(static_cast<std::size_t>(count) * 4, -1);
    skin.weight.assign(static_cast<std::size_t>(count) * 4, 0.0f);
    for (std::int32_t i = 0; i < count && r.ok; ++i) {
        r.Skip(12 + 12 + 8);
        const std::size_t at = static_cast<std::size_t>(i) * 4;
        skin.bone[at] = r.Word();
        skin.bone[at + 1] = r.Word();
        const float first = static_cast<float>(r.Byte()) / 100.0f;
        skin.weight[at] = first;
        skin.weight[at + 1] = 1.0f - first;
        r.Skip(1); // 輪郭線
    }
    if (!r.ok)
        return {};
    skin.vertexCount = count;
    return skin;
}
} // namespace

PmxSkin ReadPmxSkin(const void* data, std::size_t size) {
    Reader r{static_cast<const std::uint8_t*>(data), size};
    if (size >= 3 && std::memcmp(data, "Pmd", 3) == 0)
        return ReadPmdSkin(r);
    if (size < 4 || std::memcmp(data, "PMX ", 4) != 0)
        return {};
    r.Skip(8);
    const int flagCount = r.Byte();
    if (flagCount < 8)
        return {};
    int flags[8];
    for (int& flag : flags)
        flag = r.Byte();
    r.Skip(static_cast<std::uint64_t>(flagCount - 8));
    const int extraUv = flags[1], boneSize = flags[5];
    if (boneSize != 1 && boneSize != 2 && boneSize != 4)
        return {};
    for (int i = 0; i < 4; ++i)
        r.SkipText();
    const std::int32_t count = r.Count();
    // 1 頂点は少なくとも 12+12+8+1+1+4 バイト。数が壊れていたら、先に大きな枠を取らない。
    if (!r.ok || static_cast<std::uint64_t>(count) * 38 > r.size - r.at)
        return {};
    PmxSkin skin;
    skin.bone.assign(static_cast<std::size_t>(count) * 4, -1);
    skin.weight.assign(static_cast<std::size_t>(count) * 4, 0.0f);
    for (std::int32_t i = 0; i < count && r.ok; ++i) {
        r.Skip(12 + 12 + 8 + 16 * static_cast<std::uint64_t>(extraUv));
        int* bone = &skin.bone[static_cast<std::size_t>(i) * 4];
        float* weight = &skin.weight[static_cast<std::size_t>(i) * 4];
        switch (r.Byte()) {
        case 0: // BDEF1
            bone[0] = r.Index(boneSize);
            weight[0] = 1.0f;
            break;
        case 1:   // BDEF2
        case 3: { // SDEF（後ろの C・R0・R1 は読まない）
            const bool sdef = r.data[r.at - 1] == 3;
            bone[0] = r.Index(boneSize);
            bone[1] = r.Index(boneSize);
            weight[0] = r.Float();
            weight[1] = 1.0f - weight[0];
            if (sdef)
                r.Skip(36);
            break;
        }
        case 2: // BDEF4
        case 4: // QDEF
            for (int k = 0; k < 4; ++k)
                bone[k] = r.Index(boneSize);
            for (int k = 0; k < 4; ++k)
                weight[k] = r.Float();
            break;
        default:
            return {};
        }
        r.Skip(4); // 輪郭線の倍率
    }
    if (!r.ok)
        return {};
    skin.vertexCount = count;
    return skin;
}

std::vector<float> BoneWeights(const PmxSkin& skin, int bone) {
    std::vector<float> out(static_cast<std::size_t>(skin.vertexCount), 0.0f);
    if (bone < 0)
        return out;
    for (std::size_t i = 0; i < out.size(); ++i)
        for (int k = 0; k < 4; ++k)
            if (skin.bone[i * 4 + k] == bone)
                out[i] += skin.weight[i * 4 + k];
    return out;
}

std::vector<int> WeightedBones(const PmxSkin& skin) {
    std::vector<int> out;
    std::vector<bool> seen;
    for (std::size_t i = 0; i < skin.bone.size(); ++i) {
        const int bone = skin.bone[i];
        if (bone < 0 || skin.weight[i] <= 0.0f)
            continue;
        if (static_cast<std::size_t>(bone) >= seen.size())
            seen.resize(static_cast<std::size_t>(bone) + 1, false);
        if (!seen[static_cast<std::size_t>(bone)]) {
            seen[static_cast<std::size_t>(bone)] = true;
            out.push_back(bone);
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

PmxForPmm ReadPmxForPmm(const void* data, std::size_t size) {
    PmxForPmm out;
    Reader r{static_cast<const std::uint8_t*>(data), size};
    if (size < 4 || std::memcmp(data, "PMX ", 4) != 0)
        return out;
    r.Skip(8);
    const int flagCount = r.Byte();
    if (flagCount < 8)
        return out;
    int flags[8];
    for (int& flag : flags)
        flag = r.Byte();
    r.Skip(static_cast<std::uint64_t>(flagCount - 8));
    const bool utf16 = flags[0] == 0;
    const int extraUv = flags[1], vertexSize = flags[2], textureSize = flags[3], materialSize = flags[4];
    const int boneSize = flags[5], morphSize = flags[6], rigidSize = flags[7];
    const auto text = [&]() {
        std::size_t from = 0, length = 0;
        if (!r.Text(from, length))
            return std::string();
        return utf16 ? FromUtf16(r.data + from, length) : std::string(reinterpret_cast<const char*>(r.data + from), length);
    };
    // 空の名前は、MMD と同じく「Null_00」「Null_01」…にする（番号は、モデル名・ボーン名・モーフ名を読む順に進む）。
    int nullIndex = 0;
    const auto named = [&]() {
        std::string value = text();
        if (value.empty()) {
            char buffer[16];
            std::snprintf(buffer, sizeof buffer, "Null_%02d", nullIndex++);
            value = buffer;
        }
        return value;
    };
    out.name = named();
    out.nameEn = named();
    r.SkipText();
    r.SkipText();
    // 頂点・面・テクスチャ・材質は読み飛ばす。
    const std::int32_t vertexCount = r.Count();
    for (std::int32_t i = 0; i < vertexCount && r.ok; ++i) {
        r.Skip(12 + 12 + 8 + 16 * static_cast<std::uint64_t>(extraUv));
        switch (r.Byte()) {
        case 0: r.Skip(boneSize); break;
        case 1: r.Skip(boneSize * 2 + 4); break;
        case 2:
        case 4: r.Skip(boneSize * 4 + 16); break;
        case 3: r.Skip(boneSize * 2 + 4 + 36); break;
        default: return out;
        }
        r.Skip(4);
    }
    r.Skip(static_cast<std::uint64_t>(r.Count()) * vertexSize);
    const std::int32_t textureCount = r.Count();
    for (std::int32_t i = 0; i < textureCount && r.ok; ++i)
        r.SkipText();
    const std::int32_t materialCount = r.Count();
    for (std::int32_t i = 0; i < materialCount && r.ok; ++i) {
        r.SkipText();
        r.SkipText();
        r.Skip(16 + 12 + 4 + 12 + 1 + 16 + 4);
        r.Skip(static_cast<std::uint64_t>(textureSize) * 2 + 1);
        const int shared = r.Byte();
        r.Skip(shared != 0 ? 1 : textureSize);
        r.SkipText();
        r.Skip(4);
    }
    // ボーン。種類の決め方は MMD の PMX の読み込みと同じ: 移動できれば「移動」、軸の固定は「軸固定」、
    // 表示しないボーンは「先」。全部読んだあと、IK ボーンは「IK」、その的は「的」、つながりは「IK の下」。
    enum { kRotate, kMove, kIk, kOther };
    const std::int32_t boneCount = r.Count();
    std::vector<int> type(static_cast<std::size_t>(std::max(boneCount, 0)), kRotate);
    std::vector<int> ikTarget;
    std::vector<std::vector<int>> ikLinks;
    for (std::int32_t i = 0; i < boneCount && r.ok; ++i) {
        out.bones.push_back(named());
        named(); // 英語名（空なら番号だけ進む）
        r.Skip(12);
        r.Index(boneSize); // 親
        r.Skip(4);         // 変形の階層
        const int low = r.Byte();
        const int boneFlags = low | (r.Byte() << 8); // 読む順を決めるため、2 回に分ける
        if (boneFlags & 0x0001)
            r.Index(boneSize);
        else
            r.Skip(12);
        if (boneFlags & 0x0004)
            type[static_cast<std::size_t>(i)] = kMove;
        if (boneFlags & 0x0300) {
            r.Index(boneSize);
            r.Skip(4);
        }
        if (boneFlags & 0x0400) {
            type[static_cast<std::size_t>(i)] = kOther; // 軸固定
            r.Skip(12);
        }
        if (boneFlags & 0x0800)
            r.Skip(24);
        if (boneFlags & 0x2000)
            r.Skip(4);
        if (boneFlags & 0x0020) {
            out.ik.push_back(i);
            ikTarget.push_back(r.Index(boneSize));
            r.Skip(8); // 回数・角度
            const std::int32_t links = r.Count();
            std::vector<int> chain;
            for (std::int32_t l = 0; l < links && r.ok; ++l) {
                chain.push_back(r.Index(boneSize));
                if (r.Byte() == 1)
                    r.Skip(24);
            }
            ikLinks.push_back(chain);
        }
        if (!(boneFlags & 0x0008))
            type[static_cast<std::size_t>(i)] = kOther; // 表示しない（先）
    }
    if (!r.ok)
        return out;
    const auto setType = [&](int bone, int value) {
        if (bone >= 0 && bone < boneCount)
            type[static_cast<std::size_t>(bone)] = value;
    };
    for (std::size_t k = 0; k < out.ik.size(); ++k) {
        setType(out.ik[k], kIk);
        setType(ikTarget[k], kOther);
        for (int link : ikLinks[k])
            setType(link, kOther);
    }
    out.selectors.push_back(-1);
    for (std::int32_t i = 0; i < boneCount; ++i)
        if (type[static_cast<std::size_t>(i)] == kMove || type[static_cast<std::size_t>(i)] == kIk)
            out.selectors.push_back(i);
    // モーフ。
    const std::int32_t morphCount = r.Count();
    for (std::int32_t i = 0; i < morphCount && r.ok; ++i) {
        out.morphs.push_back(named());
        named();
        out.morphPanel.push_back(r.Byte());
        const int kind = r.Byte();
        const std::int32_t offsets = r.Count();
        std::uint64_t each = 0;
        switch (kind) {
        case 0: // グループ
        case 9: // フリップ
            each = static_cast<std::uint64_t>(morphSize) + 4;
            break;
        case 1: each = static_cast<std::uint64_t>(vertexSize) + 12; break;
        case 2: each = static_cast<std::uint64_t>(boneSize) + 12 + 16; break;
        case 3:
        case 4:
        case 5:
        case 6:
        case 7: each = static_cast<std::uint64_t>(vertexSize) + 16; break;
        case 8: each = static_cast<std::uint64_t>(materialSize) + 1 + 4 * 28; break;
        case 10: each = static_cast<std::uint64_t>(rigidSize) + 1 + 24; break;
        default: return out;
        }
        r.Skip(each * static_cast<std::uint64_t>(offsets));
    }
    // 表示枠。表情の枠（モーフの入った枠）が 1 つでもあれば、MMD は「表情」の枠を足す（数は 1 バイトに切る）。
    const std::int32_t frameCount = r.Count();
    std::uint32_t morphEntries = 0;
    for (std::int32_t f = 0; f < frameCount && r.ok; ++f) {
        r.SkipText();
        r.SkipText();
        r.Skip(1);
        const std::int32_t entries = r.Count();
        for (std::int32_t e = 0; e < entries && r.ok; ++e) {
            const int kind = r.Byte();
            r.Skip(kind != 0 ? morphSize : boneSize);
            morphEntries += kind != 0 ? 1u : 0u;
        }
    }
    if (!r.ok)
        return out;
    out.groupCount = static_cast<unsigned char>(frameCount + ((morphEntries & 0xFF) != 0 ? 1 : 0));
    out.ok = true;
    return out;
}

void WeightColor(float weight, float rgb[3]) {
    // 青 → 水色 → 緑 → 黄 → 赤 を、4 つの区間で直線につなぐ。
    static const float kStops[5][3] = {{0.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 1.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}};
    const float t = (weight < 0.0f ? 0.0f : weight > 1.0f ? 1.0f : weight) * 4.0f;
    const int at = t >= 4.0f ? 3 : static_cast<int>(t);
    const float f = t - static_cast<float>(at);
    for (int c = 0; c < 3; ++c)
        rgb[c] = kStops[at][c] + (kStops[at + 1][c] - kStops[at][c]) * f;
}

} // namespace mdsviewer
