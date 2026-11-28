// ===========================================================================
// 画像ファイルを RGBA に読む（DecodeImageFile / DecodeImageMemory の実体）
// ===========================================================================
// MMD 本家は D3DX（D3DXCreateTextureFromFileEx）で画像を読む。D3DX が読める形式は
//   bmp / dib / jpg / png / tga / dds / hdr / pfm / ppm
// の 9 つで、判別は拡張子ではなく中身で行う（.sph / .spa の中身は BMP や PNG）。
// ここでも同じく中身で判別する。
//   DDS・PFM … 自前（下）
//   それ以外 … stb_image（JPEG・PNG・BMP/DIB・TGA・HDR・PPM）
// ===========================================================================
#include "texture_cache.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_ONLY_BMP
#define STBI_ONLY_TGA
#define STBI_ONLY_HDR
#define STBI_ONLY_PNM
#define STBI_NO_STDIO
#define STBI_FAILURE_USERMSG
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4244 4456 4457)
#endif
#include "stb_image.h"
#if defined(_MSC_VER)
#pragma warning(pop)
#endif

namespace mdsviewer {

namespace {

std::string Lower(std::string text) {
    for (char& c : text)
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c - 'A' + 'a');
    return text;
}

bool IsFile(const std::string& path) {
    SDL_PathInfo info{};
    return SDL_GetPathInfo(path.c_str(), &info) && info.type == SDL_PATHTYPE_FILE;
}

// 大文字・小文字を無視して、実際にある名前に直す。見つからなければ空。
std::string ResolveIgnoringCase(const std::string& path) {
    if (IsFile(path))
        return path;
    // 先頭（ドライブや /）はそのまま、あとは 1 階層ずつ実在の名前を探す。
    std::size_t start = 0;
    std::string resolved;
    if (path.size() >= 2 && path[1] == ':') {
        resolved = path.substr(0, 2);
        start = 2;
    }
    if (start < path.size() && path[start] == '/') {
        resolved += '/';
        ++start;
    }
    while (start < path.size()) {
        std::size_t end = path.find('/', start);
        if (end == std::string::npos)
            end = path.size();
        const std::string part = path.substr(start, end - start);
        start = end + 1;
        if (part.empty() || part == ".")
            continue;
        const std::string parent = resolved.empty() ? "." : resolved;
        std::string found;
        int count = 0;
        if (char** names = SDL_GlobDirectory(parent.c_str(), nullptr, 0, &count)) {
            const std::string wanted = Lower(part);
            for (int i = 0; i < count && found.empty(); ++i)
                if (Lower(names[i]) == wanted)
                    found = names[i];
            SDL_free(names);
        }
        if (found.empty())
            return {};
        if (!resolved.empty() && resolved.back() != '/')
            resolved += '/';
        resolved += found;
    }
    return IsFile(resolved) ? resolved : std::string();
}

Uint32 ReadU32(const Uint8* p) {
    return p[0] | (p[1] << 8) | (p[2] << 16) | (static_cast<Uint32>(p[3]) << 24);
}
Uint8 ToByte(float value) {
    if (!(value > 0.0f))
        return 0;
    return value >= 1.0f ? 255 : static_cast<Uint8>(value * 255.0f + 0.5f);
}

// ---- DDS --------------------------------------------------------------------
// 対応: 圧縮なし（ビットマスクで表せる 8〜32 ビット）、DXT1〜DXT5、
//       16 ビット整数 RGBA（36）、半精度 RGBA（113）、単精度 RGBA（116）。
// 立方体や複数階層のファイルは、最初の面のいちばん大きい絵だけ読む。
// DX10 拡張ヘッダは D3DX9（＝MMD 本家）も読めないので対応しない。
void Rgb565(Uint32 c, Uint8 out[3]) {
    const Uint32 r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
    out[0] = static_cast<Uint8>((r << 3) | (r >> 2));
    out[1] = static_cast<Uint8>((g << 2) | (g >> 4));
    out[2] = static_cast<Uint8>((b << 3) | (b >> 2));
}
// 色の 8 バイト（DXT 共通）。punchThrough は DXT1 の「透明つき」の並び。
void DecodeColorBlock(const Uint8* block, bool punchThrough, Uint8 out[16][4]) {
    const Uint32 c0 = block[0] | (block[1] << 8), c1 = block[2] | (block[3] << 8);
    Uint8 palette[4][4]{};
    Rgb565(c0, palette[0]);
    Rgb565(c1, palette[1]);
    palette[0][3] = palette[1][3] = palette[2][3] = palette[3][3] = 255;
    if (c0 > c1 || !punchThrough) {
        for (int i = 0; i < 3; ++i) {
            palette[2][i] = static_cast<Uint8>((2 * palette[0][i] + palette[1][i] + 1) / 3);
            palette[3][i] = static_cast<Uint8>((palette[0][i] + 2 * palette[1][i] + 1) / 3);
        }
    } else {
        for (int i = 0; i < 3; ++i)
            palette[2][i] = static_cast<Uint8>((palette[0][i] + palette[1][i]) / 2);
        palette[3][0] = palette[3][1] = palette[3][2] = palette[3][3] = 0;
    }
    const Uint32 bits = ReadU32(block + 4);
    for (int i = 0; i < 16; ++i)
        std::memcpy(out[i], palette[(bits >> (2 * i)) & 3], 4);
}
float HalfToFloat(Uint16 h) {
    const int exponent = (h >> 10) & 31, mantissa = h & 1023;
    float value;
    if (exponent == 0)
        value = std::ldexp(static_cast<float>(mantissa), -24);
    else if (exponent == 31)
        value = mantissa == 0 ? 65504.0f : 0.0f; // 無限大は上限へ、非数は 0 へ
    else
        value = std::ldexp(static_cast<float>(mantissa + 1024), exponent - 25);
    return (h & 0x8000) ? -value : value;
}
// マスクで取り出した値を 0〜255 に引き伸ばす。
Uint8 MaskedChannel(Uint32 pixel, Uint32 mask) {
    if (mask == 0)
        return 0;
    int shift = 0;
    while (((mask >> shift) & 1u) == 0)
        ++shift;
    const Uint32 top = mask >> shift;
    return static_cast<Uint8>(((pixel & mask) >> shift) * 255u / top);
}

bool DecodeDds(const Uint8* file, std::size_t size, DecodedImage& image, std::string& error) {
    if (size < 128 || ReadU32(file + 4) != 124) {
        error = "DDS: ヘッダが壊れている";
        return false;
    }
    const Uint32 height = ReadU32(file + 12), width = ReadU32(file + 16);
    const Uint32 formatFlags = ReadU32(file + 80), fourCC = ReadU32(file + 84);
    const Uint32 bitCount = ReadU32(file + 88);
    Uint32 masks[4] = {ReadU32(file + 92), ReadU32(file + 96), ReadU32(file + 100),
                       ReadU32(file + 104)};
    // 画素の幅からはみ出したマスクは切る。それで輝度のマスクが空になるファイル
    //（8 ビットなのに 0xFF000000 と書く道具がある）は、全ビットを輝度として読む。
    const Uint32 usable = bitCount >= 32 ? 0xFFFFFFFFu : ((1u << bitCount) - 1u);
    for (Uint32& mask : masks)
        mask &= usable;
    if ((formatFlags & 0x20000) != 0 && masks[0] == 0)
        masks[0] = usable & ~masks[3];
    if (width == 0 || height == 0 || width > 16384 || height > 16384) {
        error = "DDS: 大きさが不正";
        return false;
    }
    const Uint8* data = file + 128;
    const std::size_t left = size - 128;
    const std::size_t pixels = static_cast<std::size_t>(width) * height;
    image.width = width;
    image.height = height;
    image.rgba.assign(pixels * 4, 255);
    const auto truncated = [&error] {
        error = "DDS: 途中で切れている";
        return false;
    };

    constexpr Uint32 kFourCC = 0x4, kRgb = 0x40, kLuminance = 0x20000, kAlphaPixels = 0x1,
                     kAlphaOnly = 0x2;
    const auto tag = [](char a, char b, char c, char d) {
        return static_cast<Uint32>(a) | (static_cast<Uint32>(b) << 8) |
               (static_cast<Uint32>(c) << 16) | (static_cast<Uint32>(d) << 24);
    };
    if (formatFlags & kFourCC) {
        int dxt = 0;
        for (int i = 1; i <= 5; ++i)
            if (fourCC == tag('D', 'X', 'T', static_cast<char>('0' + i)))
                dxt = i;
        if (dxt != 0) {
            const std::size_t blockBytes = dxt == 1 ? 8 : 16;
            const Uint32 blocksX = (width + 3) / 4, blocksY = (height + 3) / 4;
            if (left < static_cast<std::size_t>(blocksX) * blocksY * blockBytes)
                return truncated();
            for (Uint32 by = 0; by < blocksY; ++by)
                for (Uint32 bx = 0; bx < blocksX; ++bx) {
                    const Uint8* block =
                        data + (static_cast<std::size_t>(by) * blocksX + bx) * blockBytes;
                    Uint8 texels[16][4];
                    DecodeColorBlock(dxt == 1 ? block : block + 8, dxt == 1, texels);
                    if (dxt == 2 || dxt == 3) { // 4 ビットのアルファがそのまま並ぶ
                        for (int i = 0; i < 16; ++i)
                            texels[i][3] =
                                static_cast<Uint8>(((block[i / 2] >> (4 * (i & 1))) & 15) * 17);
                    } else if (dxt == 4 || dxt == 5) { // 2 つの端の値を 8 段に補間
                        Uint8 alpha[8] = {block[0], block[1]};
                        if (alpha[0] > alpha[1]) {
                            for (int i = 1; i < 7; ++i)
                                alpha[1 + i] = static_cast<Uint8>(
                                    ((7 - i) * alpha[0] + i * alpha[1] + 3) / 7);
                        } else {
                            for (int i = 1; i < 5; ++i)
                                alpha[1 + i] = static_cast<Uint8>(
                                    ((5 - i) * alpha[0] + i * alpha[1] + 2) / 5);
                            alpha[6] = 0;
                            alpha[7] = 255;
                        }
                        Uint64 bits = 0;
                        for (int i = 0; i < 6; ++i)
                            bits |= static_cast<Uint64>(block[2 + i]) << (8 * i);
                        for (int i = 0; i < 16; ++i)
                            texels[i][3] = alpha[(bits >> (3 * i)) & 7];
                    }
                    for (int i = 0; i < 16; ++i) {
                        const Uint32 x = bx * 4 + (i & 3), y = by * 4 + (i >> 2);
                        if (x < width && y < height)
                            std::memcpy(&image.rgba[(static_cast<std::size_t>(y) * width + x) * 4],
                                        texels[i], 4);
                    }
                }
            return true;
        }
        if (fourCC == 36) { // A16B16G16R16
            if (left < pixels * 8)
                return truncated();
            for (std::size_t i = 0; i < pixels * 4; ++i)
                image.rgba[i] = data[i * 2 + 1];
            return true;
        }
        if (fourCC == 113) { // A16B16G16R16F
            if (left < pixels * 8)
                return truncated();
            for (std::size_t i = 0; i < pixels * 4; ++i)
                image.rgba[i] = ToByte(
                    HalfToFloat(static_cast<Uint16>(data[i * 2] | (data[i * 2 + 1] << 8))));
            return true;
        }
        if (fourCC == 116) { // A32B32G32R32F
            if (left < pixels * 16)
                return truncated();
            for (std::size_t i = 0; i < pixels * 4; ++i) {
                float value;
                std::memcpy(&value, data + i * 4, 4);
                image.rgba[i] = ToByte(value);
            }
            return true;
        }
        char name[5] = {static_cast<char>(fourCC), static_cast<char>(fourCC >> 8),
                        static_cast<char>(fourCC >> 16), static_cast<char>(fourCC >> 24), 0};
        error = fourCC < 256 ? "DDS: 未対応の形式（D3DFMT " + std::to_string(fourCC) + "）"
                             : std::string("DDS: 未対応の形式（") + name + "）";
        return false;
    }
    if ((formatFlags & (kRgb | kLuminance | kAlphaOnly)) == 0 || bitCount < 8 || bitCount > 32 ||
        bitCount % 8 != 0) {
        error = "DDS: 未対応の画素形式";
        return false;
    }
    const std::size_t bytes = bitCount / 8;
    if (left < pixels * bytes)
        return truncated();
    const bool hasAlpha = (formatFlags & (kAlphaPixels | kAlphaOnly)) != 0 && masks[3] != 0;
    for (std::size_t i = 0; i < pixels; ++i) {
        Uint32 pixel = 0;
        for (std::size_t b = 0; b < bytes; ++b)
            pixel |= static_cast<Uint32>(data[i * bytes + b]) << (8 * b);
        Uint8* out = &image.rgba[i * 4];
        if (formatFlags & kAlphaOnly) {
            out[0] = out[1] = out[2] = 255;
        } else if (formatFlags & kLuminance) {
            out[0] = out[1] = out[2] = MaskedChannel(pixel, masks[0]);
        } else {
            out[0] = MaskedChannel(pixel, masks[0]);
            out[1] = MaskedChannel(pixel, masks[1]);
            out[2] = MaskedChannel(pixel, masks[2]);
        }
        out[3] = hasAlpha ? MaskedChannel(pixel, masks[3]) : 255;
    }
    return true;
}

// ---- PFM（小数の RGB / グレー。下の行から並ぶ）----------------------------------
bool DecodePfm(const Uint8* file, std::size_t size, DecodedImage& image, std::string& error) {
    const bool color = file[1] == 'F';
    std::size_t at = 2;
    double numbers[3]{};
    for (double& number : numbers) {
        while (at < size && (file[at] == ' ' || file[at] == '\n' || file[at] == '\r' ||
                             file[at] == '\t'))
            ++at;
        char text[32]{};
        std::size_t n = 0;
        while (at < size && n < sizeof text - 1 && file[at] > ' ')
            text[n++] = static_cast<char>(file[at++]);
        if (n == 0) {
            error = "PFM: ヘッダが壊れている";
            return false;
        }
        number = std::atof(text);
    }
    ++at; // ヘッダの終わりの空白 1 文字
    const Uint32 width = static_cast<Uint32>(numbers[0]), height = static_cast<Uint32>(numbers[1]);
    const bool littleEndian = numbers[2] < 0;
    const std::size_t channels = color ? 3 : 1;
    const std::size_t pixels = static_cast<std::size_t>(width) * height;
    if (width == 0 || height == 0 || width > 16384 || height > 16384 || at > size ||
        size - at < pixels * channels * 4) {
        error = "PFM: 途中で切れている";
        return false;
    }
    image.width = width;
    image.height = height;
    image.rgba.assign(pixels * 4, 255);
    for (Uint32 y = 0; y < height; ++y)
        for (Uint32 x = 0; x < width; ++x) {
            const Uint8* source =
                file + at + (static_cast<std::size_t>(height - 1 - y) * width + x) * channels * 4;
            Uint8* out = &image.rgba[(static_cast<std::size_t>(y) * width + x) * 4];
            for (std::size_t c = 0; c < 3; ++c) {
                const Uint8* p = source + (color ? c : 0) * 4;
                const Uint8 swapped[4] = {p[3], p[2], p[1], p[0]};
                float value;
                std::memcpy(&value, littleEndian ? p : swapped, 4);
                out[c] = ToByte(value);
            }
        }
    return true;
}

} // namespace

