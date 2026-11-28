#include "shader_look.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace mdsviewer {

namespace {
#define LOOK_TEXT(...)
#define LOOK_FIELD(id, key, label, kind, a, b, c, lo, hi, slot, choices, surface)                                      \
    {key, label, kind, {a, b, c}, lo, hi, slot, choices, surface},
const LookFieldInfo kInfo[kLookFieldCount] = {
#include "look_fields.inc"
};
#undef LOOK_FIELD
#undef LOOK_TEXT
#define LOOK_FIELD(...)
#define LOOK_TEXT(id, key, label, image, repeat, slot) {key, label, image, repeat, slot},
const LookTextInfo kTextInfo[kLookTextCount] = {
#include "look_fields.inc"
};
#undef LOOK_FIELD
#undef LOOK_TEXT

std::string Trim(const std::string& text) {
    std::size_t begin = 0, end = text.size();
    while (begin < end && (text[begin] == ' ' || text[begin] == '\t'))
        ++begin;
    while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t' || text[end - 1] == '\r'))
        --end;
    return text.substr(begin, end - begin);
}

float Clamp(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

// 「1.5」や「0.1,0.2,0.3」を count 個の数として読む。数が合わない・数でないなら false。
bool ReadNumbers(const std::string& text, float* out, int count) {
    const char* at = text.c_str();
    for (int i = 0; i < count; ++i) {
        char* stop = nullptr;
        out[i] = std::strtof(at, &stop);
        if (stop == at)
            return false;
        at = stop;
        if (i + 1 < count) {
            if (*at != ',')
                return false;
            ++at;
        }
    }
    return *at == 0;
}

bool ReadInt(const std::string& text, int& out) {
    char* stop = nullptr;
    const long v = std::strtol(text.c_str(), &stop, 10);
    if (text.empty() || stop == nullptr || *stop != 0)
        return false;
    out = static_cast<int>(v);
    return true;
}
} // namespace

const LookFieldInfo& LookFieldAt(int field) {
    return kInfo[field >= 0 && field < kLookFieldCount ? field : 0];
}

const LookTextInfo& LookTextAt(int text) { return kTextInfo[text >= 0 && text < kLookTextCount ? text : 0]; }

LookGroup DefaultLookGroup(const std::string& name) {
    LookGroup group;
    group.name = name;
    for (int i = 0; i < kLookFieldCount; ++i)
        for (int c = 0; c < 3; ++c)
            group.value[i][c] = kInfo[i].initial[c];
    return group;
}

int Look::GroupOf(int material) const {
    const auto found = materials.find(material);
    return found != materials.end() && found->second < static_cast<int>(groups.size()) ? found->second : 0;
}

bool ResetLook(LookGroup& group, const std::vector<int>& fields) {
    bool changed = false;
    for (int field : fields) {
        if (field < 0) {
            changed = changed || !group.text[~field].empty();
            group.text[~field].clear();
            continue;
        }
        const LookFieldInfo& info = LookFieldAt(field);
        for (int c = 0; c < 3; ++c) {
            changed = changed || group.value[field][c] != info.initial[c];
            group.value[field][c] = info.initial[c];
        }
    }
    return changed;
}

std::string HeadBone(const LookGroup& group) {
    const bool sdf = !group.text[kTextSdfTexture].empty() && group.value[kLookSdfStrength][0] > 0.0f;
    // 影を落とすグループも、顔の向きを使う（顔の下・横へずらす）。
    if (!sdf && !(group.value[kLookEyeParallax][0] > 0.0f) && !group.Casts())
        return {};
    return group.text[kTextSdfBone].empty() ? std::string(kSdfBone) : group.text[kTextSdfBone];
}

ThroughRole RoleOfGroup(const LookGroup& group) {
    if (group.value[kLookThroughHair][0] > 0.0f)
        return ThroughRole::Hair;
    return group.value[kLookThroughShow][0] > 0.5f ? ThroughRole::Shown : ThroughRole::Occluder;
}

ThroughRole Look::RoleOf(int material) const { return RoleOfGroup(groups[GroupOf(material)]); }

int Look::FakeSource(int materialCount) const {
    bool cast = false;
    int source = -1;
    for (int i = 0; i < materialCount; ++i) {
        const int index = GroupOf(i);
        const LookGroup& group = groups[index];
        cast = cast || group.Casts();
        if (group.value[kLookFakeStrength][0] > 0.0f && (source < 0 || index < source))
            source = index;
    }
    return cast ? source : -1;
}

void PrepareForImage(LookGroup& group, int text) {
    if (text != kTextMetalTexture && text != kTextRoughTexture)
        return;
    const auto isDefault = [&](int field) { return group.value[field][0] == LookFieldAt(field).initial[0]; };
    // 光沢も環境光の反射も 0 だと、画像を入れても何も変わらない。
    if (group.value[kLookPbrStrength][0] <= 0.0f && group.value[kLookEnvStrength][0] <= 0.0f) {
        group.value[kLookPbrStrength][0] = 1.0f;
        group.value[kLookEnvStrength][0] = 0.5f;
    }
    // つまみは、画像の倍率になる。
    if (text == kTextMetalTexture && group.value[kLookPbrMetal][0] <= 0.0f)
        group.value[kLookPbrMetal][0] = 1.0f;
    if (text == kTextRoughTexture && isDefault(kLookPbrRough))
        group.value[kLookPbrRough][0] = 1.0f;
}

int Look::FakeFrame(int materialCount) const {
    int frame = -1;
    for (int i = 0; i < materialCount; ++i) {
        const int index = GroupOf(i);
        if (index != 0 && groups[index].Casts() && (frame < 0 || index < frame))
            frame = index;
    }
    if (frame < 0 && !groups.empty() && groups[0].Casts())
        frame = 0;
    return frame;
}

bool Look::UsesThrough(int materialCount) const {
    bool hair = false, shown = false;
    for (int i = 0; i < materialCount; ++i) {
        const ThroughRole role = RoleOf(i);
        hair = hair || role == ThroughRole::Hair;
        shown = shown || role == ThroughRole::Shown;
    }
    return hair && shown;
}

void Look::Assign(int material, int group) {
    if (material < 0 || group < 0 || group >= static_cast<int>(groups.size()))
        return;
    if (group == 0)
        materials.erase(material);
    else
        materials[material] = group;
}

void Look::RemoveGroup(int group) {
    if (group <= 0 || group >= static_cast<int>(groups.size()))
        return;
    groups.erase(groups.begin() + group);
    for (auto it = materials.begin(); it != materials.end();) {
        if (it->second == group) {
            it = materials.erase(it);
            continue;
        }
        if (it->second > group)
            --it->second;
        ++it;
    }
}

Look ParseLook(const std::string& text) {
    Look look;
    look.groups.clear();
    enum { Top, Group, Materials } section = Top;
    std::vector<std::pair<int, int>> pairs;
    std::size_t at = 0;
    while (at < text.size()) {
        std::size_t end = text.find('\n', at);
        if (end == std::string::npos)
            end = text.size();
        const std::string line = Trim(text.substr(at, end - at));
        at = end + 1;
        if (line == "[group]") {
            section = Group;
            char name[32];
            std::snprintf(name, sizeof name, "グループ %d", static_cast<int>(look.groups.size()));
            look.groups.push_back(DefaultLookGroup(name));
            continue;
        }
        if (line == "[materials]") {
            section = Materials;
            continue;
        }
        const std::size_t equals = line.find('=');
        if (equals == std::string::npos)
            continue;
        const std::string key = Trim(line.substr(0, equals));
        const std::string value = Trim(line.substr(equals + 1));
        if (section == Top) {
            int flag = 0;
            if (key == "enabled" && ReadInt(value, flag))
                look.enabled = flag != 0;
        } else if (section == Group) {
            LookGroup& group = look.groups.back();
            if (key == "name") {
                if (!value.empty())
                    group.name = value;
            } else {
                for (int i = 0; i < kLookTextCount; ++i)
                    if (key == kTextInfo[i].key)
                        group.text[i] = value;
                for (int i = 0; i < kLookFieldCount; ++i) {
                    if (key != kInfo[i].key)
                        continue;
                    float read[3] = {0.0f, 0.0f, 0.0f};
                    if (kInfo[i].kind == 'b') {
                        int flag = 0;
                        if (ReadInt(value, flag))
                            group.value[i][0] = flag != 0 ? 1.0f : 0.0f;
                    } else if (kInfo[i].kind == 'i') {
                        int number = 0;
                        if (ReadInt(value, number))
                            group.value[i][0] = Clamp(static_cast<float>(number), kInfo[i].min, kInfo[i].max);
                    } else if (ReadNumbers(value, read, kInfo[i].kind == 'c' ? 3 : 1)) {
                        for (int c = 0; c < 3; ++c)
                            group.value[i][c] = Clamp(read[c], kInfo[i].min, kInfo[i].max);
                    }
                }
            }
        } else {
            int material = 0, group = 0;
            if (ReadInt(key, material) && ReadInt(value, group))
                pairs.push_back({material, group});
        }
    }
    if (look.groups.empty())
        look.groups.push_back(DefaultLookGroup());
    for (const auto& pair : pairs)
        if (pair.first >= 0 && pair.second > 0 && pair.second < static_cast<int>(look.groups.size()))
            look.materials[pair.first] = pair.second;
    return look;
}

std::string FormatLook(const Look& look) {
    std::string out = "mds_look=1\n";
    out += look.enabled ? "enabled=1\n" : "enabled=0\n";
    char line[160];
    for (const LookGroup& group : look.groups) {
        out += "[group]\nname=" + group.name + "\n";
        for (int i = 0; i < kLookFieldCount; ++i) {
            const float* v = group.value[i];
            if (kInfo[i].kind == 'c')
                std::snprintf(line, sizeof line, "%s=%.3f,%.3f,%.3f\n", kInfo[i].key, v[0], v[1], v[2]);
            else if (kInfo[i].kind == 'b')
                std::snprintf(line, sizeof line, "%s=%d\n", kInfo[i].key, v[0] > 0.5f ? 1 : 0);
            else if (kInfo[i].kind == 'i')
                std::snprintf(line, sizeof line, "%s=%d\n", kInfo[i].key, static_cast<int>(v[0]));
            else
                std::snprintf(line, sizeof line, "%s=%.3f\n", kInfo[i].key, v[0]);
            out += line;
        }
        for (int i = 0; i < kLookTextCount; ++i)
            out += std::string(kTextInfo[i].key) + "=" + group.text[i] + "\n";
    }
    out += "[materials]\n";
    for (const auto& pair : look.materials) {
        std::snprintf(line, sizeof line, "%d=%d\n", pair.first, pair.second);
        out += line;
    }
    return out;
}

namespace {
bool IsSlash(char c) { return c == '/' || c == 0x5C; }
bool IsAbsolute(const std::string& path) {
    return !path.empty() && (IsSlash(path[0]) || (path.size() > 1 && path[1] == ':'));
}
// 区切りを / にそろえ、「.」「..」をたたんだ部品の並び。
std::vector<std::string> Parts(const std::string& path) {
    std::vector<std::string> out;
    std::size_t at = 0;
    while (at <= path.size()) {
        std::size_t end = at;
        while (end < path.size() && !IsSlash(path[end]))
            ++end;
        const std::string part = path.substr(at, end - at);
        at = end + 1;
        if (part == "..") {
            if (!out.empty() && out.back() != "..")
                out.pop_back();
            else
                out.push_back(part);
        } else if (!part.empty() && part != ".") {
            out.push_back(part);
        }
    }
    return out;
}
std::string FxFolder(const std::string& modelPath) {
    std::size_t slash = modelPath.size();
    while (slash > 0 && !IsSlash(modelPath[slash - 1]))
        --slash;
    return modelPath.substr(0, slash) + "fx/";
}
std::string JoinParts(const std::vector<std::string>& parts, std::size_t from) {
    std::string out;
    for (std::size_t i = from; i < parts.size(); ++i)
        out += (out.empty() ? "" : "/") + parts[i];
    return out;
}
bool SameName(const std::string& a, const std::string& b) {
    if (a.size() != b.size())
        return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; };
        if (lower(a[i]) != lower(b[i]))
            return false;
    }
    return true;
}
} // namespace

