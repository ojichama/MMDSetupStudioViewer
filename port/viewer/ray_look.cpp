#include "ray_look.hpp"

#include "fx_export.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <set>

namespace mdsviewer {

const RayKind kRayKinds[] = {
    {"ふつう", "default", 0}, {"肌", "skin", 1},         {"発光", "emissive", 2},     {"向きのあるつや（髪など）", "anisotropy", 3},
    {"ガラス", "glass", 4},   {"布", "cloth", 5},        {"クリアコート", "clear_coat", 6}, {"透ける物", "subsurface", 7},
    {"セル", "cel", 8},       {"トーン", "tone_based", 9},
};
const int kRayKindCount = static_cast<int>(sizeof kRayKinds / sizeof kRayKinds[0]);

const RayMainInfo kRayMains[kRayMainCount] = {
    {"main.fx", "ふつうはこれ。ビューアが書き出す材質の .fx と、透明の分け方（0.999）がそろう"},
    {"main_ex_alpha.fx", "材質の .fx の側で、PMX より透明にしているとき（alpha を 1 未満にした・別の画像から透明度を読む）。\n"
                          "main.fx のままだと、透けた奥の空が黒く抜ける"},
    {"main_ex_mask.fx", "透明度 0.01 以上の所を、奥の絵の上に描く。半透明の所の奥の空が黒くなる。ふつうは使わない"},
    {"main_ex_noalpha.fx", "材質の .fx の側で、テクスチャの透明度を使わずに不透明にしているとき（ALPHA_MAP_FROM 0）。\n"
                            "main.fx のままだと、テクスチャの透明な所に、奥の空が足されて透けて見える"},
    {"main_ex_with_sphmap.fx", "main.fx と同じ分け方で、PMX のスフィアをつや（MATCAP）として上に足す"},
};

const RayMapInfo kRayMaps[kRayMapCount] = {
    {"NORMAL_MAP", "normal", "NORMAL", "normalMapLoopNum", false, "ノーマルマップ。面の細かい凹凸。青紫の画像（接線空間）"},
    {"NORMAL_SUB_MAP", "normal_sub", "NORMAL_SUB", "normalSubMapLoopNum", false, "細部のノーマルマップ。ノーマルマップに重ねる、細かい凹凸（肌理・織り目など）。繰り返して使う"},
    {"SMOOTHNESS_MAP", "smoothness", "SMOOTHNESS", "smoothnessMapLoopNum", false,
     "なめらかさの画像。なめらかさを場所ごとに決める白黒の画像（赤を読む）。smoothness のつまみは、その倍率になる"},
    {"METALNESS_MAP", "metalness", "METALNESS", "metalnessMapLoopNum", false,
     "金属の画像。金属の所を白で塗った画像（赤を読む）。metalness のつまみは、その倍率になる"},
    {"OCCLUSION_MAP", "occlusion", "OCCLUSION", "occlusionMapLoopNum", false, "陰の画像。すき間の陰。白で陰なし、黒で陰（赤を読む）"},
    {"EMISSIVE_MAP", "emissive", "EMISSIVE", "emissiveMapLoopNum", true, "光る所の画像。光る所の色の画像。emissive の色は、それに掛ける色になる"},
    {"SDF_MAP", "sdf", "SDF", "", false,
     "顔の影（SDF）。ray-mmd には無い枠。顔の SDF マップ。光が横へ回るほど、値の小さい所から影になる。質感の種類を「トーン」にして customA（影のかたさ）を 0 にすると、影の形がこの画像だけで決まる"},
};

namespace {

std::string Number(float value) {
    char text[32];
    std::snprintf(text, sizeof text, "%.3f", static_cast<double>(value));
    return text;
}

std::string Color(const float* value) { return Number(value[0]) + "," + Number(value[1]) + "," + Number(value[2]); }

float Clamp(float value, float low, float high) { return std::min(std::max(value, low), high); }

// 「a,b,c」を読む。数が足りなければ false（out は変えない）。
bool ReadColor(const std::string& text, float* out, float low, float high) {
    float value[3];
    const char* at = text.c_str();
    for (int i = 0; i < 3; ++i) {
        char* end = nullptr;
        value[i] = std::strtof(at, &end);
        if (end == at)
            return false;
        at = *end == ',' ? end + 1 : end;
    }
    for (int i = 0; i < 3; ++i)
        out[i] = Clamp(value[i], low, high);
    return true;
}

const char* KindKey(int id) {
    for (int i = 0; i < kRayKindCount; ++i)
        if (kRayKinds[i].id == id)
            return kRayKinds[i].key;
    return kRayKinds[0].key;
}

int KindId(const std::string& key) {
    for (int i = 0; i < kRayKindCount; ++i)
        if (key == kRayKinds[i].key)
            return kRayKinds[i].id;
    return 0;
}

std::string Float3(const float* value) {
    return "float3(" + Number(value[0]) + ", " + Number(value[1]) + ", " + Number(value[2]) + ")";
}

// ファイルの名前に使えない字を _ にする。空になったら group<番号>。同じ名前は番号を足す。
std::string FileStem(const std::string& name, int index, std::set<std::string>& taken) {
    std::string stem;
    for (char c : name)
        stem.push_back(std::string("\\/:*?\"<>|").find(c) != std::string::npos || static_cast<unsigned char>(c) < 32 ? '_' : c);
    while (!stem.empty() && (stem.back() == ' ' || stem.back() == '.'))
        stem.pop_back();
    if (stem.empty())
        stem = "group" + std::to_string(index);
    if (taken.count(stem) != 0)
        stem += "_" + std::to_string(index);
    taken.insert(stem);
    return stem;
}

} // namespace

void SetRayKind(RayMaterial& material, int kind) {
    struct Start {
        int kind;
        float a, b[3];
    };
    // 値 A、値 B の出だし。セル: 影の境目・影の色。トーン: 影のかたさ・影の色。肌・透ける物: 曲率・透ける色。
    static const Start kStart[] = {
        {1, 0.5f, {0.9f, 0.35f, 0.25f}}, {3, 0.6f, {0.5f, 0.0f, 0.0f}},  {4, 0.5f, {1.0f, 1.0f, 1.0f}},
        {5, 0.6f, {0.6f, 0.6f, 0.7f}},   {6, 0.8f, {0.0f, 0.0f, 0.0f}},  {7, 0.5f, {0.8f, 0.6f, 0.5f}},
        {8, 0.5f, {0.5f, 0.45f, 0.5f}},  {9, 0.6f, {0.5f, 0.45f, 0.5f}},
    };
    material.kind = kind;
    material.customA = 0.0f;
    std::fill(material.customB, material.customB + 3, 0.0f);
    for (const Start& start : kStart)
        if (start.kind == kind) {
            material.customA = start.a;
            std::copy(start.b, start.b + 3, material.customB);
        }
}

RayMaterial& RayLook::For(int group) {
    if (group < 0)
        group = 0;
    if (static_cast<int>(groups.size()) <= group)
        groups.resize(static_cast<std::size_t>(group) + 1);
    return groups[static_cast<std::size_t>(group)];
}

RayMaterial RayLook::Get(int group) const {
    return group >= 0 && group < static_cast<int>(groups.size()) ? groups[static_cast<std::size_t>(group)] : RayMaterial();
}

void RayLook::Remove(int group) {
    if (group >= 0 && group < static_cast<int>(groups.size()))
        groups.erase(groups.begin() + group);
}

namespace {
// 画像の行。使っていない画像は書かない（ファイルを短く保つ）。
std::string MapLines(const RayMaterial& m) {
    std::string out;
    for (int i = 0; i < kRayMapCount; ++i) {
        if (m.map[i].empty())
            continue;
        const std::string key = kRayMaps[i].key;
        out += key + "_map=" + m.map[i] + "\n" + key + "_loop=" + Number(m.mapLoop[i]) + "\n";
        if (i == kRayMapNormal)
            out += "normal_scale=" + Number(m.normalScale[0]) + "\n";
        if (i == kRayMapNormalSub)
            out += "normal_sub_scale=" + Number(m.normalScale[1]) + "\n";
        if (i == kRayMapSmoothness)
            out += "smoothness_type=" + std::to_string(m.smoothnessMapType) + "\n";
        if (i == kRayMapSdf)
            out += "sdf_soft=" + Number(m.sdfSoft) + "\nsdf_flip=" + (m.sdfFlip ? "1" : "0") + "\nsdf_type=" + std::to_string(m.sdfType) + "\n";
    }
    return out;
}

// text の中の from を、to に替える（1 か所だけあるはず）。
void Swap(std::string& text, const std::string& from, const std::string& to) {
    const std::size_t at = text.find(from);
    if (at != std::string::npos)
        text.replace(at, from.size(), to);
}

// 「#define 名前 "..."」の中身。無ければ空。
std::string DefineText(const std::string& text, const std::string& name) {
    const std::string head = "#define " + name + " \"";
    std::size_t at = text.find("\n" + head);
    if (at == std::string::npos)
        at = text.compare(0, head.size(), head) == 0 ? 0 : std::string::npos;
    else
        ++at;
    if (at == std::string::npos)
        return {};
    const std::size_t start = at + head.size(), end = text.find('"', start);
    return end == std::string::npos ? std::string() : text.substr(start, end - start);
}
} // namespace

RayLook ParseRayLook(const std::string& text) {
    RayLook look;
    RayMaterial* group = nullptr;
    std::size_t at = 0;
    while (at < text.size()) {
        std::size_t end = text.find('\n', at);
        if (end == std::string::npos)
            end = text.size();
        std::string line = text.substr(at, end - at);
        at = end + 1;
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line == "[group]") {
            look.groups.emplace_back();
            group = &look.groups.back();
            continue;
        }
        const std::size_t equal = line.find('=');
        if (equal == std::string::npos)
            continue;
        const std::string key = line.substr(0, equal), value = line.substr(equal + 1);
        const float number = std::strtof(value.c_str(), nullptr);
        if (group == nullptr) {
            if (key == "enabled")
                look.enabled = value == "1";
            else if (key == "root")
                look.root = value;
            else if (key == "sky" && !value.empty())
                look.sky = value;
            else if (key == "exposure")
                look.scene.exposure = Clamp(number, 0.0f, 8.0f);
            else if (key == "sun")
                look.scene.sunIntensity = Clamp(number, 0.0f, 10.0f);
            else if (key == "env_diffuse")
                look.scene.envDiffuse = Clamp(number, 0.0f, 6.283f);
            else if (key == "env_specular")
                look.scene.envSpecular = Clamp(number, 0.0f, 6.283f);
            else if (key == "env_sss")
                look.scene.envSss = Clamp(number, 0.0f, 6.283f);
            else if (key == "shadow_color")
                ReadColor(value, look.scene.shadowColor, 0.0f, 1.0f);
            continue;
        }
        if (key == "smoothness")
            group->smoothness = Clamp(number, 0.0f, 1.0f);
        else if (key == "metalness")
            group->metalness = Clamp(number, 0.0f, 1.0f);
        else if (key == "specular")
            group->specular = Clamp(number, 0.0f, 1.0f);
        else if (key == "kind")
            group->kind = KindId(value);
        else if (key == "custom_a")
            group->customA = Clamp(number, 0.0f, 1.0f);
        else if (key == "custom_b")
            ReadColor(value, group->customB, 0.0f, 1.0f);
        else if (key == "emissive")
            ReadColor(value, group->emissive, 0.0f, 1.0f);
        else if (key == "emissive_intensity")
            group->emissiveIntensity = Clamp(number, 0.0f, 100.0f);
        else if (key == "albedo")
            ReadColor(value, group->albedo, 0.0f, 4.0f);
        else if (key == "normal_scale")
            group->normalScale[0] = Clamp(number, 0.0f, 4.0f);
        else if (key == "normal_sub_scale")
            group->normalScale[1] = Clamp(number, 0.0f, 4.0f);
        else if (key == "smoothness_type")
            group->smoothnessMapType = std::min(std::max(static_cast<int>(number + 0.5f), 0), 2);
        else if (key == "main")
            group->mainFx = std::min(std::max(static_cast<int>(number + 0.5f), 0), kRayMainCount - 1);
        else if (key == "cast_shadow")
            group->castShadow = value != "0";
        else if (key == "sdf_soft")
            group->sdfSoft = Clamp(number, 0.0f, 0.5f);
        else if (key == "sdf_flip")
            group->sdfFlip = value == "1";
        else if (key == "sdf_type")
            group->sdfType = std::min(std::max(static_cast<int>(number + 0.5f), 0), 1);
        else
            for (int i = 0; i < kRayMapCount; ++i) {
                if (key == std::string(kRayMaps[i].key) + "_map")
                    group->map[i] = value;
                else if (key == std::string(kRayMaps[i].key) + "_loop")
                    group->mapLoop[i] = Clamp(number, 0.01f, 256.0f);
            }
    }
    return look;
}

