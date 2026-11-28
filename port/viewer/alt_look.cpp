#include "alt_look.hpp"

#include "fx_export.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <set>

namespace mdsviewer {

const char* const kAltTabs[kAltTabCount] = {"シェーディング1", "シェーディング2", "シェーディング3", "エッジ", "セルフシャドウ", "照明", "その他", "SDF"};

namespace {
const AltFieldInfo kFields[kAltFieldCount] = {
#define ALT_FIELD(name, key, label, kind, initial, low, high, tab, choices, parent, tip) \
    {key, label, kind, initial, low, high, tab, choices, kAlt##parent, tip},
#define ALT_TEXT(...)
#include "alt_fields.inc"
#undef ALT_FIELD
#undef ALT_TEXT
};
const AltTextInfo kTexts[kAltTextCount] = {
#define ALT_FIELD(...)
#define ALT_TEXT(name, key, label, tab, define, tip) {key, label, tab, define, tip},
#include "alt_fields.inc"
#undef ALT_FIELD
#undef ALT_TEXT
};

float Clamp(float value, float low, float high) { return std::min(std::max(value, low), high); }

std::string Number(float value) {
    char text[32];
    std::snprintf(text, sizeof text, "%.6g", static_cast<double>(value));
    return text;
}

std::string Slashes(std::string path) {
    std::replace(path.begin(), path.end(), '\\', '/');
    return path;
}

std::string Root(const std::string& root) {
    std::string out = Slashes(root);
    while (!out.empty() && out.back() == '/')
        out.pop_back();
    return out;
}

// 行の頭の「#define 名前」。コメントの行は入らない。
bool Defines(const std::string& text, const std::string& name, std::string* value = nullptr) {
    for (std::size_t at = 0; at < text.size();) {
        std::size_t end = text.find('\n', at);
        if (end == std::string::npos)
            end = text.size();
        std::string line = text.substr(at, end - at);
        at = end + 1;
        std::size_t p = line.find_first_not_of(" \t");
        if (p == std::string::npos || line.compare(p, 7, "#define") != 0)
            continue;
        p = line.find_first_not_of(" \t", p + 7);
        if (p == std::string::npos || line.compare(p, name.size(), name) != 0)
            continue;
        const char next = p + name.size() < line.size() ? line[p + name.size()] : ' ';
        if (next != ' ' && next != '\t' && next != '\r')
            continue;
        if (value != nullptr) {
            const std::size_t open = line.find('"', p), close = open == std::string::npos ? open : line.find('"', open + 1);
            if (close == std::string::npos)
                continue;
            *value = line.substr(open + 1, close - open - 1);
        }
        return true;
    }
    return false;
}

// 「float 名前 = 数;」（float3 なら { , , }）。読めれば true。
bool Values(const std::string& text, const std::string& name, float* out, int count) {
    for (std::size_t at = text.find(name); at != std::string::npos; at = text.find(name, at + 1)) {
        const std::size_t line = text.rfind('\n', at) == std::string::npos ? 0 : text.rfind('\n', at) + 1;
        const std::string head = text.substr(line, at - line);
        const std::size_t first = head.find_first_not_of(" \t");
        if (first == std::string::npos || head.compare(first, 5, "float") != 0)
            continue;
        std::size_t p = text.find_first_not_of(" \t", at + name.size());
        if (p == std::string::npos || text[p] != '=')
            continue;
        ++p;
        float read[3];
        bool ok = true;
        for (int i = 0; i < count && ok; ++i) {
            p = text.find_first_not_of(" \t{,", p);
            char* end = nullptr;
            read[i] = p == std::string::npos ? 0.0f : std::strtof(text.c_str() + p, &end);
            ok = p != std::string::npos && end != text.c_str() + p;
            if (ok)
                p = static_cast<std::size_t>(end - text.c_str());
        }
        if (!ok)
            continue;
        std::copy(read, read + count, out);
        return true;
    }
    return false;
}
} // namespace

const AltFieldInfo& AltFieldAt(int field) { return kFields[field]; }
const AltTextInfo& AltTextAt(int text) { return kTexts[text]; }

AltMaterial::AltMaterial() {
    for (int i = 0; i < kAltFieldCount; ++i)
        for (int c = 0; c < 3; ++c)
            value[i][c] = kFields[i].initial;
    text[kAltNote] = "created by MMD Setup Studio Viewer.";
}

AltMaterial& AltLook::For(int group) {
    group = std::max(group, 0);
    if (static_cast<int>(groups.size()) <= group)
        groups.resize(static_cast<std::size_t>(group) + 1);
    return groups[static_cast<std::size_t>(group)];
}

AltMaterial AltLook::Get(int group) const {
    return group >= 0 && group < static_cast<int>(groups.size()) ? groups[static_cast<std::size_t>(group)] : AltMaterial();
}

void AltLook::Remove(int group) {
    if (group >= 0 && group < static_cast<int>(groups.size()))
        groups.erase(groups.begin() + group);
}

AltLook ParseAltLook(const std::string& text) {
    AltLook look;
    AltMaterial* group = nullptr;
    for (std::size_t at = 0; at < text.size();) {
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
            else if (key == "auto_export")
                look.autoExport = value == "1";
            else if (key == "copy_textures")
                look.copyTextures = value == "1";
            else if (key == "morph_fix_normal")
                look.fixNormal = Clamp(number, 0.0f, 1.0f);
            else if (key == "morph_bias")
                look.biasGain = Clamp(number, 0.0f, 1.0f);
            else if (key == "drop_x")
                look.dropOffset[0] = Clamp(number, -5.0f, 5.0f);
            else if (key == "drop_y")
                look.dropOffset[1] = Clamp(number, -5.0f, 5.0f);
            else if (key == "drop_z")
                look.dropOffset[2] = Clamp(number, -5.0f, 5.0f);
            else if (key == "drop_rate")
                look.dropRate = Clamp(number, 0.0f, 5.0f);
            else if (key == "drop_light")
                look.dropLight = value == "1";
            else if (key == "drop_space")
                look.dropSpace = value == "1" ? 1 : 0;
            else if (key == "es_rx" || key == "es_ry" || key == "es_rz")
                look.esRotation[key[4] - 'x'] = Clamp(number, -360.0f, 360.0f);
            else if (key == "es_si")
                look.esSize = Clamp(number, 0.05f, 10.0f);
            else if (key == "es_bundled")
                look.esBundled = value == "1";
            else if (key == "ssao")
                look.ssao = value == "1";
            else if (key == "ssao_si")
                look.ssaoSize = Clamp(number, 0.0f, 10.0f);
            else if (key == "ssao_x" || key == "ssao_y")
                look.ssaoOffset[key[5] - 'x'] = Clamp(number, -0.99f, 10.0f);
            else if (key == "drop_materials")
                for (const char* from = value.c_str(); *from != 0;) {
                    char* stop = nullptr;
                    const long index = std::strtol(from, &stop, 10);
                    if (stop == from)
                        break;
                    if (index >= 0)
                        look.dropMaterials.insert(static_cast<int>(index));
                    from = *stop == ',' ? stop + 1 : stop;
                }
            continue;
        }
        for (int i = 0; i < kAltFieldCount; ++i)
            if (key == kFields[i].key) {
                const char* from = value.c_str();
                for (int c = 0; c < (kFields[i].kind == 'c' ? 3 : 1); ++c) {
                    char* stop = nullptr;
                    const float v = std::strtof(from, &stop);
                    if (stop == from)
                        break;
                    group->value[i][c] = Clamp(v, kFields[i].min, kFields[i].max);
                    from = *stop == ',' ? stop + 1 : stop;
                }
            }
        for (int i = 0; i < kAltTextCount; ++i)
            if (key == kTexts[i].key)
                group->text[i] = value;
    }
    return look;
}

std::string FormatAltLook(const AltLook& look) {
    std::string out = "mds_alt=1\nenabled=" + std::string(look.enabled ? "1" : "0") + "\nroot=" + look.root + "\nauto_export=" +
                      (look.autoExport ? "1" : "0") + "\ncopy_textures=" + (look.copyTextures ? "1" : "0") + "\nmorph_fix_normal=" +
                      Number(look.fixNormal) + "\nmorph_bias=" + Number(look.biasGain) + "\ndrop_x=" + Number(look.dropOffset[0]) + "\ndrop_y=" +
                      Number(look.dropOffset[1]) + "\nes_rx=" + Number(look.esRotation[0]) + "\nes_ry=" + Number(look.esRotation[1]) + "\nes_rz=" + Number(look.esRotation[2]) +
                      "\nes_si=" + Number(look.esSize) + "\nes_bundled=" + (look.esBundled ? "1" : "0") + "\nssao=" + (look.ssao ? "1" : "0") + "\nssao_si=" + Number(look.ssaoSize) + "\nssao_x=" +
                      Number(look.ssaoOffset[0]) + "\nssao_y=" + Number(look.ssaoOffset[1]) + "\ndrop_z=" + Number(look.dropOffset[2]) + "\ndrop_rate=" + Number(look.dropRate) +
                      "\ndrop_light=" + (look.dropLight ? "1" : "0") + "\ndrop_space=" + std::to_string(look.dropSpace) + "\ndrop_materials=";
    bool firstDrop = true;
    for (const int index : look.dropMaterials) {
        out += (firstDrop ? "" : ",") + std::to_string(index);
        firstDrop = false;
    }
    out += "\n";
    for (const AltMaterial& m : look.groups) {
        out += "[group]\n";
        for (int i = 0; i < kAltFieldCount; ++i) {
            out += std::string(kFields[i].key) + "=" + Number(m.value[i][0]);
            if (kFields[i].kind == 'c')
                out += "," + Number(m.value[i][1]) + "," + Number(m.value[i][2]);
            out += "\n";
        }
        for (int i = 0; i < kAltTextCount; ++i)
            out += std::string(kTexts[i].key) + "=" + m.text[i] + "\n";
    }
    return out;
}

std::string AltPathFor(const std::string& modelPath) {
    const std::size_t slash = modelPath.find_last_of("/\\"), dot = modelPath.find_last_of('.');
    return (dot != std::string::npos && (slash == std::string::npos || dot > slash) ? modelPath.substr(0, dot) : modelPath) + ".alt.txt";
}

std::string AltDefaultHint(const std::string& root) {
    const std::string folder = Root(root);
    return folder.empty() ? std::string() : folder + "/shading_hint.png";
}

std::string AltSdfBone(const AltMaterial& m) { return m.text[kAltSdfBone].empty() ? std::string(kSdfBone) : m.text[kAltSdfBone]; }

namespace {
// AlternativeFull.fxsub の先頭に足す、顔の SDF 影の計算（MME の .fx の書き方）。式は、調整した見た目の方の顔の SDF 影と同じ。
const char kSdfBlock[] = R"FX(// ---- ここから: MMD Setup Studio Viewer が足した、顔の SDF 影（元の AlternativeFull には無い）----
#ifdef SDF_MAP_FILE
texture SdfMap < string ResourceName = SDF_MAP_FILE; int MipLevels = 0; >;
sampler SdfMapSamp = sampler_state {
	texture = <SdfMap>;
	MINFILTER = LINEAR; MAGFILTER = LINEAR; MIPFILTER = LINEAR;
	ADDRESSU = WRAP; ADDRESSV = WRAP;
};
// いつも MMD の照明の向きを使う（拡張ExcellentShadow では、LightDirection が別の光になるため）。
float3 SdfLightDirection : DIRECTION < string Object = "Light"; >;
float4x4 SdfHead : CONTROLOBJECT < string name = "(self)"; string item = SDF_BONE; >;

// 画像の値を、影に入る角度（0 正面の光でも影、1 真後ろの光でも影にならない）に直す。
float SdfAngleOf(float v)
{
	float s = v;
	if (SdfKind > 1.5)
		s = acos(clamp(2.0 * v - 1.0, -1.0, 1.0)) / 3.14159265;
	else if (SdfKind > 0.5)
		s = acos(clamp(1.0 - 2.0 * v, -1.0, 1.0)) / 3.14159265;
	return s + 0.5 * saturate(s * 40.0 - 39.0) - 0.5 * saturate(1.0 - s * 40.0);
}

// 光の向きが、正面から何度ずれているか（0 正面、1 真後ろ）。
float SdfTurn(float3 F, float3 H)
{
	float size = length(H);
	return acos(clamp(dot(H, F) / max(size, 0.0001), -1.0, 1.0)) / 3.14159265 * saturate(size * 20.0);
}

// 画像の値の段（1/255 刻み）をならし、境目をぼかすほど影の形もぼかす。
float4 SdfSmooth(float2 uv, float soft, bool alpha)
{
	float4 center = tex2D(SdfMapSamp, uv);
	float reach = min(0.03 + 0.35 * soft, 0.1), range = 1.0 / (0.012 + 0.3 * soft + 40.0 * soft * soft);
	float4 sum = center * 0.001, all = float4(0.001, 0.001, 0.001, 0.001);
	for (int i = 0; i < 40; i++) {
		float part = (float(i) + 0.5) / 40.0, turn = float(i) * 2.39996;
		float2 off = float2(cos(turn), sin(turn)) * (sqrt(part) * reach);
		float4 value = tex2Dgrad(SdfMapSamp, uv + off, float2(reach * 0.095, 0.0), float2(0.0, reach * 0.095));
		float4 away = (value - center) * range;
		float4 w = saturate(1.0 - away * away * 0.25);
		w *= w * (exp(-2.0 * part) * saturate((alpha ? value.a : max(max(value.r, value.g), value.b)) * 40.0));
		sum += value * w;
		all += w;
	}
	return sum / all;
}

// x: 明るいか（1 明るい、0 影）、y: SDF を使う割合。
float2 SdfShade(float2 uv, float3 P, float3 L)
{
	bool found = dot(SdfHead[2].xyz, SdfHead[2].xyz) > 0.1;
	float3 F = found ? -normalize(SdfHead[2].xyz) : float3(0.0, 0.0, -1.0);
	float3 U = found ? normalize(SdfHead[1].xyz) : float3(0.0, 1.0, 0.0);
	float3 R = found ? -normalize(SdfHead[0].xyz) : float3(-1.0, 0.0, 0.0);
	L = normalize(L);
	float2 back = float2(1.0 - uv.x, uv.y);
	float4 rawHere = tex2D(SdfMapSamp, uv), rawThere = tex2D(SdfMapSamp, back);
	bool alpha = SdfMode > 3.5 && SdfMode < 4.5;
	float4 here = SdfSmooth(uv, SdfSoft, alpha), there = SdfSmooth(back, SdfSoft, alpha);
	float lightUp = dot(L, U), lightRight = dot(L, R);
	float k = saturate(lightRight / SdfSide * 0.5 + 0.5);
	if (SdfFlip > 0.5)
		k = 1.0 - k;
	float fromLeft = here.r, fromRight = here.g, seen = max(rawHere.r, rawHere.g);
	if (SdfMode > 4.5) {
		fromLeft = (here.r + here.g) * 0.5;
		fromRight = (there.r + there.g) * 0.5;
		seen = max(max(rawHere.r, rawHere.g), max(rawThere.r, rawThere.g));
	} else if (SdfMode > 3.5) {
		fromLeft = here.a;
		fromRight = there.a;
		seen = max(rawHere.a, rawThere.a);
	} else if (SdfMode > 2.5) {
		float side = saturate(dot(P - SdfHead[3].xyz, R) * 20.0 + 0.5);
		fromLeft = lerp(here.r, here.g, side);
		fromRight = lerp(here.g, here.r, side);
	} else if (SdfMode > 0.5 && SdfMode < 1.5) {
		fromRight = there.r;
		seen = max(rawHere.r, rawThere.r);
	}
	float edge = lerp(SdfAngleOf(fromLeft), SdfAngleOf(fromRight), k) - SdfTurn(F, L - U * lightUp) - SdfOffset;
	float four = SdfMode > 1.5 && SdfMode < 2.5 ? 1.0 : 0.0;
	float kv = lerp(1.0, saturate(lightUp / SdfSide * 0.5 + 0.5), four);
	float tall = lerp(SdfAngleOf(here.a), SdfAngleOf(here.b), kv) - SdfTurn(F, L - R * lightRight) - SdfOffset;
	float keep = lerp(saturate(lightUp), 1.0, four) * saturate(1.0 - abs(lightRight));
	edge = lerp(edge, min(edge, tall), keep * SdfVert);
	float use = SdfStrength * lerp(1.0, saturate(seen * 40.0), SdfBlank);
	return float2(smoothstep(-SdfSoft, SdfSoft, edge), use);
}
#endif
// ---- ここまで: MMD Setup Studio Viewer が足した分 ----

)FX";
} // namespace

