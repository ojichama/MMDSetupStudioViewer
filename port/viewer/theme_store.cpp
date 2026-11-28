#include "theme_store.hpp"

#include <algorithm>
#include <cstdlib>

namespace mdsviewer {

namespace {
Theme BuiltIn(int index) {
    const palette::Palette& p = palette::Get(index);
    Theme t;
    t.key = p.key;
    t.name = p.name;
    t.colors = p.colors;
    t.builtIn = true;
    return t;
}

std::string Trim(const std::string& text) {
    std::size_t begin = 0, end = text.size();
    while (begin < end && (text[begin] == ' ' || text[begin] == '\t'))
        ++begin;
    while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t' || text[end - 1] == '\r'))
        --end;
    return text.substr(begin, end - begin);
}

// "user12" → 12（ほかの形なら 0）。
int UserNumber(const std::string& key) {
    if (key.size() <= 4 || key.compare(0, 4, "user") != 0)
        return 0;
    for (std::size_t i = 4; i < key.size(); ++i)
        if (key[i] < '0' || key[i] > '9')
            return 0;
    return std::atoi(key.c_str() + 4);
}
} // namespace

ThemeStore::ThemeStore() {
    for (int i = 0; i < palette::Count(); ++i) {
        themes_.push_back(BuiltIn(i));
        bases_.emplace_back();
    }
}

const Theme& ThemeStore::At(int index) const {
    return themes_[index >= 0 && index < Count() ? index : 0];
}

int ThemeStore::IndexOf(const std::string& key) const {
    for (int i = 0; i < Count(); ++i)
        if (themes_[i].key == key)
            return i;
    return -1;
}

std::string ThemeStore::UniqueName(const std::string& wanted) const {
    const auto taken = [this](const std::string& name) {
        for (const Theme& t : themes_)
            if (t.name == name)
                return true;
        return false;
    };
    if (!taken(wanted))
        return wanted;
    for (int n = 2;; ++n) {
        const std::string candidate = wanted + " " + std::to_string(n);
        if (!taken(candidate))
            return candidate;
    }
}

int ThemeStore::Duplicate(int index) {
    const Theme& source = At(index);
    Theme copy;
    copy.colors = source.colors;
    copy.name = UniqueName(source.name + " のコピー");
    copy.key = "user" + std::to_string(nextUser_++);
    copy.builtIn = false;
    const std::string base = source.builtIn ? source.key : bases_[index >= 0 && index < Count() ? index : 0];
    themes_.push_back(copy);
    bases_.push_back(base);
    return Count() - 1;
}

bool ThemeStore::Rename(int index, const std::string& name) {
    if (index < 0 || index >= Count() || themes_[index].builtIn)
        return false;
    const std::string trimmed = Trim(name);
    if (trimmed.empty())
        return false;
    for (int i = 0; i < Count(); ++i)
        if (i != index && themes_[i].name == trimmed)
            return false;
    themes_[index].name = trimmed;
    return true;
}

bool ThemeStore::SetColor(int index, int which, std::uint32_t color) {
    if (index < 0 || index >= Count() || themes_[index].builtIn || which < 0 || which >= palette::kColorCount)
        return false;
    palette::ColorAt(themes_[index].colors, which) = color;
    return true;
}

bool ThemeStore::Remove(int index) {
    if (index < 0 || index >= Count() || themes_[index].builtIn)
        return false;
    themes_.erase(themes_.begin() + index);
    bases_.erase(bases_.begin() + index);
    return true;
}

bool ThemeStore::ResetColors(int index) {
    if (index < 0 || index >= Count() || themes_[index].builtIn)
        return false;
    themes_[index].colors = palette::Get(palette::IndexOf(bases_[index])).colors;
    return true;
}

std::string ThemeStore::FormatUser() const {
    std::string out;
    for (int i = 0; i < Count(); ++i) {
        const Theme& t = themes_[i];
        if (t.builtIn)
            continue;
        out += "[" + t.key + "]\nname=" + t.name + "\n";
        for (int c = 0; c < palette::kColorCount; ++c)
            out += std::string(palette::ColorKey(c)) + "=" + palette::FormatHex(palette::ColorAt(t.colors, c)) + "\n";
        if (!bases_[i].empty())
            out += "base=" + bases_[i] + "\n";
        out += "\n";
    }
    return out;
}

void ThemeStore::ParseUser(const std::string& text) {
    // 組み込みだけに戻してから読む。
    while (!themes_.empty() && !themes_.back().builtIn) {
        themes_.pop_back();
        bases_.pop_back();
    }
    nextUser_ = 1;
    int current = -1; // いま読んでいる配色の番号
    std::vector<int> unnamed;
    std::size_t at = 0;
    while (at <= text.size()) {
        std::size_t end = text.find('\n', at);
        if (end == std::string::npos)
            end = text.size();
        const std::string line = Trim(text.substr(at, end - at));
        at = end + 1;
        if (line.empty())
            continue;
        if (line.front() == '[' && line.back() == ']') {
            Theme t;
            t.key = line.substr(1, line.size() - 2);
            t.colors = palette::Get(0).colors;
            if (UserNumber(t.key) == 0 || IndexOf(t.key) >= 0) {
                current = -1; // user<番号> の形でない・重なる key は読まない
                continue;
            }
            nextUser_ = std::max(nextUser_, UserNumber(t.key) + 1);
            themes_.push_back(t);
            bases_.emplace_back();
            current = Count() - 1;
            unnamed.push_back(current);
            continue;
        }
        const std::size_t equals = line.find('=');
        if (current < 0 || equals == std::string::npos)
            continue;
        const std::string name = Trim(line.substr(0, equals));
        const std::string value = Trim(line.substr(equals + 1));
        if (name == "name") {
            themes_[current].name = value;
        } else if (name == "base") {
            bases_[current] = value;
        } else {
            const int which = palette::ColorIndex(name);
            std::uint32_t color = 0;
            if (which >= 0 && palette::ParseHex(value, color))
                palette::ColorAt(themes_[current].colors, which) = color;
        }
    }
    // 名前が無い・重なる配色に名前を付ける（読んだ順に、前のものを優先）。
    for (const int index : unnamed) {
        std::string wanted = themes_[index].name.empty() ? std::string("わたしの配色") : themes_[index].name;
        themes_[index].name.clear();
        themes_[index].name = UniqueName(wanted);
    }
}

} // namespace mdsviewer
