#include "ray_env.hpp"

#include "texture_cache.hpp"

#include <algorithm>
#include <cstring>

namespace mdsviewer {
namespace {

std::uint32_t Read32(const std::uint8_t* at) {
    return static_cast<std::uint32_t>(at[0]) | static_cast<std::uint32_t>(at[1]) << 8 |
           static_cast<std::uint32_t>(at[2]) << 16 | static_cast<std::uint32_t>(at[3]) << 24;
}

// マスクの立っているバイトの番号（0〜3）。1 バイトぶんのマスクでなければ -1。
int ByteOf(std::uint32_t mask) {
    for (int i = 0; i < 4; ++i)
        if (mask == (0xFFu << (i * 8)))
            return i;
    return -1;
}

// 縮小版つきのテクスチャを作って、絵を送る。
SDL_GPUTexture* Upload(SDL_GPUDevice* device, std::uint32_t width, std::uint32_t height,
                       const std::vector<std::vector<std::uint8_t>>& levels) {
    SDL_GPUTextureCreateInfo info{};
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    info.width = width;
    info.height = height;
    info.layer_count_or_depth = 1;
    info.num_levels = static_cast<Uint32>(levels.size());
    info.sample_count = SDL_GPU_SAMPLECOUNT_1;
    info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
    SDL_GPUTexture* texture = SDL_CreateGPUTexture(device, &info);
    if (texture == nullptr)
        return nullptr;
    std::size_t total = 0;
    for (const auto& level : levels)
        total += level.size();
    SDL_GPUTransferBufferCreateInfo tb{};
    tb.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    tb.size = static_cast<Uint32>(total);
    SDL_GPUTransferBuffer* upload = SDL_CreateGPUTransferBuffer(device, &tb);
    std::uint8_t* mapped = upload != nullptr ? static_cast<std::uint8_t*>(SDL_MapGPUTransferBuffer(device, upload, false)) : nullptr;
    if (mapped == nullptr) {
        if (upload != nullptr)
            SDL_ReleaseGPUTransferBuffer(device, upload);
        SDL_ReleaseGPUTexture(device, texture);
        return nullptr;
    }
    std::size_t at = 0;
    for (const auto& level : levels) {
        std::memcpy(mapped + at, level.data(), level.size());
        at += level.size();
    }
    SDL_UnmapGPUTransferBuffer(device, upload);
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device);
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
    at = 0;
    for (std::size_t i = 0; i < levels.size(); ++i) {
        SDL_GPUTextureTransferInfo from{};
        from.transfer_buffer = upload;
        from.offset = static_cast<Uint32>(at);
        SDL_GPUTextureRegion to{};
        to.texture = texture;
        to.mip_level = static_cast<Uint32>(i);
        to.w = std::max<Uint32>(width >> i, 1);
        to.h = std::max<Uint32>(height >> i, 1);
        to.d = 1;
        SDL_UploadToGPUTexture(copy, &from, &to, false);
        at += levels[i].size();
    }
    SDL_EndGPUCopyPass(copy);
    SDL_SubmitGPUCommandBuffer(cmd);
    SDL_ReleaseGPUTransferBuffer(device, upload);
    return texture;
}

SDL_GPUTexture* LoadDds(SDL_GPUDevice* device, const std::string& path, int& levels, std::string& error) {
    std::size_t size = 0;
    void* bytes = SDL_LoadFile(path.c_str(), &size);
    if (bytes == nullptr) {
        error = path + ": 開けない";
        return nullptr;
    }
    std::string why;
    const DdsImage image = ParseDds(bytes, size, why);
    SDL_free(bytes);
    if (image.levels.empty()) {
        error = path + ": " + why;
        return nullptr;
    }
    levels = static_cast<int>(image.levels.size());
    SDL_GPUTexture* texture = Upload(device, image.width, image.height, image.levels);
    if (texture == nullptr)
        error = path + ": テクスチャを作れない";
    return texture;
}

} // namespace

std::vector<std::uint8_t> ShrinkRgba(const std::vector<std::uint8_t>& rgba, std::uint32_t& width, std::uint32_t& height,
                                     std::uint32_t limit) {
    std::vector<std::uint8_t> now = rgba;
    while (width > limit && width >= 2 && height >= 2) {
        const std::uint32_t w = width / 2, h = height / 2;
        std::vector<std::uint8_t> half(static_cast<std::size_t>(w) * h * 4);
        for (std::uint32_t y = 0; y < h; ++y)
            for (std::uint32_t x = 0; x < w; ++x)
                for (int c = 0; c < 4; ++c) {
                    const std::size_t a = (static_cast<std::size_t>(y) * 2 * width + x * 2) * 4 + c;
                    const std::size_t b = a + static_cast<std::size_t>(width) * 4;
                    half[(static_cast<std::size_t>(y) * w + x) * 4 + c] =
                        static_cast<std::uint8_t>((now[a] + now[a + 4] + now[b] + now[b + 4] + 2) / 4);
                }
        now.swap(half);
        width = w;
        height = h;
    }
    return now;
}

