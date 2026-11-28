#pragma once

// glTF の JSON を読むための、小さな JSON の読み取り（port/motion の中だけで使う）。
// 値の種類は null・真偽・数・文字列・配列・オブジェクト。文字列は UTF-8（\uXXXX も直す）。

#include <string>
#include <utility>
#include <vector>

namespace mdsmotion {

struct JsonValue {
    enum class Type { Null, Bool, Number, String, Array, Object };
    Type type = Type::Null;
    bool boolean = false;
    double number = 0.0;
    std::string string;
    std::vector<JsonValue> array;
    std::vector<std::pair<std::string, JsonValue>> object;

    // オブジェクトの key の値。無ければ nullptr。
    const JsonValue* Get(const char* key) const;
    // 数として読む（数でなければ fallback）。
    double Num(double fallback = 0.0) const { return type == Type::Number ? number : fallback; }
    int Int(int fallback = -1) const { return type == Type::Number ? static_cast<int>(number) : fallback; }
};

// 読めなければ false。
bool ParseJson(const std::string& text, JsonValue* out);

} // namespace mdsmotion
