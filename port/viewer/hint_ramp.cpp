#include "hint_ramp.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace mdsviewer {

const char* const kHintJoins[3] = {"直線", "なめらか", "くっきり"};

namespace {
const char kChunkKey[] = "mds_hint"; // PNG の tEXt の名前

HintStop Grey(float at, float value, int join = kHintLinear) { return {at, {value, value, value}, join}; }
HintStop Light(float at, float strength, int join = kHintLinear) { return {at, {strength, 0.0f, 0.0f}, join}; }

void Sort(std::vector<HintStop>& stops) {
    std::stable_sort(stops.begin(), stops.end(), [](const HintStop& a, const HintStop& b) { return a.at < b.at; });
}

void Eval(const std::vector<HintStop>& stops, float at, float out[3]) {
    if (stops.empty()) {
        std::fill(out, out + 3, 0.0f);
        return;
    }
    std::size_t right = 0;
    while (right < stops.size() && stops[right].at <= at)
        ++right;
    if (right == 0 || right == stops.size()) {
        const HintStop& end = right == 0 ? stops.front() : stops.back();
        std::copy(end.value, end.value + 3, out);
        return;
    }
    const HintStop &a = stops[right - 1], &b = stops[right];
    float t = b.at > a.at ? (at - a.at) / (b.at - a.at) : 1.0f;
    if (a.join == kHintStep)
        t = 0.0f;
    else if (a.join == kHintSmooth)
        t = t * t * (3.0f - 2.0f * t);
    for (int c = 0; c < 3; ++c)
        out[c] = a.value[c] + (b.value[c] - a.value[c]) * t;
}

// 並んだ値を、誤差が tolerance に収まる少ない折れ線にする。
void Split(const std::vector<std::array<float, 3>>& row, std::size_t from, std::size_t to, float tolerance, std::vector<std::size_t>& keep) {
    std::size_t worst = from;
    float most = tolerance;
    for (std::size_t i = from + 1; i < to; ++i) {
        const float t = static_cast<float>(i - from) / static_cast<float>(to - from);
        for (int c = 0; c < 3; ++c) {
            const float away = std::fabs(row[i][c] - (row[from][c] + (row[to][c] - row[from][c]) * t));
            if (away > most) {
                most = away;
                worst = i;
            }
        }
    }
    if (worst == from)
        return;
    Split(row, from, worst, tolerance, keep);
    keep.push_back(worst);
    Split(row, worst, to, tolerance, keep);
}

std::vector<HintStop> Fit(const std::vector<std::array<float, 3>>& row, std::size_t most) {
    const std::size_t last = row.size() - 1;
    std::vector<std::size_t> keep;
    for (float tolerance = 0.012f; tolerance < 0.5f; tolerance *= 1.5f) {
        keep = {0};
        Split(row, 0, last, tolerance, keep);
        if (last > 0)
            keep.push_back(last);
        if (keep.size() <= most)
            break;
    }
    std::vector<HintStop> stops;
    for (std::size_t i : keep) {
        HintStop stop;
        stop.at = (static_cast<float>(i) + 0.5f) / static_cast<float>(row.size());
        std::copy(row[i].begin(), row[i].end(), stop.value);
        stops.push_back(stop);
    }
    // 端から端まで同じなら、点は 1 つでよい。端の点は、端へ。
    if (stops.size() == 2 && std::equal(stops[0].value, stops[0].value + 3, stops[1].value))
        stops.pop_back();
    if (stops.size() > 1) {
        stops.front().at = 0.0f;
        stops.back().at = 1.0f;
    }
    return stops;
}

std::uint32_t Crc(const std::uint8_t* data, std::size_t size) {
    std::uint32_t crc = 0xFFFFFFFFu;
    for (std::size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (int k = 0; k < 8; ++k)
            crc = (crc >> 1) ^ ((crc & 1u) != 0 ? 0xEDB88320u : 0u);
    }
    return ~crc;
}
std::uint32_t Big(const std::uint8_t* p) {
    return (static_cast<std::uint32_t>(p[0]) << 24) | (static_cast<std::uint32_t>(p[1]) << 16) | (static_cast<std::uint32_t>(p[2]) << 8) | p[3];
}
void Put(std::string& out, std::uint32_t v) {
    for (int shift = 24; shift >= 0; shift -= 8)
        out.push_back(static_cast<char>((v >> shift) & 0xFF));
}

std::string ReadChunk(const std::string& path) {
    std::size_t size = 0;
    auto* data = static_cast<std::uint8_t*>(SDL_LoadFile(path.c_str(), &size));
    std::string found;
    if (data != nullptr && size > 8 && std::memcmp(data, "\x89PNG\r\n\x1a\n", 8) == 0) {
        const std::size_t key = sizeof kChunkKey; // 終わりの 0 も含む
        for (std::size_t at = 8; at + 12 <= size;) {
            const std::uint32_t length = Big(data + at);
            if (length > size - at - 12)
                break;
            if (std::memcmp(data + at + 4, "tEXt", 4) == 0 && length > key && std::memcmp(data + at + 8, kChunkKey, key) == 0) {
                found.assign(reinterpret_cast<const char*>(data + at + 8 + key), length - key);
                break;
            }
            at += 12 + length;
        }
    }
    SDL_free(data);
    return found;
}
} // namespace

