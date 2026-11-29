#include "fx_export.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwctype>
#include <set>
#include <utility>
#include <vector>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <iconv.h>
#endif

namespace mdsviewer {

namespace {
#include "fx_templates.inc"

const char kMaskStem[] = "through_mask"; // マスクの .fx の名前は、グループに使わせない
const char kFakeStem[] = "fake_mask";    // 髪の落とす影の形を描く .fx の名前
const char kSignature[] = "MMD Physics Batch Editor";
constexpr char kBackslash = 0x5C;

// ---- 文字 --------------------------------------------------------------------
std::vector<std::uint32_t> Decode(const std::string& utf8) {
    std::vector<std::uint32_t> out;
    for (std::size_t i = 0; i < utf8.size();) {
        const unsigned char c = static_cast<unsigned char>(utf8[i]);
        const std::size_t length = c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : 2;
        std::uint32_t code = length == 1 ? c : c & (0xFFu >> (length + 1));
        for (std::size_t k = 1; k < length && i + k < utf8.size(); ++k)
            code = (code << 6) | (static_cast<unsigned char>(utf8[i + k]) & 0x3F);
        out.push_back(code);
        i += length;
    }
    return out;
}

void Encode(std::string& out, std::uint32_t c) {
    if (c < 0x80) {
        out.push_back(static_cast<char>(c));
        return;
    }
    const int extra = c < 0x800 ? 1 : c < 0x10000 ? 2 : 3;
    out.push_back(static_cast<char>((extra == 1 ? 0xC0 : extra == 2 ? 0xE0 : 0xF0) | (c >> (6 * extra))));
    for (int k = extra - 1; k >= 0; --k)
        out.push_back(static_cast<char>(0x80 | ((c >> (6 * k)) & 0x3F)));
}

// 1 字を Shift_JIS（CP932）へ。無い字なら空。
std::string Cp932(std::uint32_t code) {
    if (code < 0x80)
        return std::string(1, static_cast<char>(code));
#if defined(_WIN32)
    if (code >= 0x10000)
        return {};
    const wchar_t wide = static_cast<wchar_t>(code);
    char bytes[4] = {};
    BOOL replaced = FALSE;
    const int n = WideCharToMultiByte(932, WC_NO_BEST_FIT_CHARS, &wide, 1, bytes, sizeof bytes, nullptr, &replaced);
    return n > 0 && !replaced ? std::string(bytes, static_cast<std::size_t>(n)) : std::string();
#else
    std::string utf8;
    Encode(utf8, code);
    iconv_t converter = iconv_open("CP932", "UTF-8");
    if (converter == reinterpret_cast<iconv_t>(-1))
        return {};
    char bytes[8] = {};
    char* in = utf8.data();
    char* out = bytes;
    std::size_t inLeft = utf8.size(), outLeft = sizeof bytes;
    const bool ok = iconv(converter, &in, &inLeft, &out, &outLeft) != static_cast<std::size_t>(-1);
    iconv_close(converter);
    return ok ? std::string(bytes, sizeof bytes - outLeft) : std::string();
#endif
}

// Shift_JIS に無いが、形のよく似た字があるもの（波線・マイナスなど）。無ければそのまま。
std::uint32_t Lookalike(std::uint32_t code) {
    switch (code) {
    case 0x301C: return 0xFF5E;
    case 0x2212: return 0xFF0D;
    case 0x2016: return 0x2225;
    case 0x00A2: return 0xFFE0;
    case 0x00A3: return 0xFFE1;
    case 0x00AC: return 0xFFE2;
    default: return code;
    }
}

std::uint32_t Lower(std::uint32_t code) {
#if defined(_WIN32)
    if (code >= 0x10000)
        return code;
    return static_cast<std::uint32_t>(
        reinterpret_cast<std::uintptr_t>(CharLowerW(reinterpret_cast<LPWSTR>(static_cast<std::uintptr_t>(code)))));
#else
    return static_cast<std::uint32_t>(std::towlower(static_cast<std::wint_t>(code)));
#endif
}

// ---- ひな形への差し込み（@名前@ を値に置き換える。並びの順に、1 つずつ）----
using Values = std::vector<std::pair<std::string, std::string>>;

std::string Fill(std::string text, const Values& values) {
    for (const auto& pair : values) {
        const std::string mark = "@" + pair.first + "@";
        for (std::size_t at = text.find(mark); at != std::string::npos;
             at = text.find(mark, at + pair.second.size()))
            text.replace(at, mark.size(), pair.second);
    }
    return text;
}

Values With(Values values, const Values& more) {
    values.insert(values.end(), more.begin(), more.end());
    return values;
}

std::string Number(float value) {
    char text[32];
    std::snprintf(text, sizeof text, "%.3f", value);
    return text;
}

// .fx の "…" の中に書く形。Shift_JIS の 2 バイト目が円記号になる字（表・ソ など）のあとに、円記号を足す。
std::string InString(const std::string& text) {
    std::string out;
    for (std::uint32_t c : Decode(text)) {
        if (c == 0x22)
            continue;
        Encode(out, c);
        const std::string bytes = Cp932(c);
        if (bytes.size() == 2 && bytes[1] == kBackslash)
            out.push_back(kBackslash);
    }
    return out;
}

// .fx の中では円記号がエスケープになるので / にする。" は入れられない。
std::string Resource(const std::string& path) {
    std::string out;
    for (char c : path)
        out.push_back(c == kBackslash ? '/' : c);
    return InString(out);
}

std::string Join(const std::vector<std::string>& parts) {
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i)
        out += (i == 0 ? "" : "\n") + parts[i];
    return out;
}

// 「static const float Gn_X = 0.5;」の値を、4 つずつのパラメーターにまとめる（アドオンの pack_values と同じ）。
// 定数で書くと、MME のコンパイラの定数の畳み込みが、値の組み合わせによって失敗する（落ちることもある）。
struct PackLine {
    bool color = false;
    std::string name, value, rest;
};
bool ReadPackLine(const std::string& line, PackLine& out) {
    const std::string head = "static const float";
    if (line.compare(0, head.size(), head) != 0)
        return false;
    std::size_t at = head.size();
    out.color = line.compare(at, 2, "3 ") == 0;
    at += out.color ? 2 : 1;
    if (line[at - 1] != ' ' || at >= line.size() || line[at] != 'G')
        return false;
    const std::size_t equal = line.find(" = ", at), bar = line.find('_', at);
    if (equal == std::string::npos || bar == std::string::npos || bar == at + 1 || bar + 1 >= equal)
        return false;
    for (std::size_t i = at + 1; i < bar; ++i)
        if (line[i] < '0' || line[i] > '9')
            return false;
    out.name = line.substr(at, equal - at);
    for (char c : out.name)
        if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_'))
            return false;
    std::size_t from = equal + 3;
    if (out.color) {
        if (line.compare(from, 7, "float3(") != 0)
            return false;
        from += 7;
    }
    const std::size_t end = line.find(out.color ? ");" : ";", from);
    if (end == std::string::npos || end == from)
        return false;
    out.value = line.substr(from, end - from);
    for (char c : out.value)
        if (!((c >= '0' && c <= '9') || c == '-' || c == '.' || (out.color && (c == ',' || c == ' '))))
            return false;
    out.rest = line.substr(end + (out.color ? 2 : 1));
    return true;
}

std::string PackValues(const std::string& text) {
    std::vector<std::string> lines;
    for (std::size_t at = 0;;) {
        const std::size_t end = text.find('\n', at);
        lines.push_back(text.substr(at, end == std::string::npos ? end : end - at));
        if (end == std::string::npos)
            break;
        at = end + 1;
    }
    std::vector<std::pair<std::size_t, PackLine>> hits;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        PackLine line;
        if (ReadPackLine(lines[i], line))
            hits.push_back({i, line});
    }
    if (hits.empty())
        return text;
    // まとめる数の上限。グループ（＝ピクセルシェーダー 1 本）ごとに数える（ps_3_0 の定数の枠 224 は、シェーダー 1 本ごと）。
    // 超える分の数値は、定数のまま書く。fx_shader.py の PACK_LIMIT・pack_values と同じ。
    constexpr int kPackLimit = 26;
    const auto owner = [](const PackLine& line) { return line.name.substr(0, line.name.find('_')); }; // "G3" など
    std::vector<std::string> owners;
    for (const auto& hit : hits)
        if (std::find(owners.begin(), owners.end(), owner(hit.second)) == owners.end())
            owners.push_back(owner(hit.second));
    std::vector<std::string> packs;
    std::map<std::string, std::string> place;
    for (const std::string& group : owners) {
        int room = kPackLimit;
        for (const auto& hit : hits)
            if (hit.second.color && owner(hit.second) == group)
                --room;
        room = std::max(room, 0) * 4;
        std::vector<const PackLine*> scalars;
        for (const auto& hit : hits)
            if (!hit.second.color && owner(hit.second) == group && room-- > 0)
                scalars.push_back(&hit.second);
        for (std::size_t at = 0; at < scalars.size(); at += 4) {
            const std::string pack = "LookPack" + std::to_string(packs.size());
            std::string values, names;
            for (std::size_t k = 0; k < 4; ++k) {
                const bool has = at + k < scalars.size();
                values += std::string(k == 0 ? "" : ", ") + (has ? scalars[at + k]->value : std::string("0.000"));
                if (has) {
                    names += (k == 0 ? "" : ", ") + scalars[at + k]->name;
                    place[scalars[at + k]->name] = pack + "." + "xyzw"[k];
                }
            }
            packs.push_back("float4 " + pack + " = float4(" + values + "); // " + names);
        }
    }
    std::vector<std::pair<std::size_t, PackLine>> kept;
    for (const auto& hit : hits)
        if (hit.second.color || place.count(hit.second.name) != 0)
            kept.push_back(hit);
    hits.swap(kept);
    if (hits.empty())
        return text;
    for (const auto& hit : hits)
        if (hit.second.color) {
            const std::string pack = "LookPack" + std::to_string(packs.size());
            place[hit.second.name] = pack + ".xyz";
            packs.push_back("float4 " + pack + " = float4(" + hit.second.value + ", 0.000); // " + hit.second.name);
        }
    for (const auto& hit : hits)
        lines[hit.first] = std::string("static float") + (hit.second.color ? "3 " : " ") + hit.second.name + " = " + place[hit.second.name] + ";" +
                           hit.second.rest;
    packs.insert(packs.begin(), "// 値は 4 つずつまとめて渡す（定数で書くと、MME のコンパイラが組み合わせによって失敗する）。");
    lines.insert(lines.begin() + static_cast<std::ptrdiff_t>(hits[0].first), packs.begin(), packs.end());
    std::string out;
    for (std::size_t i = 0; i < lines.size(); ++i)
        out += (i == 0 ? "" : "\n") + lines[i];
    return out;
}