DecodedImage DecodeImageMemory(const void* bytes, std::size_t size, std::string& error) {
    DecodedImage image;
    const Uint8* file = static_cast<const Uint8*>(bytes);
    if (size < 4) {
        error = "短すぎる";
        return image;
    }
    if (std::memcmp(file, "DDS ", 4) == 0) {
        if (!DecodeDds(file, size, image, error))
            image = {};
        return image;
    }
    if (file[0] == 'P' && (file[1] == 'F' || file[1] == 'f') && file[2] <= ' ') {
        if (!DecodePfm(file, size, image, error))
            image = {};
        return image;
    }
    // HDR は D3DX と同じく、明るさをそのまま 0〜1 で切って 8 ビットにする（ガンマ補正なし）。
    stbi_hdr_to_ldr_gamma(1.0f);
    stbi_hdr_to_ldr_scale(1.0f);
    int width = 0, height = 0, channels = 0;
    stbi_uc* pixels =
        stbi_load_from_memory(file, static_cast<int>(size), &width, &height, &channels, 4);
    if (pixels == nullptr) {
        error = std::string("未対応か壊れた画像（") + stbi_failure_reason() + "）";
        return image;
    }
    image.width = static_cast<Uint32>(width);
    image.height = static_cast<Uint32>(height);
    image.rgba.assign(pixels, pixels + static_cast<std::size_t>(width) * height * 4);
    stbi_image_free(pixels);
    return image;
}

DecodedImage DecodeImageFile(const std::string& path, std::string& error) {
    std::string normalized = path;
    std::replace(normalized.begin(), normalized.end(), '\\', '/');
    const std::string resolved = ResolveIgnoringCase(normalized);
    if (resolved.empty()) {
        error = "ファイルが無い";
        return {};
    }
    std::size_t size = 0;
    void* data = SDL_LoadFile(resolved.c_str(), &size);
    if (data == nullptr) {
        error = SDL_GetError();
        return {};
    }
    DecodedImage image = DecodeImageMemory(data, size, error);
    SDL_free(data);
    return image;
}

} // namespace mdsviewer