HintRamp DefaultHint() {
    HintRamp ramp;
    ramp.shade = {Grey(0.0f, 0.0f), Grey(1.0f, 1.0f)};
    return ramp;
}

const std::vector<HintPreset>& HintPresets() {
    static const std::vector<HintPreset> presets = [] {
        std::vector<HintPreset> list;
        list.push_back({"なめらか", DefaultHint()});
        HintRamp ramp;
        ramp.shade = {Grey(0.0f, 0.0f, kHintSmooth), Grey(1.0f, 1.0f)};
        list.push_back({"なめらか（S 字）", ramp});
        ramp.shade = {Grey(0.0f, 0.0f, kHintStep), Grey(0.5f, 1.0f)};
        list.push_back({"2 段（くっきり）", ramp});
        ramp.shade = {Grey(0.42f, 0.0f, kHintSmooth), Grey(0.58f, 1.0f)};
        list.push_back({"2 段（やわらかい）", ramp});
        ramp.shade = {Grey(0.0f, 0.0f, kHintStep), Grey(0.3f, 0.5f, kHintStep), Grey(0.6f, 1.0f)};
        list.push_back({"3 段（くっきり）", ramp});
        ramp.shade = {Grey(0.2f, 0.0f, kHintSmooth), Grey(0.32f, 0.5f), Grey(0.52f, 0.5f, kHintSmooth), Grey(0.64f, 1.0f)};
        list.push_back({"3 段（やわらかい）", ramp});
        // 肌: 影の縁に赤みが残る（赤が先に明るくなる）。
        ramp.shade = {{0.35f, {0.0f, 0.0f, 0.0f}, kHintSmooth}, {0.5f, {0.85f, 0.45f, 0.35f}, kHintSmooth}, {0.65f, {1.0f, 1.0f, 1.0f}, kHintLinear}};
        list.push_back({"肌（影の縁が赤い）", ramp});
        ramp.shade = {Grey(0.42f, 0.0f, kHintSmooth), Grey(0.58f, 1.0f)};
        ramp.light = {Light(0.86f, 0.0f, kHintSmooth), Light(0.96f, 1.0f)};
        list.push_back({"2 段＋ハイライト", ramp});
        ramp.shade = {Grey(0.0f, 0.0f), Grey(1.0f, 1.0f)};
        ramp.light = {Light(0.8f, 0.0f), Light(1.0f, 1.0f)};
        list.push_back({"なめらか＋ハイライト", ramp});
        return list;
    }();
    return presets;
}

namespace {
HintStop Tint(float at, float r, float g, float b, int join = kHintLinear) { return {at, {r, g, b}, join}; }
} // namespace

HintRamp DefaultRamp() {
    HintRamp ramp;
    ramp.shade = {Tint(0.42f, 0.72f, 0.62f, 0.68f, kHintSmooth), Tint(0.58f, 1.0f, 1.0f, 1.0f)};
    return ramp;
}