std::string FormatRayLook(const RayLook& look) {
    std::string out = "mds_ray=1\nenabled=" + std::string(look.enabled ? "1" : "0") + "\nroot=" + look.root + "\nsky=" + look.sky +
                      "\nexposure=" + Number(look.scene.exposure) + "\nsun=" + Number(look.scene.sunIntensity) +
                      "\nenv_diffuse=" + Number(look.scene.envDiffuse) + "\nenv_specular=" + Number(look.scene.envSpecular) +
                      "\nenv_sss=" + Number(look.scene.envSss) + "\nshadow_color=" + Color(look.scene.shadowColor) + "\n";
    for (const RayMaterial& m : look.groups)
        out += "[group]\nalbedo=" + Color(m.albedo) + "\nsmoothness=" + Number(m.smoothness) + "\nmetalness=" + Number(m.metalness) +
               "\nspecular=" + Number(m.specular) + "\nkind=" + KindKey(m.kind) + "\ncustom_a=" + Number(m.customA) +
               "\ncustom_b=" + Color(m.customB) + "\nemissive=" + Color(m.emissive) + "\nemissive_intensity=" +
               Number(m.emissiveIntensity) + "\ncast_shadow=" + (m.castShadow ? "1" : "0") + "\nmain=" + std::to_string(m.mainFx) + "\n" + MapLines(m);
    return out;
}

