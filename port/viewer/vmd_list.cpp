#include "vmd_list.hpp"

#include <SDL3/SDL.h>

#include <cstring>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <iconv.h>
#endif

namespace mdsviewer {

namespace {

// Shift_JIS（CP932）→ UTF-8（モデル名用）。失敗したら空。
// SDL に入っている変換は CP932 を知らないので、OS のものを使う。
std::string SjisToUtf8(const char* sjis) {
    if (sjis[0] == 0)
        return {};
#if defined(_WIN32)
    wchar_t wide[64] = {};
    if (MultiByteToWideChar(932, 0, sjis, -1, wide, 64) <= 0)
        return {};
    char utf8[256] = {};
    if (WideCharToMultiByte(65001, 0, wide, -1, utf8, sizeof utf8, nullptr, nullptr) <= 0)
        return {};
    return utf8;
#else
    iconv_t converter = iconv_open("UTF-8", "CP932");
    if (converter == reinterpret_cast<iconv_t>(-1))
        return {};
    char utf8[256] = {};
    char* in = const_cast<char*>(sjis);
    char* out = utf8;
    std::size_t inLeft = std::strlen(sjis), outLeft = sizeof utf8 - 1;
    const bool ok = iconv(converter, &in, &inLeft, &out, &outLeft) != static_cast<std::size_t>(-1);
    iconv_close(converter);
    return ok ? std::string(utf8) : std::string();
#endif
}

} // namespace

VmdInfo ReadVmdInfo(const std::string& path) {
    VmdInfo info;
    std::size_t size = 0;
    void* loaded = SDL_LoadFile(path.c_str(), &size);
    if (loaded == nullptr)
        return info;
    const unsigned char* data = static_cast<const unsigned char*>(loaded);
    std::size_t at = 0;
    bool intact = true; // 途中で切れていたら false（そこまでの値は残す）
    const auto take = [&](std::size_t bytes) -> const unsigned char* {
        if (!intact || bytes > size - at) {
            intact = false;
            return nullptr;
        }
        const unsigned char* p = data + at;
        at += bytes;
        return p;
    };
    const auto u32 = [&]() -> unsigned {
        const unsigned char* p = take(4);
        return p == nullptr ? 0u : (p[0] | (p[1] << 8) | (p[2] << 16) | (static_cast<unsigned>(p[3]) << 24));
    };
    // キーの並びを飛ばしながら、いちばん後ろのフレームを覚える。
    const auto scan = [&](unsigned count, std::size_t nameBytes, std::size_t restBytes) {
        for (unsigned i = 0; i < count && intact; ++i) {
            take(nameBytes);
            const unsigned frame = u32();
            if (intact && frame > info.lastFrame)
                info.lastFrame = frame;
            take(restBytes);
        }
    };

    const unsigned char* head = take(30);
    if (head == nullptr) {
        SDL_free(loaded);
        return info;
    }
    const bool v2 = std::memcmp(head, "Vocaloid Motion Data 0002", 25) == 0;
    info.version = v2 ? "2.0 (MMD3)" : "1.0";
    char name[21] = {};
    if (const unsigned char* p = take(v2 ? 20 : 10))
        std::memcpy(name, p, v2 ? 20 : 10);
    info.modelName = SjisToUtf8(name);

    info.bones = u32();
    scan(info.bones, 15, 12 + 16 + 64);
    info.morphs = u32();
    scan(info.morphs, 15, 4);
    info.cameras = u32();
    scan(info.cameras, 0, 4 + 12 + 12 + 24 + 4 + 1);
    info.lights = u32();
    scan(info.lights, 0, 12 + 12);
    const unsigned shadows = u32(); // セルフ影
    scan(shadows, 0, 1 + 4);
    info.display = u32(); // 表示／IK
    SDL_free(loaded);
    info.ok = true;
    return info;
}

int VmdList::Remember(const std::string& path) {
    if (path.empty())
        return -1;
    for (std::size_t i = 0; i < paths_.size(); ++i)
        if (paths_[i] == path)
            return static_cast<int>(i);
    paths_.push_back(path);
    return static_cast<int>(paths_.size()) - 1;
}

void VmdList::Remove(int row) {
    if (row >= 0 && static_cast<std::size_t>(row) < paths_.size())
        paths_.erase(paths_.begin() + row);
}

std::string VmdList::Format() const {
    std::string out;
    for (const std::string& path : paths_) {
        out += path;
        out += '\n';
    }
    return out;
}

void VmdList::Parse(const std::string& text) {
    paths_.clear();
    std::size_t start = 0;
    if (text.size() >= 3 && std::memcmp(text.data(), "\xEF\xBB\xBF", 3) == 0)
        start = 3; // BOM
    while (start < text.size()) {
        std::size_t end = text.find('\n', start);
        if (end == std::string::npos)
            end = text.size();
        std::string line = text.substr(start, end - start);
        start = end + 1;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' '))
            line.pop_back();
        Remember(line);
    }
}

std::string VmdList::BaseName(const std::string& path) {
    const std::size_t slash = path.find_last_of("/\\");
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

} // namespace mdsviewer
