// ===========================================================================
// TextureCache: 画像ファイルのパスを渡すと、GPU のテクスチャが返る
// ===========================================================================
// 使う側が知っていればよいこと:
//   - Get は必ず使えるテクスチャを返す。読めなかったら白 1 画素（Failures に理由が残る）。
//   - 同じパスは 1 回しか読まない。ただし Refresh を呼ぶと、ファイルが書き換わった画像
//     （無かったファイルが現れたものも）だけを捨て、次の Get で読み直す（モデルの読み直しで呼ぶ）。
//   - パスは UTF-8。区切りは \ でも / でもよい。大文字・小文字が違っていても探す
//     （MMD のモデルは Windows 前提で書かれていて、Mac / Linux では名前が合わないことがある）。
//   - 読める形式は MMD 本家（D3DX）と同じ: bmp / dib / jpg / png / tga / dds / hdr / pfm / ppm。
//     拡張子ではなく中身で判別する（.sph / .spa もそのまま読める）。
//   - 返したテクスチャの持ち主はこのクラス。破棄はデストラクタで行う。
// ===========================================================================
#pragma once
#include <SDL3/SDL_gpu.h>

#include <string>
#include <unordered_map>
#include <vector>

namespace mdsviewer {

class TextureCache {
public:
    explicit TextureCache(SDL_GPUDevice* device);
    ~TextureCache();
    TextureCache(const TextureCache&) = delete;
    TextureCache& operator=(const TextureCache&) = delete;

    SDL_GPUTexture* Get(const std::string& path);
    // その場所の画像を、渡した画素に替える（作りかけの画像を、書く前に絵へ出す）。次の Get から、この画像になる。
    void Replace(const std::string& path, const void* rgba, Uint32 width, Uint32 height);
    SDL_GPUTexture* White() const { return white_; }
    // 読んだときから書き換わったファイルの画像を捨てる（次の Get で読み直す）。捨てたテクスチャは
    // 使えなくなるので、前に Get で受け取ったものを持ち続けている側は、呼んだあとに Get し直すこと。
    // 捨てた数を返す。
    int Refresh();

    int LoadedCount() const { return loaded_; }
    const std::vector<std::string>& Failures() const { return failures_; } // 「パス: 理由」

private:
    SDL_GPUTexture* Upload(const void* rgba, Uint32 width, Uint32 height);

    SDL_GPUDevice* device_;
    SDL_GPUTexture* white_ = nullptr;
    std::unordered_map<std::string, SDL_GPUTexture*> textures_;
    std::unordered_map<std::string, Sint64> stamps_; // 読んだときのファイルの更新時刻（無ければ -1）
    std::vector<std::string> failures_;
    int loaded_ = 0;
};

// 画像を RGBA（1 画素 4 バイト、上の行から）に読む。失敗したら空で、error に理由。
// TextureCache の中身だが、GPU なしで試せるように外へ出してある。
struct DecodedImage {
    Uint32 width = 0, height = 0;
    std::vector<Uint8> rgba;
};
DecodedImage DecodeImageFile(const std::string& path, std::string& error);
DecodedImage DecodeImageMemory(const void* bytes, std::size_t size, std::string& error);

} // namespace mdsviewer