std::string RayPathFor(const std::string& modelPath) {
    const std::size_t slash = modelPath.find_last_of("/\\");
    const std::size_t dot = modelPath.find_last_of('.');
    const bool hasExtension = dot != std::string::npos && (slash == std::string::npos || dot > slash);
    return (hasExtension ? modelPath.substr(0, dot) : modelPath) + ".ray.txt";
}

namespace {
// 「const 型 名前 = 値;」の値（= と ; の間）。// で消してある行は見ない。無ければ空。
std::string ConstValue(const std::string& text, const std::string& name) {
    std::size_t at = 0;
    while (at < text.size()) {
        std::size_t end = text.find('\n', at);
        if (end == std::string::npos)
            end = text.size();
        const std::string line = text.substr(at, end - at);
        at = end + 1;
        const std::size_t first = line.find_first_not_of(" \t");
        if (first == std::string::npos || line.compare(first, 6, "const ") != 0)
            continue;
        const std::size_t equal = line.find('=');
        if (equal == std::string::npos)
            continue;
        // = の前の最後の語が、名前。
        std::size_t stop = line.find_last_not_of(" \t", equal - 1);
        if (stop == std::string::npos)
            continue;
        const std::size_t start = line.find_last_of(" \t", stop);
        if (line.substr(start + 1, stop - start) != name)
            continue;
        const std::size_t semi = line.find(';', equal);
        return line.substr(equal + 1, (semi == std::string::npos ? line.size() : semi) - equal - 1);
    }
    return {};
}

// 「#define 名前 数」の数。無ければ fallback。
int DefineValue(const std::string& text, const std::string& name, int fallback) {
    std::size_t at = 0;
    while (at < text.size()) {
        std::size_t end = text.find('\n', at);
        if (end == std::string::npos)
            end = text.size();
        const std::string line = text.substr(at, end - at);
        at = end + 1;
        const std::size_t first = line.find_first_not_of(" \t");
        const std::string head = "#define " + name;
        if (first == std::string::npos || line.compare(first, head.size(), head) != 0)
            continue;
        const char* rest = line.c_str() + first + head.size();
        if (*rest != ' ' && *rest != '\t')
            continue; // もっと長い名前
        return std::atoi(rest);
    }
    return fallback;
}

// 「0.5」「float3(0.8, 0.75, 0.7)」を読む。数 1 つなら、count 個とも同じ値。
bool ReadNumbers(const std::string& value, float* out, int count) {
    const std::size_t open = value.find('(');
    const char* at = value.c_str() + (open == std::string::npos ? 0 : open + 1);
    float read[3] = {0.0f, 0.0f, 0.0f};
    int got = 0;
    while (got < 3) {
        char* end = nullptr;
        const float number = std::strtof(at, &end);
        if (end == at)
            break;
        read[got++] = number;
        at = end;
        while (*at == ' ' || *at == '\t' || *at == ',')
            ++at;
    }
    if (got == 0)
        return false;
    for (int i = 0; i < count; ++i)
        out[i] = read[got >= count ? i : 0];
    return true;
}
} // namespace

