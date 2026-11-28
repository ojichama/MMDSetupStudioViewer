#include "json_lite.hpp"

#include <cstdlib>
#include <cstring>

namespace mdsmotion {

const JsonValue* JsonValue::Get(const char* key) const {
    if (type != Type::Object)
        return nullptr;
    for (const auto& [k, v] : object)
        if (k == key)
            return &v;
    return nullptr;
}

namespace {

class Parser {
public:
    explicit Parser(const std::string& t) : s_(t) {}

    bool Value(JsonValue& out, int depth = 0) {
        if (depth > 256)
            return false;
        Skip();
        if (i_ >= s_.size())
            return false;
        const char c = s_[i_];
        if (c == '{')
            return ObjectValue(out, depth);
        if (c == '[')
            return ArrayValue(out, depth);
        if (c == '"') {
            out.type = JsonValue::Type::String;
            return String(out.string);
        }
        if (Literal("true")) {
            out.type = JsonValue::Type::Bool;
            out.boolean = true;
            return true;
        }
        if (Literal("false")) {
            out.type = JsonValue::Type::Bool;
            return true;
        }
        if (Literal("null")) {
            out.type = JsonValue::Type::Null;
            return true;
        }
        const char* begin = s_.c_str() + i_;
        char* end = nullptr;
        const double v = std::strtod(begin, &end);
        if (end == begin)
            return false;
        i_ += static_cast<std::size_t>(end - begin);
        out.type = JsonValue::Type::Number;
        out.number = v;
        return true;
    }

    bool AtEnd() {
        Skip();
        return i_ >= s_.size() || s_[i_] == '\0';
    }

private:
    void Skip() {
        while (i_ < s_.size() && (s_[i_] == ' ' || s_[i_] == '\t' || s_[i_] == '\n' || s_[i_] == '\r'))
            ++i_;
    }
    bool Literal(const char* w) {
        const std::size_t n = std::strlen(w);
        if (s_.compare(i_, n, w) != 0)
            return false;
        i_ += n;
        return true;
    }
    bool ObjectValue(JsonValue& out, int depth) {
        out.type = JsonValue::Type::Object;
        ++i_;
        Skip();
        if (i_ < s_.size() && s_[i_] == '}') {
            ++i_;
            return true;
        }
        for (;;) {
            Skip();
            std::string key;
            if (i_ >= s_.size() || s_[i_] != '"' || !String(key))
                return false;
            Skip();
            if (i_ >= s_.size() || s_[i_] != ':')
                return false;
            ++i_;
            JsonValue v;
            if (!Value(v, depth + 1))
                return false;
            out.object.emplace_back(std::move(key), std::move(v));
            Skip();
            if (i_ < s_.size() && s_[i_] == ',') {
                ++i_;
                continue;
            }
            if (i_ < s_.size() && s_[i_] == '}') {
                ++i_;
                return true;
            }
            return false;
        }
    }
    bool ArrayValue(JsonValue& out, int depth) {
        out.type = JsonValue::Type::Array;
        ++i_;
        Skip();
        if (i_ < s_.size() && s_[i_] == ']') {
            ++i_;
            return true;
        }
        for (;;) {
            JsonValue v;
            if (!Value(v, depth + 1))
                return false;
            out.array.push_back(std::move(v));
            Skip();
            if (i_ < s_.size() && s_[i_] == ',') {
                ++i_;
                continue;
            }
            if (i_ < s_.size() && s_[i_] == ']') {
                ++i_;
                return true;
            }
            return false;
        }
    }
    static void Utf8(std::string& out, unsigned cp) {
        if (cp < 0x80) {
            out += static_cast<char>(cp);
        } else if (cp < 0x800) {
            out += static_cast<char>(0xC0 | (cp >> 6));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            out += static_cast<char>(0xE0 | (cp >> 12));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            out += static_cast<char>(0xF0 | (cp >> 18));
            out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        }
    }
    bool Hex4(unsigned& v) {
        if (i_ + 4 > s_.size())
            return false;
        v = 0;
        for (int k = 0; k < 4; ++k) {
            const char c = s_[i_++];
            v <<= 4;
            if (c >= '0' && c <= '9')
                v |= static_cast<unsigned>(c - '0');
            else if (c >= 'a' && c <= 'f')
                v |= static_cast<unsigned>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F')
                v |= static_cast<unsigned>(c - 'A' + 10);
            else
                return false;
        }
        return true;
    }
    bool String(std::string& out) {
        ++i_; // "
        while (i_ < s_.size()) {
            const char c = s_[i_++];
            if (c == '"')
                return true;
            if (c != '\\') {
                out += c;
                continue;
            }
            if (i_ >= s_.size())
                return false;
            const char e = s_[i_++];
            switch (e) {
            case '"': out += '"'; break;
            case '\\': out += '\\'; break;
            case '/': out += '/'; break;
            case 'b': out += '\b'; break;
            case 'f': out += '\f'; break;
            case 'n': out += '\n'; break;
            case 'r': out += '\r'; break;
            case 't': out += '\t'; break;
            case 'u': {
                unsigned cp = 0;
                if (!Hex4(cp))
                    return false;
                if (cp >= 0xD800 && cp < 0xDC00 && i_ + 6 <= s_.size() && s_[i_] == '\\' && s_[i_ + 1] == 'u') {
                    i_ += 2;
                    unsigned lo = 0;
                    if (!Hex4(lo))
                        return false;
                    cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                }
                Utf8(out, cp);
                break;
            }
            default:
                return false;
            }
        }
        return false;
    }

    const std::string& s_;
    std::size_t i_ = 0;
};

} // namespace

bool ParseJson(const std::string& text, JsonValue* out) {
    Parser p(text);
    JsonValue v;
    if (!p.Value(v) || !p.AtEnd())
        return false;
    *out = std::move(v);
    return true;
}

} // namespace mdsmotion
