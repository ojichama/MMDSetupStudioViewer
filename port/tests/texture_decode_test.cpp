// 画像の読み込み（viewer/texture_cache.cpp の DecodeImageFile）を GPU なしで確かめる。
//   texture_decode_test <画像> <出力.rgba>
// 幅・高さを表示し、RGBA の生データを書き出す。別の道具（Python の PIL など）で読んだ
// 結果と突き合わせて使う。
#include "texture_cache.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <cstdio>

int main(int argc, char** argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: texture_decode_test <image> <out.rgba>\n");
        return 64;
    }
    std::string error;
    const mdsviewer::DecodedImage image = mdsviewer::DecodeImageFile(argv[1], error);
    if (image.rgba.empty()) {
        std::fprintf(stderr, "decode failed: %s\n", error.c_str());
        return 1;
    }
    if (!SDL_SaveFile(argv[2], image.rgba.data(), image.rgba.size())) {
        std::fprintf(stderr, "write failed: %s\n", SDL_GetError());
        return 2;
    }
    std::printf("%u %u\n", image.width, image.height);
    return 0;
}