bool PatchAltForSdf(const std::string& fxsub, std::string& out) {
    const std::string line = fxsub.find("\r\n") != std::string::npos ? "\r\n" : "\n";
    // 1. 明るさ d を決めた所（影なし・影ありの 2 か所）で、SDF の明るさに替える。
    const std::string mark = "float d = saturate(dot(N,-LightDirection));" + line + "#endif" + line;
    std::string body;
    std::size_t from = 0;
    int count = 0;
    for (std::size_t at = fxsub.find(mark); at != std::string::npos; at = fxsub.find(mark, from)) {
        const std::size_t end = at + mark.size();
        body += fxsub.substr(from, end - from);
        body += "#ifdef SDF_MAP_FILE" + line + "\tfloat2 sdfLight = SdfShade(IN.Tex, CameraPosition - IN.Eye, -SdfLightDirection);" + line +
                "\td = lerp(d, sdfLight.x, sdfLight.y);" + line + "#endif" + line;
        from = end;
        ++count;
    }
    body += fxsub.substr(from);
    // 2. セルフシャドウを使う所の前で、SDF の所の影を外す（2D ドロップシャドウは残す）。
    const std::string use = "#ifndef SELFSHADOW_AFTER_SHADING" + line + "\td *= ds;";
    const std::size_t at = body.find(use);
    if (count != 2 || at == std::string::npos)
        return false;
    body.insert(at, "#if defined(SDF_MAP_FILE) && defined(USE_SDF_ONLY)" + line + "\tfloat sdfDrop = 1;" + line + "\t#ifdef USE_2D_DROPSHADOW" + line +
                        "\tsdfDrop = 1 - tex2D(DropHairSamp, TransScreenTex).r * SelfShadowPower;" + line + "\t#endif" + line +
                        "\tds = lerp(ds, sdfDrop, sdfLight.y);" + line + "#endif" + line);
    out = ToMmeText(kSdfBlock) + body;
    return true;
}