bool ReadRayMaterialFx(const std::string& text, RayMaterial& out) {
    // 材質の .fx の目印: なめらかさと、質感の種類の行がある。
    if (ConstValue(text, "smoothness").empty() && DefineValue(text, "CUSTOM_ENABLE", -1) < 0)
        return false;
    RayMaterial m;
    float one = 0.0f;
    if (DefineValue(text, "ALBEDO_MAP_APPLY_SCALE", 0) == 1 || DefineValue(text, "ALBEDO_MAP_FROM", 3) == 0)
        if (ReadNumbers(ConstValue(text, "albedo"), m.albedo, 3))
            for (float& c : m.albedo)
                c = Clamp(c, 0.0f, 4.0f);
    if (ReadNumbers(ConstValue(text, "smoothness"), &one, 1))
        m.smoothness = Clamp(one, 0.0f, 1.0f);
    if (ReadNumbers(ConstValue(text, "metalness"), &one, 1))
        m.metalness = Clamp(one, 0.0f, 1.0f);
    if (ReadNumbers(ConstValue(text, "specular"), &one, 1))
        m.specular = Clamp(one, 0.0f, 1.0f);
    const int kind = DefineValue(text, "CUSTOM_ENABLE", 0);
    m.kind = kind >= 0 && kind <= 9 ? kind : 0;
    if (ReadNumbers(ConstValue(text, "customA"), &one, 1))
        m.customA = Clamp(one, 0.0f, 1.0f);
    if (ReadNumbers(ConstValue(text, "customB"), m.customB, 3))
        for (float& c : m.customB)
            c = Clamp(c, 0.0f, 1.0f);
    if (DefineValue(text, "EMISSIVE_ENABLE", 0) != 0) {
        if (ReadNumbers(ConstValue(text, "emissive"), m.emissive, 3))
            for (float& c : m.emissive)
                c = Clamp(c, 0.0f, 1.0f);
    }
    if (ReadNumbers(ConstValue(text, "emissiveIntensity"), &one, 1))
        m.emissiveIntensity = Clamp(one, 0.0f, 100.0f);
    // 画像: 場所を書いてある設定（MAP_FROM 1）だけを読む。
    for (int i = 0; i < kRayMapCount; ++i) {
        const std::string define = kRayMaps[i].define;
        if (DefineValue(text, define + "_MAP_FROM", 0) != 1)
            continue;
        if (i == kRayMapEmissive && DefineValue(text, "EMISSIVE_ENABLE", 0) == 0)
            continue;
        m.map[i] = DefineText(text, define + "_MAP_FILE");
        float loop[2] = {1.0f, 1.0f};
        if (kRayMaps[i].loop[0] != '\0' && ReadNumbers(ConstValue(text, kRayMaps[i].loop), loop, 1))
            m.mapLoop[i] = Clamp(loop[0], 0.01f, 256.0f);
    }
    if (ReadNumbers(ConstValue(text, "normalMapScale"), &one, 1))
        m.normalScale[0] = Clamp(one, 0.0f, 4.0f);
    if (ReadNumbers(ConstValue(text, "normalSubMapScale"), &one, 1))
        m.normalScale[1] = Clamp(one, 0.0f, 4.0f);
    m.smoothnessMapType = std::min(std::max(DefineValue(text, "SMOOTHNESS_MAP_TYPE", 0), 0), 2);
    if (ReadNumbers(ConstValue(text, "sdfSoft"), &one, 1))
        m.sdfSoft = Clamp(one, 0.0f, 0.5f);
    if (ReadNumbers(ConstValue(text, "sdfFlip"), &one, 1))
        m.sdfFlip = one > 0.5f;
    if (ReadNumbers(ConstValue(text, "sdfType"), &one, 1))
        m.sdfType = one > 0.5f ? 1 : 0;
    out = m;
    return true;
}