const std::vector<HintPreset>& RampPresets() {
    static const std::vector<HintPreset> presets = [] {
        std::vector<HintPreset> list;
        list.push_back({"2 段（やわらかい）", DefaultRamp()});
        HintRamp ramp;
        ramp.shade = {Tint(0.0f, 0.72f, 0.62f, 0.68f, kHintStep), Tint(0.5f, 1.0f, 1.0f, 1.0f)};
        list.push_back({"2 段（くっきり）", ramp});
        ramp.shade = {Tint(0.0f, 0.6f, 0.55f, 0.65f, kHintSmooth), Tint(1.0f, 1.0f, 1.0f, 1.0f)};
        list.push_back({"なめらか", ramp});
        ramp.shade = {Tint(0.0f, 0.58f, 0.52f, 0.62f, kHintStep), Tint(0.3f, 0.8f, 0.72f, 0.76f, kHintStep), Tint(0.6f, 1.0f, 1.0f, 1.0f)};
        list.push_back({"3 段（くっきり）", ramp});
        ramp.shade = {Tint(0.2f, 0.58f, 0.52f, 0.62f, kHintSmooth), Tint(0.32f, 0.8f, 0.72f, 0.76f), Tint(0.52f, 0.8f, 0.72f, 0.76f, kHintSmooth),
                      Tint(0.64f, 1.0f, 1.0f, 1.0f)};
        list.push_back({"3 段（やわらかい）", ramp});
        // 肌: 影の縁に赤みが残る（赤が先に明るくなる）。
        ramp.shade = {Tint(0.35f, 0.72f, 0.58f, 0.6f, kHintSmooth), Tint(0.5f, 1.0f, 0.72f, 0.62f, kHintSmooth), Tint(0.65f, 1.0f, 1.0f, 1.0f)};
        list.push_back({"肌（影の縁が赤い）", ramp});
        // 寒色の影: 影の側を青紫に寄せる。
        ramp.shade = {Tint(0.4f, 0.62f, 0.62f, 0.82f, kHintSmooth), Tint(0.6f, 1.0f, 1.0f, 1.0f)};
        list.push_back({"青紫の影", ramp});
        return list;
    }();
    return presets;
}

std::array<float, 4> EvalHint(const HintRamp& ramp, float at) {
    float shade[3], light[3];
    Eval(ramp.shade, at, shade);
    Eval(ramp.light, at, light);
    return {shade[0], shade[1], shade[2], 1.0f - light[0]};
}

std::vector<std::uint8_t> RenderHint(const HintRamp& ramp, int width, int height) {
    std::vector<std::array<float, 4>> row(static_cast<std::size_t>(width));
    for (int x = 0; x < width; ++x)
        row[static_cast<std::size_t>(x)] = EvalHint(ramp, (static_cast<float>(x) + 0.5f) / static_cast<float>(width));
    const int reach = static_cast<int>(ramp.blur * 0.5f * static_cast<float>(width) + 0.5f);
    if (reach > 0) { // 箱のぼかしを 3 回（ほぼガウス）。端の外は、端の値
        const int part = std::max(1, reach / 2);
        for (int turn = 0; turn < 3; ++turn) {
            const auto before = row;
            for (int x = 0; x < width; ++x) {
                std::array<float, 4> sum{};
                for (int k = -part; k <= part; ++k)
                    for (int c = 0; c < 4; ++c)
                        sum[c] += before[static_cast<std::size_t>(std::clamp(x + k, 0, width - 1))][c];
                for (int c = 0; c < 4; ++c)
                    row[static_cast<std::size_t>(x)][c] = sum[c] / static_cast<float>(2 * part + 1);
            }
        }
    }
    std::vector<std::uint8_t> out(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4);
    for (int x = 0; x < width; ++x)
        for (int c = 0; c < 4; ++c)
            out[static_cast<std::size_t>(x * 4 + c)] =
                static_cast<std::uint8_t>(std::clamp(row[static_cast<std::size_t>(x)][c], 0.0f, 1.0f) * 255.0f + 0.5f);
    for (int y = 1; y < height; ++y)
        std::memcpy(out.data() + static_cast<std::size_t>(y * width * 4), out.data(), static_cast<std::size_t>(width * 4));
    return out;
}

HintRamp FlipHint(const HintRamp& ramp) {
    HintRamp out = ramp;
    for (auto* stops : {&out.shade, &out.light}) {
        std::vector<HintStop> from(stops->rbegin(), stops->rend());
        stops->clear();
        for (std::size_t i = 0; i < from.size(); ++i) {
            HintStop stop = from[i];
            stop.at = 1.0f - stop.at;
            // つなぎ方は「その点から右」なので、1 つずらす。
            stop.join = i + 1 < from.size() ? from[i + 1].join : static_cast<int>(kHintLinear);
            const bool step = i + 1 < from.size() && stop.join == kHintStep;
            if (step)
                stop.join = kHintLinear;
            stops->push_back(stop);
            if (step) { // くっきりは、もとの左の点の色が続いていた: 同じ場所に、その色の点を足す
                std::copy(from[i + 1].value, from[i + 1].value + 3, stop.value);
                stops->push_back(stop);
            }
        }
    }
    return out;
}

std::string HintToText(const HintRamp& ramp) {
    char text[96];
    std::snprintf(text, sizeof text, "v1;blur=%.4f;shade=", ramp.blur);
    std::string out = text;
    for (const HintStop& s : ramp.shade) {
        std::snprintf(text, sizeof text, "%.4f,%.4f,%.4f,%.4f,%d|", s.at, s.value[0], s.value[1], s.value[2], s.join);
        out += text;
    }
    out += ";light=";
    for (const HintStop& s : ramp.light) {
        std::snprintf(text, sizeof text, "%.4f,%.4f,0,0,%d|", s.at, s.value[0], s.join);
        out += text;
    }
    return out;
}