std::string LookImagePath(const std::string& modelPath, const std::string& image) {
    if (image.empty())
        return {};
    const std::string full = IsAbsolute(image) ? image : FxFolder(modelPath) + image;
    const std::string joined = JoinParts(Parts(full), 0);
    return IsSlash(full[0]) ? (full.size() > 1 && IsSlash(full[1]) ? "//" : "/") + joined : joined;
}

std::string LookImageFromPath(const std::string& modelPath, const std::string& path) {
    const std::vector<std::string> from = Parts(FxFolder(modelPath)), to = Parts(path);
    std::size_t same = 0;
    while (same < from.size() && same + 1 < to.size() && SameName(from[same], to[same]))
        ++same;
    if (same == 0) // 別のドライブなど
        return JoinParts(to, 0);
    std::string out;
    for (std::size_t i = same; i < from.size(); ++i)
        out += "../";
    return out + JoinParts(to, same);
}

void FillLookData(const LookGroup& group, float* out) {
    for (int i = 0; i < kLookDataVectors * 4; ++i)
        out[i] = 0.0f;
    for (int i = 0; i < kLookFieldCount; ++i)
        for (int c = 0; c < (kInfo[i].kind == 'c' ? 3 : 1); ++c)
            out[kInfo[i].slot + c] = group.value[i][c];
    for (int i = 0; i < kLookTextCount; ++i)
        out[kTextInfo[i].slot] = group.text[i].empty() ? 0.0f : 1.0f;
}

std::string LookPathFor(const std::string& modelPath) {
    const std::size_t slash = modelPath.find_last_of("/\\");
    const std::size_t dot = modelPath.find_last_of('.');
    const bool hasExtension = dot != std::string::npos && (slash == std::string::npos || dot > slash);
    return (hasExtension ? modelPath.substr(0, dot) : modelPath) + ".look.txt";
}

} // namespace mdsviewer
