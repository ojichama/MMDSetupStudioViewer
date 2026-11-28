#include "texture_cache.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstring>

namespace mdsviewer {
namespace {
Sint64 FileStamp(const std::string& path) {
    SDL_PathInfo info{};
    return SDL_GetPathInfo(path.c_str(), &info) ? static_cast<Sint64>(info.modify_time) : -1;
}
} // namespace

TextureCache::TextureCache(SDL_GPUDevice* device) : device_(device) {
    const Uint8 white[4] = {255, 255, 255, 255};
    white_ = Upload(white, 1, 1);
}

TextureCache::~TextureCache() {
    for (auto& entry : textures_)
        if (entry.second != white_)
            SDL_ReleaseGPUTexture(device_, entry.second);
    if (white_ != nullptr)
        SDL_ReleaseGPUTexture(device_, white_);
}

SDL_GPUTexture* TextureCache::Get(const std::string& path) {
    if (path.empty())
        return white_;
    const auto known = textures_.find(path);
    if (known != textures_.end())
        return known->second;
    std::string error;
    stamps_[path] = FileStamp(path); // 読む前に取る（読んでいる間に書き換わっても、次の Refresh で拾う）
    const DecodedImage image = DecodeImageFile(path, error);
    SDL_GPUTexture* texture = nullptr;
    if (!image.rgba.empty()) {
        texture = Upload(image.rgba.data(), image.width, image.height);
        if (texture == nullptr)
            error = SDL_GetError();
    }
    if (texture == nullptr) {
        failures_.push_back(path + ": " + error);
        texture = white_;
    } else {
        ++loaded_;
    }
    textures_.emplace(path, texture);
    return texture;
}

void TextureCache::Replace(const std::string& path, const void* rgba, Uint32 width, Uint32 height) {
    SDL_GPUTexture* texture = Upload(rgba, width, height);
    if (texture == nullptr)
        return;
    SDL_GPUTexture*& slot = textures_[path];
    if (slot != nullptr && slot != white_)
        SDL_ReleaseGPUTexture(device_, slot); // 使い終わるまで、SDL が待ってから消す
    slot = texture;
    stamps_[path] = FileStamp(path); // いまのファイルを基準にする（このあと書かれたら Refresh で読み直す）
}

int TextureCache::Refresh() {
    int dropped = 0;
    for (auto it = textures_.begin(); it != textures_.end();) {
        const auto stamp = stamps_.find(it->first);
        if (stamp == stamps_.end() || FileStamp(it->first) == stamp->second) {
            ++it;
            continue;
        }
        if (it->second != nullptr && it->second != white_)
            SDL_ReleaseGPUTexture(device_, it->second); // 使い終わるまで、SDL が待ってから消す
        stamps_.erase(stamp);
        it = textures_.erase(it);
        ++dropped;
    }
    return dropped;
}

SDL_GPUTexture* TextureCache::Upload(const void* rgba, Uint32 width, Uint32 height) {
    Uint32 levels = 1;
    for (Uint32 side = std::max(width, height); side > 1; side >>= 1)
        ++levels;
    SDL_GPUTextureCreateInfo info{};
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    info.width = width;
    info.height = height;
    info.layer_count_or_depth = 1;
    info.num_levels = levels;
    info.sample_count = SDL_GPU_SAMPLECOUNT_1;
    // 縮小版（ミップマップ）を GPU に作らせるには、描画先としても使える必要がある。
    // サンプラーなしで読む枠にも置ける（明暗のヒント画像）。
    info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_GRAPHICS_STORAGE_READ;
    SDL_GPUTexture* texture = SDL_CreateGPUTexture(device_, &info);
    if (texture == nullptr)
        return nullptr;

    const Uint32 bytes = width * height * 4;
    SDL_GPUTransferBufferCreateInfo tb{};
    tb.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    tb.size = bytes;
    SDL_GPUTransferBuffer* upload = SDL_CreateGPUTransferBuffer(device_, &tb);
    void* mapped = upload != nullptr ? SDL_MapGPUTransferBuffer(device_, upload, false) : nullptr;
    if (mapped == nullptr) {
        if (upload != nullptr)
            SDL_ReleaseGPUTransferBuffer(device_, upload);
        SDL_ReleaseGPUTexture(device_, texture);
        return nullptr;
    }
    std::memcpy(mapped, rgba, bytes);
    SDL_UnmapGPUTransferBuffer(device_, upload);

    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device_);
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTextureTransferInfo from{};
    from.transfer_buffer = upload;
    SDL_GPUTextureRegion to{};
    to.texture = texture;
    to.w = width;
    to.h = height;
    to.d = 1;
    SDL_UploadToGPUTexture(copy, &from, &to, false);
    SDL_EndGPUCopyPass(copy);
    if (levels > 1)
        SDL_GenerateMipmapsForGPUTexture(cmd, texture);
    SDL_SubmitGPUCommandBuffer(cmd);
    SDL_ReleaseGPUTransferBuffer(device_, upload);
    return texture;
}

} // namespace mdsviewer