// ---- グループと材質 ------------------------------------------------------------
using MemberMap = std::map<int, std::vector<int>>;

MemberMap Members(const Look& look) {
    MemberMap members;
    for (const auto& pair : look.materials)
        if (pair.first >= 0 && pair.second > 0 && pair.second < static_cast<int>(look.groups.size()))
            members[pair.second].push_back(pair.first);
    return members;
}

bool UsesThrough(const Look& look, const MemberMap& members) {
    bool hair = false, shown = false;
    const auto see = [&](int index) {
        const ThroughRole role = RoleOfGroup(look.groups[index]);
        hair = hair || role == ThroughRole::Hair;
        shown = shown || role == ThroughRole::Shown;
    };
    see(0); // 既定のグループは「残り全部」なので、いつも使われると見る
    for (const auto& member : members)
        see(member.first);
    return hair && shown;
}

// 髪の落とす影を受けるグループのうち、番号のいちばん小さいもの（ずらす量を決める）。無ければ -1。
// 影を落とす側と受ける側の両方に材質があるときだけ、番号を返す（fx_shader.py の _fake_source と同じ）。
int FakeSource(const Look& look, const MemberMap& members) {
    std::vector<int> used{0}; // 既定のグループは「残り全部」なので、いつも使われると見る
    for (const auto& member : members)
        used.push_back(member.first);
    bool cast = false;
    for (int index : used)
        cast = cast || look.groups[index].Casts();
    if (!cast)
        return -1;
    for (int index : used)
        if (look.groups[index].value[kLookFakeStrength][0] > 0.0f)
            return index;
    return -1;
}