std::string BuildAltFx(const AltMaterial& m, const std::string& include) {
    std::string note = m.text[kAltNote];
    for (std::size_t at = note.find("*/"); at != std::string::npos; at = note.find("*/"))
        note.replace(at, 2, "* ");
    std::string out = "/* ------------------------------------------------------------\n * AlternativeFull\n"
                      " * ------------------------------------------------------------ */\n/* " + note + " */\n";
    const auto define = [&](const char* name) { out += std::string("#define ") + name + "\n"; };
    const auto number = [&](const char* name, float value) { out += std::string("float ") + name + " = " + Number(value) + ";\n"; };
    const auto image = [&](int text) {
        out += std::string("#define ") + kTexts[text].define + " \"" + FxResource(m.text[text]) + "\"\n";
        return true;
    };
    const auto value = [&](int field) { return m.value[field][0]; };
    image(kAltHint);
    if (m.text[kAltShadowTexture].empty())
        define("USE_MATERIAL_TEXTURE");
    else
        image(kAltShadowTexture);
    if (!m.text[kAltHighlightTexture].empty()) {
        define("USE_HIGHLIGHT_TEXTURE");
        image(kAltHighlightTexture);
    }
    if (!m.text[kAltBiasTexture].empty())
        image(kAltBiasTexture);
    if (!m.text[kAltNormal].empty()) {
        define("USE_NORMALMAP");
        image(kAltNormal);
        number("NormalMapResolution", value(kAltNormalScale));
        if (m.On(kAltParallax)) {
            define("USE_PARALLAXMAP");
            number("ParallaxHeightRate", value(kAltParallaxRate) * 0.001f);
        }
    }
    switch (static_cast<int>(value(kAltShadowKind) + 0.5f)) {
    case 1:
        define("USE_ABSOLUTE_SHADOW_SYSTEM");
        break;
    case 2:
        define("USE_EXCELLENT_SHADOW_SYSTEM");
        break;
    case 3:
        define("USE_EXCELLENT_SHADOW_SYSTEM");
        define("USE_EXTRA_EXCELLENT_SHADOW_SYSTEM");
        break;
    case 4:
        define("USE_EXTEND_SHADOW_SYSTEM");
        break;
    default:
        break;
    }
    if (m.On(kAltDrop2D))
        define("USE_2D_DROPSHADOW");
    define("USE_SELFSHADOW_MODE");
    define("USE_NONE_SELFSHADOW_MODE");
    if (m.On(kAltHighlight)) {
        define("USE_HIGHLIGHT_CHEET");
        number("HighlightPower", value(kAltHighlightPower));
        define(value(kAltHighlightType) > 0.5f ? "USE_HIGHLIGHT_COLOR_TYPE2" : "USE_HIGHLIGHT_COLOR_TYPE1");
    }
    if (m.On(kAltSoft)) {
        define("USE_SOFT_SHADOW");
        number("SoftShadowParam", value(kAltSoftPower));
    }
    number("SelfShadowPower", value(kAltShadowPower));
    if (m.On(kAltAlphaClip))
        define("USE_TEXTURE_ALPHA_CLIP_SHADOW");
    if (m.On(kAltAfterShading))
        define("SELFSHADOW_AFTER_SHADING");
    if (m.On(kAltAntiLuminous))
        define("HIGHLIGHT_ANTI_AUTOLUMINOUS");
    if (m.On(kAltSpecular)) {
        define("USE_MATERIAL_SPECULAR");
        if (value(kAltSpecularBoost) != 1.0f) {
            define("USE_SPECULAR_CHEET");
            number("SpecularBoost", value(kAltSpecularBoost));
        }
    }
    if (value(kAltSpecularKind) > 0.5f)
        define("USE_EXSPECULAR");
    if (m.On(kAltSphere)) {
        define("USE_MATERIAL_SPHERE");
        if (value(kAltSphereBoost) != 1.0f) {
            define("USE_SPHERE_CHEET");
            number("SphereBoost", value(kAltSphereBoost));
        }
    }
    if (m.On(kAltSelfMul)) {
        define("USE_SHADOWCOLOR_SELFPOWER_MODE");
        number("SelfPowerShadowStrength", value(kAltSelfMulPower));
        if (m.On(kAltSelfMulIgnore))
            define("SELFPOWER_MODE_IGNORE_SHADOWLEVEL");
    }
    const float* c = m.value[kAltShadowColor];
    out += "float3 DefaultModeShadowColor = {" + Number(c[0]) + "," + Number(c[1]) + "," + Number(c[2]) + "};\n";
    if (value(kAltLightKind) > 0.5f) {
        define("USE_LAMBERT");
        number("LambertFactor", value(kAltLambert));
    }
    if (m.On(kAltExtend))
        define("USE_EXTRA_LIGHT_DIRECTION");
    if (m.On(kAltFill1)) {
        define("USE_FILL_LIGHT_TYPE1");
        number("FillLight1Power", value(kAltFill1Power));
    }
    if (m.On(kAltFill2)) {
        define("USE_FILL_LIGHT_TYPE2");
        number("FillLight2Power", value(kAltFill2Power));
    }
    if (m.On(kAltRim)) {
        define("USE_RIM_LIGHT");
        number("RimLightPower", value(kAltRimPower));
        number("RimLightThreshold", value(kAltRimSharp));
    }
    if (m.On(kAltFixNormal))
        define("USE_LIGHT_FIXED_NORMAL");
    if (m.On(kAltEdge)) {
        define("USE_EDGE_TWEAK");
        number("EdgeTickness", value(kAltEdgeWidth) * 0.001f);
        number("EdgeScale", value(kAltEdgeScale));
        number("EdgePower", value(kAltEdgePower));
        number("EdgeDarkness", value(kAltEdgeDark));
        if (!m.text[kAltEdgeTexture].empty())
            image(kAltEdgeTexture);
        if (!m.text[kAltEdgeScaleTexture].empty())
            image(kAltEdgeScaleTexture);
    }
    if (!m.text[kAltSdf].empty()) {
        // 顔の SDF 影（AlternativeFull には無い。AlternativeFull_sdf.fxsub が読む）。
        image(kAltSdf);
        out += "#define SDF_BONE \"" + FxResource(AltSdfBone(m)) + "\"\n";
        if (m.On(kAltSdfOnly))
            define("USE_SDF_ONLY");
        number("SdfStrength", value(kAltSdfStrength));
        number("SdfSoft", std::max(value(kAltSdfSoft), 0.0005f));
        number("SdfMode", value(kAltSdfMode));
        number("SdfKind", value(kAltSdfValue));
        number("SdfFlip", value(kAltSdfFlip));
        number("SdfBlank", value(kAltSdfBlank));
        number("SdfOffset", value(kAltSdfOffset));
        number("SdfSide", value(kAltSdfSide));
        number("SdfVert", value(kAltSdfVert));
    }
    if (m.On(kAltAniso)) {
        define("USE_MIPMAP");
        out += "#define FX_MAX_ANISOTROPY " + std::to_string(2 << static_cast<int>(value(kAltAnisoSamples) + 0.5f)) + "\n";
    }
    if (m.On(kAltAdaptive))
        define("USE_ADAPTIVE_TEXTURE_FILTERING");
    out += "#define MAX_ANISOTROPY 16\n\n#include \"" + Slashes(include) + "\"\n";
    return out;
}