DdsImage ParseDds(const void* bytes, std::size_t size, std::string& error) {
    DdsImage image;
    const std::uint8_t* data = static_cast<const std::uint8_t*>(bytes);
    if (size < 128 || std::memcmp(data, "DDS ", 4) != 0 || Read32(data + 4) != 124) {
        error = "DDS ではない";
        return image;
    }
    const std::uint32_t height = Read32(data + 12), width = Read32(data + 16);
    std::uint32_t count = std::max<std::uint32_t>(Read32(data + 28), 1);
    const std::uint32_t formatFlags = Read32(data + 80), bits = Read32(data + 88);
    const int red = ByteOf(Read32(data + 92)), green = ByteOf(Read32(data + 96)), blue = ByteOf(Read32(data + 100)),
              alpha = ByteOf(Read32(data + 104));
    // 圧縮なしの RGB（0x40）で、1 画素 4 バイトのものだけを読む（ray-mmd の空の画像は、これ）。
    if ((formatFlags & 0x40u) == 0 || (formatFlags & 0x4u) != 0 || bits != 32 || red < 0 || green < 0 || blue < 0) {
        error = "圧縮なし・1 画素 4 バイトの DDS だけ読める";
        return image;
    }
    if (width == 0 || height == 0 || width > 16384 || height > 16384) {
        error = "大きさがおかしい";
        return image;
    }
    std::size_t at = 128;
    std::vector<std::vector<std::uint8_t>> levels;
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::size_t w = std::max<std::uint32_t>(width >> i, 1), h = std::max<std::uint32_t>(height >> i, 1);
        if (at + w * h * 4 > size)
            break; // 途中で切れている: 読めた所まで使う
        std::vector<std::uint8_t> level(w * h * 4);
        const std::uint8_t* from = data + at;
        for (std::size_t p = 0; p < w * h; ++p) {
            level[p * 4 + 0] = from[p * 4 + red];
            level[p * 4 + 1] = from[p * 4 + green];
            level[p * 4 + 2] = from[p * 4 + blue];
            level[p * 4 + 3] = alpha >= 0 ? from[p * 4 + alpha] : 255;
        }
        levels.push_back(std::move(level));
        at += w * h * 4;
        if (w == 1 && h == 1)
            break;
    }
    if (levels.empty()) {
        error = "絵が入っていない";
        return image;
    }
    image.width = width;
    image.height = height;
    image.levels = std::move(levels);
    return image;
}

bool LoadRayEnv(SDL_GPUDevice* device, const std::string& rayRoot, const std::string& sky, RayEnv& env, std::string& error) {
    ReleaseRayEnv(device, env);
    const std::string folder = rayRoot + "/Skybox/" + sky + "/texture/";
    int levels = 1;
    // 空の絵は、skybox.dds（RGBT）か skybox.hdr。hdr は、MMD（D3DX）と同じく 0〜1 で切った色として読む。
    env.skyRgbt = SDL_GetPathInfo((folder + "skybox.dds").c_str(), nullptr);
    if (env.skyRgbt) {
        env.skybox = LoadDds(device, folder + "skybox.dds", levels, error);
    } else {
        std::string why;
        DecodedImage sky = DecodeImageFile(folder + "skybox.hdr", why);
        if (sky.rgba.empty()) {
            error = folder + "skybox.hdr: " + why;
        } else {
            std::uint32_t width = sky.width, height = sky.height;
            const std::vector<std::uint8_t> small = ShrinkRgba(sky.rgba, width, height, 4096);
            env.skybox = Upload(device, width, height, {small});
            if (env.skybox == nullptr)
                error = folder + "skybox.hdr: テクスチャを作れない";
        }
    }
    if (env.skybox != nullptr)
        env.diffuse = LoadDds(device, folder + "skydiff_hdr.dds", levels, error);
    if (env.diffuse != nullptr)
        env.specular = LoadDds(device, folder + "skyspec_hdr.dds", env.specularLevels, error);
    if (env.specular != nullptr) {
        std::string why;
        const std::string path = rayRoot + "/Shader/textures/BRDF.tga";
        const DecodedImage lut = DecodeImageFile(path, why);
        if (lut.rgba.empty())
            error = path + ": " + why;
        else
            env.brdf = Upload(device, lut.width, lut.height, {lut.rgba});
    }
    if (!env.Ready()) {
        ReleaseRayEnv(device, env);
        return false;
    }
    return true;
}

void ReleaseRayEnv(SDL_GPUDevice* device, RayEnv& env) {
    for (SDL_GPUTexture** texture : {&env.skybox, &env.diffuse, &env.specular, &env.brdf}) {
        if (*texture != nullptr)
            SDL_ReleaseGPUTexture(device, *texture);
        *texture = nullptr;
    }
    env.specularLevels = 1;
    env.skyRgbt = true;
}

} // namespace mdsviewer