// [0,1,2,5,7,8] → "0-2,5,7-8"（MME の Subset の書き方）。材質は小さい順。
std::string SubsetText(const std::vector<int>& materials) {
    std::string out;
    for (std::size_t i = 0; i < materials.size();) {
        std::size_t last = i;
        while (last + 1 < materials.size() && materials[last + 1] == materials[last] + 1)
            ++last;
        out += (out.empty() ? "" : ",") + std::to_string(materials[i]);
        if (last != i)
            out += "-" + std::to_string(materials[last]);
        i = last + 1;
    }
    return out;
}

std::string Subset(const MemberMap& members, int index) {
    return index == 0 ? std::string() : " string Subset = \"" + SubsetText(members.at(index)) + "\";";
}

// 質感の項目（fx_surface.py の FIELDS）か。値の行は、これだけ自動で書く（ほかは kGroupValues にある）。
bool IsSurfaceField(int field) { return field >= kLookShade2Strength; } // 質感の項目は、基本の項目のあとに並ぶ

// 条件（「項目:判定」を空白で並べたもの）がそろっているか。fx_surface.py の enabled と同じ。
bool Enabled(const FxBlock& block, const LookGroup& group) {
    const std::string all = block.conditions;
    for (std::size_t at = 0; at < all.size();) {
        std::size_t end = all.find(' ', at);
        if (end == std::string::npos)
            end = all.size();
        const std::string one = all.substr(at, end - at);
        at = end + 1;
        const std::size_t colon = one.find(':');
        const std::string key = one.substr(0, colon), test = one.substr(colon + 1);
        float number = 0.0f;
        bool set = false;
        for (int i = 0; i < kLookFieldCount; ++i)
            if (key == LookFieldAt(i).key)
                number = group.value[i][0];
        for (int i = 0; i < kLookTextCount; ++i)
            if (key == LookTextAt(i).key)
                set = !group.text[i].empty();
        if ((test == ">0" && !(number > 0.0f)) || (test == "set" && !set) || (test == "unset" && set))
            return false;
        if (test == "hue" && group.value[kLookShadowHue][0] == 0.0f && group.value[kLookShadowSat][0] == 1.0f)
            return false;
    }
    return true;
}

// 1 グループの値と、ピクセルシェーダーの文。values に差し込み用の値を返す。
// uses は、質感の計算式を 1 つでも使うか（使うなら、部品の関数が要る）。
// excellent は、ExcellentShadow の画面の影を使うか（髪の向こうを描くマスクでは使わない）。
// fake は、髪の落とす影を受けるか。
// 1 つの材質で読める画像は 16 枚まで（ps_3_0）。超えるときに外す順番（絵への影響が小さいものから。fx_shader.py の DROP_ORDER）。
const int kDropOrder[] = {kTextDetailTexture, kTextSoftTexture, kTextHintTexture, kTextMatcap2Texture, kTextMask2Texture};
const char kDroppedMark[] = "画像が多すぎるので外したもの";

// このグループの .fx が、その画像を読むか。
bool UsesImage(const LookGroup& group, int text) {
    const LookTextInfo& info = LookTextAt(text);
    if (!info.image || group.text[text].empty() ||
        (text == kTextMetalTexture && group.text[text] == group.text[kTextRoughTexture]))
        return false;
    if (text == kTextHintTexture || text == kTextShadowTexture)
        return true;
    bool any = false, named = false;
    const std::string mark = std::string("@T_") + info.key + "@";
    for (const FxBlock& block : kFxBlocks)
        if (Enabled(block, group)) {
            any = true;
            named = named || std::string(block.text).find(mark) != std::string::npos;
        }
    return text == kTextMaskTexture || text == kTextMask2Texture ? any : named;
}

// 画像が多すぎれば外す。主・スフィア・影の 3 枚と、髪ごし・落とす影の画像も数える。
std::vector<int> FitImages(LookGroup& group, bool through, bool fake) {
    std::vector<int> dropped;
    for (int text : kDropOrder) {
        int count = 3 + (through ? 1 : 0) + (fake ? 1 : 0);
        for (int i = 0; i < kLookTextCount; ++i)
            count += UsesImage(group, i) ? 1 : 0;
        if (count <= 16)
            break;
        if (UsesImage(group, text)) {
            group.text[text].clear();
            dropped.push_back(text);
        }
    }
    return dropped;
}

