#include "value_text.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace mdsviewer {

namespace {
std::string Strip(const std::string& text) {
    const std::size_t first = text.find_first_not_of(" \t\r\n"), last = text.find_last_not_of(" \t\r\n");
    return first == std::string::npos ? std::string() : text.substr(first, last - first + 1);
}

// 全角の数字・記号を半角に直し、かっこと単位を空白にする（UTF-8 のまま）。
std::string Plain(const std::string& text) {
    static const char* const kWide[][2] = {{"０", "0"}, {"１", "1"}, {"２", "2"}, {"３", "3"}, {"４", "4"}, {"５", "5"}, {"６", "6"}, {"７", "7"},
                                           {"８", "8"}, {"９", "9"}, {"．", "."}, {"。", "."}, {"，", ","}, {"、", ","}, {"－", "-"}, {"−", "-"},
                                           {"＋", "+"}, {"　", " "}, {"＝", "="}, {"％", " "}, {"°", " "}};
    std::string out;
    for (std::size_t i = 0; i < text.size();) {
        bool found = false;
        for (const auto& pair : kWide) {
            const std::size_t size = std::strlen(pair[0]);
            if (text.compare(i, size, pair[0]) == 0) {
                out += pair[1];
                i += size;
                found = true;
                break;
            }
        }
        if (!found) {
            const char c = text[i++];
            out += std::strchr("{}()[]%;", c) != nullptr ? ' ' : c;
        }
    }
    return out;
}

template <typename Visit>
void EachLine(const std::string& text, Visit visit) {
    for (std::size_t at = 0; at < text.size();) {
        std::size_t end = text.find('\n', at);
        if (end == std::string::npos)
            end = text.size();
        std::string line = text.substr(at, end - at);
        at = end + 1;
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        const std::size_t equal = line.find('=');
        if (equal != std::string::npos)
            visit(line, Strip(line.substr(0, equal)));
    }
}
} // namespace

std::string ValuesToText(const float* values, int count) {
    std::string out;
    for (int i = 0; i < count; ++i) {
        char text[32];
        std::snprintf(text, sizeof text, "%s%.6g", i == 0 ? "" : ", ", static_cast<double>(values[i]));
        out += text;
    }
    return out;
}

bool TextToValues(const std::string& text, float* values, int count, float low, float high) {
    std::string source = Strip(Plain(text));
    const std::size_t equal = source.rfind('=');
    if (equal != std::string::npos)
        source = Strip(source.substr(equal + 1));
    float read[4] = {};
    if (count < 1 || count > 4 || source.empty())
        return false;
    if (count == 1) {
        std::string word;
        for (char c : source)
            word += c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
        if (word == "入" || word == "on" || word == "true" || word == "切" || word == "off" || word == "false") {
            values[0] = std::min(std::max(word == "入" || word == "on" || word == "true" ? 1.0f : 0.0f, low), high);
            return true;
        }
    }
    if (count >= 3 && source[0] == '#') {
        if (source.size() != 7 || source.find_first_not_of("0123456789abcdefABCDEF", 1) != std::string::npos)
            return false;
        const unsigned long hex = std::strtoul(source.c_str() + 1, nullptr, 16);
        for (int i = 0; i < 3; ++i)
            read[i] = static_cast<float>((hex >> (16 - 8 * i)) & 0xFF) / 255.0f;
    } else {
        // 数字で始まらないもの（nan・inf・16 進など）は読まない。
        if (source.find_first_not_of("0123456789.+-eE, \t\r\n") != std::string::npos)
            return false;
        const char* at = source.c_str();
        int got = 0;
        for (;;) {
            at += std::strspn(at, ", \t\r\n");
            if (*at == 0)
                break;
            char* end = nullptr;
            const float number = std::strtof(at, &end);
            if (end == at || !std::isfinite(number) || got >= count)
                return false;
            read[got++] = number;
            at = end;
        }
        if (got != count)
            return false;
    }
    for (int i = 0; i < count; ++i)
        values[i] = std::min(std::max(read[i], low), high);
    return true;
}

std::string KeepLines(const std::string& text, const std::vector<std::string>& keys) {
    std::string out;
    EachLine(text, [&](const std::string& line, const std::string& key) {
        if (std::find(keys.begin(), keys.end(), key) != keys.end())
            out += line + "\n";
    });
    return out;
}

bool HasLine(const std::string& text, const std::string& key) {
    bool found = false;
    EachLine(text, [&](const std::string&, const std::string& name) { found = found || name == key; });
    return found;
}

} // namespace mdsviewer