bool ReadAltFx(const std::string& source, AltMaterial& out) {
    if (source.find("AlternativeFull.fxsub") == std::string::npos && !Defines(source, "TEXTURE_THRESHOLD"))
        return false;
    std::string text = source;
    text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
    AltMaterial m;
    const auto on = [&](int field, const char* name) {
        m.value[field][0] = Defines(text, name) ? 1.0f : 0.0f;
        return m.On(field);
    };
    const auto number = [&](int field, const char* name, float scale = 1.0f) {
        float v = 0.0f;
        if (Values(text, name, &v, 1))
            m.value[field][0] = v * scale;
    };
    for (int i = 0; i < kAltTextCount; ++i)
        if (kTexts[i].define[0] != 0)
            Defines(text, kTexts[i].define, &m.text[i]);
    if (!Defines(text, "USE_NORMALMAP"))
        m.text[kAltNormal].clear();
    if (!Defines(text, "USE_HIGHLIGHT_TEXTURE"))
        m.text[kAltHighlightTexture].clear();
    if (Defines(text, "USE_MATERIAL_TEXTURE"))
        m.text[kAltShadowTexture].clear();
    number(kAltNormalScale, "NormalMapResolution");
    on(kAltParallax, "USE_PARALLAXMAP");
    number(kAltParallaxRate, "ParallaxHeightRate", 1000.0f);
    m.value[kAltShadowKind][0] = Defines(text, "USE_EXTRA_EXCELLENT_SHADOW_SYSTEM")                                            ? 3.0f
                                 : Defines(text, "USE_EXCELLENT_SHADOW_SYSTEM")                                                ? 2.0f
                                 : Defines(text, "USE_ABSOLUTE_SHADOW_SYSTEM")                                                 ? 1.0f
                                 : Defines(text, "USE_EXTEND_SHADOW_SYSTEM") || Defines(text, "USE_EXTEND_SYADOW_SYSTEM") ? 4.0f
                                                                                                                               : 0.0f;
    on(kAltDrop2D, "USE_2D_DROPSHADOW");
    on(kAltHighlight, "USE_HIGHLIGHT_CHEET");
    number(kAltHighlightPower, "HighlightPower");
    on(kAltHighlightType, "USE_HIGHLIGHT_COLOR_TYPE2");
    on(kAltSoft, "USE_SOFT_SHADOW");
    number(kAltSoftPower, "SoftShadowParam");
    number(kAltShadowPower, "SelfShadowPower");
    on(kAltAlphaClip, "USE_TEXTURE_ALPHA_CLIP_SHADOW");
    on(kAltAfterShading, "SELFSHADOW_AFTER_SHADING");
    on(kAltAntiLuminous, "HIGHLIGHT_ANTI_AUTOLUMINOUS");
    on(kAltSpecular, "USE_MATERIAL_SPECULAR");
    if (Defines(text, "USE_SPECULAR_CHEET"))
        number(kAltSpecularBoost, "SpecularBoost");
    on(kAltSpecularKind, "USE_EXSPECULAR");
    on(kAltSphere, "USE_MATERIAL_SPHERE");
    if (Defines(text, "USE_SPHERE_CHEET"))
        number(kAltSphereBoost, "SphereBoost");
    on(kAltSelfMul, "USE_SHADOWCOLOR_SELFPOWER_MODE");
    number(kAltSelfMulPower, "SelfPowerShadowStrength");
    on(kAltSelfMulIgnore, "SELFPOWER_MODE_IGNORE_SHADOWLEVEL");
    Values(text, "DefaultModeShadowColor", m.value[kAltShadowColor], 3);
    on(kAltLightKind, "USE_LAMBERT");
    number(kAltLambert, "LambertFactor");
    on(kAltExtend, "USE_EXTRA_LIGHT_DIRECTION");
    on(kAltFill1, "USE_FILL_LIGHT_TYPE1");
    number(kAltFill1Power, "FillLight1Power");
    on(kAltFill2, "USE_FILL_LIGHT_TYPE2");
    number(kAltFill2Power, "FillLight2Power");
    on(kAltRim, "USE_RIM_LIGHT");
    number(kAltRimPower, "RimLightPower");
    number(kAltRimSharp, "RimLightThreshold");
    on(kAltFixNormal, "USE_LIGHT_FIXED_NORMAL");
    on(kAltEdge, "USE_EDGE_TWEAK");
    number(kAltEdgeWidth, "EdgeTickness", 1000.0f);
    number(kAltEdgeScale, "EdgeScale");
    number(kAltEdgePower, "EdgePower");
    number(kAltEdgeDark, "EdgeDarkness");
    if (Defines(text, "SDF_MAP_FILE")) {
        Defines(text, "SDF_BONE", &m.text[kAltSdfBone]);
        if (m.text[kAltSdfBone] == kSdfBone)
            m.text[kAltSdfBone].clear();
        on(kAltSdfOnly, "USE_SDF_ONLY");
        number(kAltSdfStrength, "SdfStrength");
        number(kAltSdfSoft, "SdfSoft");
        number(kAltSdfMode, "SdfMode");
        number(kAltSdfValue, "SdfKind");
        number(kAltSdfFlip, "SdfFlip");
        number(kAltSdfBlank, "SdfBlank");
        number(kAltSdfOffset, "SdfOffset");
        number(kAltSdfSide, "SdfSide");
        number(kAltSdfVert, "SdfVert");
    }
    on(kAltAniso, "USE_MIPMAP");
    const std::size_t aniso = text.find("#define FX_MAX_ANISOTROPY");
    if (aniso != std::string::npos) {
        const int samples = std::atoi(text.c_str() + aniso + 25);
        m.value[kAltAnisoSamples][0] = samples >= 16 ? 3.0f : samples >= 8 ? 2.0f : samples >= 4 ? 1.0f : 0.0f;
    }
    on(kAltAdaptive, "USE_ADAPTIVE_TEXTURE_FILTERING");
    // 説明は、2 つ目の /* */。
    const std::size_t first = text.find("*/"), open = first == std::string::npos ? first : text.find("/* ", first),
                      close = open == std::string::npos ? open : text.find(" */", open);
    if (close != std::string::npos && text.find('\n', open) > close)
        m.text[kAltNote] = text.substr(open + 3, close - open - 3);
    out = m;
    return true;
}