std::string GroupCode(const LookGroup& source, int index, const char* through, bool excellent, Values& values, bool& uses,
                      bool fake = false) {
    LookGroup group = source;
    const std::vector<int> dropped = FitImages(group, through[0] != 0, fake);
    std::string note;
    for (int text : dropped)
        note += (note.empty() ? std::string("（") + kDroppedMark + "（MME は 1 つの材質で 16 枚まで）: " : std::string(", ")) + LookTextAt(text).key;
    if (!note.empty())
        note += "）";
    const std::string number = "G" + std::to_string(index);
    values = {{"G", number}, {"TITLE", "グループ " + std::to_string(index) + ": " + group.name + note}};
    for (int i = 0; i < kLookFieldCount; ++i) {
        const LookFieldInfo& info = LookFieldAt(i);
        const float* v = group.value[i];
        if (info.kind == 'f')
            values.push_back({info.key, Number(v[0])});
        else if (info.kind == 'c')
            values.push_back(
                {info.key, "float3(" + Number(v[0]) + ", " + Number(v[1]) + ", " + Number(v[2]) + ")"});
        else
            values.push_back({info.key, std::to_string(static_cast<int>(v[0])) + ".0"});
    }
    std::string morph;
    for (char c : group.text[kTextBlushMorph])
        if (c != kBackslash)
            morph.push_back(c);
    values.push_back({"blush_morph", InString(morph)});
    values.push_back({"NOT_EXCELLENT", excellent ? " && !Exist_ExcellentShadow" : ""});
    std::string bone;
    for (char c : group.text[kTextSdfBone].empty() ? std::string(kSdfBone) : group.text[kTextSdfBone])
        if (c != kBackslash)
            bone.push_back(c);
    values.push_back({"sdf_bone", InString(bone)});

    std::vector<const FxBlock*> blocks;
    std::string allText, declares;
    for (const FxBlock& block : kFxBlocks)
        if (Enabled(block, group)) {
            blocks.push_back(&block);
            allText += block.text;
            allText += block.declare;
            declares += block.declare;
        }
    uses = !blocks.empty();
    std::vector<std::string> out{Fill(kGroupValues, values)};
    if (fake)
        out.push_back(Fill(kFakeValues, values));
    const bool edged = group.value[kLookSssStrength][0] > 0.0f; // 影の縁の色を使うか（使うときだけ、ふちの場所を読む）
    values.push_back({"FAKE_WIDE", edged ? Fill(kFakeWide, values) : std::string()});
    values.push_back({"FAKE", fake ? Fill(kFakeMix, values) : std::string()});
    values.push_back({"OPEN_WIDE", edged ? Fill(kOpenWide, values) : std::string()});
    std::string lines;
    for (int i = 0; i < kLookFieldCount; ++i) {
        const LookFieldInfo& info = LookFieldAt(i);
        // 使う計算式の中に「@G@_名前」が（続きの無い形で）あれば、その値を書く。
        const std::string mark = std::string("@G@_") + info.key;
        bool used = false;
        for (std::size_t at = allText.find(mark); at != std::string::npos && !used; at = allText.find(mark, at + 1)) {
            const char next = at + mark.size() < allText.size() ? allText[at + mark.size()] : ' ';
            used = !((next >= 'a' && next <= 'z') || (next >= '0' && next <= '9') || next == '_');
        }
        if (used && IsSurfaceField(i))
            lines += std::string("static const float") + (info.kind == 'c' ? "3" : "") + " @G@_" + info.key + " = @" +
                     info.key + "@;\n";
    }
    lines += declares;
    if (!lines.empty())
        out.push_back(Fill(lines, values));
    for (int i = 0; i < kLookTextCount; ++i) {
        if (i == kTextHintTexture || i == kTextShadowTexture)
            continue;
        const LookTextInfo& info = LookTextAt(i);
        // 粗さと金属度が同じ画像なら、粗さの方の 1 枚を読む（画像の枠を節約する）。
        const bool shared = i == kTextMetalTexture && !group.text[i].empty() && group.text[i] == group.text[kTextRoughTexture];
        values.push_back({std::string("TG_") + info.key, "tex2Dgrad(" + number + "_" + info.key + "Sampler,"});
        values.push_back({std::string("T_") + info.key,
                          "tex2D(" + number + "_" + LookTextAt(shared ? kTextRoughTexture : i).key + "Sampler,"});
        const bool mask = i == kTextMaskTexture || i == kTextMask2Texture;
        if (info.image && !shared && !group.text[i].empty() &&
            ((mask && uses) || allText.find(std::string("@T_") + info.key + "@") != std::string::npos))
            out.push_back(Fill(kTexture, With(values, {{"KIND", info.key},
                                                       {"FILE", Resource(group.text[i])},
                                                       {"ADDRESS", info.repeat ? "WRAP" : "CLAMP"},
                                                       {"MIPS", i == kTextSdfTexture ? " int MipLevels = 0;" : ""}, // SDF は、ぼかすときに縮小版を読む
                                                       {"MIP", i == kTextSdfTexture ? "LINEAR" : "NONE"}})));
    }
    std::string masks;
    if (uses) {
        const std::pair<const char*, int> both[] = {{"maskA", kTextMaskTexture}, {"maskB", kTextMask2Texture}};
        for (const auto& one : both)
            masks += std::string("    float4 ") + one.first + " = " +
                     (group.text[one.second].empty()
                          ? std::string("float4(1.0, 1.0, 1.0, 1.0)")
                          : std::string("tex2D(@G@_") + LookTextAt(one.second).key + "Sampler, uv)") +
                     ";\n";
    }
    values.push_back({"MASKS", Fill(masks, values)});
    for (const char* marker : kFxMarkers) {
        std::string text;
        for (const FxBlock* block : blocks)
            if (std::strcmp(block->marker, marker) == 0)
                text += std::string("    {   // ") + block->name + "\n" + block->text + "    }\n";
        text = Fill(text, values);
        if (uses && std::strcmp(marker, "UV") == 0)
            text = "    float lookTime = LookTime;\n" + text;
        values.push_back({std::string("M_") + marker, text});
    }
    const std::string hint = Resource(group.text[kTextHintTexture]), drawn = Resource(group.text[kTextShadowTexture]);
    if (!hint.empty())
        out.push_back(Fill(kTexture, With(values, {{"KIND", "Hint"}, {"FILE", hint}, {"ADDRESS", "CLAMP"}, {"MIPS", ""}, {"MIP", "NONE"}})));
    if (!drawn.empty())
        out.push_back(Fill(kTexture, With(values, {{"KIND", "Shadow"}, {"FILE", drawn}, {"ADDRESS", "WRAP"}, {"MIPS", ""}, {"MIP", "NONE"}})));
    values.push_back({"LIT", Fill(hint.empty() ? kLitNumber : kLitHint, values)});
    values.push_back({"DARK", Fill(drawn.empty() ? kDarkNumber : kDarkTexture, values)});
    values.push_back({"THROUGH", Fill(through, values)});
    const bool hidden = group.Hidden(), plane = group.value[kLookPlaneShadow][0] > 0.5f;
    const bool ownSpec = group.value[kLookSpecOwn][0] > 0.5f;
    values.push_back({"SPEC_COLOR", ownSpec ? number + "_SpecOwn * LightSpecular" : std::string("SpecularColor")});
    values.push_back({"SPEC_POWER", ownSpec ? "20.0" : "SpecularPower"});
    values.push_back({"HIDE", hidden ? std::string("    clip(-1.0); // 見せない（落とす影の形だけに使う）\n")
                              : plane ? Fill("    {   // 影の板: 板の形のまま、下の色に影色を掛ける（テクニックで乗算にしてある）\n        float planeAmount = @G@_ShadowStrength * (use_texture ? tex2D(ObjTexSampler, IN.Tex).a : 1.0);\n        return float4(lerp(float3(1.0, 1.0, 1.0), @G@_ShadowColor, planeAmount), 1.0);\n    }\n", values)
                                      : std::string()});
    values.push_back({"STATE", plane && !hidden ? "        AlphaBlendEnable = TRUE; SrcBlend = DESTCOLOR; DestBlend = ZERO; ZWriteEnable = FALSE; // 乗算で重ねる（影の板）\n" : ""});
    values.push_back({"EDGE", Fill(hint.empty() ? kEdgeNumber : kEdgeHint, values)});
    values.push_back({"SSS", group.value[kLookSssStrength][0] > 0.0f ? Fill(kSssMix, values) : std::string()});
    // 画像の枠は 16（主テクスチャ・スフィア・MMD の影の画像と、髪ごしのマスク）。足りなければ SSAO、影の順に外す。
    int room = 0;
    if (excellent) {
        room = 16 - 3 - (through[0] != 0 ? 1 : 0) - (fake ? 1 : 0);
        for (const std::string& part : out)
            room -= part.compare(0, 8, "texture ") == 0 ? 1 : 0;
    }
    values.push_back({"OWN", !group.text[kTextSdfTexture].empty() && group.value[kLookSdfStrength][0] > 0.0f ? "1.0" : "0.0"});
    values.push_back({"OPEN", Fill(room > 0 ? kOpenExcellent : kOpenMmd, values)});
    values.push_back({"EXCELLENT", room > 0 ? Fill(kShadeExcellent, {{"AO", room > 1 ? kAoExcellent : ""}}) : std::string()});
    out.push_back(Fill(kGroupPs, values));
    return Join(out);
}