std::string BuildRayMaterialFx(const RayMaterial& m, const std::string& include) {
    // 光る色が黒でなければ光る。光る所の画像を使うときも、光る色（掛ける色）が黒でなければ光る。
    const bool lit = m.emissive[0] > 0.0f || m.emissive[1] > 0.0f || m.emissive[2] > 0.0f;
    const int kind = lit && m.kind == 0 ? 2 : m.kind;
    // 並びは ray-mmd の標準の材質（Materials/material_2.0.fx）と同じ。値だけを差し替える。
    std::string out =
        "// ray-mmd 1.5.2 用の材質。MMD Physics Batch Editor のビューアが書き出した（手で直してもよい）。\n"
        "#define ALBEDO_MAP_FROM 3\n#define ALBEDO_MAP_UV_FLIP 0\n#define ALBEDO_MAP_APPLY_SCALE 1\n"
        "#define ALBEDO_MAP_APPLY_DIFFUSE 1\n#define ALBEDO_MAP_APPLY_MORPH_COLOR 0\n#define ALBEDO_MAP_FILE \"albedo.png\"\n\n"
        "const float3 albedo = " + Float3(m.albedo) + ";\nconst float2 albedoMapLoopNum = 1.0;\n\n"
        "#define ALBEDO_SUB_ENABLE 0\n#define ALBEDO_SUB_MAP_FROM 0\n#define ALBEDO_SUB_MAP_UV_FLIP 0\n"
        "#define ALBEDO_SUB_MAP_APPLY_SCALE 0\n#define ALBEDO_SUB_MAP_FILE \"albedo.png\"\n\n"
        "const float3 albedoSub = 1.0;\nconst float2 albedoSubMapLoopNum = 1.0;\n\n"
        "#define ALPHA_MAP_FROM 3\n#define ALPHA_MAP_UV_FLIP 0\n#define ALPHA_MAP_SWIZZLE 3\n#define ALPHA_MAP_FILE \"alpha.png\"\n\n"
        "const float alpha = 1.0;\nconst float alphaMapLoopNum = 1.0;\n\n"
        "#define NORMAL_MAP_FROM 0\n#define NORMAL_MAP_TYPE 0\n#define NORMAL_MAP_UV_FLIP 0\n#define NORMAL_MAP_FILE \"normal.png\"\n\n"
        "const float normalMapScale = 1.0;\nconst float normalMapLoopNum = 1.0;\n\n"
        "#define NORMAL_SUB_MAP_FROM 0\n#define NORMAL_SUB_MAP_TYPE 0\n#define NORMAL_SUB_MAP_UV_FLIP 0\n"
        "#define NORMAL_SUB_MAP_FILE \"normal.png\"\n\n"
        "const float normalSubMapScale = 1.0;\nconst float normalSubMapLoopNum = 1.0;\n\n"
        "#define SMOOTHNESS_MAP_FROM 0\n#define SMOOTHNESS_MAP_TYPE 0\n#define SMOOTHNESS_MAP_UV_FLIP 0\n"
        "#define SMOOTHNESS_MAP_SWIZZLE 0\n#define SMOOTHNESS_MAP_APPLY_SCALE 0\n#define SMOOTHNESS_MAP_FILE \"smoothness.png\"\n\n"
        "const float smoothness = " + Number(m.smoothness) + ";\nconst float smoothnessMapLoopNum = 1.0;\n\n"
        "#define METALNESS_MAP_FROM 0\n#define METALNESS_MAP_UV_FLIP 0\n#define METALNESS_MAP_SWIZZLE 0\n"
        "#define METALNESS_MAP_APPLY_SCALE 0\n#define METALNESS_MAP_FILE \"metalness.png\"\n\n"
        "const float metalness = " + Number(m.metalness) + ";\nconst float metalnessMapLoopNum = 1.0;\n\n"
        "#define SPECULAR_MAP_FROM 0\n#define SPECULAR_MAP_TYPE 0\n#define SPECULAR_MAP_UV_FLIP 0\n#define SPECULAR_MAP_SWIZZLE 0\n"
        "#define SPECULAR_MAP_APPLY_SCALE 0\n#define SPECULAR_MAP_FILE \"specular.png\"\n\n"
        "const float3 specular = " + Number(m.specular) + ";\nconst float2 specularMapLoopNum = 1.0;\n\n"
        "#define OCCLUSION_MAP_FROM 0\n#define OCCLUSION_MAP_TYPE 0\n#define OCCLUSION_MAP_UV_FLIP 0\n#define OCCLUSION_MAP_SWIZZLE 0\n"
        "#define OCCLUSION_MAP_APPLY_SCALE 0\n#define OCCLUSION_MAP_FILE \"occlusion.png\"\n\n"
        "const float occlusion = 1.0;\nconst float occlusionMapLoopNum = 1.0;\n\n"
        "#define PARALLAX_MAP_FROM 0\n#define PARALLAX_MAP_TYPE 0\n#define PARALLAX_MAP_UV_FLIP 0\n#define PARALLAX_MAP_SWIZZLE 0\n"
        "#define PARALLAX_MAP_FILE \"height.png\"\n\n"
        "const float parallaxMapScale = 1.0;\nconst float parallaxMapLoopNum = 1.0;\n\n"
        "#define EMISSIVE_ENABLE " + std::string(lit ? "1" : "0") + "\n#define EMISSIVE_MAP_FROM 0\n#define EMISSIVE_MAP_UV_FLIP 0\n"
        "#define EMISSIVE_MAP_APPLY_SCALE 0\n#define EMISSIVE_MAP_APPLY_MORPH_COLOR 0\n#define EMISSIVE_MAP_APPLY_MORPH_INTENSITY 0\n"
        "#define EMISSIVE_MAP_APPLY_BLINK 0\n#define EMISSIVE_MAP_FILE \"emissive.png\"\n\n"
        "const float3 emissive = " + (lit ? Float3(m.emissive) : std::string("1.0")) + ";\nconst float3 emissiveBlink = 1.0;\n"
        "const float  emissiveIntensity = " + Number(m.emissiveIntensity) + ";\nconst float2 emissiveMapLoopNum = 1.0;\n\n"
        "#define CUSTOM_ENABLE " + std::to_string(kind) + "\n\n"
        "#define CUSTOM_A_MAP_FROM 0\n#define CUSTOM_A_MAP_UV_FLIP 0\n#define CUSTOM_A_MAP_COLOR_FLIP 0\n#define CUSTOM_A_MAP_SWIZZLE 0\n"
        "#define CUSTOM_A_MAP_APPLY_SCALE 0\n#define CUSTOM_A_MAP_FILE \"custom.png\"\n\n"
        "const float customA = " + Number(m.customA) + ";\nconst float customAMapLoopNum = 1.0;\n\n"
        "#define CUSTOM_B_MAP_FROM 0\n#define CUSTOM_B_MAP_UV_FLIP 0\n#define CUSTOM_B_MAP_COLOR_FLIP 0\n"
        "#define CUSTOM_B_MAP_APPLY_SCALE 0\n#define CUSTOM_B_MAP_FILE \"custom.png\"\n\n"
        "const float3 customB = " + Float3(m.customB) + ";\nconst float2 customBMapLoopNum = 1.0;\n\n"
        "#include \"" + include + "\"\n";
    // 画像: 場所を書いて読ませる（MAP_FROM 1）。繰り返しと、種類ごとの設定も入れる。
    for (int i = 0; i < kRayMapCount; ++i) {
        if (m.map[i].empty() || i == kRayMapSdf)
            continue;
        const std::string define = kRayMaps[i].define, loop = kRayMaps[i].loop;
        std::string file = m.map[i];
        std::replace(file.begin(), file.end(), '\\', '/');
        Swap(out, "#define " + define + "_MAP_FROM 0\n", "#define " + define + "_MAP_FROM 1\n");
        const std::size_t at = out.find("#define " + define + "_MAP_FILE \"");
        if (at != std::string::npos) {
            const std::size_t end = out.find('\n', at);
            out.replace(at, end - at, "#define " + define + "_MAP_FILE \"" + file + "\"");
        }
        Swap(out, std::string("const ") + (kRayMaps[i].loop2 ? "float2 " : "float ") + loop + " = 1.0;",
             std::string("const ") + (kRayMaps[i].loop2 ? "float2 " : "float ") + loop + " = " + Number(m.mapLoop[i]) + ";");
    }
    if (!m.map[kRayMapNormal].empty())
        Swap(out, "const float normalMapScale = 1.0;", "const float normalMapScale = " + Number(m.normalScale[0]) + ";");
    if (!m.map[kRayMapNormalSub].empty())
        Swap(out, "const float normalSubMapScale = 1.0;", "const float normalSubMapScale = " + Number(m.normalScale[1]) + ";");
    if (!m.map[kRayMapSmoothness].empty()) {
        Swap(out, "#define SMOOTHNESS_MAP_TYPE 0\n", "#define SMOOTHNESS_MAP_TYPE " + std::to_string(m.smoothnessMapType) + "\n");
        Swap(out, "#define SMOOTHNESS_MAP_APPLY_SCALE 0\n", "#define SMOOTHNESS_MAP_APPLY_SCALE 1\n");
    }
    if (!m.map[kRayMapMetalness].empty())
        Swap(out, "#define METALNESS_MAP_APPLY_SCALE 0\n", "#define METALNESS_MAP_APPLY_SCALE 1\n");
    if (!m.map[kRayMapEmissive].empty())
        Swap(out, "#define EMISSIVE_MAP_APPLY_SCALE 0\n", "#define EMISSIVE_MAP_APPLY_SCALE 1\n");
    if (!m.map[kRayMapSdf].empty()) {
        // 顔の SDF 影: ray-mmd には無いので、SDF を足した共通部品（同じフォルダに書き出す写し）を読み込む。
        std::string file = m.map[kRayMapSdf];
        std::replace(file.begin(), file.end(), '\\', '/');
        Swap(out, "#include \"" + include + "\"\n",
             "#define SDF_MAP_FROM 1\n#define SDF_MAP_FILE \"" + file + "\"\n#define SDF_BONE \"頭\"\n\n"
             "const float sdfSoft = " + Number(m.sdfSoft) + ";\nconst float sdfFlip = " + Number(m.sdfFlip ? 1.0f : 0.0f) +
                 ";\nconst float sdfType = " + Number(static_cast<float>(m.sdfType)) + ";\n\n#include \"material_common_sdf.fxsub\"\n");
    }
    return out;
}

