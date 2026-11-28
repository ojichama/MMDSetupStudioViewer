#include "effect_paths.hpp"

namespace mdsviewer {

EffectPaths ParseEffectPaths(const std::string& text) {
    EffectPaths paths;
    std::size_t from = 0;
    while (from < text.size()) {
        std::size_t end = text.find('\n', from);
        if (end == std::string::npos)
            end = text.size();
        std::string line = text.substr(from, end - from);
        from = end + 1;
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        const std::size_t equal = line.find('=');
        if (equal == std::string::npos)
            continue;
        const std::string key = line.substr(0, equal), value = CleanFolder(line.substr(equal + 1));
        if (key == "ray")
            paths.ray = value;
        else if (key == "alt")
            paths.alt = value;
    }
    return paths;
}

std::string FormatEffectPaths(const EffectPaths& paths) {
    return "ray=" + paths.ray + "\nalt=" + paths.alt + "\n";
}

std::string CleanFolder(const std::string& folder) {
    std::size_t from = 0, to = folder.size();
    const auto space = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '"'; };
    while (from < to && space(folder[from]))
        ++from;
    while (to > from && space(folder[to - 1]))
        --to;
    std::string out = folder.substr(from, to - from);
    // 末尾の区切りは落とす。ただし「C:\」のようなドライブだけのときは残す。
    while (out.size() > 1 && (out.back() == '/' || out.back() == '\\') && !(out.size() == 3 && out[1] == ':'))
        out.pop_back();
    return out;
}

std::string ChooseRoot(const std::string& launch, const std::string& pref, const std::string& saved) {
    if (!launch.empty())
        return launch;
    if (!pref.empty())
        return pref;
    return saved;
}

} // namespace mdsviewer