struct MmdPass {
    const char *name, *suffix, *flag;
};
const MmdPass kPasses[] = {{"object", "", "false"}, {"object_ss", "SS", "true"}};

// グループ 1 つだけの .fx（割り当ては .emd がするので Subset は書かない）。
std::string BuildGroupFx(const LookGroup& group, const std::string& maskFile, const std::string& fakeFile,
                         const Values& fakeFrame) {
    const bool hair = !maskFile.empty() && RoleOfGroup(group) == ThroughRole::Hair;
    const bool fake = !fakeFile.empty() && group.value[kLookFakeStrength][0] > 0.0f;
    Values values;
    bool uses = false;
    const std::string code = GroupCode(group, 0, hair ? kThroughMix : "", true, values, uses, fake);
    std::vector<std::string> out{kHeader};
    if (uses)
        out.push_back(kFxLibrary);
    out.push_back(kExcellent);
    if (hair)
        out.push_back(Fill(kThroughTarget, With(values, {{"MASK", maskFile}})));
    if (fake)
        {
            Values target = fakeFrame;
            target.push_back({"MASK", fakeFile});
            out.push_back(Fill(kFakeTarget, target));
        }
    out.push_back(code);
    const bool hidden = group.Hidden(), ownEdge = group.value[kLookEdgeOwn][0] > 0.5f && !hidden;
    if (ownEdge)
        out.push_back(Fill(kGroupEdgePs, values));
    out.push_back("// ---- テクニック（上から順に、合うものが使われる）----\n");
    const std::string passes = std::string(kMainPass) + (ownEdge ? kEdgePass : "");
    for (const MmdPass& pass : kPasses) {
        const std::string body = Fill(passes, With(values, {{"SSFLAG", pass.flag}}));
        out.push_back(Fill(kTechnique, With(values, {{"PASS", pass.name},
                                                     {"SS", pass.suffix},
                                                     {"SUBSET", ""},
                                                     {"PASSES", body}})));
    }
    if (ownEdge || hidden)
        out.push_back(Fill(hidden ? kHideOff : kEdgeOff, With(values, {{"SUBSET", ""}})));
    out.push_back(kFooter);
    return PackValues(Join(out));
}