namespace {
// 共通部品の先頭に入れる、顔の SDF 影の計算（MME の .fx の書き方）。式は、トゥーンの方の顔の SDF 影と同じ。
const char kSdfBlock[] =
    "// ---- ここから: MMD Setup Studio Viewer が足した、顔の SDF 影（元の ray-mmd には無い）----\n"
    "// 下の元の中身は ray-mmd 1.5.2（MIT License、Copyright (C) 2016-2018 Rui）の Materials/material_common_2.0.fxsub。\n"
    "// 足したのは、この SdfShade と、陰（visibility）に掛ける行だけ。\n"
    "#ifndef SDF_MAP_FROM\n"
    "#define SDF_MAP_FROM 0\n"
    "#endif\n"
    "#if SDF_MAP_FROM\n"
    "texture SdfMap<string ResourceName = SDF_MAP_FILE; int MipLevels = 0;>;\n"
    "sampler SdfMapSamp = sampler_state {\n"
    "	texture = <SdfMap>;\n"
    "	MINFILTER = LINEAR; MAGFILTER = LINEAR; MIPFILTER = LINEAR;\n"
    "	ADDRESSU = CLAMP; ADDRESSV = CLAMP;\n"
    "};\n"
    "float3 SdfLightDirection : DIRECTION<string Object = \"Light\";>;\n"
    "float4x4 SdfHead : CONTROLOBJECT<string name = \"(self)\"; string item = SDF_BONE;>;\n"
    "\n"
    "// 画像の値の端（0 と 1）を、必ず影・必ず明るい、にする。\n"
    "float SdfValue(float s)\n"
    "{\n"
    "	return s + 0.5 * saturate(s * 40.0 - 39.0) - 0.5 * saturate(1.0 - s * 40.0);\n"
    "}\n"
    "\n"
    "// 画像の値の段（1/255 刻み）をならし、境目をぼかすほど影の形もぼかす。\n"
    "float4 SdfSmooth(float2 uv, float soft, bool alpha)\n"
    "{\n"
    "	float4 center = tex2D(SdfMapSamp, uv);\n"
    "	float reach = min(0.03 + 0.35 * soft, 0.1), range = 1.0 / (0.012 + 0.3 * soft + 40.0 * soft * soft);\n"
    "	float4 sum = center * 0.001, all = float4(0.001, 0.001, 0.001, 0.001);\n"
    "	for (int i = 0; i < 40; i++) {\n"
    "		float part = (float(i) + 0.5) / 40.0, turn = float(i) * 2.39996;\n"
    "		float2 off = float2(cos(turn), sin(turn)) * (sqrt(part) * reach);\n"
    "		float4 value = tex2Dgrad(SdfMapSamp, uv + off, float2(reach * 0.095, 0.0), float2(0.0, reach * 0.095));\n"
    "		float4 away = (value - center) * range;\n"
    "		float4 w = saturate(1.0 - away * away * 0.25);\n"
    "		w *= w * (exp(-2.0 * part) * saturate((alpha ? value.a : max(max(value.r, value.g), value.b)) * 40.0));\n"
    "		sum += value * w;\n"
    "		all += w;\n"
    "	}\n"
    "	return sum / all;\n"
    "}\n"
    "\n"
    "// 顔の影: 1 で明るい、0 で影。光が顔の正面から横へ回るほど、画像の値が小さい所から影になる。\n"
    "float SdfShade(float2 coord)\n"
    "{\n"
    "	bool found = dot(SdfHead[2].xyz, SdfHead[2].xyz) > 0.1;\n"
    "	float3 F = found ? -normalize(SdfHead[2].xyz) : float3(0.0, 0.0, -1.0);\n"
    "	float3 U = found ? normalize(SdfHead[1].xyz) : float3(0.0, 1.0, 0.0);\n"
    "	float3 R = found ? -normalize(SdfHead[0].xyz) : float3(-1.0, 0.0, 0.0);\n"
    "	float3 L = normalize(-SdfLightDirection);\n"
    "	float2 back = float2(1.0 - coord.x, coord.y);\n"
    "	float4 rawHere = tex2D(SdfMapSamp, coord), rawThere = tex2D(SdfMapSamp, back);\n"
    "	float4 here = SdfSmooth(coord, sdfSoft, false), there = SdfSmooth(back, sdfSoft, false);\n"
    "	float lightUp = dot(L, U);\n"
    "	float lightRight = dot(L, R);\n"
    "	float k = saturate(lightRight / 0.06 * 0.5 + 0.5);\n"
    "	if (sdfFlip > 0.5)\n"
    "		k = 1.0 - k;\n"
    "	float fromLeft = sdfType > 0.5 ? (here.r + here.g) * 0.5 : here.r;\n"
    "	float fromRight = sdfType > 0.5 ? (there.r + there.g) * 0.5 : there.r;\n"
    "	float seen = sdfType > 0.5 ? max(max(rawHere.r, rawHere.g), max(rawThere.r, rawThere.g)) : max(rawHere.r, rawThere.r);\n"
    "	float3 H = L - U * lightUp;\n"
    "	float size = length(H);\n"
    "	float angle = acos(clamp(dot(H, F) / max(size, 0.0001), -1.0, 1.0)) / 3.14159265 * saturate(size * 20.0);\n"
    "	float edge = lerp(SdfValue(fromLeft), SdfValue(fromRight), k) - angle;\n"
    "	float lit = smoothstep(-sdfSoft, sdfSoft, edge);\n"
    "	// 画像に何も描いていない所（顔の外）は、影にしない。\n"
    "	return lerp(1.0, lit, saturate(seen * 40.0));\n"
    "}\n"
    "#endif\n"
    "// ---- ここまで: MMD Setup Studio Viewer が足した分 ----\n"
    "\n";
} // namespace

