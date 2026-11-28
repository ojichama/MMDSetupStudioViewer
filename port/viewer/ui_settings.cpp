#include "ui_settings.hpp"

#include <cstdio>
#include <cstdlib>

namespace mdsviewer {

namespace {
const UiSettingInfo kInfo[kUiSettingCount] = {
    {"scale", "UI の大きさ", 0.75f, 2.0f},
    {"font", "文字の大きさ", 0.8f, 1.6f},
    {"round", "角の丸み", 0.0f, 2.0f},
    {"gradient", "グラデーション", 0.0f, 2.0f},
    {"glass", "すりガラス", 0.0f, 1.0f},
    {"scrollbar", "スクロールバーの幅", 0.5f, 3.0f},
};

std::string Trim(const std::string& text) {
    std::size_t begin = 0, end = text.size();
    while (begin < end && (text[begin] == ' ' || text[begin] == '\t'))
        ++begin;
    while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t' || text[end - 1] == '\r'))
        --end;
    return text.substr(begin, end - begin);
}
} // namespace

const UiSettingInfo& UiSettingAt(int which) { return kInfo[which >= 0 && which < kUiSettingCount ? which : 0]; }

float& UiSettingValue(UiSettings& settings, int which) {
    float* const all[kUiSettingCount] = {&settings.scale, &settings.font, &settings.round, &settings.gradient,
                                         &settings.glass, &settings.scrollbar};
    return *all[which >= 0 && which < kUiSettingCount ? which : 0];
}

float UiSettingValue(const UiSettings& settings, int which) {
    return UiSettingValue(const_cast<UiSettings&>(settings), which);
}

UiSettings Clamp(UiSettings settings) {
    for (int i = 0; i < kUiSettingCount; ++i) {
        float& v = UiSettingValue(settings, i);
        v = v < kInfo[i].min ? kInfo[i].min : (v > kInfo[i].max ? kInfo[i].max : v);
    }
    return settings;
}

std::string Format(const UiSettings& settings) {
    std::string out;
    for (int i = 0; i < kUiSettingCount; ++i) {
        char line[64];
        std::snprintf(line, sizeof line, "%s=%.2f\n", kInfo[i].key, UiSettingValue(settings, i));
        out += line;
    }
    return out;
}

UiSettings ParseUiSettings(const std::string& text) {
    UiSettings settings;
    std::size_t at = 0;
    while (at < text.size()) {
        std::size_t end = text.find('\n', at);
        if (end == std::string::npos)
            end = text.size();
        const std::string line = text.substr(at, end - at);
        at = end + 1;
        const std::size_t equals = line.find('=');
        if (equals == std::string::npos)
            continue;
        const std::string key = Trim(line.substr(0, equals));
        const std::string value = Trim(line.substr(equals + 1));
        char* stop = nullptr;
        const float number = std::strtof(value.c_str(), &stop);
        if (value.empty() || stop == nullptr || *stop != 0)
            continue;
        for (int i = 0; i < kUiSettingCount; ++i)
            if (key == kInfo[i].key)
                UiSettingValue(settings, i) = number;
    }
    return Clamp(settings);
}

} // namespace mdsviewer