// 髪ごしのマスクを描く .fx。見せる側は色を、ほかは隠すだけ、髪は描かない。
std::string BuildMaskFx(const Look& look, const MemberMap& members) {
    std::vector<int> order;
    for (const auto& member : members)
        order.push_back(member.first);
    order.push_back(0); // 既定のグループは「残り全部」として最後に
    std::vector<std::string> out{kHeader, kMaskOccluder}, techniques;
    bool library = false;
    for (int index : order) {
        const LookGroup& group = look.groups[index];
        const ThroughRole role = RoleOfGroup(group);
        const std::string number = "G" + std::to_string(index);
        Values values{{"G", number}};
        if (role == ThroughRole::Shown) {
            bool uses = false;
            out.push_back(GroupCode(group, index, "", false, values, uses));
            library = library || uses;
            out.push_back(Fill(kMaskShownPs, values));
        }
        for (const MmdPass& pass : kPasses) {
            const std::string head =
                std::string(" < string MMDPass = \"") + pass.name + "\";" + Subset(members, index) + " >";
            if (role == ThroughRole::Hair || group.Hidden()) {
                techniques.push_back("technique " + number + "_Skip" + pass.suffix + head + " { }\n");
                continue;
            }
            const std::string name =
                (index == 0 && role == ThroughRole::Occluder ? std::string("OccludeTec") : number + "_Mask") +
                pass.suffix;
            techniques.push_back("technique " + name + head + " {\n" +
                                 Fill(role == ThroughRole::Shown ? kMaskShownPass : kMaskOccluderPass,
                                      With(values, {{"SSFLAG", pass.flag}})) +
                                 "}\n");
        }
    }
    if (library)
        out.insert(out.begin() + 1, kFxLibrary);
    out.insert(out.end(), techniques.begin(), techniques.end());
    out.push_back(kMaskFooter);
    return PackValues(Join(out));
}

// 落とす影の画像の決まりごと（.fx の部品に入れる値）。基準のボーンは、影を落とすグループのうち、番号の
// いちばん小さいもの（既定は最後）のもの。
Values FakeFrame(const Look& look, const MemberMap& members) {
    std::vector<int> order;
    for (const auto& member : members)
        order.push_back(member.first);
    order.push_back(0);
    std::string name = kSdfBone;
    for (int index : order) {
        const LookGroup& group = look.groups[index];
        if (group.Casts()) {
            if (!group.text[kTextSdfBone].empty())
                name = group.text[kTextSdfBone];
            break;
        }
    }
    std::string bone;
    for (char c : name)
        if (c != kBackslash)
            bone.push_back(c);
    char range[16];
    std::snprintf(range, sizeof range, "%.1f", static_cast<double>(kFakeRange));
    return {{"FAKE_RANGE", range}, {"FAKE_SIZE", std::to_string(kFakeSize)}, {"fake_bone", InString(bone)}};
}

// 落とす影の形を描く .fx。影を落とす側だけを、そのグループのずらす量で、顔の正面から見た絵に描く。ほかは描かない。
// 照明を受ける影の板の、ピクセルシェーダー（とその SDF の画像）。fx_shader.py の _fake_light と同じ。
std::string FakeLight(const LookGroup& group, const std::string& name) {
    const bool sdf = !group.text[kTextSdfTexture].empty() && group.value[kLookSdfStrength][0] > 0.0f;
    std::string bone;
    for (char c : group.text[kTextSdfBone].empty() ? std::string(kSdfBone) : group.text[kTextSdfBone])
        if (c != kBackslash)
            bone.push_back(c);
    Values values{{"G", name},
                  {"sdf_bone", InString(bone)},
                  {"HAS_SDF", sdf ? "1.0" : "0.0"},
                  {"SDF_TEXTURE", sdf ? Fill(kTexture, Values{{"G", name}, {"KIND", "Plate"}, {"FILE", Resource(group.text[kTextSdfTexture])},
                                                              {"MIPS", ""}, {"MIP", "NONE"}, {"ADDRESS", "WRAP"}})
                                      : std::string()},
                  {"SDF_HERE", sdf ? "tex2D(" + name + "_PlateSampler, IN.Tex)" : std::string("float4(0.0, 0.0, 0.0, 0.0)")},
                  {"SDF_THERE", sdf ? "tex2D(" + name + "_PlateSampler, float2(1.0 - IN.Tex.x, IN.Tex.y))"
                                    : std::string("float4(0.0, 0.0, 0.0, 0.0)")}};
    const std::pair<const char*, int> numbers[] = {{"sdf_mode", kLookSdfMode},     {"sdf_value", kLookSdfValue},
                                                   {"sdf_side", kLookSdfSide},     {"sdf_offset", kLookSdfOffset},
                                                   {"sdf_strength", kLookSdfStrength}};
    for (const auto& number : numbers)
        values.push_back({number.first, Number(group.value[number.second][0])});
    // 照明の影の出やすさは、ここにだけ効く（fx_shader.py と同じ）。
    values.push_back({"shade_pos", Number(group.value[kLookShadePos][0] + group.value[kLookFakeLightShift][0])});
    values.push_back({"fake_light_mode", Number(group.value[kLookFakeLightMode][0])});
    values.push_back({"fake_light_angle", Number(group.value[kLookFakeLightAngle][0])});
    values.push_back({"sdf_flip", Number(group.value[kLookSdfFlip][0] > 0.5f ? 1.0f : 0.0f)});
    values.push_back({"sdf_blank", Number(group.value[kLookSdfBlank][0] > 0.5f ? 1.0f : 0.0f)});
    return Fill(kFakeLight, values);
}

