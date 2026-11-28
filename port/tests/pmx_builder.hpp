// テスト用の、いちばん小さな PMX（箱 1 つ・ボーン 1 本・材質 1 つ）をメモリの上で組み立てる。
// 表示枠と剛体の数を変えられる。中身は tools/make_test_pmx.py（mac-ci）と同じ形。
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace pmxbuild {

struct Frame {
    std::u16string name, nameEn;
    bool special = false;
    std::vector<std::pair<int, int>> entries; // （0 = ボーン・1 = モーフ, 番号）
};

struct Options {
    std::vector<Frame> frames;
    bool utf8 = false;  // 文字コード（既定は UTF-16）
    int rigids = 0;     // 剛体の数（ボーン 0 に付く箱。名前は「剛体」）
};

inline void PutI32(std::vector<char>& out, std::int32_t v) {
    for (int i = 0; i < 4; ++i)
        out.push_back(static_cast<char>((static_cast<std::uint32_t>(v) >> (8 * i)) & 0xFF));
}
inline void PutF32(std::vector<char>& out, float v) {
    std::uint32_t bits;
    std::memcpy(&bits, &v, 4);
    PutI32(out, static_cast<std::int32_t>(bits));
}
inline void PutU8(std::vector<char>& out, int v) { out.push_back(static_cast<char>(v)); }

inline void PutText(std::vector<char>& out, const std::u16string& s, bool utf8) {
    std::vector<char> bytes;
    for (char16_t c : s) { // 基本面の文字だけ
        if (!utf8) {
            bytes.push_back(static_cast<char>(c & 0xFF));
            bytes.push_back(static_cast<char>(c >> 8));
        } else if (c < 0x80) {
            bytes.push_back(static_cast<char>(c));
        } else if (c < 0x800) {
            bytes.push_back(static_cast<char>(0xC0 | (c >> 6)));
            bytes.push_back(static_cast<char>(0x80 | (c & 0x3F)));
        } else {
            bytes.push_back(static_cast<char>(0xE0 | (c >> 12)));
            bytes.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
            bytes.push_back(static_cast<char>(0x80 | (c & 0x3F)));
        }
    }
    PutI32(out, static_cast<std::int32_t>(bytes.size()));
    out.insert(out.end(), bytes.begin(), bytes.end());
}

inline std::vector<char> BoxPmx(const Options& o) {
    std::vector<char> out = {'P', 'M', 'X', ' '};
    PutF32(out, 2.0f);
    // 文字コード、追加 UV 0、頂点 2 バイト、テクスチャ・材質・ボーン・モーフ・剛体 1 バイト
    const int globals[9] = {8, o.utf8 ? 1 : 0, 0, 2, 1, 1, 1, 1, 1};
    for (int g : globals)
        PutU8(out, g);
    PutText(out, u"箱", o.utf8);
    PutText(out, u"Box", o.utf8);
    PutText(out, u"test model", o.utf8);
    PutText(out, u"test model", o.utf8);

    // 頂点 4 つ（正方形 1 枚、BDEF1 でボーン 0）と面 2 つ。
    const float corner[4][2] = {{-1, 0}, {-1, 2}, {1, 2}, {1, 0}};
    PutI32(out, 4);
    for (const auto& c : corner) {
        const float values[8] = {c[0], c[1], 0, 0, 0, -1, (c[0] + 1) / 2, c[1] / 2};
        for (float v : values)
            PutF32(out, v);
        PutU8(out, 0); // BDEF1
        PutU8(out, 0); // ボーン 0
        PutF32(out, 1.0f);
    }
    const int index[6] = {0, 1, 2, 0, 2, 3};
    PutI32(out, 6);
    for (int i : index) {
        PutU8(out, i);
        PutU8(out, 0);
    }
    PutI32(out, 0); // テクスチャ

    PutI32(out, 1); // 材質
    PutText(out, u"箱", o.utf8);
    PutText(out, u"box", o.utf8);
    const float colors[15] = {0.9f, 0.55f, 0.25f, 1.0f, 0.2f, 0.2f, 0.2f, 10.0f, 0.45f, 0.28f, 0.12f};
    for (int i = 0; i < 11; ++i)
        PutF32(out, colors[i]);
    PutU8(out, 0x10 | 0x02 | 0x04 | 0x08);
    for (float v : {0.0f, 0.0f, 0.0f, 1.0f, 1.0f}) // 輪郭の色・太さ
        PutF32(out, v);
    PutU8(out, 0xFF); // テクスチャなし
    PutU8(out, 0xFF); // スフィアなし
    PutU8(out, 0);
    PutU8(out, 1); // 共有トゥーン
    PutU8(out, 0);
    PutText(out, u"", o.utf8);
    PutI32(out, 6);

    PutI32(out, 1); // ボーン
    PutText(out, u"センター", o.utf8);
    PutText(out, u"center", o.utf8);
    for (int i = 0; i < 3; ++i)
        PutF32(out, 0.0f);
    PutU8(out, 0xFF); // 親なし
    PutI32(out, 0);   // 変形階層
    const int flags = 0x0002 | 0x0004 | 0x0008 | 0x0010;
    PutU8(out, flags & 0xFF);
    PutU8(out, flags >> 8);
    for (float v : {0.0f, 1.0f, 0.0f})
        PutF32(out, v);

    PutI32(out, 0); // モーフ

    PutI32(out, static_cast<std::int32_t>(o.frames.size())); // 表示枠
    for (const Frame& f : o.frames) {
        PutText(out, f.name, o.utf8);
        PutText(out, f.nameEn, o.utf8);
        PutU8(out, f.special ? 1 : 0);
        PutI32(out, static_cast<std::int32_t>(f.entries.size()));
        for (const auto& e : f.entries) {
            PutU8(out, e.first);
            PutU8(out, e.second);
        }
    }

    PutI32(out, o.rigids); // 剛体
    for (int i = 0; i < o.rigids; ++i) {
        PutText(out, u"剛体", o.utf8);
        PutText(out, u"rigid", o.utf8);
        PutU8(out, 0);    // ボーン 0
        PutU8(out, 0);    // グループ
        PutU8(out, 0xFF); // 当たる相手
        PutU8(out, 0xFF);
        PutU8(out, 1); // 箱
        for (float v : {1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.5f, 0.5f, 0.0f, 0.5f})
            PutF32(out, v);
        PutU8(out, 0); // ボーン追従
    }
    PutI32(out, 0); // ジョイント
    return out;
}

// PMX Editor が付ける 2 つの特殊枠。
inline Frame RootFrame(std::vector<std::pair<int, int>> entries = {}) {
    return Frame{u"Root", u"Root", true, std::move(entries)};
}
inline Frame FacialFrame() { return Frame{u"表情", u"Exp", true, {}}; }

} // namespace pmxbuild
