#include "look_clip.hpp"

#include "value_text.hpp"

#include <algorithm>

namespace mdsviewer {

namespace {
std::vector<std::string> LookKeys(const std::vector<int>& fields) {
    std::vector<std::string> keys;
    for (int field : fields)
        keys.push_back(field >= 0 ? LookFieldAt(field).key : LookTextAt(~field).key);
    return keys;
}
std::vector<std::string> AltKeys(int tab) {
    std::vector<std::string> keys;
    for (int i = 0; i < kAltFieldCount; ++i)
        if (tab < 0 || AltFieldAt(i).tab == tab)
            keys.push_back(AltFieldAt(i).key);
    for (int i = 0; i < kAltTextCount; ++i)
        if (tab < 0 || AltTextAt(i).tab == tab)
            keys.push_back(AltTextAt(i).key);
    return keys;
}
// 「[group]」より後ろ（材質 1 つ分の行）。
std::string Body(const std::string& text) {
    const std::size_t at = text.find("[group]\n"), end = text.find("[materials]");
    return at == std::string::npos ? std::string() : text.substr(at + 8, end == std::string::npos ? end : end - at - 8);
}
std::string Line(const std::string& text) {
    const std::size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return {};
    const std::size_t end = text.find_first_of("\r\n", first);
    std::string out = text.substr(first, end == std::string::npos ? end : end - first);
    while (!out.empty() && (out.back() == ' ' || out.back() == '\t'))
        out.pop_back();
    // エクスプローラーの「パスのコピー」は、" で囲まれている。
    if (out.size() > 1 && out.front() == '"' && out.back() == '"')
        out = out.substr(1, out.size() - 2);
    return out;
}
// 1 つの文字の項目に、そのまま入れてよい文字か（1 行だけ）。
bool OneLine(const std::string& text) {
    const std::string line = Line(text);
    const std::size_t at = text.find(line);
    return !line.empty() && text.find_first_not_of("\" \t\r\n", at + line.size()) == std::string::npos && line.size() < 500;
}
bool Any(const std::string& text, const std::vector<std::string>& keys) {
    return std::any_of(keys.begin(), keys.end(), [&](const std::string& key) { return HasLine(text, key); });
}
} // namespace

std::vector<int> AllLookFields() {
    std::vector<int> fields;
    for (int i = 0; i < kLookFieldCount; ++i)
        fields.push_back(i);
    for (int i = 0; i < kLookTextCount; ++i)
        fields.push_back(~i);
    return fields;
}

std::string LookToText(const LookGroup& group, const std::vector<int>& fields) {
    if (fields.size() == 1)
        return fields[0] >= 0 ? ValuesToText(group.value[fields[0]], LookFieldAt(fields[0]).kind == 'c' ? 3 : 1) : group.text[~fields[0]];
    Look look;
    look.groups = {group};
    return KeepLines(Body(FormatLook(look)), LookKeys(fields));
}

bool LookFromText(LookGroup& group, const std::string& text, const std::vector<int>& fields) {
    LookGroup before = group;
    const std::vector<std::string> keys = LookKeys(fields);
    if (Any(text, keys)) {
        const Look look = ParseLook("mds_look=1\n[group]\n" + KeepLines(text, keys));
        if (look.groups.empty())
            return false;
        for (int field : fields)
            if (HasLine(text, field >= 0 ? LookFieldAt(field).key : LookTextAt(~field).key)) {
                if (field >= 0)
                    std::copy(look.groups[0].value[field], look.groups[0].value[field] + 3, group.value[field]);
                else
                    group.text[~field] = look.groups[0].text[~field];
            }
    } else if (fields.size() == 1 && fields[0] >= 0) {
        const LookFieldInfo& info = LookFieldAt(fields[0]);
        float* v = group.value[fields[0]];
        const bool color = info.kind == 'c';
        if (!TextToValues(text, v, color ? 3 : 1, color ? 0.0f : info.min, color ? 1.0f : info.max))
            return false;
        if (info.kind == 'b')
            v[0] = v[0] > 0.5f ? 1.0f : 0.0f;
        if (info.kind == 'i')
            v[0] = static_cast<float>(static_cast<int>(v[0] + 0.5f));
    } else if (fields.size() == 1 && OneLine(text)) {
        group.text[~fields[0]] = Line(text);
    }
    for (int field : fields)
        if (field >= 0 ? !std::equal(before.value[field], before.value[field] + 3, group.value[field]) : before.text[~field] != group.text[~field])
            return true;
    return false;
}

bool LookCanPaste(const std::string& text, const std::vector<int>& fields) {
    if (Any(text, LookKeys(fields)))
        return true;
    if (fields.size() != 1)
        return false;
    if (fields[0] < 0)
        return OneLine(text);
    float v[3];
    return TextToValues(text, v, LookFieldAt(fields[0]).kind == 'c' ? 3 : 1, 0.0f, 1.0f);
}

std::string AltToText(const AltMaterial& material, int tab) {
    AltLook look;
    look.groups = {material};
    return KeepLines(Body(FormatAltLook(look)), AltKeys(tab));
}

bool AltCanPaste(const std::string& text, int tab) { return Any(text, AltKeys(tab)); }

bool AltFromText(AltMaterial& material, const std::string& text, int tab) {
    if (!AltCanPaste(text, tab))
        return false;
    const std::string before = AltToText(material, -1);
    const AltLook look = ParseAltLook("[group]\n" + KeepLines(text, AltKeys(tab)));
    for (int i = 0; i < kAltFieldCount; ++i)
        if ((tab < 0 || AltFieldAt(i).tab == tab) && HasLine(text, AltFieldAt(i).key))
            std::copy(look.groups[0].value[i], look.groups[0].value[i] + 3, material.value[i]);
    for (int i = 0; i < kAltTextCount; ++i)
        if ((tab < 0 || AltTextAt(i).tab == tab) && HasLine(text, AltTextAt(i).key))
            material.text[i] = look.groups[0].text[i];
    return AltToText(material, -1) != before;
}

std::string RayToText(const RayMaterial& material) {
    RayLook look;
    look.groups = {material};
    return Body(FormatRayLook(look));
}

bool RayCanPaste(const std::string& text) { return HasLine(text, "smoothness") && HasLine(text, "metalness"); }

bool RayFromText(RayMaterial& material, const std::string& text) {
    if (!RayCanPaste(text))
        return false;
    const RayLook look = ParseRayLook("mds_ray=1\n[group]\n" + text);
    if (look.groups.empty())
        return false;
    const std::string before = RayToText(material);
    material = look.groups[0];
    return RayToText(material) != before;
}

} // namespace mdsviewer