std::string BuildFakeFx(const Look& look, const MemberMap& members) {
    std::vector<std::string> out{kHeader, Fill(kFakeMask, FakeFrame(look, members))};
    std::vector<int> order;
    for (const auto& member : members)
        order.push_back(member.first);
    order.push_back(0); // 既定のグループは「残り全部」として最後に
    for (int index : order)
        if (look.groups[index].Casts() && look.groups[index].value[kLookFakeLight][0] > 0.5f) {
            out.insert(out.begin() + 1, kFxLibrary); // 照明を受ける影の板が、明暗の式を使う
            break;
        }
    for (int index : order) {
        const LookGroup& group = look.groups[index];
        const bool cast = group.Casts(), hidden = group.Hidden();
        const std::string number = "G" + std::to_string(index);
        const bool lighted = cast && group.value[kLookFakeLight][0] > 0.5f;
        if (lighted)
            out.push_back(FakeLight(group, number));
        const Values values{{"fake_ps", lighted ? number + "_FakeLightPS" : std::string("FakePS")},
                            {"fake_offset", Number(group.value[kLookFakeOffset][0])},
                            {"fake_x", Number(group.value[kLookFakeX][0])},
                            {"fake_near", Number(hidden ? kFakeNear : 0.0f)},
                            {"fake_limit", Number(hidden ? kFakeLimitHidden : kFakeLimit)},
                            {"fake_shape", Number(hidden ? group.value[kLookFakeAlpha][0] : 0.0f)}};
        for (const MmdPass& pass : kPasses) {
            const std::string head =
                std::string(" < string MMDPass = \"") + pass.name + "\";" + Subset(members, index) + " >";
            out.push_back(cast ? "technique " + number + "_Fake" + pass.suffix + head + " {\n" + Fill(kFakePass, values) + "}\n"
                               : "technique " + number + "_FakeSkip" + pass.suffix + head + " { }\n");
        }
    }
    out.push_back(kMaskFooter);
    return Join(out);
}

bool BadInFileName(std::uint32_t c) {
    static const char kBad[] = {kBackslash, '/', ':', '*', '?', 0x22, '<', '>', '|'};
    if (c < 32)
        return true;
    for (char bad : kBad)
        if (c == static_cast<std::uint32_t>(bad))
            return true;
    return false;
}

// グループの名前から .fx のファイル名（拡張子なし）を作る。Shift_JIS に無い字と、2 バイト目が 0x5C に
// なる字（「表」「ソ」など。パスの区切りと取り違えられる）を含む名前は使わず、group<番号> にする。
std::string FileStem(const std::string& name, int index, std::set<std::string>& taken) {
    std::vector<std::uint32_t> chars = Decode(name);
    for (std::uint32_t& c : chars)
        if (BadInFileName(c))
            c = '_';
    while (!chars.empty() && (chars.back() == ' ' || chars.back() == '.'))
        chars.pop_back();
    while (!chars.empty() && (chars.front() == ' ' || chars.front() == '.'))
        chars.erase(chars.begin());
    bool risky = chars.empty();
    std::string stem, key;
    for (std::uint32_t c : chars) {
        const std::string bytes = Cp932(c);
        risky = risky || bytes.empty() || (bytes.size() == 2 && bytes[1] == kBackslash);
        Encode(stem, c);
        Encode(key, Lower(c));
    }
    if (risky)
        stem = key = "group" + std::to_string(index);
    if (taken.count(key) != 0) {
        stem += "_" + std::to_string(index);
        key += "_" + std::to_string(index);
    }
    taken.insert(key);
    return stem;
}

bool Contains(const std::string& path, const char* text) {
    std::size_t size = 0;
    void* data = SDL_LoadFile(path.c_str(), &size);
    if (data == nullptr)
        return false;
    const bool found = std::string(static_cast<const char*>(data), size).find(text) != std::string::npos;
    SDL_free(data);
    return found;
}
} // namespace

std::map<std::string, std::string> BuildFxFiles(const Look& look, const std::string& stem) {
    const MemberMap members = Members(look);
    const std::string maskFile = UsesThrough(look, members) ? std::string(kMaskStem) + ".fx" : std::string();
    std::map<std::string, std::string> files;
    if (!maskFile.empty())
        files["fx/" + maskFile] = BuildMaskFx(look, members);
    const int fakeSource = FakeSource(look, members);
    const std::string fakeFile = fakeSource >= 0 ? std::string(kFakeStem) + ".fx" : std::string();
    if (!fakeFile.empty())
        files["fx/" + fakeFile] = BuildFakeFx(look, members);
    std::set<std::string> taken{kMaskStem, kFakeStem};
    std::map<int, std::string> stems;
    stems[0] = FileStem(look.groups[0].name, 0, taken);
    for (const auto& member : members)
        stems[member.first] = FileStem(look.groups[member.first].name, member.first, taken);
    for (const auto& pair : stems)
        files["fx/" + pair.second + ".fx"] = BuildGroupFx(look.groups[pair.first], maskFile, fakeFile, FakeFrame(look, members));
    const std::string sep(1, kBackslash); // emd の中のパスの区切りは円記号
    std::string emd = "[Info]\nVersion = 3\n\n[Effect]\nObj = fx" + sep + stems[0] + ".fx\nObj.show = true\n";
    for (const auto& pair : look.materials)
        if (pair.second != 0 && stems.count(pair.second) != 0)
            emd += "Obj[" + std::to_string(pair.first) + "] = fx" + sep + stems[pair.second] + ".fx\n";
    files[stem + ".emd"] = emd;
    return files;
}

std::string FxResource(const std::string& path) { return Resource(path); }

bool MmeCanOpen(const std::string& path) {
    for (std::uint32_t c : Decode(path))
        if (Cp932(c).empty())
            return false;
    return true;
}

std::string MmeNameNote(const std::string& modelPath) {
    return MmeCanOpen(modelPath) ? std::string() : "。モデルの名前かフォルダに、MMD（MME）が読めない字（中国語など）があります。MMD では、英数字か日本語の名前にした写しで使ってください";
}