bool HintFromText(const std::string& text, HintRamp& ramp) {
    if (text.compare(0, 3, "v1;") != 0)
        return false;
    HintRamp read;
    const std::size_t blur = text.find("blur="), shade = text.find("shade="), light = text.find("light=");
    if (blur == std::string::npos || shade == std::string::npos || light == std::string::npos)
        return false;
    read.blur = std::clamp(std::strtof(text.c_str() + blur + 5, nullptr), 0.0f, 0.5f);
    for (int which = 0; which < 2; ++which) {
        std::size_t at = (which == 0 ? shade : light) + 6;
        const std::size_t end = std::min(text.find(';', at), text.size());
        while (at < end) {
            float v[4];
            int join = 0, used = 0;
            if (std::sscanf(text.c_str() + at, "%f,%f,%f,%f,%d|%n", &v[0], &v[1], &v[2], &v[3], &join, &used) < 5 || used <= 0)
                return false;
            HintStop stop;
            stop.at = std::clamp(v[0], 0.0f, 1.0f);
            for (int c = 0; c < 3; ++c)
                stop.value[c] = std::clamp(v[c + 1], 0.0f, 1.0f);
            stop.join = std::clamp(join, 0, 2);
            (which == 0 ? read.shade : read.light).push_back(stop);
            at += static_cast<std::size_t>(used);
        }
    }
    if (read.shade.empty())
        return false;
    Sort(read.shade);
    Sort(read.light);
    ramp = read;
    return true;
}

HintRamp HintFromRow(const std::vector<std::array<float, 4>>& row) {
    if (row.empty())
        return DefaultHint();
    std::vector<std::array<float, 3>> shade, light;
    bool any = false;
    for (const auto& p : row) {
        shade.push_back({p[0], p[1], p[2]});
        light.push_back({1.0f - p[3], 0.0f, 0.0f});
        any = any || p[3] < 0.996f;
    }
    HintRamp ramp;
    ramp.shade = Fit(shade, 12);
    if (any)
        ramp.light = Fit(light, 12);
    return ramp;
}

bool SaveHintPng(const std::string& path, const HintRamp& ramp, std::string& error) {
    if (SDL_GetPathInfo(path.c_str(), nullptr) && ReadChunk(path).empty()) {
        error = "ほかで作った画像なので、上書きしません: " + path;
        return false;
    }
    std::vector<std::uint8_t> pixels = RenderHint(ramp);
    SDL_Surface* surface = SDL_CreateSurfaceFrom(kHintWidth, kHintHeight, SDL_PIXELFORMAT_RGBA32, pixels.data(), kHintWidth * 4);
    SDL_IOStream* stream = SDL_IOFromDynamicMem();
    std::string png;
    if (surface != nullptr && stream != nullptr && SDL_SavePNG_IO(surface, stream, false)) {
        png.resize(static_cast<std::size_t>(SDL_TellIO(stream)));
        SDL_SeekIO(stream, 0, SDL_IO_SEEK_SET);
        if (SDL_ReadIO(stream, png.data(), png.size()) != png.size())
            png.clear();
    }
    if (stream != nullptr)
        SDL_CloseIO(stream);
    SDL_DestroySurface(surface);
    if (png.size() < 33) {
        error = std::string("画像を作れません: ") + SDL_GetError();
        return false;
    }
    // 元の点を、見出し（IHDR）のすぐ後に入れる。
    std::string body = std::string("tEXt") + std::string(kChunkKey, sizeof kChunkKey) + HintToText(ramp), chunk;
    Put(chunk, static_cast<std::uint32_t>(body.size() - 4));
    chunk += body;
    Put(chunk, Crc(reinterpret_cast<const std::uint8_t*>(body.data()), body.size()));
    png.insert(33, chunk);
    if (!SDL_SaveFile(path.c_str(), png.data(), png.size())) {
        error = std::string("画像を書けません: ") + SDL_GetError();
        return false;
    }
    return true;
}

bool LoadHintPng(const std::string& path, HintRamp& ramp) { return HintFromText(ReadChunk(path), ramp); }

std::string FreeHintPath(const std::string& folder, const std::string& stem) {
    for (int n = 1;; ++n) {
        const std::string path = folder + stem + (n > 1 ? "_" + std::to_string(n) : std::string()) + ".png";
        if (!SDL_GetPathInfo(path.c_str(), nullptr))
            return path;
    }
}

} // namespace mdsviewer