bool PatchRayCommonForSdf(const std::string& common, std::string& out) {
    const std::string line = common.find("\r\n") != std::string::npos ? "\r\n" : "\n";
    const std::string mark = "material.visibility = GetOcclusion(";
    std::string body;
    std::size_t from = 0;
    int count = 0;
    for (std::size_t at = common.find(mark); at != std::string::npos; at = common.find(mark, from)) {
        std::size_t end = common.find('\n', at);
        end = end == std::string::npos ? common.size() : end + 1;
        body += common.substr(from, end - from);
        body += "#if SDF_MAP_FROM" + line + "\tmaterial.visibility *= SdfShade(coord0);" + line + "#endif" + line;
        from = end;
        ++count;
    }
    if (count == 0)
        return false;
    body += common.substr(from);
    // 足す分は UTF-8 で書いてあるので、MME が読む形（Shift_JIS・CRLF）に直してから、元の中身（そのまま）の前に置く。
    out = ToMmeText(kSdfBlock) + body;
    return true;
}

std::map<int, std::string> RayFxStems(const Look& look, int materialCount) {
    // 材質のあるグループと、既定（残り全部）。
    std::set<int> used{0};
    for (int i = 0; i < materialCount; ++i)
        used.insert(look.GroupOf(i));
    std::map<int, std::string> stems;
    std::set<std::string> taken;
    for (int group : used)
        if (group < static_cast<int>(look.groups.size()))
            stems[group] = FileStem(look.groups[static_cast<std::size_t>(group)].name, group, taken);
    return stems;
}