std::string ReadableImages::Use(const std::string& image) {
    if (image.empty())
        return image;
    const std::string from = LookImagePath(modelPath_, image);
    if (MmeCanOpen(image)) {
        // 無い画像が 1 枚でもあると、MMD（MME）ではその .fx ごと読めない。
        if (!SDL_GetPathInfo(from.c_str(), nullptr) && ("、" + missing_ + "、").find("、" + image + "、") == std::string::npos)
            missing_ += (missing_.empty() ? "" : "、") + image;
        return image;
    }
    const auto known = names_.find(from);
    if (known != names_.end())
        return known->second;
    std::string name = "img_";
    const std::size_t slash = from.rfind('/');
    for (std::uint32_t c : Decode(slash == std::string::npos ? from : from.substr(slash + 1)))
        Encode(name, Cp932(c).empty() ? static_cast<std::uint32_t>('_') : c);
    const std::size_t dot = name.rfind('.');
    const std::string stem = name.substr(0, dot), tail = dot == std::string::npos ? std::string() : name.substr(dot);
    for (int n = 2; taken_.count(name) != 0; ++n)
        name = stem + "_" + std::to_string(n) + tail;
    if (!SDL_GetPathInfo(from.c_str(), nullptr) || !SDL_CopyFile(from.c_str(), (folder_ + name).c_str())) {
        failed_ += (failed_.empty() ? "" : "、") + image;
        name.clear();
    } else {
        taken_.insert(name);
    }
    names_[from] = name;
    return name;
}

std::string ReadableImages::Note() const {
    std::string out;
    if (!taken_.empty())
        out += "。MMD（MME）が読めない場所の画像 " + std::to_string(taken_.size()) + " 枚を、.fx の隣に写しました";
    if (!missing_.empty())
        out += "。画像が見つかりません（MMD では、その画像を使う .fx が読めません）: " + missing_;
    if (!failed_.empty())
        out += "。画像が見つからないので外しました: " + failed_;
    return out;
}

std::string FromMmeText(const std::string& bytes) {
    std::string out;
#if defined(_WIN32)
    const int size = static_cast<int>(bytes.size());
    const int n = MultiByteToWideChar(932, 0, bytes.data(), size, nullptr, 0);
    std::wstring wide(static_cast<std::size_t>(n > 0 ? n : 0), 0);
    if (n > 0)
        MultiByteToWideChar(932, 0, bytes.data(), size, &wide[0], n);
    for (wchar_t c : wide)
        Encode(out, static_cast<std::uint32_t>(c));
#else
    iconv_t converter = iconv_open("UTF-8", "CP932");
    if (converter == reinterpret_cast<iconv_t>(-1))
        return bytes;
    std::string in = bytes;
    out.assign(bytes.size() * 3 + 4, 0);
    char* from = in.empty() ? nullptr : &in[0];
    char* to = &out[0];
    std::size_t left = in.size(), room = out.size();
    iconv(converter, &from, &left, &to, &room);
    iconv_close(converter);
    out.resize(out.size() - room);
#endif
    return out;
}

std::string FxFileStem(const std::string& name, int index, std::set<std::string>& taken) { return FileStem(name, index, taken); }

std::string ToMmeText(const std::string& utf8) {
    std::string out;
    for (std::uint32_t c : Decode(utf8)) {
        if (c == '\n') {
            out += "\r\n";
            continue;
        }
        std::string bytes = Cp932(c);
        if (bytes.empty()) // 形のよく似た字があるものは、それにする（アドオンの書き方と同じ）
            bytes = Cp932(Lookalike(c));
        out += bytes.empty() ? std::string("?") : bytes;
    }
    return out;
}

FxWriteResult WriteFxFiles(const Look& look, const std::string& modelPath) {
    FxWriteResult result;
    std::size_t slash = std::string::npos;
    for (std::size_t i = 0; i < modelPath.size(); ++i)
        if (modelPath[i] == '/' || modelPath[i] == kBackslash)
            slash = i;
    const std::string folder = slash == std::string::npos ? std::string() : modelPath.substr(0, slash + 1);
    std::string stem = slash == std::string::npos ? modelPath : modelPath.substr(slash + 1);
    const std::size_t dot = stem.find_last_of('.');
    if (dot != std::string::npos)
        stem.erase(dot);
    if (stem.empty()) {
        result.message = "書き出す先の名前がありません";
        return result;
    }
    if (!SDL_CreateDirectory((folder + "fx").c_str())) {
        result.message = std::string("fx フォルダを作れません: ") + SDL_GetError();
        return result;
    }
    ReadableImages images(modelPath, folder + "fx/");
    Look readable = look;
    for (LookGroup& group : readable.groups)
        for (int i = 0; i < kLookTextCount; ++i)
            if (LookTextAt(i).image)
                group.text[i] = images.Use(group.text[i]);
    const std::map<std::string, std::string> files = BuildFxFiles(readable, stem);
    int kept = 0;
    for (const auto& pair : files) {
        const std::string path = folder + pair.first, backup = path + ".bak";
        const bool emd = pair.first.find('/') == std::string::npos;
        if (SDL_GetPathInfo(path.c_str(), nullptr) && !SDL_GetPathInfo(backup.c_str(), nullptr) &&
            (emd || !Contains(path, kSignature))) {
            if (!SDL_CopyFile(path.c_str(), backup.c_str())) {
                result.message = "前のファイルを控えられないので、書き出しをやめました: " + pair.first;
                return result;
            }
            ++kept;
        }
        const std::string bytes = ToMmeText(pair.second);
        if (!SDL_SaveFile(path.c_str(), bytes.data(), bytes.size())) {
            result.message = "書き出せません（" + pair.first + "）: " + SDL_GetError();
            return result;
        }
    }
    result.ok = true;
    result.message = stem + ".emd と fx " + std::to_string(files.size() - 1) + " 本を書き出しました" +
                     (kept > 0 ? "（前のファイルは .bak に控えました）" : "");
    result.message += images.Note() + MmeNameNote(modelPath);
    std::string crowded;
    for (const auto& pair : files)
        if (pair.second.find(kDroppedMark) != std::string::npos)
            crowded += (crowded.empty() ? "" : "、") + pair.first;
    if (!crowded.empty())
        result.message += "。画像が 16 枚を超える材質は、一部を外しました（" + crowded + " の中に、外したものを書いてあります）";
    return result;
}

} // namespace mdsviewer