void AltSecondLight(const float rotation[3], float out[3]) {
    const float k = 3.14159265f / 180.0f;
    const float sx = std::sin(rotation[0] * k), cx = std::cos(rotation[0] * k), sy = std::sin(rotation[1] * k), cy = std::cos(rotation[1] * k),
                sz = std::sin(rotation[2] * k), cz = std::cos(rotation[2] * k);
    // 上向き (0,1,0) を、Z、X、Y の順に回す（行ベクトル）。
    const float x = -sz, y = cz * cx, z = cz * sx;
    out[0] = x * cy + z * sy;
    out[1] = y;
    out[2] = -x * sy + z * cy;
}

bool AltLook::DropsShadow(int material, int group) const {
    return dropMaterials.count(material) != 0 || (group < static_cast<int>(groups.size()) && groups[static_cast<std::size_t>(group)].On(kAltCastDrop));
}

// 2D ドロップシャドウの、影の形を描くエフェクト（AlternativeFull は、DropShadowRT という名前の画像を読む）。
// MMEffect の割り当てをしなくて済むように、どの材質が影を落とすかを書いておく。
static void AddDropFiles(std::map<std::string, std::string>& files, const AltLook& alt, const std::string& casters, const std::string& modelFile) {
    files["alt/DropHair.x"] = "xof 0303txt 0032\n"
                              "Mesh mesh_0 {\n 3;\n 0;0;-5000;,\n 0;0;-5000;,\n 0;0;-5000;;\n 1;\n 3;0,1,2;;\n"
                              " MeshMaterialList {\n  1;\n  1;\n  0;;\n  Material {\n   1;1;1;1;;\n   5;\n   0;0;0;;\n   0;0;0;;\n  }\n }\n}\n";
    files["alt/DropHair.fx"] = "// 2D ドロップシャドウ（MMD Setup Studio Viewer が書き出した物）。DropHair.x を MMD に読み込むと働く。\n"
                               "// 別のモデルを書き出した DropHair.x と、AlternativeFull に付いている DropHair.x とは、一緒に読み込まない。\n"
                               "float Script : STANDARDSGLOBAL < string ScriptOutput = \"color\"; string ScriptClass = \"scene\"; string ScriptOrder = \"postprocess\"; > = 0.8;\n"
                               "shared texture DropShadowRT : OFFSCREENRENDERTARGET <\n"
                               "    string Description = \"2D drop shadow\";\n"
                               "    float4 ClearColor = { 0, 0, 0, 0 };\n"
                               "    float ClearDepth = 1.0;\n"
                               "    string Format = \"A8R8G8B8\";\n"
                               "    bool AntiAlias = true;\n"
                               "    string DefaultEffect = \"self = hide; " + modelFile + " = DropMask.fx; * = DropBlack.fx;\";\n"
                               ">;\n"
                               "technique Nothing { }\n";
    const std::string common =
        "float3 OwnerPos : CONTROLOBJECT < string name = \"(OffscreenOwner)\"; >; // DropHair.x を動かした分も足す\n"
        "static const float3 BaseOffset = float3(" + Number(alt.dropOffset[0]) + ", " + Number(alt.dropOffset[1]) + ", " + Number(alt.dropOffset[2]) + ");\n"
        "float4x4 ViewMatrix : VIEW;\n"
        "float4x4 WorldMatrix : WORLD;\n"
        "float4x4 ViewProjMatrix : VIEWPROJECTION;\n"
        "float4 MaterialDiffuse : DIFFUSE < string Object = \"Geometry\"; >;\n"
        "bool use_texture;\n"
        "texture ObjectTexture : MATERIALTEXTURE;\n"
        "sampler ObjTexSampler = sampler_state { texture = <ObjectTexture>; MINFILTER = LINEAR; MAGFILTER = LINEAR; };\n"
        "sampler MMDSamp0 : register(s0);\n"
        "sampler MMDSamp1 : register(s1);\n"
        "sampler MMDSamp2 : register(s2);\n" +
        (alt.dropSpace == 1 ? std::string("// ずらす向きは、カメラから見た横・縦・奥。\n"
                                          "float4 Moved(float4 pos, float3 off) {\n"
                                          "    float4 world = mul(pos, WorldMatrix);\n"
                                          "    world.xyz += off.x * ViewMatrix._11_21_31 + off.y * ViewMatrix._12_22_32 + off.z * ViewMatrix._13_23_33;\n"
                                          "    return mul(world, ViewProjMatrix);\n"
                                          "}\n")
                            : std::string("float4 Moved(float4 pos, float3 off) {\n"
                                          "    float4 world = mul(pos, WorldMatrix);\n"
                                          "    world.xyz += off;\n"
                                          "    return mul(world, ViewProjMatrix);\n"
                                          "}\n")) +
        "struct Seen { float4 Pos : POSITION; float2 Tex : TEXCOORD0; };\n"
        "Seen Black_VS(float4 Pos : POSITION, float2 Tex : TEXCOORD0, uniform bool moved) {\n"
        "    Seen Out;\n"
        "    Out.Pos = Moved(Pos, moved ? OwnerPos + BaseOffset : float3(0, 0, 0));\n"
        "    Out.Tex = Tex;\n"
        "    return Out;\n"
        "}\n"
        "float4 Black_PS(Seen IN) : COLOR0 { return float4(0, 0, 0, 1); }\n";
    // ほかの物は、元の場所と、ずらした場所の 2 回、黒で描く（手前の物が、影を落とす物を隠すとき用）。
    const auto black = [](const char* name, const char* pass) {
        return std::string("technique ") + name + " < string MMDPass = \"" + pass + "\"; > {\n"
               "    pass A { VertexShader = compile vs_2_0 Black_VS(false); PixelShader = compile ps_2_0 Black_PS(); }\n"
               "    pass B { VertexShader = compile vs_2_0 Black_VS(true); PixelShader = compile ps_2_0 Black_PS(); }\n}\n";
    };
    const std::string none = "technique EdgeTec < string MMDPass = \"edge\"; > { }\ntechnique ShadowTec < string MMDPass = \"shadow\"; > { }\n"
                             "technique ZplotTec < string MMDPass = \"zplot\"; > { }\n";
    files["alt/DropBlack.fx"] = "// 2D ドロップシャドウ: 影を落とさない物\n" + common + black("Black", "object") + black("BlackSS", "object_ss") + none;
    std::string mask = "// 2D ドロップシャドウ: 影を落とす材質は白、ほかは黒\n" + common +
                       "float OwnerTr : CONTROLOBJECT < string name = \"(OffscreenOwner)\"; string item = \"Tr\"; >;\n"
                       "float3 BoneOffset : CONTROLOBJECT < string name = \"(self)\"; string item = \"DSOffset\"; >; // ボーン DSOffset（あれば）\n"
                       "float3 LightDirection : DIRECTION < string Object = \"Light\"; >;\n"
                       "static const float LightShift = " + Number(alt.dropLight ? alt.dropRate * 0.5f : 0.0f) + ";\n"
                       "Seen Mask_VS(float4 Pos : POSITION, float2 Tex : TEXCOORD0) {\n"
                       "    Seen Out;\n"
                       "    float3 off = OwnerPos + BaseOffset + BoneOffset;\n"
                       "    off.xy += mul(LightDirection, (float3x3)ViewMatrix).xy * (LightShift * OwnerTr);\n"
                       "    Out.Pos = Moved(Pos, off);\n"
                       "    Out.Tex = Tex;\n"
                       "    return Out;\n"
                       "}\n"
                       "float4 Mask_PS(Seen IN) : COLOR0 {\n"
                       "    float alpha = MaterialDiffuse.a;\n"
                       "    if (use_texture)\n"
                       "        alpha *= tex2D(ObjTexSampler, IN.Tex).a;\n"
                       "    return float4(1, 1, 1, alpha);\n"
                       "}\n";
    for (const char* pass : {"object", "object_ss"})
        mask += std::string("technique Mask") + (pass[6] == 0 ? "" : "SS") + " < string MMDPass = \"" + pass + "\"; string Subset = \"" + casters + "\"; > {\n"
                "    pass A { VertexShader = compile vs_2_0 Mask_VS(); PixelShader = compile ps_2_0 Mask_PS(); }\n}\n";
    files["alt/DropMask.fx"] = mask + black("Black", "object") + black("BlackSS", "object_ss") + none;
}

