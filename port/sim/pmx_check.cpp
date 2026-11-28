#include "pmx_check.hpp"

#include <cstdio>
#include <cstring>
#include <vector>

#if defined(_WIN32)
#include <cwchar>
#endif

namespace mdssim {

namespace {

// 範囲を越えたら ok が false になり、以後は何も読まない読み取り器。
struct Reader {
    const std::uint8_t* data;
    std::size_t size;
    std::size_t at = 0;
    bool ok = true;

    void Skip(std::size_t bytes) {
        if (!ok || bytes > size - at)
            ok = false;
        else
            at += bytes;
    }
    std::uint8_t U8() {
        if (!ok || at >= size) {
            ok = false;
            return 0;
        }
        return data[at++];
    }
    std::uint16_t U16() {
        const std::uint16_t lo = U8();
        return static_cast<std::uint16_t>(lo | (U8() << 8));
    }
    std::int32_t I32() {
        std::uint32_t value = 0;
        for (int shift = 0; shift < 32; shift += 8)
            value |= static_cast<std::uint32_t>(U8()) << shift;
        return static_cast<std::int32_t>(value);
    }
    // 個数。負や、残りの長さでは絶対に入らない数は「切れている」とみなす。
    std::int32_t Count(std::size_t minBytesEach) {
        const std::int32_t count = I32();
        if (count < 0 || (minBytesEach != 0 &&
                          static_cast<std::size_t>(count) > (size - at) / minBytesEach + 1))
            ok = false;
        return ok ? count : 0;
    }
    void Text() {
        const std::int32_t length = I32();
        if (length < 0)
            ok = false;
        else
            Skip(static_cast<std::size_t>(length));
    }
};

// 表示枠の区画の場所（PadPmxDisplayFrames が使う）。
struct FrameSection {
    std::uint8_t encoding = 0; // 0 = UTF-16、1 = UTF-8
    std::size_t countAt = 0;   // 表示枠の数（4 バイト）の位置
    std::size_t end = 0;       // 最後の表示枠の次の位置（剛体の数の位置）
    std::int32_t count = 0;
};

PmxCheck Walk(const std::uint8_t* data, std::size_t size, FrameSection* frames) {
    if (size < 4 || std::memcmp(data, "PMX ", 4) != 0)
        return PmxCheck::NotPmx;
    Reader r{data, size};
    r.Skip(4);
    float version = 0.0f;
    if (size >= 8)
        std::memcpy(&version, data + 4, 4);
    r.Skip(4);
    const std::uint8_t globalCount = r.U8();
    if (!r.ok || globalCount < 8)
        return PmxCheck::Truncated;
    std::uint8_t globals[8] = {};
    for (int i = 0; i < 8; ++i)
        globals[i] = r.U8();
    frames->encoding = globals[0];
    r.Skip(static_cast<std::size_t>(globalCount) - 8);
    const std::size_t additionalUv = globals[1];
    const std::size_t vertexIndex = globals[2], textureIndex = globals[3];
    const std::size_t materialIndex = globals[4], boneIndex = globals[5];
    const std::size_t morphIndex = globals[6], rigidIndex = globals[7];
    const auto validIndex = [](std::size_t bytes) { return bytes == 1 || bytes == 2 || bytes == 4; };
    if (!r.ok || additionalUv > 4 || !validIndex(vertexIndex) || !validIndex(textureIndex) ||
        !validIndex(materialIndex) || !validIndex(boneIndex) || !validIndex(morphIndex) ||
        !validIndex(rigidIndex))
        return PmxCheck::Truncated;

    for (int i = 0; i < 4; ++i) // モデル名（日・英）、コメント（日・英）
        r.Text();

    // ---- 頂点 ----
    for (std::int32_t i = 0, n = r.Count(37); i < n && r.ok; ++i) {
        r.Skip(12 + 12 + 8 + 16 * additionalUv);
        switch (r.U8()) { // ウェイトの方式
        case 0: r.Skip(boneIndex); break;                  // BDEF1
        case 1: r.Skip(2 * boneIndex + 4); break;          // BDEF2
        case 2: r.Skip(4 * boneIndex + 16); break;         // BDEF4
        case 3: r.Skip(2 * boneIndex + 4 + 36); break;     // SDEF
        case 4: r.Skip(4 * boneIndex + 16); break;         // QDEF（2.1）
        default: r.ok = false; break;
        }
        r.Skip(4); // 輪郭の倍率
    }
    // ---- 面 ----
    r.Skip(static_cast<std::size_t>(r.Count(vertexIndex)) * vertexIndex);
    // ---- テクスチャ ----
    for (std::int32_t i = 0, n = r.Count(4); i < n && r.ok; ++i)
        r.Text();
    // ---- 材質 ----
    for (std::int32_t i = 0, n = r.Count(60); i < n && r.ok; ++i) {
        r.Text();
        r.Text();
        r.Skip(16 + 12 + 4 + 12 + 1 + 16 + 4); // 色、描画フラグ、輪郭
        r.Skip(2 * textureIndex + 1);          // テクスチャ、スフィア、スフィアの方式
        if (r.U8() != 0)
            r.Skip(1); // 共有トゥーンの番号
        else
            r.Skip(textureIndex);
        r.Text(); // メモ
        r.Skip(4); // 面の数
    }
    // ---- ボーン ----
    for (std::int32_t i = 0, n = r.Count(20); i < n && r.ok; ++i) {
        r.Text();
        r.Text();
        r.Skip(12 + boneIndex + 4);
        const std::uint16_t flags = r.U16();
        r.Skip((flags & 0x0001) ? boneIndex : 12); // 接続先
        if (flags & 0x0300)                        // 回転付与・移動付与
            r.Skip(boneIndex + 4);
        if (flags & 0x0400) // 軸固定
            r.Skip(12);
        if (flags & 0x0800) // ローカル軸
            r.Skip(24);
        if (flags & 0x2000) // 外部親
            r.Skip(4);
        if (flags & 0x0020) { // IK
            r.Skip(boneIndex + 4 + 4);
            for (std::int32_t k = 0, links = r.Count(boneIndex + 1); k < links && r.ok; ++k) {
                r.Skip(boneIndex);
                if (r.U8() != 0)
                    r.Skip(24); // 角度制限
            }
        }
    }
    // ---- モーフ ----
    for (std::int32_t i = 0, n = r.Count(14); i < n && r.ok; ++i) {
        r.Text();
        r.Text();
        r.Skip(1); // パネル
        const std::uint8_t type = r.U8();
        std::size_t each = 0;
        switch (type) {
        case 0: each = morphIndex + 4; break;              // グループ
        case 1: each = vertexIndex + 12; break;            // 頂点
        case 2: each = boneIndex + 12 + 16; break;         // ボーン
        case 3: case 4: case 5: case 6: case 7:
            each = vertexIndex + 16; break;                // UV・追加 UV
        case 8: each = materialIndex + 1 + 112; break;     // 材質
        case 9: each = morphIndex + 4; break;              // フリップ（2.1）
        case 10: each = rigidIndex + 1 + 12 + 12; break;   // インパルス（2.1）
        default: r.ok = false; break;
        }
        r.Skip(static_cast<std::size_t>(r.Count(each)) * each);
    }
    // ---- 表示枠 ----
    frames->countAt = r.at;
    frames->count = r.Count(13);
    for (std::int32_t i = 0; i < frames->count && r.ok; ++i) {
        r.Text();
        r.Text();
        r.Skip(1);
        for (std::int32_t k = 0, items = r.Count(2); k < items && r.ok; ++k)
            r.Skip(r.U8() == 0 ? boneIndex : morphIndex);
    }
    frames->end = r.at;
    // ---- 剛体 ----
    for (std::int32_t i = 0, n = r.Count(70); i < n && r.ok; ++i) {
        r.Text();
        r.Text();
        r.Skip(boneIndex + 1 + 2 + 1 + 12 + 12 + 12 + 20 + 1);
    }
    // ---- ジョイント ----
    for (std::int32_t i = 0, n = r.Count(100); i < n && r.ok; ++i) {
        r.Text();
        r.Text();
        r.Skip(1 + 2 * rigidIndex + 12 + 12 + 48 + 24);
    }
    // 2.1 にはこのあとソフトボディがあるが、コアは読まないので見ない。
    (void)version;
    return r.ok ? PmxCheck::Complete : PmxCheck::Truncated;
}

// 文字列（長さ 4 バイト＋中身）を書く。text は UTF-16 の基本面の文字だけ。
void PutText(std::vector<char>& out, const char16_t* text, std::uint8_t encoding) {
    std::vector<char> bytes;
    for (; *text != 0; ++text) {
        const char16_t c = *text;
        if (encoding == 0) {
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
    const std::uint32_t length = static_cast<std::uint32_t>(bytes.size());
    for (int i = 0; i < 4; ++i)
        out.push_back(static_cast<char>((length >> (8 * i)) & 0xFF));
    out.insert(out.end(), bytes.begin(), bytes.end());
}

} // namespace

PmxCheck CheckPmx(const std::uint8_t* data, std::size_t size) {
    FrameSection frames;
    return Walk(data, size, &frames);
}

bool PadPmxDisplayFrames(std::vector<char>& data) {
    FrameSection frames;
    if (Walk(reinterpret_cast<const std::uint8_t*>(data.data()), data.size(), &frames) !=
            PmxCheck::Complete ||
        frames.count >= 2)
        return false;
    // 足りない分を、今ある枠のうしろに足す（1 つ目の枠は Root のまま）。
    // 名前は空にしない（コアは空の名前に Null_00 から番号を振るので、剛体などの番号がずれる）。
    std::vector<char> added;
    static const char16_t* const kNames[2][2] = {{u"Root", u"Root"}, {u"表情", u"Exp"}};
    for (std::int32_t f = frames.count; f < 2; ++f) {
        PutText(added, kNames[f][0], frames.encoding);
        PutText(added, kNames[f][1], frames.encoding);
        added.push_back(1); // 特殊枠
        added.insert(added.end(), std::size_t{4}, char{0}); // 中身 0 個
    }
    data.insert(data.begin() + static_cast<std::ptrdiff_t>(frames.end), added.begin(), added.end());
    data[frames.countAt] = 2;
    for (int i = 1; i < 4; ++i)
        data[frames.countAt + static_cast<std::size_t>(i)] = 0;
    return true;
}

PmxCheck CheckPmxFile(const std::string& path) {
    std::FILE* file = nullptr;
#if defined(_WIN32)
    // Windows のファイル名は UTF-16。UTF-8 から直して開く（ASCII の範囲は 1 対 1）。
    std::wstring wide;
    for (std::size_t i = 0; i < path.size();) {
        std::uint32_t c = static_cast<std::uint8_t>(path[i]);
        int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        c &= extra == 3 ? 0x07 : extra == 2 ? 0x0F : extra == 1 ? 0x1F : 0x7F;
        ++i;
        for (; extra > 0 && i < path.size(); --extra, ++i)
            c = (c << 6) | (static_cast<std::uint8_t>(path[i]) & 0x3F);
        if (c >= 0x10000) {
            c -= 0x10000;
            wide += static_cast<wchar_t>(0xD800 + (c >> 10));
            wide += static_cast<wchar_t>(0xDC00 + (c & 0x3FF));
        } else {
            wide += static_cast<wchar_t>(c == '/' ? L'\\' : c);
        }
    }
    file = _wfopen(wide.c_str(), L"rb");
#else
    file = std::fopen(path.c_str(), "rb");
#endif
    if (file == nullptr)
        return PmxCheck::Truncated;
    std::vector<std::uint8_t> bytes;
    std::uint8_t chunk[65536];
    for (std::size_t n; (n = std::fread(chunk, 1, sizeof chunk, file)) > 0;)
        bytes.insert(bytes.end(), chunk, chunk + n);
    std::fclose(file);
    return CheckPmx(bytes.data(), bytes.size());
}

} // namespace mdssim
