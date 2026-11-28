// look.txt から .emd と fx フォルダを書き出す（tools/fx_export_parity.py が使う）。
//   fx_export_tool <look.txt> <出す先のフォルダ> <モデルの名前>
#include "fx_export.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <cstdio>

int main(int argc, char** argv) {
    if (argc < 4)
        return 64;
    std::size_t size = 0;
    void* data = SDL_LoadFile(argv[1], &size);
    if (data == nullptr)
        return 1;
    const mdsviewer::Look look = mdsviewer::ParseLook(std::string(static_cast<const char*>(data), size));
    SDL_free(data);
    const mdsviewer::FxWriteResult result =
        mdsviewer::WriteFxFiles(look, std::string(argv[2]) + "/" + argv[3] + ".pmx");
    std::printf("%s\n", result.message.c_str());
    return result.ok ? 0 : 1;
}