std::map<std::string, std::string> BuildAltFiles(const Look& look, const AltLook& alt, int materialCount, const std::string& stem,
                                                 const std::string& modelFile) {
    std::set<int> used{0};
    for (int i = 0; i < materialCount; ++i)
        used.insert(look.GroupOf(i));
    std::map<std::string, std::string> files;
    std::set<std::string> taken;
    std::map<int, std::string> stems;
    bool drop = false;
    for (int group : used) {
        if (group >= static_cast<int>(look.groups.size()))
            continue;
        AltMaterial m = alt.Get(group);
        if (m.text[kAltHint].empty())
            m.text[kAltHint] = AltDefaultHint(alt.root);
        stems[group] = FxFileStem(look.groups[static_cast<std::size_t>(group)].name, group, taken);
        files["alt/" + stems[group] + ".fx"] = BuildAltFx(m, m.text[kAltSdf].empty() ? "AlternativeFull.fxsub" : "AlternativeFull_sdf.fxsub");
        drop = drop || m.On(kAltDrop2D);
    }
    std::string emd = "[Info]\nVersion = 3\n\n[Effect]\nObj = alt\\" + stems[0] + ".fx\nObj.show = true\n";
    for (const auto& pair : look.materials)
        if (pair.second != 0 && pair.first < materialCount && stems.count(pair.second) != 0)
            emd += "Obj[" + std::to_string(pair.first) + "] = alt\\" + stems[pair.second] + ".fx\n";
    files[stem + ".emd"] = emd;
    std::string casters;
    for (int i = 0; i < materialCount; ++i)
        if (alt.DropsShadow(i, look.GroupOf(i)))
            casters += (casters.empty() ? "" : ",") + std::to_string(i);
    if (drop && !casters.empty())
        AddDropFiles(files, alt, casters, modelFile.empty() ? stem + ".pmx" : modelFile);
    return files;
}