std::map<std::string, std::string> BuildRayFiles(const Look& look, const RayLook& ray, const std::vector<std::string>& materialNames,
                                                 const std::string& common) {
    // 共通部品は、.fx の隣に写したものを読む（MME は、日本語の入った、ドライブ名から始まる場所の include を読めない）。
    const std::string include = "material_common_2.0.fxsub";
    const int materialCount = static_cast<int>(materialNames.size());
    const std::map<int, std::string> stems = RayFxStems(look, materialCount);
    std::map<std::string, std::string> files;
    std::string list = "ray-mmd の材質の割り当て\n\n"
                       "MMD で ray.x を読み込み、MMEffect の「エフェクト割当」の MaterialMap タブで、モデルを開いて、\n"
                       "下の材質（サブセット）に、このフォルダの .fx を当ててください。\n"
                       "番号は、材質の並び順（0 から）です。\n";
    for (const auto& [group, stem] : stems) {
        files["ray/" + stem + ".fx"] = BuildRayMaterialFx(ray.Get(group), include);
        std::string patched;
        if (!ray.Get(group).map[kRayMapSdf].empty() && PatchRayCommonForSdf(common, patched))
            files["ray/material_common_sdf.fxsub"] = patched;
        list += "\n" + stem + ".fx\n";
        int count = 0;
        for (int i = 0; i < materialCount; ++i)
            if (look.GroupOf(i) == group) {
                list += "  " + std::to_string(i) + ": " + materialNames[static_cast<std::size_t>(i)] + "\n";
                ++count;
            }
        if (count == 0)
            list += "  （材質なし）\n";
    }
    // 影を落とさないグループ: .fx では決められないので、MME の影のタブで外してもらう。
    std::string off;
    for (int i = 0; i < materialCount; ++i)
        if (!ray.Get(look.GroupOf(i)).castShadow)
            off += "  " + std::to_string(i) + ": " + materialNames[static_cast<std::size_t>(i)] + "\n";
    if (!off.empty())
        list += "\n影を落とさない材質\n"
                "「エフェクト割当」の PSSM1・PSSM2・PSSM3・PSSM4 の 4 つのタブで、モデルを開いて、\n"
                "下の材質（サブセット）のチェックを外してください（4 つとも同じに）。\n" + off;
    files["ray/割り当て.txt"] = list;
    if (!common.empty())
        files["ray/material_common_2.0.fxsub"] = common;
    return files;
}

RayWriteResult WriteRayFiles(const Look& look, const RayLook& ray, const std::vector<std::string>& materialNames,
                             const std::string& modelPath) {
    RayWriteResult result;
    if (ray.root.empty()) {
        result.message = "ray-mmd のフォルダが決まっていません";
        return result;
    }
    const std::size_t slash = modelPath.find_last_of("/\\");
    const std::string folder = slash == std::string::npos ? std::string() : modelPath.substr(0, slash + 1);
    if (!SDL_CreateDirectory((folder + "ray").c_str())) {
        result.message = std::string("ray フォルダを作れません: ") + SDL_GetError();
        return result;
    }
    // ray-mmd の共通の部品を読む（.fx の隣へ写す）。顔の SDF 影を使うグループがあれば、SDF を足した写しも書き出す。
    bool wantsSdf = false;
    for (const RayMaterial& m : ray.groups)
        wantsSdf = wantsSdf || !m.map[kRayMapSdf].empty();
    std::string common;
    {
        std::string root = ray.root;
        std::replace(root.begin(), root.end(), '\\', '/');
        const std::string path = root + (root.back() == '/' ? "" : "/") + "Materials/material_common_2.0.fxsub";
        std::size_t size = 0;
        void* bytes = SDL_LoadFile(path.c_str(), &size);
        if (bytes != nullptr) {
            common.assign(static_cast<const char*>(bytes), size);
            SDL_free(bytes);
        }
        if (common.empty()) {
            result.message = "ray-mmd の Materials/material_common_2.0.fxsub が読めません";
            return result;
        }
        std::string patched;
        if (wantsSdf && !PatchRayCommonForSdf(common, patched)) {
            result.message = "顔の SDF 影を足せません（ray-mmd の material_common_2.0.fxsub を読めないか、版が違います）";
            return result;
        }
    }
    ReadableImages images(modelPath, folder + "ray/");
    RayLook readable = ray;
    for (RayMaterial& m : readable.groups)
        for (std::string& file : m.map)
            file = images.Use(file);
    const std::map<std::string, std::string> files = BuildRayFiles(look, readable, materialNames, common);
    int fxCount = 0;
    for (const auto& pair : files) {
        // .fx は MME が読む形（Shift_JIS・CRLF）、一覧は人が読むので UTF-8（先頭に BOM）。
        // SDF つきの共通部品（.fxsub）は、もう MME が読む形なので、そのまま書く。
        const bool fx = pair.first.size() > 3 && pair.first.compare(pair.first.size() - 3, 3, ".fx") == 0;
        const bool raw = pair.first.size() > 6 && pair.first.compare(pair.first.size() - 6, 6, ".fxsub") == 0;
        fxCount += fx ? 1 : 0;
        const std::string bytes = raw ? pair.second : fx ? ToMmeText(pair.second) : "\xEF\xBB\xBF" + pair.second;
        if (!SDL_SaveFile((folder + pair.first).c_str(), bytes.data(), bytes.size())) {
            result.message = "書き出せません（" + pair.first + "）: " + SDL_GetError();
            return result;
        }
    }
    result.ok = true;
    result.message = "ray フォルダに .fx " + std::to_string(fxCount) + " 本と、割り当て.txt を書き出しました" + images.Note() +
                     (wantsSdf ? "（顔の SDF 影の部品つき）" : "");
    return result;
}

namespace {
SDL_EnumerationResult AddSky(void* userdata, const char* dirname, const char* fname) {
    // 空の絵（skybox.dds か skybox.hdr）と、空の明かりの画像がそろっているフォルダだけ。
    const std::string folder = std::string(dirname) + fname + "/texture/";
    if ((SDL_GetPathInfo((folder + "skybox.dds").c_str(), nullptr) || SDL_GetPathInfo((folder + "skybox.hdr").c_str(), nullptr)) &&
        SDL_GetPathInfo((folder + "skydiff_hdr.dds").c_str(), nullptr) && SDL_GetPathInfo((folder + "skyspec_hdr.dds").c_str(), nullptr))
        static_cast<std::vector<std::string>*>(userdata)->push_back(fname);
    return SDL_ENUM_CONTINUE;
}
} // namespace

std::vector<std::string> ListRaySkies(const std::string& root) {
    std::vector<std::string> names;
    if (!root.empty())
        SDL_EnumerateDirectory((root + "/Skybox").c_str(), AddSky, &names);
    std::sort(names.begin(), names.end());
    return names;
}

} // namespace mdsviewer