AltWriteResult WriteAltFiles(const Look& look, const AltLook& source, const std::vector<std::string>& materialNames, const std::string& modelPath) {
    AltWriteResult result;
    if (source.root.empty()) {
        result.message = "AlternativeFull のフォルダが決まっていません";
        return result;
    }
    const std::size_t slash = modelPath.find_last_of("/\\");
    const std::string folder = slash == std::string::npos ? std::string() : modelPath.substr(0, slash + 1);
    std::string stem = slash == std::string::npos ? modelPath : modelPath.substr(slash + 1);
    const std::size_t dot = stem.find_last_of('.');
    if (dot != std::string::npos)
        stem.erase(dot);
    if (!SDL_CreateDirectory((folder + "alt").c_str())) {
        result.message = std::string("alt フォルダを作れません: ") + SDL_GetError();
        return result;
    }
    // 本体（AlternativeFull.fxsub）は、ユーザーの手元のものを .fx の隣へ写す（include は、隣の場所でないと読めないため）。
    for (const char* name : {"AlternativeFull.fxsub", "AbsoluteShadowShaderSystem.fx", "AbsoluteShadowCommonSystem.fx"}) {
        const std::string from = Root(source.root) + "/" + name, to = folder + "alt/" + name;
        if (from == Slashes(to) || !SDL_GetPathInfo(from.c_str(), nullptr)) {
            if (from == Slashes(to) || name != std::string("AlternativeFull.fxsub"))
                continue;
            result.message = "AlternativeFull.fxsub が見つかりません（" + from + "）";
            return result;
        }
        SDL_PathInfo a{}, b{};
        if (SDL_GetPathInfo(from.c_str(), &a) && SDL_GetPathInfo(to.c_str(), &b) && a.size == b.size)
            continue; // もう写してある
        if (!SDL_CopyFile(from.c_str(), to.c_str())) {
            result.message = std::string(name) + " を写せません: " + SDL_GetError();
            return result;
        }
    }
    for (const AltMaterial& m : source.groups)
        if (!m.text[kAltSdf].empty()) {
            // 顔の SDF 影を使うグループがある: 本体に SDF を足した写しも書く。
            std::size_t size = 0;
            void* data = SDL_LoadFile((Root(source.root) + "/AlternativeFull.fxsub").c_str(), &size);
            const std::string fxsub = data != nullptr ? std::string(static_cast<const char*>(data), size) : std::string();
            SDL_free(data);
            std::string patched;
            if (!PatchAltForSdf(fxsub, patched) || !SDL_SaveFile((folder + "alt/AlternativeFull_sdf.fxsub").c_str(), patched.data(), patched.size())) {
                result.message = "顔の SDF 影を足せません（AlternativeFull.fxsub の版が違うか、書き込めません）";
                return result;
            }
            break;
        }
    AltLook alt = source;
    if (alt.copyTextures) {
        // 画像を .fx と同じ場所へ写し、名前だけで書く。
        for (AltMaterial& m : alt.groups) {
            if (m.text[kAltHint].empty())
                m.text[kAltHint] = AltDefaultHint(alt.root);
            for (int i = 0; i < kAltTextCount; ++i) {
                if (kTexts[i].define[0] == 0 || m.text[i].empty())
                    continue;
                const std::string from = LookImagePath(modelPath, m.text[i]);
                const std::size_t cut = from.find_last_of("/\\");
                std::string name = cut == std::string::npos ? from : from.substr(cut + 1);
                if (!MmeCanOpen(name))
                    continue; // 下で、開ける名前にして写す
                const std::string to = folder + "alt/" + name;
                if (Slashes(from) != Slashes(to) && !SDL_CopyFile(from.c_str(), to.c_str())) {
                    result.message = "画像を写せません（" + name + "）: " + SDL_GetError();
                    return result;
                }
                m.text[i] = name;
            }
        }
    }
    ReadableImages images(modelPath, folder + "alt/");
    for (AltMaterial& m : alt.groups)
        for (int i = 0; i < kAltTextCount; ++i)
            if (kTexts[i].define[0] != 0)
                m.text[i] = images.Use(m.text[i]);
    const std::map<std::string, std::string> files = BuildAltFiles(look, alt, static_cast<int>(materialNames.size()), stem,
                                                               slash == std::string::npos ? modelPath : modelPath.substr(slash + 1));
    bool extended = false;
    for (const auto& pair : files)
        extended = extended || pair.second.find("#define USE_EXTRA_EXCELLENT_SHADOW_SYSTEM") != std::string::npos;
    int count = 0;
    for (const auto& pair : files) {
        const bool emd = pair.first.find('/') == std::string::npos;
        const std::string path = folder + pair.first;
        // ほかで作った .emd は、初めの 1 回だけ控える。
        if (emd && SDL_GetPathInfo(path.c_str(), nullptr) && !SDL_GetPathInfo((path + ".bak").c_str(), nullptr))
            SDL_CopyFile(path.c_str(), (path + ".bak").c_str());
        const std::string bytes = ToMmeText(pair.second);
        if (!SDL_SaveFile(path.c_str(), bytes.data(), bytes.size())) {
            result.message = "書き出せません（" + pair.first + "）: " + SDL_GetError();
            return result;
        }
        count += emd || pair.first.compare(0, 8, "alt/Drop") == 0 ? 0 : 1;
    }
    result.ok = true;
    result.message = stem + ".emd と、alt フォルダに .fx " + std::to_string(count) + " 本を書き出しました" +
                     (files.count("alt/DropHair.x") != 0 ? "。2Dドロップシャドウは、alt フォルダの DropHair.x を MMD に読み込むと出ます（割り当ては要りません）" : "") +
                     (extended ? "。「拡張ExcellentShadow」は、AlternativeFull に付いている ExcellentShadow.x でだけ動きます（ほかの ExcellentShadow では「ExcellentShadow」を選びます）" : "") + images.Note() + MmeNameNote(modelPath);
    return result;
}

} // namespace mdsviewer
