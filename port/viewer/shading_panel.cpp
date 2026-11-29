#include "shading_panel.hpp"
#include "eye_fit.hpp"
#include "fx_export.hpp"
#include "look_clip.hpp"
#include "shared_image.hpp"
#include "value_edit.hpp"
#include "texture_cache.hpp"

#include "imgui.h"
#include "ui_theme.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstring>

namespace mdsviewer {

namespace {
enum { kCardLight = 0, kCardGroups, kCardExport, kCardValues };
constexpr float kLightHeight = 218.0f, kExportHeight = 152.0f;

// 値のカードの見出し・説明・素材のひな形（look_ui.inc は tools/gen_fx_templates.py が look_ui.py から作る）。
struct SectionInfo {
    const char* label;
    bool open;               // 最初から開いておくか
    std::vector<int> fields; // LookField。文字の項目は ~LookText
};
struct PresetValue {
    int field;
    float value[3];
};
struct PresetInfo {
    const char* name;
    std::vector<PresetValue> values;
};
#include "look_ui.inc"
constexpr int kSectionCount = static_cast<int>(sizeof kSections / sizeof kSections[0]);

const char* TipFor(const char* key) {
    for (const TipInfo& tip : kTips)
        if (std::strcmp(tip.key, key) == 0)
            return tip.tip;
    return "";
}

bool Changed(const LookGroup& group, int field) {
    const LookFieldInfo& info = LookFieldAt(field);
    for (int c = 0; c < (info.kind == 'c' ? 3 : 1); ++c)
        if (std::fabs(group.value[field][c] - info.initial[c]) > 0.0005f)
            return true;
    return false;
}

const char* BaseName(const std::string& path) {
    const std::size_t slash = path.find_last_of("/\\");
    return path.c_str() + (slash == std::string::npos ? 0 : slash + 1);
}

// 行の頭の名前。
void RowLabel(const char* label, float width, const char* tip) {
    const float start = ImGui::GetCursorPosX();
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", label);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s%s数値はダブルクリックで入力。右クリックか、重ねて Ctrl+C・Ctrl+V でコピー・貼り付け", tip, *tip != 0 ? "\n" : "");
    ImGui::SameLine();
    ImGui::SetCursorPosX(start + width); // SameLine に渡すと、BeginGroup の中でずれる
}

// 「共有」ボタン: ほかのモードで、同じ役目の欄に入れてある画像を、この欄へ入れる。入れたら true。
// 候補が無ければ押せない。候補が 1 つでも、どのモードのどの画像かを見せてから選んでもらう。
bool SharedImageButton(const ShadingPanel::Scene& scene, int group, ShadeMode mode, int slot, std::string& value, float width) {
    const std::vector<SharedPick> picks = SharedPicks(scene.look, scene.ray, scene.alt, group, mode, SharedRole(mode, slot), value);
    char id[64];
    SDL_snprintf(id, sizeof id, "共有###shared%d_%d", static_cast<int>(mode), slot);
    ImGui::BeginDisabled(picks.empty());
    const bool open = mdsui::PillButton(id, {width, mdsui::Sc(22.0f)}, mdsui::Pill::Soft);
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("%s", SharedRole(mode, slot) < 0 ? "この欄は、ほかのモードと共有しません"
                                : picks.empty()         ? "ほかのモードの同じ欄に、別の画像が入っていません"
                                                        : "ほかのモードで、このグループの同じ欄に入れてある画像を使う");
    SDL_snprintf(id, sizeof id, "##sharedPopup%d_%d", static_cast<int>(mode), slot);
    if (open)
        ImGui::OpenPopup(id);
    bool changed = false;
    if (ImGui::BeginPopup(id)) {
        ImGui::TextDisabled("ほかのモードの画像を使う");
        for (std::size_t i = 0; i < picks.size(); ++i) {
            char line[600];
            SDL_snprintf(line, sizeof line, "%s:  %s##pick%d", ShadeModeName(picks[i].mode), picks[i].path.c_str(), static_cast<int>(i));
            if (ImGui::Selectable(line)) {
                value = picks[i].path;
                changed = true;
            }
        }
        ImGui::EndPopup();
    }
    return changed;
}
} // namespace

ShadingPanel::ShadingPanel()
    : dock_(mdsui::DockLayout({{"light", kLightHeight, 0.0f, kLightHeight},
                               {"group", 0.0f, 60.0f, 220.0f},
                               {"export", kExportHeight, 0.0f, kExportHeight},
                               {"values", 0.0f, 100.0f, 260.0f}},
                              mdsui::DockLayout::Right),
            {"照明", "グループと材質", "書き出し (MMD + MME)", "シェーディングの値"}) {
    dock_.Layout().Move(kCardLight, mdsui::DockLayout::Left, 0);
    dock_.Layout().Move(kCardGroups, mdsui::DockLayout::Left, 1);
    dock_.Layout().Move(kCardExport, mdsui::DockLayout::Left, 2);
    for (const SectionInfo& section : kSections)
        open_.push_back(section.open);
}

ShadingPanel::Events ShadingPanel::Draw(const Scene& scene) {
    Events events;
    scene_ = &scene;
    group_ = std::clamp(group_, 0, static_cast<int>(scene.look.groups.size()) - 1);
    modelPath_ = scene.modelPath;
    if (dock_.BeginCard(kCardLight))
        DrawLight(scene.light, scene.shadow, events);
    dock_.EndCard();
    if (dock_.BeginCard(kCardGroups))
        DrawGroups(scene, events);
    dock_.EndCard();
    if (dock_.BeginCard(kCardExport))
        DrawExport(scene, events);
    dock_.EndCard();
    if (dock_.BeginCard(kCardValues))
        DrawValues(scene, events);
    dock_.EndCard();
    return events;
}

void ShadingPanel::DrawLight(LightRig& light, SelfShadow& shadow, Events& events) {
    // 左に球（引くと回る）、右に数値。
    const float ball = mdsui::Sc(92.0f), gap = mdsui::Sc(12.0f);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("##lightBall", {ball, ball});
    if (ImGui::IsItemActive()) {
        const ImVec2 move = ImGui::GetIO().MouseDelta;
        if (move.x != 0.0f || move.y != 0.0f)
            light.Rotate(move.x / mdsui::Scale() * 1.2f, -move.y / mdsui::Scale() * 1.2f);
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        if (!ImGui::IsItemActive())
            ImGui::SetTooltip("引くと照明が回る。3D ビューでは、L を押しながら引く");
    }
    // 球: 光の来るほうを明るく。点は光の来る向き（モデルの正面から見た図。奥から来るときは輪）。
    const LightVector to = light.ToLight();
    const ImVec2 center(origin.x + ball * 0.5f, origin.y + ball * 0.5f);
    const float radius = ball * 0.5f - mdsui::Sc(4.0f);
    ImDrawList* list = ImGui::GetWindowDrawList();
    list->AddCircleFilled(center, radius, mdsui::Contrast(mdsui::color::kWell, 0.45f), 48);
    for (int i = 1; i <= 14; ++i) { // 明るいほうへずらしながら小さい円を重ねて、丸く見せる
        const float t = static_cast<float>(i) / 14.0f;
        const float front = std::max(0.0f, -to.z); // 奥から来る光では、表はほとんど照らされない
        const float shift = radius * 0.42f * t;
        const ImU32 shade = mdsui::Mix(mdsui::Contrast(mdsui::color::kWell, 0.45f), mdsui::color::kWell,
                                       t * (0.25f + 0.75f * front));
        list->AddCircleFilled({center.x + to.x * shift, center.y - to.y * shift}, radius * (1.0f - 0.62f * t), shade, 40);
    }
    list->AddCircle(center, radius, mdsui::Contrast(mdsui::color::kWell, 0.25f), 48, mdsui::Sc(1.0f));
    const ImVec2 dot(center.x + to.x * radius * 0.92f, center.y - to.y * radius * 0.92f);
    if (to.z <= 0.0f)
        list->AddCircleFilled(dot, mdsui::Sc(6.0f), mdsui::color::kAccent, 20);
    else
        list->AddCircle(dot, mdsui::Sc(5.0f), mdsui::color::kAccent, 20, mdsui::Sc(2.0f));
    ImGui::SameLine(0.0f, gap);
    ImGui::BeginGroup();
    const float width = ImGui::GetContentRegionAvail().x, label = mdsui::Sc(44.0f);
    float yaw = light.Yaw(), pitch = light.Pitch();
    bool turned = false;
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("横");
    ImGui::SameLine(label); // グループの中なので、グループの左端から数える
    ImGui::SetNextItemWidth(width - label);
    static const LightRig kDefaultLight;
    const float yawFirst = kDefaultLight.Yaw(), pitchFirst = kDefaultLight.Pitch();
    turned |= mdsui::SliderFloat("##lightYaw", &yaw, -180.0f, 180.0f, "%.0f°");
    turned |= mdsui::ValueMenu("##lightYaw", &yaw, 1, -180.0f, 180.0f, &yawFirst);
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("高さ");
    ImGui::SameLine(label); // グループの中なので、グループの左端から数える
    ImGui::SetNextItemWidth(width - label);
    turned |= mdsui::SliderFloat("##lightPitch", &pitch, -89.0f, 89.0f, "%.0f°");
    turned |= mdsui::ValueMenu("##lightPitch", &pitch, 1, -89.0f, 89.0f, &pitchFirst);
    if (turned)
        light.Set(yaw, pitch);
    if (mdsui::PillButton("既定に戻す###lightReset", {width, mdsui::Sc(26.0f)}, mdsui::Pill::Soft))
        light.Reset();
    ImGui::EndGroup();

    mdsui::Check("自動で回す", &light.spinning);
    ImGui::SameLine(0.0f, gap);
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
    ImGui::BeginDisabled(!light.spinning);
    mdsui::SliderFloat("##lightSpin", &light.spinDegreesPerSecond, -180.0f, 180.0f, "1 秒に %.0f°");
    mdsui::ValueMenu("##lightSpin", &light.spinDegreesPerSecond, 1, -180.0f, 180.0f, &kDefaultLight.spinDegreesPerSecond);
    ImGui::EndDisabled();
    // セルフシャドウ（MMD の「セルフ影操作」と同じ並び）。
    static const char* const kModes[] = {"影なし", "モード 1", "モード 2"};
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("セルフ影");
    ImGui::SameLine(0.0f, gap);
    ImGui::SetNextItemWidth(mdsui::Sc(92.0f));
    if (ImGui::BeginCombo("##selfShadowMode", kModes[shadow.mode])) {
        for (int i = 0; i < 3; ++i)
            if (ImGui::Selectable(kModes[i], i == shadow.mode)) {
                shadow.SetMode(i);
                events.shadowChanged = true;
            }
        ImGui::EndCombo();
    }
    ImGui::SameLine(0.0f, gap);
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
    ImGui::BeginDisabled(!shadow.On());
    int range = shadow.range;
    bool ranged = mdsui::SliderInt("##selfShadowRange", &range, 0, SelfShadow::kMaxRange, "影範囲 %d");
    float rangeValue = static_cast<float>(range);
    static const float kRangeFirst = static_cast<float>(SelfShadow().range);
    if (mdsui::ValueMenu("##selfShadowRange", &rangeValue, 1, 0.0f, static_cast<float>(SelfShadow::kMaxRange), &kRangeFirst)) {
        range = static_cast<int>(rangeValue + 0.5f);
        ranged = true;
    }
    if (ranged) {
        shadow.SetRange(range);
        events.shadowChanged = true;
    }
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("MMD の「セルフ影操作」の影範囲と同じ。大きいほど、近くの影が細かい（MMD の既定は 8875）");
    const LightVector mmd = light.MmdValues();
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("MMD の照明の値:  X %+.2f   Y %+.2f   Z %+.2f", mmd.x, mmd.y, mmd.z);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("MMD の「照明操作」の X・Y・Z のつまみをこの値に合わせると、同じ向きになる\n（照明の向きは .fx には入らない）");
}

void ShadingPanel::DrawGroups(const Scene& scene, Events& events) {
    Look& look = scene.look;
    events.lookChanged |= mdsui::Check("調整した見た目で描く", &look.enabled);
    const float cardWidth = ImGui::GetContentRegionAvail().x;
    const float small = mdsui::Sc(44.0f), gap = mdsui::Sc(6.0f);
    ImGui::SetNextItemWidth(cardWidth - 2.0f * (small + gap));
    char label[360];
    SDL_snprintf(label, sizeof label, "%d: %s", group_, look.groups[group_].name.c_str());
    if (ImGui::BeginCombo("##lookGroup", label)) {
        for (int i = 0; i < static_cast<int>(look.groups.size()); ++i) {
            SDL_snprintf(label, sizeof label, "%d: %s###lookGroup%d", i, look.groups[i].name.c_str(), i);
            if (ImGui::Selectable(label, i == group_))
                group_ = i;
        }
        ImGui::EndCombo();
    }
    ImGui::SameLine(0.0f, gap);
    // 足すときは、いま開いているグループの値を写す（少しだけ変えた組を作りやすいように）。
    if (mdsui::PillButton("足す###lookAdd", {small, mdsui::Sc(24.0f)}, mdsui::Pill::Soft)) {
        LookGroup added = look.groups[group_];
        char name[32];
        SDL_snprintf(name, sizeof name, "グループ %d", static_cast<int>(look.groups.size()));
        added.name = name;
        look.groups.push_back(added);
        // ray モードの値も、同じように写す。
        const RayMaterial rayAdded = scene.ray.Get(group_);
        scene.ray.For(static_cast<int>(look.groups.size()) - 1) = rayAdded;
        events.rayChanged = true;
        if (!scene.alt.groups.empty()) { // AlternativeFull モードを使っているときだけ
            const AltMaterial altAdded = scene.alt.Get(group_);
            scene.alt.For(static_cast<int>(look.groups.size()) - 1) = altAdded;
            events.altChanged = true;
        }
        group_ = static_cast<int>(look.groups.size()) - 1;
        events.lookChanged = true;
    }
    ImGui::SameLine(0.0f, gap);
    ImGui::BeginDisabled(group_ == 0); // 既定は消せない
    if (mdsui::PillButton("消す###lookRemove", {small, mdsui::Sc(24.0f)}, mdsui::Pill::Soft)) {
        look.RemoveGroup(group_);
        scene.ray.Remove(group_);
        events.rayChanged = true;
        if (!scene.alt.groups.empty()) {
            scene.alt.Remove(group_);
            events.altChanged = true;
        }
        group_ = std::min(group_, static_cast<int>(look.groups.size()) - 1);
        events.lookChanged = true;
    }
    ImGui::EndDisabled();
    LookGroup& group = look.groups[group_];
    if (group_ != 0) {
        char buffer[128];
        SDL_strlcpy(buffer, group.name.c_str(), sizeof buffer);
        const float start = ImGui::GetCursorPosX(), width = mdsui::Sc(44.0f);
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("名前");
        ImGui::SameLine(start + width);
        ImGui::SetNextItemWidth(cardWidth - width);
        if (ImGui::InputText("##lookName", buffer, sizeof buffer)) {
            group.name = buffer;
            events.lookChanged = true;
        }
    }
    // 開いているグループの材質だけを見せる（もう一度押すと、全部に戻る）。隠した材質があれば、全部に戻すボタンも出す。
    MaterialView& view = scene.view;
    std::vector<int> members;
    for (int i = 0; i < static_cast<int>(scene.materials.size()); ++i)
        if (look.GroupOf(i) == group_)
            members.push_back(i);
    const int hiddenCount = view.HiddenCount();
    const float half = std::floor((cardWidth - gap) * 0.5f);
    const bool only = !members.empty() && view.IsOnly(members);
    ImGui::BeginDisabled(members.empty());
    if (mdsui::PillButton(only ? "グループだけ表示をやめる###lookOnly" : "このグループだけ表示###lookOnly", {half, mdsui::Sc(24.0f)},
                          mdsui::Pill::Soft)) {
        if (only)
            view.ShowAll();
        else
            view.Only(members);
    }
    ImGui::EndDisabled();
    ImGui::SameLine(0.0f, gap);
    ImGui::BeginDisabled(hiddenCount == 0);
    char all[64];
    if (hiddenCount == 0)
        SDL_snprintf(all, sizeof all, "全部表示###lookShowAll");
    else
        SDL_snprintf(all, sizeof all, "全部表示（%d 個が非表示）###lookShowAll", hiddenCount);
    if (mdsui::PillButton(all, {half, mdsui::Sc(24.0f)}, mdsui::Pill::Soft))
        view.ShowAll();
    ImGui::EndDisabled();
    ImGui::TextDisabled("材質（押すと「%s」へ入れる。目の印で表示・非表示）", group.name.c_str());
    if (mdsui::BeginWell("##lookMaterials", {0.0f, 0.0f})) {
        const bool named = scene.materialNames.size() == scene.materials.size();
        for (int i = 0; i < static_cast<int>(scene.materials.size()); ++i) {
            const std::string& texture = scene.materials[i].texturePath;
            const char* textureName = texture.empty() ? "（テクスチャなし）" : BaseName(texture);
            const bool hasName = named && !scene.materialNames[i].empty();
            const int of = look.GroupOf(i);
            SDL_snprintf(label, sizeof label, "%3d  [%s]  %s###lookMaterial%d", i, look.groups[of].name.c_str(),
                         hasName ? scene.materialNames[i].c_str() : textureName, i);
            // 目の印: 表示・非表示（ビューアの中だけ。書き出しには入らない）。Alt を押しながらなら、これだけ表示。
            bool shown = view.Shown(i);
            char eye[32];
            SDL_snprintf(eye, sizeof eye, "##lookEye%d", i);
            if (mdsui::EyeToggle(eye, &shown)) {
                if (!ImGui::GetIO().KeyAlt)
                    view.Set(i, shown);
                else if (view.IsOnly({i}))
                    view.ShowAll();
                else
                    view.Only({i});
            }
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("この材質の表示・非表示（Alt を押しながらで、これだけ表示）\nビューアの中だけで、書き出しには入りません");
            ImGui::SameLine(0.0f, 0.0f);
            if (mdsui::ListRow(label, of == group_, !view.Shown(i))) {
                look.Assign(i, of == group_ ? 0 : group_);
                events.lookChanged = true;
            }
            if (hasName && ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", textureName);
            char menu[32];
            SDL_snprintf(menu, sizeof menu, "##lookMaterialMenu%d", i);
            if (ImGui::BeginPopupContextItem(menu)) {
                if (ImGui::MenuItem(view.Shown(i) ? "この材質を隠す" : "この材質を表示"))
                    view.Set(i, !view.Shown(i));
                if (ImGui::MenuItem("この材質だけ表示"))
                    view.Only({i});
                if (ImGui::MenuItem("全部表示", nullptr, false, view.HiddenCount() != 0))
                    view.ShowAll();
                ImGui::EndPopup();
            }
        }
    }
    mdsui::EndWell();
}

void ShadingPanel::DrawExport(const Scene& scene, Events& events) {
    const float width = ImGui::GetContentRegionAvail().x, gap = mdsui::Sc(6.0f);
    const float half = std::floor((width - gap) * 0.5f);
    ImGui::TextDisabled("%s", BaseName(scene.modelPath));
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", scene.modelPath.c_str());
    if (mdsui::PillButton("このモデルの隣へ###exportHere", {half, mdsui::Sc(28.0f)}, mdsui::Pill::Primary))
        events.exportHere = true;
    ImGui::SameLine(0.0f, gap);
    if (mdsui::PillButton("場所を選ぶ...###exportAs", {half, mdsui::Sc(28.0f)}, mdsui::Pill::Soft))
        events.exportAs = true;
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("MMD で使うモデル（.pmx）を選ぶと、その隣へ書き出す");
    ImGui::PushTextWrapPos(0.0f);
    const bool altOn = scene.alt.enabled && scene.altAvailable; // AlternativeFull モードでは、その .fx を書く
    const std::string& message = altOn ? scene.altMessage : scene.exportMessage;
    if (message.empty())
        ImGui::TextDisabled("%s", altOn ? "モデルの隣に .emd、alt フォルダに AlternativeFull の .fx ができる" : "モデルの隣に .emd、fx フォルダに .fx ができる");
    else
        ImGui::TextUnformatted(message.c_str());
    ImGui::PopTextWrapPos();
}

// 直前に描いた物の右クリックのメニュー: fields の値をコピー・貼り付け・既定に戻す。
// コピーした値は文字でクリップボードに入るので、ほかのグループやほかのモードへも貼れる。
void ShadingPanel::ClipMenu(const char* id, LookGroup& group, const std::vector<int>& fields, const char* copy,
                            const char* paste, Events& events) {
    mdsui::MenuItems items;
    items.copy = [&] { return LookToText(group, fields); };
    items.canPaste = [&](const std::string& text) { return LookCanPaste(text, fields); };
    items.paste = [&](const std::string& text) {
        const bool empty = fields.size() == 1 && fields[0] < 0 && group.text[~fields[0]].empty();
        const bool changed = LookFromText(group, text, fields);
        if (changed && empty && LookTextAt(~fields[0]).image)
            PrepareForImage(group, ~fields[0]);
        return changed;
    };
    items.reset = [&] { return ResetLook(group, fields); };
    items.copyLabel = copy;
    items.pasteLabel = paste;
    char slider[32] = "";
    if (fields.size() == 1 && fields[0] >= 0 && LookFieldAt(fields[0]).kind == 'f')
        SDL_snprintf(slider, sizeof slider, "##look%d", fields[0]);
    items.sliderId = slider;
    events.lookChanged |= mdsui::Menu(id, items);
}

// 開いているグループの値を、丸ごとコピー・貼り付け（どのモードでも同じ場所に出す）。
void ShadingPanel::DrawGroupClip(const Scene& scene, Events& events) {
    const bool ray = scene.ray.enabled && scene.rayAvailable, alt = !ray && scene.alt.enabled && scene.altAvailable;
    LookGroup& group = scene.look.groups[group_];
    const float gap = mdsui::Sc(6.0f), half = std::floor((ImGui::GetContentRegionAvail().x - gap) * 0.5f);
    if (mdsui::PillButton("全部の値をコピー###groupCopy", {half, mdsui::Sc(24.0f)}, mdsui::Pill::Soft))
        ImGui::SetClipboardText((ray ? RayToText(scene.ray.Get(group_)) : alt ? AltToText(scene.alt.Get(group_), -1) : LookToText(group, AllLookFields())).c_str());
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("このグループの値を全部コピーする。ほかのグループを開いて貼り付ける（別のモデルでもよい）");
    ImGui::SameLine(0.0f, gap);
    const bool pasted = mdsui::PillButton("貼り付け###groupPaste", {half, mdsui::Sc(24.0f)}, mdsui::Pill::Soft);
    // クリップボードは、押したときと、重ねたときだけ読む（毎フレーム読むと、ほかのアプリのコピーの邪魔になる）。
    const bool began = ImGui::IsItemHovered() && !groupPasteHovered_;
    groupPasteHovered_ = ImGui::IsItemHovered();
    if (pasted || began) {
        const char* clip = ImGui::GetClipboardText();
        const std::string text = clip != nullptr ? clip : "";
        groupCanPaste_ = text.find('\n') != std::string::npos &&
                         (ray ? RayCanPaste(text) : alt ? AltCanPaste(text, -1) : LookCanPaste(text, AllLookFields()));
        if (pasted && groupCanPaste_) {
            if (ray)
                events.rayChanged |= RayFromText(scene.ray.For(group_), text);
            else if (alt)
                events.altChanged |= AltFromText(scene.alt.For(group_), text, -1);
            else
                events.lookChanged |= LookFromText(group, text, AllLookFields());
        }
    }
    if (groupPasteHovered_)
        ImGui::SetTooltip("%s", groupCanPaste_ ? "コピーした値を、このグループへ入れる" : "貼り付けられる値が、コピーされていません");
}

// 折りたたみの見出し。開いていれば true。
bool ShadingPanel::Section(int index, const char* label, bool changed, Events& events) {
    ImGui::PushID(index);
    const float height = mdsui::Sc(26.0f), width = ImGui::GetContentRegionAvail().x;
    const ImVec2 at = ImGui::GetCursorScreenPos();
    if (ImGui::InvisibleButton("##section", {width, height})) {
        open_[index] = !open_[index];
        events.layoutChanged = true;
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("右クリックで、この見出しの値をまとめてコピー・貼り付け・既定に戻す");
    ImDrawList* list = ImGui::GetWindowDrawList();
    list->AddRectFilled(at, {at.x + width, at.y + height},
                        mdsui::Contrast(mdsui::color::kWell, ImGui::IsItemHovered() ? 0.12f : 0.06f),
                        mdsui::Sc(mdsui::kWellRadius));
    const float s = mdsui::Sc(4.0f);
    const ImVec2 c(at.x + mdsui::Sc(13.0f), at.y + height * 0.5f);
    if (open_[index])
        list->AddTriangleFilled({c.x - s, c.y - s * 0.6f}, {c.x + s, c.y - s * 0.6f}, {c.x, c.y + s * 0.8f},
                                mdsui::color::kInk);
    else
        list->AddTriangleFilled({c.x - s * 0.6f, c.y - s}, {c.x + s * 0.8f, c.y}, {c.x - s * 0.6f, c.y + s},
                                mdsui::color::kInk);
    if (mdsui::TitleFont() != nullptr)
        ImGui::PushFont(mdsui::TitleFont());
    const ImVec2 text = ImGui::CalcTextSize(label);
    list->AddText({at.x + mdsui::Sc(24.0f), at.y + (height - text.y) * 0.5f}, mdsui::color::kInk, label);
    if (changed) // 既定から変えた項目がある見出しに、点を付ける
        list->AddCircleFilled({at.x + width - mdsui::Sc(14.0f), c.y}, mdsui::Sc(3.5f), mdsui::color::kAccent, 16);
    if (mdsui::TitleFont() != nullptr)
        ImGui::PopFont();
    ImGui::PopID();
    return open_[index];
}

void ShadingPanel::DrawField(LookGroup& group, int field, float full, float labelWidth, Events& events) {
    const LookFieldInfo& info = LookFieldAt(field);
    float* v = group.value[field];
    char id[96];
    if (info.kind == 'b') {
        bool on = v[0] > 0.5f;
        SDL_snprintf(id, sizeof id, "%s###look%d", info.label, field);
        if (mdsui::Check(id, &on)) {
            v[0] = on ? 1.0f : 0.0f;
            events.lookChanged = true;
            // 影の板は、描いてある場所にそのまま影を出すもの。ずらす量が既定のままなら、0 にする。
            if (on && field == kLookFakeHide)
                for (int shift : {kLookFakeOffset, kLookFakeX})
                    if (!Changed(group, shift))
                        group.value[shift][0] = 0.0f;
        }
        if (ImGui::IsItemHovered() && TipFor(info.key) != nullptr)
            ImGui::SetTooltip("%s", TipFor(info.key));
        return;
    }
    char label[96];
    SDL_snprintf(label, sizeof label, "%s", info.label);
    RowLabel(label, labelWidth, TipFor(info.key));
    ImGui::SetNextItemWidth(full - labelWidth);
    SDL_snprintf(id, sizeof id, "##look%d", field);
    if (info.kind == 'c') {
        events.lookChanged |= ImGui::ColorEdit3(id, v, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoOptions);
    } else if (info.kind == 'i') {
        // 選ぶものは | 区切り。
        const std::string all = info.choices;
        std::vector<std::string> names;
        for (std::size_t at = 0; at <= all.size();) {
            std::size_t end = all.find('|', at);
            if (end == std::string::npos)
                end = all.size();
            names.push_back(all.substr(at, end - at));
            at = end + 1;
        }
        const int now = std::clamp(static_cast<int>(v[0]), 0, static_cast<int>(names.size()) - 1);
        if (ImGui::BeginCombo(id, names[now].c_str())) {
            for (int n = 0; n < static_cast<int>(names.size()); ++n)
                if (ImGui::Selectable(names[n].c_str(), n == now)) {
                    v[0] = static_cast<float>(n);
                    events.lookChanged = true;
                }
            ImGui::EndCombo();
        }
    } else {
        const char* format = info.max <= 0.5f ? "%.3f" : info.max >= 64.0f ? "%.0f" : "%.2f";
        events.lookChanged |= mdsui::SliderFloat(id, v, info.min, info.max, format);
    }
}

void ShadingPanel::DrawText(LookGroup& group, int text, float full, float labelWidth, Events& events) {
    const LookTextInfo& info = LookTextAt(text);
    std::string& value = group.text[text];
    // 画像が見つからないときは、名前に印を付ける（絵には入らない）。
    const bool missing = info.image && !value.empty() &&
                         !SDL_GetPathInfo(LookImagePath(modelPath_, value).c_str(), nullptr);
    char label[96];
    SDL_snprintf(label, sizeof label, missing ? "%s（無い）" : "%s", info.label);
    RowLabel(label, labelWidth, missing ? "この画像が見つからない。fx フォルダから見た場所で書く" : TipFor(info.key));
    char id[64], buffer[260];
    SDL_snprintf(id, sizeof id, "##lookText%d", text);
    SDL_strlcpy(buffer, value.c_str(), sizeof buffer);
    const float button = info.image ? mdsui::Sc(52.0f) : 0.0f, gap = info.image ? mdsui::Sc(4.0f) : 0.0f;
    const bool shared = scene_ != nullptr && SharedRole(ShadeMode::Look, text) >= 0;
    ImGui::SetNextItemWidth(full - labelWidth - (button + gap) * (shared ? 2.0f : 1.0f));
    if (ImGui::InputText(id, buffer, sizeof buffer)) {
        if (value.empty() && buffer[0] != 0)
            PrepareForImage(group, text);
        value = buffer;
        events.lookChanged = true;
    }
    if (!info.image)
        return;
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", value.empty() ? "fx フォルダから見た場所（例: ../tex/絵.png）" : value.c_str());
    ImGui::SameLine(0.0f, gap);
    SDL_snprintf(id, sizeof id, "選ぶ###lookPick%d", text);
    if (mdsui::PillButton(id, {button, mdsui::Sc(22.0f)}, mdsui::Pill::Soft)) {
        imageGroup_ = group_;
        imageText_ = text;
        events.pickImage = true;
    }
    if (shared) {
        ImGui::SameLine(0.0f, gap);
        const bool wasEmpty = value.empty();
        if (SharedImageButton(*scene_, group_, ShadeMode::Look, text, value, button)) {
            if (wasEmpty)
                PrepareForImage(group, text);
            events.lookChanged = true;
        }
    }
}

bool ShadingPanel::SetImage(Look& look, const std::string& image) {
    if (imageText_ < 0 || imageGroup_ >= static_cast<int>(look.groups.size()))
        return false;
    look.groups[imageGroup_].text[imageText_] = image;
    PrepareForImage(look.groups[imageGroup_], imageText_);
    look.enabled = true;
    imageText_ = -1;
    return true;
}

// 素材のひな形: 質感の項目を既定に戻してから、その素材の値を入れる（画像・陰影・輪郭線などは変えない）。
void ShadingPanel::DrawPresets(const Scene& scene, LookGroup& group, Events& events) {
    const float width = ImGui::GetContentRegionAvail().x;
    ImGui::SetNextItemWidth(width);
    if (ImGui::BeginCombo("##lookPreset", "素材のひな形を入れる...", ImGuiComboFlags_HeightLarge)) {
        for (const PresetInfo& preset : kPresets)
            if (ImGui::Selectable(preset.name)) {
                for (int i = 0; i < kLookFieldCount; ++i)
                    if (LookFieldAt(i).surface)
                        std::copy(LookFieldAt(i).initial, LookFieldAt(i).initial + 3, group.value[i]);
                for (const PresetValue& value : preset.values)
                    std::copy(value.value, value.value + 3, group.value[value.field]);
                // 瞳のひな形は、瞳の場所が合っていないと絵が崩れるので、続けて合わせる。
                if (std::any_of(preset.values.begin(), preset.values.end(),
                                [](const PresetValue& v) { return v.field == kLookEyeParallax; }))
                    FitEye(scene, group);
                events.lookChanged = true;
            }
        ImGui::EndCombo();
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("質感の値を既定に戻してから、その素材の値を入れる。\n画像・陰影・リム・輪郭線・前髪の値は変わらない");
}

void ShadingPanel::DrawValues(const Scene& scene, Events& events) {
    Look& look = scene.look;
    LookGroup& group = look.groups[group_];
    ImGui::TextDisabled("%d: %s", group_, group.name.c_str());
    // ray モード: ray-mmd と同じ見え方で描いて、その材質の値を詰める。入れている間は、下の値はこちらに替わる。
    ImGui::BeginDisabled(!scene.rayAvailable);
    if (mdsui::Check("ray-mmd モード###rayOn", &scene.ray.enabled)) {
        events.rayChanged = true;
        if (scene.ray.enabled && scene.alt.enabled) {
            scene.alt.enabled = false;
            events.altChanged = true;
        }
    }
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip(scene.rayAvailable ? "ray-mmd と同じ見え方（空の明かり・金属・つや）で描いて、ray-mmd 用の材質の値を決める"
                                             : "この環境では、まだ使えない");
    // AlternativeFull モード: AlternativeFull と同じ見え方で描いて、その .fx の値を決める。
    ImGui::BeginDisabled(!scene.altAvailable);
    if (mdsui::Check("AlternativeFull モード###altOn", &scene.alt.enabled)) {
        events.altChanged = true;
        if (scene.ray.enabled && scene.alt.enabled) {
            scene.ray.enabled = false;
            events.rayChanged = true;
        }
    }
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip(scene.altAvailable ? "AlternativeFull と同じ見え方で描いて、その .fx の値を決める（設定ツールと同じ項目）" : "この環境では、まだ使えない");
    const bool lookBefore = events.lookChanged;
    events.lookChanged = false;
    DrawGroupClip(scene, events);
    look.enabled = look.enabled || events.lookChanged; // 貼り付けたら、調整した見た目に替える
    events.lookChanged = events.lookChanged || lookBefore;
    if (scene.ray.enabled && scene.rayAvailable) {
        DrawRay(scene, events);
        return;
    }
    if (scene.alt.enabled && scene.altAvailable) {
        DrawAlt(scene, events);
        return;
    }
    // 切ったままだと、値を変えても絵が変わらず「効かない」ように見える。切れていることを書いておき、
    // 値を変えたら入れる（見比べたいときは、左の「調整した見た目で描く」でまた切れる）。
    if (!look.enabled)
        ImGui::TextWrapped("いまは元の見た目で描いています。値を変えると、調整した見た目に替わります。");
    // 材質の入っていないグループでは、何を変えても絵が変わらない。
    bool any = false;
    for (int i = 0; i < static_cast<int>(scene.materials.size()) && !any; ++i)
        any = look.GroupOf(i) == group_;
    if (!any)
        ImGui::TextWrapped("このグループには、材質が入っていません（値を変えても絵は変わりません）。左の一覧で材質を押して入れてください。");
    const bool before = events.lookChanged;
    events.lookChanged = false;
    DrawPresets(scene, group, events);
    DrawSections(scene, group, events);
    look.enabled = look.enabled || events.lookChanged;
    events.lookChanged = events.lookChanged || before;
}

// ray モードの値: 場面（ray-mmd の場所・空・露出など）と、開いているグループの材質。
void ShadingPanel::DrawRay(const Scene& scene, Events& events) {
    RayLook& ray = scene.ray;
    if (!mdsui::BeginWell("##rayValues", {0.0f, 0.0f})) {
        mdsui::EndWell();
        return;
    }
    const float full = ImGui::GetContentRegionAvail().x;
    const float labelWidth = std::min(mdsui::Sc(150.0f), full * 0.48f);
    // 既定の値: 場面か材質の、同じ場所にある値。
    static const RayMaterial kMaterialFirst;
    static const RayScene kSceneFirst;
    const auto initialOf = [&](const float* value) -> const float* {
        const char* at = reinterpret_cast<const char*>(value);
        const auto inside = [at](const void* base, std::size_t size) {
            return at >= static_cast<const char*>(base) && at < static_cast<const char*>(base) + size;
        };
        if (inside(&ray.scene, sizeof ray.scene))
            return reinterpret_cast<const float*>(reinterpret_cast<const char*>(&kSceneFirst) + (at - reinterpret_cast<const char*>(&ray.scene)));
        const RayMaterial& mine = ray.For(group_);
        if (inside(&mine, sizeof mine))
            return reinterpret_cast<const float*>(reinterpret_cast<const char*>(&kMaterialFirst) + (at - reinterpret_cast<const char*>(&mine)));
        return nullptr;
    };
    const auto slider = [&](const char* label, const char* tip, const char* id, float* value, float low, float high) {
        ImGui::BeginGroup();
        RowLabel(label, labelWidth, tip);
        ImGui::SetNextItemWidth(full - labelWidth);
        if (mdsui::SliderFloat(id, value, low, high, "%.2f"))
            events.rayChanged = true;
        ImGui::EndGroup();
        events.rayChanged |= mdsui::ValueMenu(id, value, 1, low, high, initialOf(value));
    };
    // 選ぶ項目（番号）・入切の、直前に描いた物のメニュー。
    const auto choice = [&](const char* id, int* value, int count) {
        float number = static_cast<float>(*value);
        if (mdsui::ValueMenu(id, &number, 1, 0.0f, static_cast<float>(count - 1), nullptr, false)) {
            *value = static_cast<int>(number + 0.5f);
            events.rayChanged = true;
        }
    };
    const auto color = [&](const char* label, const char* tip, const char* id, float* value) {
        ImGui::BeginGroup();
        RowLabel(label, labelWidth, tip);
        ImGui::SetNextItemWidth(full - labelWidth);
        if (ImGui::ColorEdit3(id, value, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoOptions))
            events.rayChanged = true;
        ImGui::EndGroup();
        events.rayChanged |= mdsui::ValueMenu(id, value, 3, 0.0f, 1.0f, initialOf(value));
    };

    ImGui::TextDisabled("場面");
    char buffer[520];
    SDL_strlcpy(buffer, ray.root.c_str(), sizeof buffer);
    RowLabel("ray-mmd のフォルダ", labelWidth, "ray.x のあるフォルダ。空の画像を、ここの Skybox から読む（ビューアには入っていない）");
    ImGui::SetNextItemWidth(full - labelWidth);
    if (ImGui::InputText("##rayRoot", buffer, sizeof buffer)) {
        ray.root = buffer;
        events.rayChanged = true;
    }
    events.rayChanged |= mdsui::TextMenu("##rayRoot", &ray.root);
    if (skyRoot_ != ray.root) {
        skyRoot_ = ray.root;
        skies_ = ListRaySkies(ray.root);
    }
    RowLabel("空", labelWidth, "ray-mmd の Skybox のフォルダ。MMD でも同じ空（Sky with box.pmx）を読み込むと、同じ明かりになる");
    ImGui::SetNextItemWidth(full - labelWidth);
    if (ImGui::BeginCombo("##raySky", ray.sky.c_str())) {
        for (const std::string& name : skies_)
            if (ImGui::Selectable(name.c_str(), name == ray.sky)) {
                ray.sky = name;
                events.rayChanged = true;
            }
        if (skies_.empty())
            ImGui::TextDisabled("（空の画像が見つからない）");
        ImGui::EndCombo();
    }
    events.rayChanged |= mdsui::TextMenu("##raySky", &ray.sky);
    slider("Exposure", "露出。ray_controller の Exposure+・-（既定 2）", "##rayExposure", &ray.scene.exposure, 0.0f, 8.0f);
    slider("SunLight", "照明の強さ。ray_controller の SunLight+・-（既定 1）", "##raySun", &ray.scene.sunIntensity, 0.0f, 10.0f);
    slider("EnvDiffLight", "空の明かり。空のモデルの EnvDiffLight+・-（既定 1）", "##rayEnvDiffuse", &ray.scene.envDiffuse, 0.0f, 6.28f);
    slider("EnvSpecLight", "空の映り込み。空のモデルの EnvSpecLight+・-（既定 1）", "##rayEnvSpecular", &ray.scene.envSpecular, 0.0f, 6.28f);
    color("SunShadow", "影に足す色。ray_controller の SunShadowR+・G+・B+。影の所に、この色（の 2 乗）を足す。黒なら足さない", "##rayShadowColor",
          ray.scene.shadowColor);
    if (!scene.rayMessage.empty()) {
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextUnformatted(scene.rayMessage.c_str());
        ImGui::PopTextWrapPos();
    }

    ImGui::Spacing();
    ImGui::TextDisabled("材質（%d: %s）", group_, scene.look.groups[group_].name.c_str());
    RayMaterial& m = ray.For(group_);
    int now = 0;
    for (int i = 0; i < kRayKindCount; ++i)
        if (kRayKinds[i].id == m.kind)
            now = i;
    if (mdsui::PillButton("材質の .fx から値を読む...###rayReadFx", {full, mdsui::Sc(24.0f)}, mdsui::Pill::Soft))
        events.rayPickFx = true;
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("手持ちの ray-mmd の材質（Toon_SKIN.fx など）を選ぶと、その値と画像の設定を、このグループへ読み込む");
    RowLabel("CUSTOM_ENABLE", labelWidth, "質感の種類。種類ごとに customA・customB の意味が変わる。\n"
                                       "セルとトーンは、ray.conf の TOON_ENABLE が 1 か 2 のときに効く");
    ImGui::SetNextItemWidth(full - labelWidth);
    if (ImGui::BeginCombo("##rayKind", kRayKinds[now].label)) {
        for (int i = 0; i < kRayKindCount; ++i)
            if (ImGui::Selectable(kRayKinds[i].label, i == now)) {
                // 種類を替えたら、その種類で絵が出る値を入れる（値 A・B の意味が、種類ごとに違うため）。
                if (m.kind != kRayKinds[i].id)
                    SetRayKind(m, kRayKinds[i].id);
                events.rayChanged = true;
            }
        ImGui::EndCombo();
    }
    {
        int kind = now;
        choice("##rayKind", &kind, kRayKindCount);
        if (kind != now)
            SetRayKind(m, kRayKinds[kind].id);
    }
    RowLabel("影を落とす", labelWidth,
             "このグループが、ほかの物へ影を落とすか。切ると、顔を SDF の影だけにできる（顔と前髪で切る）。\n"
             "MMD では .fx では決められないので、書き出した 割り当て.txt のとおりに、PSSM1〜4 タブでチェックを外す");
    if (ImGui::Checkbox("##rayCast", &m.castShadow))
        events.rayChanged = true;
    events.rayChanged |= mdsui::ValueMenu("##rayCast", &m.castShadow, &kMaterialFirst.castShadow);
    {
        // MME の Main タブに当てる .fx。ふつうは main.fx。透明な所の扱いが違うので、ビューアの絵も変わる。
        const int main = std::min(std::max(m.mainFx, 0), kRayMainCount - 1);
        RowLabel("Main", labelWidth, "MME の Main タブに当てる、ray-mmd の Main フォルダの .fx。ふつうは main.fx。\n"
                                     "透明な所の扱いが違う。.pmm を作ると、材質ごとにこれを割り当てる");
        ImGui::SetNextItemWidth(full - labelWidth);
        if (ImGui::BeginCombo("##rayMain", kRayMains[main].file)) {
            for (int i = 0; i < kRayMainCount; ++i) {
                if (ImGui::Selectable(kRayMains[i].file, i == main)) {
                    m.mainFx = i;
                    events.rayChanged = true;
                }
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s", kRayMains[i].tip);
            }
            ImGui::EndCombo();
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", kRayMains[main].tip);
        choice("##rayMain", &m.mainFx, kRayMainCount);
    }
    color("albedo", "色に掛ける値。テクスチャの色に、この色を掛ける", "##rayAlbedo", m.albedo);
    slider("smoothness",
           "なめらかさ。0 でざらざら、1 でつるつる（映り込みがくっきりする）。画像があるときは、その倍率", "##raySmoothness",
           &m.smoothness, 0.0f, 1.0f);
    slider("metalness",
           "金属らしさ。1 で金属（色が、そのまま映り込みの色になる）。画像があるときは、その倍率", "##rayMetalness", &m.metalness,
           0.0f, 1.0f);
    slider("specular", "反射の強さ。0.5 がふつう", "##raySpecular", &m.specular, 0.0f, 1.0f);
    // 種類ごとの値の名前。
    const char* nameA = "質感の種類ごとに意味が違う値";
    const char* nameB = "質感の種類ごとに意味が違う色";
    switch (m.kind) {
    case 1: case 7: nameA = "曲率（透け方）"; nameB = "透ける色"; break;
    case 3: nameA = "つやの伸び"; nameB = "つやのずれ（赤の値だけ使う）"; break;
    case 4: nameA = "屈折"; nameB = "透ける光の色"; break;
    case 5: nameA = "つや（布）の割合"; nameB = "つやの色"; break;
    case 6: nameA = "コートのなめらかさ"; break;
    case 8: nameA = "影の境目"; nameB = "影の色"; break;
    case 9: nameA = "影のかたさ"; nameB = "影の色"; break;
    default: break;
    }
    if (m.kind != 0 && m.kind != 2) {
        slider("customA", nameA, "##rayCustomA", &m.customA, 0.0f, 1.0f);
        if (m.kind != 6)
            color("customB", nameB, "##rayCustomB", m.customB);
    }
    color("emissive", "光る色。黒なら光らない", "##rayEmissive", m.emissive);
    slider("emissiveIntensity", "光る強さ（emissive に掛ける）", "##rayEmissiveIntensity", &m.emissiveIntensity, 0.0f, 20.0f);
    if (m.kind == 4)
        ImGui::TextWrapped("ガラスの向こうには、空だけが透けて見えます（MMD では、後ろにあるモデルも透けます）。");

    // ---- 画像（ノーマルマップと、質感のマップ）----
    ImGui::Spacing();
    ImGui::TextDisabled("画像（場所は、ray フォルダから見た場所）");
    for (int i = 0; i < kRayMapCount; ++i) {
        ImGui::PushID(i);
        std::string& file = m.map[i];
        const bool missing = !file.empty() && !SDL_GetPathInfo(LookImagePath(modelPath_, file).c_str(), nullptr);
        char label[96];
        SDL_snprintf(label, sizeof label, missing ? "%s（無い）" : "%s", kRayMaps[i].label);
        RowLabel(label, labelWidth, missing ? "この画像が見つからない" : kRayMaps[i].tip);
        const float button = mdsui::Sc(52.0f), gap = mdsui::Sc(4.0f);
        const bool shared = SharedRole(ShadeMode::Ray, i) >= 0;
        char text[520];
        SDL_strlcpy(text, file.c_str(), sizeof text);
        ImGui::SetNextItemWidth(full - labelWidth - (button + gap) * (shared ? 2.0f : 1.0f));
        if (ImGui::InputText("##rayMapFile", text, sizeof text)) {
            file = text;
            events.rayChanged = true;
        }
        if (ImGui::IsItemHovered() && !file.empty())
            ImGui::SetTooltip("%s", file.c_str());
        events.rayChanged |= mdsui::TextMenu("##rayMapFile", &file);
        ImGui::SameLine(0.0f, gap);
        if (mdsui::PillButton("選ぶ###rayMapPick", {button, mdsui::Sc(22.0f)}, mdsui::Pill::Soft))
            events.rayPickMap = i;
        if (shared) {
            ImGui::SameLine(0.0f, gap);
            events.rayChanged |= SharedImageButton(scene, group_, ShadeMode::Ray, i, file, button);
        }
        if (!file.empty()) {
            slider((std::string("　") + kRayMaps[i].loop).c_str(), "繰り返し。画像を、テクスチャの中で何回くり返すか", "##rayMapLoop", &m.mapLoop[i], 0.1f, 32.0f);
            if (i == kRayMapNormal)
                slider("　normalMapScale", "ノーマルマップの凹凸の強さ", "##rayMapScale", &m.normalScale[0], 0.0f, 4.0f);
            if (i == kRayMapNormalSub)
                slider("　normalSubMapScale", "細部のノーマルマップの凹凸の強さ", "##rayMapScale", &m.normalScale[1], 0.0f, 4.0f);
            if (i == kRayMapSmoothness) {
                static const char* const kTypes[] = {"なめらかさ（白でつるつる）", "粗さ（白でざらざら。平方根で直す）", "粗さ（白でざらざら）"};
                RowLabel("　SMOOTHNESS_MAP_TYPE", labelWidth, "画像の中身。画像が、なめらかさを描いたものか、粗さ（ラフネス）を描いたものか");
                ImGui::SetNextItemWidth(full - labelWidth);
                if (ImGui::BeginCombo("##raySmoothType", kTypes[std::clamp(m.smoothnessMapType, 0, 2)])) {
                    for (int t = 0; t < 3; ++t)
                        if (ImGui::Selectable(kTypes[t], t == m.smoothnessMapType)) {
                            m.smoothnessMapType = t;
                            events.rayChanged = true;
                        }
                    ImGui::EndCombo();
                }
                choice("##raySmoothType", &m.smoothnessMapType, 3);
            }
            if (i == kRayMapSdf) {
                slider("　やわらかさ", "影の境目のやわらかさ。0 でくっきり", "##raySdfSoft", &m.sdfSoft, 0.0f, 0.2f);
                static const char* const kTypes[] = {"赤（左右は鏡写しで読む）", "赤と緑の平均（値を 2 つに分けた画像）"};
                RowLabel("　画像の中身", labelWidth, "SDF マップの値の入れ方。影が段になるときは、もう一方を試す");
                ImGui::SetNextItemWidth(full - labelWidth);
                if (ImGui::BeginCombo("##raySdfType", kTypes[std::clamp(m.sdfType, 0, 1)])) {
                    for (int t = 0; t < 2; ++t)
                        if (ImGui::Selectable(kTypes[t], t == m.sdfType)) {
                            m.sdfType = t;
                            events.rayChanged = true;
                        }
                    ImGui::EndCombo();
                }
                choice("##raySdfType", &m.sdfType, 2);
                RowLabel("　左右を入れ替える", labelWidth, "影が、光の当たる側に出るときに入れる");
                if (ImGui::Checkbox("##raySdfFlip", &m.sdfFlip))
                    events.rayChanged = true;
                events.rayChanged |= mdsui::ValueMenu("##raySdfFlip", &m.sdfFlip, &kMaterialFirst.sdfFlip);
            }
        }
        ImGui::PopID();
    }

    ImGui::Spacing();
    if (mdsui::PillButton("ray-mmd 用の .fx を書き出す###rayExport", {full, mdsui::Sc(28.0f)}, mdsui::Pill::Primary))
        events.rayExport = true;
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("モデルの隣の ray フォルダに、グループごとの材質の .fx と、割り当て.txt を書く");
    if (mdsui::PillButton("MMD の場面（.pmm）も作る###rayPmm", {full, mdsui::Sc(26.0f)}, mdsui::Pill::Soft))
        events.rayPmm = true;
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("上の .fx を書き出したうえで、モデルの隣に <モデル名>_ray.pmm と、MME の割り当て <モデル名>_ray.emm を作る。\n"
                          "モデル・ray_controller・選んだ空・ray.x を読み込み、材質の .fx・空の明かり・影を落とさない材質を割り当て済み。\n"
                          "カメラ・照明・視野角はいまのビューアと同じ。露出・照明の強さ・空の明かり・影に足す色は、モーフの値にして入れる");
    mdsui::EndWell();
}

namespace {
// 選ぶもの（| 区切り）を分ける。
std::vector<std::string> Choices(const char* all) {
    std::vector<std::string> names;
    const std::string text = all;
    for (std::size_t at = 0; at <= text.size();) {
        std::size_t end = text.find('|', at);
        if (end == std::string::npos)
            end = text.size();
        names.push_back(text.substr(at, end - at));
        at = end + 1;
    }
    return names;
}
} // namespace

// 作っているヒント画像・ランプ画像を書く（つまみを離したとき・別の画像へ移るとき）。
void ShadingPanel::SaveHint(HintMaker& maker, Events& events) {
    if (!maker.dirty)
        return;
    maker.dirty = false;
    std::string error;
    maker.message = SaveHintPng(maker.file, maker.ramp, error) ? std::string() : error;
    events.altChanged = events.altChanged || maker.message.empty(); // 自動の書き出しにも乗せる
}

bool ShadingPanel::DrawHintMaker(const Scene& scene, std::string& text, const std::string& fallback, mdsui::HintKind kind, float full,
                                 Events& events) {
    const bool rampKind = kind == mdsui::HintKind::Ramp;
    HintMaker& maker = rampKind ? rampMaker_ : hintMaker_;
    ImGui::PushID(rampKind ? "rampMaker" : "hintMaker");
    bool changedText = false;
    const std::string file = text.empty() ? fallback : text;
    const std::string path = file.empty() ? std::string() : LookImagePath(modelPath_, file);
    if (path != maker.file) {
        SaveHint(maker, events);
        maker.file = path;
        maker.own = !path.empty() && LoadHintPng(path, maker.ramp);
        maker.edit = mdsui::HintEditState();
        maker.message.clear();
    }
    // 新しい画像を作って、このグループに入れる。
    const auto create = [&](const HintRamp& ramp) {
        const std::size_t slash = modelPath_.find_last_of("/\\");
        const std::string folder = (slash == std::string::npos ? std::string() : modelPath_.substr(0, slash + 1)) + "hint/";
        std::set<std::string> taken;
        const std::string stem = std::string(rampKind ? "ramp_" : "hint_") +
                                 FxFileStem(scene.look.groups[static_cast<std::size_t>(group_)].name, group_, taken);
        const std::string made = FreeHintPath(folder, stem);
        std::string error;
        if (!SDL_CreateDirectory(folder.c_str()) || !SaveHintPng(made, ramp, error)) {
            maker.message = error.empty() ? std::string("hint フォルダを作れません: ") + SDL_GetError() : error;
            return;
        }
        text = LookImageFromPath(modelPath_, made);
        maker.file = LookImagePath(modelPath_, text);
        maker.ramp = ramp;
        maker.own = true;
        maker.edit = mdsui::HintEditState();
        events.hintPath = maker.file;
        events.hintPixels = RenderHint(maker.ramp);
        changedText = true;
    };
    if (!maker.own) {
        if (mdsui::PillButton(rampKind ? "ランプ画像を自分で作る###hintCreate" : "ヒント画像を自分で作る###hintCreate", {full, mdsui::Sc(26.0f)},
                              mdsui::Pill::Primary)) {
            // いまの画像があれば、それに近いものから始める。
            HintRamp ramp = rampKind ? DefaultRamp() : DefaultHint();
            std::string error;
            const DecodedImage image = path.empty() ? DecodedImage{} : DecodeImageFile(path, error);
            if (!image.rgba.empty()) {
                std::vector<std::array<float, 4>> row;
                for (Uint32 x = 0; x < image.width; ++x) {
                    const Uint8* p = image.rgba.data() + x * 4;
                    row.push_back({p[0] / 255.0f, p[1] / 255.0f, p[2] / 255.0f, rampKind ? 1.0f : p[3] / 255.0f});
                }
                ramp = HintFromRow(row);
            }
            create(ramp);
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("いまの画像に近いものから始める（元の画像は変えない）。モデルの隣の hint フォルダに、新しい画像ができる");
    } else {
        ImGui::PushID("hintEditor");
        if (mdsui::HintEditor(maker.ramp, maker.edit, full, std::min(mdsui::Sc(120.0f), full * 0.4f), kind)) {
            maker.dirty = true;
            events.hintPath = maker.file;
            events.hintPixels = RenderHint(maker.ramp);
        }
        ImGui::PopID();
        if (mdsui::PillButton("別の画像として複製する###hintCopy", {full, mdsui::Sc(24.0f)}, mdsui::Pill::Soft)) {
            SaveHint(maker, events);
            create(maker.ramp);
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("同じ画像を使っているほかのグループは変えずに、このグループだけ別の画像にする");
        if (maker.dirty && !ImGui::IsAnyItemActive())
            SaveHint(maker, events);
    }
    if (!maker.message.empty())
        ImGui::TextWrapped("%s", maker.message.c_str());
    ImGui::PopID();
    return changedText;
}

// ヒント画像の、明暗・ハイライトの傾向と、いまの設定での陰影のプレビュー（左が影、右が光）。
void ShadingPanel::DrawAltHint(const Scene& scene, const AltMaterial& m, float full) {
    const std::string file = m.text[kAltHint].empty() ? AltDefaultHint(scene.alt.root) : m.text[kAltHint];
    const std::string path = file.empty() ? std::string() : LookImagePath(modelPath_, file);
    if (hintMaker_.own && path == hintMaker_.file) { // 作っている画像は、書く前のものを見せる
        hint_.clear();
        hintLights_ = false;
        const std::vector<std::uint8_t> row = RenderHint(hintMaker_.ramp, 256, 1);
        for (std::size_t x = 0; x < row.size(); x += 4) {
            hint_.push_back({row[x] / 255.0f, row[x + 1] / 255.0f, row[x + 2] / 255.0f, row[x + 3] / 255.0f});
            hintLights_ = hintLights_ || row[x + 3] < 254;
        }
        hintPath_ = "?";
    } else if (path != hintPath_) {
        hintPath_ = path;
        hint_.clear();
        hintLights_ = false;
        std::string error;
        const DecodedImage image = path.empty() ? DecodedImage{} : DecodeImageFile(path, error);
        for (Uint32 x = 0; x < image.width; ++x) {
            const Uint8* p = image.rgba.data() + x * 4;
            hint_.push_back({p[0] / 255.0f, p[1] / 255.0f, p[2] / 255.0f, p[3] / 255.0f});
            hintLights_ = hintLights_ || p[3] < 254;
        }
    }
    if (hint_.empty()) {
        ImGui::TextWrapped(file.empty() ? "AlternativeFull のフォルダを決めると、標準のシェーディングヒントで描きます。いまは、そのままの諧調で描いています。"
                                        : "シェーディングヒントの画像が読めません。いまは、そのままの諧調で描いています。");
        return;
    }
    const auto at = [this](float u) {
        const float spot = std::clamp(u * static_cast<float>(hint_.size()) - 0.5f, 0.0f, static_cast<float>(hint_.size() - 1));
        const std::size_t low = static_cast<std::size_t>(spot), high = std::min(low + 1, hint_.size() - 1);
        std::array<float, 4> out{};
        for (int c = 0; c < 4; ++c)
            out[c] = hint_[low][c] + (hint_[high][c] - hint_[low][c]) * (spot - static_cast<float>(low));
        return out;
    };
    const auto bar = [&](const char* label, const char* tip, auto colorAt) {
        ImGui::TextDisabled("%s", label);
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        const float height = mdsui::Sc(22.0f);
        constexpr int kParts = 96;
        ImDrawList* list = ImGui::GetWindowDrawList();
        for (int i = 0; i < kParts; ++i) {
            const std::array<float, 3> c = colorAt(at((static_cast<float>(i) + 0.5f) / kParts));
            list->AddRectFilled({std::floor(origin.x + full * i / kParts), origin.y}, {std::floor(origin.x + full * (i + 1) / kParts), origin.y + height},
                                ImGui::ColorConvertFloat4ToU32({std::clamp(c[0], 0.0f, 1.0f), std::clamp(c[1], 0.0f, 1.0f), std::clamp(c[2], 0.0f, 1.0f), 1.0f}));
        }
        ImGui::Dummy({full, height});
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", tip);
    };
    bar("陰影の傾向", "左が影、右が光。白いほど明るい色（材質の色）になる", [](const std::array<float, 4>& h) { return std::array<float, 3>{h[0], h[1], h[2]}; });
    bar("ハイライトの傾向", "画像のアルファ。黒い所ほど、ハイライトで光る", [](const std::array<float, 4>& h) { return std::array<float, 3>{h[3], h[3], h[3]}; });
    bar("陰影プレビュー", "肌色の材質に、いまの設定（影の色とハイライト）で描いたときの色", [&m](const std::array<float, 4>& h) {
        const float base[3] = {0.96f, 0.80f, 0.72f};
        std::array<float, 3> out{};
        for (int c = 0; c < 3; ++c) {
            const float tint = m.value[kAltShadowColor][c];
            float dark = base[c] * 0.82f, lit = base[c];
            if (!m.On(kAltSelfMul) || !m.On(kAltSelfMulIgnore))
                dark *= tint;
            if (m.On(kAltSelfMul)) {
                const float own = std::pow(base[c] - 0.01f, m.value[kAltSelfMulPower][0]);
                dark = m.On(kAltSelfMulIgnore) ? own : dark * own;
            }
            if (m.On(kAltHighlight)) {
                const float gone = 1.0f - h[3], power = m.value[kAltHighlightPower][0];
                const float bright = m.value[kAltHighlightType][0] < 0.5f
                                         ? lit * (gone > 0.0f ? 1.0f + std::pow(gone, 1.0f / std::max(power, 0.0001f)) : 1.0f)
                                         : std::pow(lit, 1.0f / (1.0f + gone)) * (1.0f + power * power * power * 0.01f);
                lit = bright + (lit - bright) * h[3];
            }
            out[c] = dark + (lit - dark) * h[c];
        }
        return out;
    });
}

// 材質の名前。読めていなければ、テクスチャの名前。
static std::string MaterialName(const ShadingPanel::Scene& scene, int i) {
    if (i < static_cast<int>(scene.materialNames.size()) && !scene.materialNames[static_cast<std::size_t>(i)].empty())
        return scene.materialNames[static_cast<std::size_t>(i)];
    const std::string& path = scene.materials[static_cast<std::size_t>(i)].texturePath;
    const std::size_t slash = path.find_last_of("/\\");
    return path.empty() ? "（テクスチャなし）" : slash == std::string::npos ? path : path.substr(slash + 1);
}

// ExcellentShadow.x と ExShadowSSAO.x の、アクセサリ操作の値（MMD で入れる値を、ビューアで先に決める）。
void ShadingPanel::DrawAltShadowSystem(const Scene& scene, const AltMaterial& m, float full, Events& events) {
    AltLook& alt = scene.alt;
    const int kind = static_cast<int>(m.value[kAltShadowKind][0] + 0.5f);
    if (kind != 2 && kind != 3)
        return;
    const float labelWidth = std::min(mdsui::Sc(150.0f), full * 0.48f);
    const auto slider = [&](const char* text, const char* tip, const char* id, float* value, float low, float high, const char* format, float initial) {
        const float start = ImGui::GetCursorPosX();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", text);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", tip);
        ImGui::SameLine();
        ImGui::SetCursorPosX(start + labelWidth);
        ImGui::SetNextItemWidth(full - labelWidth);
        events.altChanged |= mdsui::SliderFloat(id, value, low, high, format);
        events.altChanged |= mdsui::ValueMenu(id, value, 1, low, high, &initial, true);
    };
    ImGui::Spacing();
    ImGui::SeparatorText("ExcellentShadow.x の値（全グループ共通）");
    if (kind == 2) {
        if (mdsui::Check("AlternativeFull に付いているものを使う###altEsBundled", &alt.esBundled))
            events.altChanged = true;
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("ふつうの ExcellentShadow と、AlternativeFull に付いているものでは、ぼかしの強さと、MMD標準の影を重ねるかが違う");
        slider("Rx（影のぼかし）", "-100 でぼかしなし、0 が標準、100 で 2 倍", "##altEsRx", &alt.esRotation[0], -100.0f, 100.0f, "%.0f", 0.0f);
    } else {
        slider("Rx（光の上下・ぼかし）", "光の向き。影のぼかしも、この値で変わる", "##altEsRx", &alt.esRotation[0], -180.0f, 180.0f, "%.0f", 0.0f);
        slider("Ry（光の横まわり）", "光の向き", "##altEsRy", &alt.esRotation[1], -180.0f, 180.0f, "%.0f", 0.0f);
        slider("Rz（光の傾き）", "光の向き", "##altEsRz", &alt.esRotation[2], -180.0f, 180.0f, "%.0f", 0.0f);
    }
    slider("Si（影の範囲）", "大きいほど、広い範囲に影が出る代わりに、淡く粗くなる", "##altEsSi", &alt.esSize, 0.1f, 5.0f, "%.2f", 1.0f);
    if (mdsui::Check("ExShadowSSAO.x も読み込む（すき間の影）###altSsao", &alt.ssao))
        events.altChanged = true;
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("首もと・服のすき間などの、光の当たっている所を少し暗くする");
    ImGui::BeginDisabled(!alt.ssao);
    slider("Si（濃さ）", "ExShadowSSAO.x の Si", "##altSsaoSi", &alt.ssaoSize, 0.0f, 5.0f, "%.2f", 1.0f);
    slider("X（判定強度）", "ExShadowSSAO.x の X。大きいほど、離れた物の影も出る", "##altSsaoX", &alt.ssaoOffset[0], -0.9f, 5.0f, "%.2f", 0.0f);
    slider("Y（判定減衰度）", "ExShadowSSAO.x の Y。大きいほど、浅いすき間の影が減る", "##altSsaoY", &alt.ssaoOffset[1], -0.9f, 5.0f, "%.2f", 0.0f);
    ImGui::EndDisabled();
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextDisabled("ここの値は .fx には入りません。MMD では、アクセサリ操作の同じ欄に、同じ数を入れてください。");
    ImGui::PopTextWrapPos();
    ImGui::Spacing();
}

// 2D ドロップシャドウ（髪などの影を、画面の中でずらして落とす）。受ける側は開いているグループ、落とす側は材質の一覧で選ぶ。
void ShadingPanel::DrawAltDrop(const Scene& scene, AltMaterial& m, float full, Events& events) {
    AltLook& alt = scene.alt;
    const float gap = mdsui::Sc(4.0f), labelWidth = std::min(mdsui::Sc(150.0f), full * 0.48f);
    const int count = static_cast<int>(scene.materials.size());
    const auto wrapped = [](const char* text) {
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextDisabled("%s", text);
        ImGui::PopTextWrapPos();
    };
    const auto row = [&](const char* text, const char* tip) {
        const float start = ImGui::GetCursorPosX();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", text);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", tip);
        ImGui::SameLine();
        ImGui::SetCursorPosX(start + labelWidth);
        ImGui::SetNextItemWidth(full - labelWidth);
    };
    const auto slider = [&](const char* text, const char* tip, const char* id, float* value, float low, float high) {
        row(text, tip);
        events.altChanged |= mdsui::SliderFloat(id, value, low, high, "%.2f");
        events.altChanged |= mdsui::ValueMenu(id, value, 1, low, high);
    };
    ImGui::Spacing();
    ImGui::SeparatorText("2Dドロップシャドウ");
    bool use = m.On(kAltDrop2D);
    if (mdsui::Check("このグループに影を落とす###altDropUse", &use)) {
        m.value[kAltDrop2D][0] = use ? 1.0f : 0.0f;
        events.altChanged = true;
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("開いているグループの材質（顔など）に、下で選んだ材質の影を落とす（設定ツールの「2Dドロップシャドウを使う」）");
    // 前の版の、グループごとの印は、材質ごとの印に直す。
    for (int g = 0; g < static_cast<int>(alt.groups.size()); ++g)
        if (alt.groups[static_cast<std::size_t>(g)].On(kAltCastDrop)) {
            for (int i = 0; i < count; ++i)
                if (scene.look.GroupOf(i) == g)
                    alt.dropMaterials.insert(i);
            alt.groups[static_cast<std::size_t>(g)].value[kAltCastDrop][0] = 0.0f;
        }
    int casters = 0;
    for (const int i : alt.dropMaterials)
        casters += i < count ? 1 : 0;
    ImGui::TextDisabled("影を落とす材質（%d）", casters);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("髪など、影の元にする材質。全部のグループで共通");
    const float rowHeight = ImGui::GetTextLineHeightWithSpacing();
    if (ImGui::BeginChild("##altDropList", {full, rowHeight * std::min(6.5f, static_cast<float>(count) + 0.5f)}, ImGuiChildFlags_Borders)) {
        for (int i = 0; i < count; ++i) {
            bool on = alt.dropMaterials.count(i) != 0;
            char id[200];
            SDL_snprintf(id, sizeof id, "%d: %s###altDropMat%d", i, MaterialName(scene, i).c_str(), i);
            if (mdsui::Check(id, &on)) {
                if (on)
                    alt.dropMaterials.insert(i);
                else
                    alt.dropMaterials.erase(i);
                events.altChanged = true;
            }
        }
    }
    ImGui::EndChild();
    const float half = std::floor((full - gap) * 0.5f);
    if (mdsui::PillButton("髪を選ぶ###altDropHair", {half, mdsui::Sc(24.0f)}, mdsui::Pill::Soft)) {
        for (int i = 0; i < count; ++i) {
            // 名前かテクスチャの名前で決める（髪の影の板などは除く）。
            const std::string& path = scene.materials[static_cast<std::size_t>(i)].texturePath;
            std::string name = MaterialName(scene, i) + " " + BaseName(path);
            if (name.find("影") != std::string::npos)
                continue;
            for (char& c : name)
                c = c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c;
            for (const char* word : {"髪", "发", "髮", "hair", "bang", "もみあげ"})
                if (name.find(word) != std::string::npos)
                    alt.dropMaterials.insert(i);
        }
        events.altChanged = true;
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("材質の名前かテクスチャの名前に「髪」「hair」などが入る材質を選ぶ");
    ImGui::SameLine(0.0f, gap);
    ImGui::BeginDisabled(alt.dropMaterials.empty());
    if (mdsui::PillButton("全部外す###altDropNone", {half, mdsui::Sc(24.0f)}, mdsui::Pill::Soft)) {
        alt.dropMaterials.clear();
        events.altChanged = true;
    }
    ImGui::EndDisabled();
    slider("影の位置 X", "影をずらす量（右が +）", "##altDropX", &alt.dropOffset[0], -5.0f, 5.0f);
    slider("影の位置 Y", "影をずらす量（上が +）", "##altDropY", &alt.dropOffset[1], -5.0f, 5.0f);
    slider("影の位置 Z", "影をずらす量（奥が +）。奥へやると、手前の物に隠れて影が減る", "##altDropZ", &alt.dropOffset[2], -5.0f, 5.0f);
    if (mdsui::Check("光の向きでもずらす###altDropLight", &alt.dropLight))
        events.altChanged = true;
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("入れると、照明を動かしたとき、影も光と反対の側へ動く");
    ImGui::BeginDisabled(!alt.dropLight);
    slider("光でずらす量", "1 で、光の向きの 0.5 倍だけずらす（DropHair の標準）", "##altDropRate", &alt.dropRate, 0.0f, 5.0f);
    ImGui::EndDisabled();
    row("ずらす向き", "「世界の XY」は、DropHair の標準。カメラを横へ回すと、影が奥行きの向きに動く。「カメラから見た向き」は、どこから見ても画面の中でずれる");
    if (ImGui::BeginCombo("##altDropSpace", alt.dropSpace == 1 ? "カメラから見た向き" : "世界の XY（標準）")) {
        for (int n = 0; n < 2; ++n)
            if (ImGui::Selectable(n == 1 ? "カメラから見た向き" : "世界の XY（標準）", n == alt.dropSpace)) {
                alt.dropSpace = n;
                events.altChanged = true;
            }
        ImGui::EndCombo();
    }
    mdsui::Check("影の形を絵に出す（確認用）###altDropShow", &alt.dropShow);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("影になる所を赤で出す。影を受けないグループは暗くなる");
    bool receivers = false;
    for (int i = 0; i < count; ++i)
        receivers = receivers || alt.Get(scene.look.GroupOf(i)).On(kAltDrop2D);
    if (receivers && casters == 0)
        wrapped("影を落とす材質が選ばれていないので、まだ出ません。上の一覧で、髪などを選んでください。");
    else if (!receivers && casters != 0)
        wrapped("影を受けるグループがありません。顔などのグループを開いて「このグループに影を落とす」を入れてください。");
    else if (receivers)
        wrapped("濃さは「セルフシャドウの濃さ」です。書き出すと alt フォルダに DropHair.x ができます。MMD に読み込むだけで出ます。");
}

// AlternativeFull モードの値: 開いているグループの材質（設定ツールと同じ 7 つのタブと、SDF）と、.fx の出し入れ。
void ShadingPanel::DrawAlt(const Scene& scene, Events& events) {
    AltLook& alt = scene.alt;
    if (!mdsui::BeginWell("##altValues", {0.0f, 0.0f})) {
        mdsui::EndWell();
        return;
    }
    const float full = ImGui::GetContentRegionAvail().x, gap = mdsui::Sc(4.0f);
    const float labelWidth = std::min(mdsui::Sc(150.0f), full * 0.48f), button = mdsui::Sc(52.0f);
    const auto label = [&](const char* text, const char* tip) {
        const float start = ImGui::GetCursorPosX();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", text);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s%s数値はダブルクリックで入力。右クリックか、重ねて Ctrl+C・Ctrl+V でコピー・貼り付け", tip, *tip != 0 ? "\n" : "");
        ImGui::SameLine();
        ImGui::SetCursorPosX(start + labelWidth);
    };
    const auto wrapped = [](const char* text) {
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextDisabled("%s", text);
        ImGui::PopTextWrapPos();
    };
    const auto slider = [&](const char* text, const char* tip, const char* id, float* value, float low, float high) {
        label(text, tip);
        ImGui::SetNextItemWidth(full - labelWidth);
        if (mdsui::SliderFloat(id, value, low, high, "%.2f"))
            events.altChanged = true;
        events.altChanged |= mdsui::ValueMenu(id, value, 1, low, high);
    };

    // ---- フォルダと、.fx の出し入れ ----
    char buffer[520];
    SDL_strlcpy(buffer, alt.root.c_str(), sizeof buffer);
    label("フォルダ", "AlternativeFull.fxsub のある所。書き出す .fx は、ここの AlternativeFull.fxsub を読み込む（ビューアには入っていない）");
    ImGui::SetNextItemWidth(full - labelWidth - button - gap);
    if (ImGui::InputText("##altRoot", buffer, sizeof buffer)) {
        alt.root = buffer;
        events.altChanged = true;
    }
    if (ImGui::IsItemHovered() && !alt.root.empty())
        ImGui::SetTooltip("%s", alt.root.c_str());
    events.altChanged |= mdsui::TextMenu("##altRoot", &alt.root);
    ImGui::SameLine(0.0f, gap);
    if (mdsui::PillButton("選ぶ###altPickRoot", {button, mdsui::Sc(22.0f)}, mdsui::Pill::Soft))
        events.altPickRoot = true;
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("AlternativeFull.fxsub を選ぶ");
    if (alt.root.empty())
        wrapped("はじめに、AlternativeFull のフォルダを決めてください。");
    else if (!SDL_GetPathInfo((alt.root + "/AlternativeFull.fxsub").c_str(), nullptr))
        wrapped("このフォルダに AlternativeFull.fxsub がありません。");
    const float half = std::floor((full - gap) * 0.5f);
    if (mdsui::PillButton("fx参照...###altReadFx", {half, mdsui::Sc(26.0f)}, mdsui::Pill::Soft))
        events.altPickFx = true;
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("手持ちの AlternativeFull の .fx（設定ツールで作ったものなど）を選ぶと、その値を、このグループへ読み込む");
    ImGui::SameLine(0.0f, gap);
    ImGui::BeginDisabled(alt.root.empty());
    if (mdsui::PillButton("fx出力###altExport", {half, mdsui::Sc(26.0f)}, mdsui::Pill::Primary))
        events.altExport = true;
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("モデルの隣に .emd、alt フォルダにグループごとの .fx を書く");
    if (mdsui::Check("値が変更されたら自動的に出力する###altAuto", &alt.autoExport))
        events.altChanged = true;
    if (mdsui::Check("テクスチャを同じフォルダにコピーする###altCopy", &alt.copyTextures))
        events.altChanged = true;
    if (!scene.altMessage.empty())
        wrapped(scene.altMessage.c_str());

    // ---- タブ ----
    ImGui::Spacing();
    alt.For(static_cast<int>(scene.look.groups.size()) - 1); // 先に全部のグループの分を用意する（m を持っている間に増やさない）
    AltMaterial& m = alt.For(group_);
    const float third = std::floor((full - 2.0f * gap) / 3.0f);
    for (int i = 0; i < kAltTabCount; ++i) {
        char id[64];
        SDL_snprintf(id, sizeof id, "%s###altTab%d", kAltTabs[i], i);
        if (mdsui::PillButton(id, {third, mdsui::Sc(24.0f)}, i == altTab_ ? mdsui::Pill::Primary : mdsui::Pill::Soft))
            altTab_ = i;
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("右クリックで、このタブの値をまとめてコピー・貼り付け・既定に戻す");
        mdsui::MenuItems items;
        items.copy = [&] { return AltToText(m, i); };
        items.canPaste = [&](const std::string& text) { return AltCanPaste(text, i); };
        items.paste = [&](const std::string& text) { return AltFromText(m, text, i); };
        items.reset = [&] { return AltFromText(m, AltToText(AltMaterial(), i), i); };
        items.copyLabel = "このタブの値をコピー";
        items.pasteLabel = "このタブへ貼り付け";
        SDL_snprintf(id, sizeof id, "##altTabMenu%d", i);
        events.altChanged |= mdsui::Menu(id, items);
        if (i % 3 != 2 && i + 1 < kAltTabCount)
            ImGui::SameLine(0.0f, gap);
    }
    ImGui::Spacing();
    const auto drawText = [&](int text) {
        const AltTextInfo& info = AltTextAt(text);
        std::string& value = m.text[text];
        const bool image = info.define[0] != 0;
        const bool missing = image && !value.empty() && !SDL_GetPathInfo(LookImagePath(modelPath_, value).c_str(), nullptr);
        char shown[160], id[48];
        SDL_snprintf(shown, sizeof shown, missing ? "%s（無い）" : "%s", info.label);
        ImGui::TextDisabled("%s", shown);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", missing ? "この画像が見つからない。alt フォルダから見た場所で書く" : info.tip);
        SDL_snprintf(id, sizeof id, "##altText%d", text);
        SDL_strlcpy(buffer, value.c_str(), sizeof buffer);
        const bool shared = image && SharedRole(ShadeMode::Alt, text) >= 0;
        ImGui::SetNextItemWidth(image ? full - (shared ? 3.0f : 2.0f) * (button + gap) : full);
        if (ImGui::InputTextWithHint(id, text == kAltHint ? "（標準の shading_hint.png）" : "", buffer, sizeof buffer)) {
            value = buffer;
            events.altChanged = true;
        }
        if (image && ImGui::IsItemHovered() && !value.empty())
            ImGui::SetTooltip("%s", value.c_str());
        events.altChanged |= mdsui::TextMenu(id, &value);
        if (!image)
            return;
        ImGui::SameLine(0.0f, gap);
        SDL_snprintf(id, sizeof id, "選ぶ###altPick%d", text);
        if (mdsui::PillButton(id, {button, mdsui::Sc(22.0f)}, mdsui::Pill::Soft))
            events.altPickText = text;
        ImGui::SameLine(0.0f, gap);
        ImGui::BeginDisabled(value.empty());
        SDL_snprintf(id, sizeof id, "外す###altClear%d", text);
        if (mdsui::PillButton(id, {button, mdsui::Sc(22.0f)}, mdsui::Pill::Soft)) {
            value.clear();
            events.altChanged = true;
        }
        ImGui::EndDisabled();
        if (shared) {
            ImGui::SameLine(0.0f, gap);
            events.altChanged |= SharedImageButton(scene, group_, ShadeMode::Alt, text, value, button);
        }
    };
    const auto drawField = [&](int field) {
        const AltFieldInfo& info = AltFieldAt(field);
        float* v = m.value[field];
        char id[160];
        bool usable = info.parent == kAltNone || m.On(info.parent);
        if (field == kAltNormalScale || field == kAltParallax || field == kAltParallaxRate)
            usable = usable && !m.text[kAltNormal].empty();
        if (info.tab == 7)
            usable = !m.text[kAltSdf].empty();
        if (field == kAltSoft || field == kAltSoftPower)
            usable = usable && m.value[kAltShadowKind][0] < 0.5f;
        ImGui::BeginDisabled(!usable);
        ImGui::BeginGroup();
        if (info.kind == 'b') {
            bool on = v[0] > 0.5f;
            SDL_snprintf(id, sizeof id, "%s###alt%d", info.label, field);
            if (mdsui::Check(id, &on)) {
                v[0] = on ? 1.0f : 0.0f;
                events.altChanged = true;
            }
            if (info.tip[0] != 0 && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip("%s", info.tip);
        } else {
            label(info.label, info.tip);
            ImGui::SetNextItemWidth(full - labelWidth);
            SDL_snprintf(id, sizeof id, "##alt%d", field);
            if (info.kind == 'c') {
                events.altChanged |= ImGui::ColorEdit3(id, v, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoOptions);
            } else if (info.kind == 'i') {
                const std::vector<std::string> names = Choices(info.choices);
                const int now = std::clamp(static_cast<int>(v[0] + 0.5f), 0, static_cast<int>(names.size()) - 1);
                if (ImGui::BeginCombo(id, names[now].c_str())) {
                    for (int n = 0; n < static_cast<int>(names.size()); ++n)
                        if (ImGui::Selectable(names[n].c_str(), n == now)) {
                            v[0] = static_cast<float>(n);
                            events.altChanged = true;
                        }
                    ImGui::EndCombo();
                }
            } else {
                events.altChanged |= mdsui::SliderFloat(id, v, info.min, info.max, "%.2f");
            }
        }
        ImGui::EndGroup();
        // 行のどこでも、右クリックと Ctrl+C・Ctrl+V。
        const float first[3] = {info.initial, info.initial, info.initial};
        SDL_snprintf(id, sizeof id, "##alt%d", field);
        if (mdsui::ValueMenu(id, v, info.kind == 'c' ? 3 : 1, info.min, info.max, first, info.kind == 'f')) {
            if (info.kind == 'b')
                v[0] = v[0] > 0.5f ? 1.0f : 0.0f;
            if (info.kind == 'i')
                v[0] = static_cast<float>(static_cast<int>(v[0] + 0.5f));
            events.altChanged = true;
        }
        ImGui::EndDisabled();
        if (field == kAltFixNormal && m.On(kAltFixNormal))
            slider("光源法線傾向（モーフ）", "MMD では、モデルのモーフ「光源法線傾向」で動かす。ここの値は、ビューアの絵だけに使う", "##altFix", &alt.fixNormal, 0.0f, 1.0f);
    };
    // 選んだものが効かない理由が材質のほうにあるときは、書いておく。
    bool specular = false, sphere = false, any = false;
    for (int i = 0; i < static_cast<int>(scene.materials.size()); ++i)
        if (scene.look.GroupOf(i) == group_) {
            const mdssim::MeshMaterial& material = scene.materials[static_cast<std::size_t>(i)];
            any = true;
            specular = specular || material.specular[0] + material.specular[1] + material.specular[2] > 0.0f;
            sphere = sphere || (material.sphereMode != mdssim::SphereMode::None && !material.spherePath.empty());
        }
    if (!any)
        wrapped("このグループには、材質が入っていません（値を変えても絵は変わりません）。");
    const bool textsFirst = altTab_ == 0 || altTab_ == 2 || altTab_ == 7;
    if (altTab_ == 7) {
        // 調整した見た目の方で SDF を決めてあれば、その値を写せる。
        const LookGroup& own = scene.look.groups[group_];
        ImGui::BeginDisabled(own.text[kTextSdfTexture].empty());
        if (mdsui::PillButton("調整した見た目の SDF を写す###altSdfCopy", {full, mdsui::Sc(26.0f)}, mdsui::Pill::Soft)) {
            m.text[kAltSdf] = own.text[kTextSdfTexture];
            m.text[kAltSdfBone] = own.text[kTextSdfBone];
            const std::pair<int, int> pairs[] = {{kAltSdfStrength, kLookSdfStrength}, {kAltSdfMode, kLookSdfMode}, {kAltSdfValue, kLookSdfValue},
                                                 {kAltSdfFlip, kLookSdfFlip}, {kAltSdfBlank, kLookSdfBlank}, {kAltSdfOffset, kLookSdfOffset},
                                                 {kAltSdfSide, kLookSdfSide}, {kAltSdfVert, kLookSdfVert}};
            for (const auto& pair : pairs)
                m.value[pair.first][0] = own.value[pair.second][0];
            events.altChanged = true;
        }
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("このグループの「顔の SDF 影」（調整した見た目のほう）の画像と値を、ここへ写す");
    }
    for (int part = 0; part < 2; ++part) {
        if ((part == 0) == textsFirst) {
            for (int i = 0; i < kAltTextCount; ++i)
                if (AltTextAt(i).tab == altTab_) {
                    drawText(i);
                    if (i == kAltBiasTexture && !m.text[i].empty())
                        slider("影傾向強さ（モーフ）", "MMD では、モデルのモーフ「影傾向強さ」で動かす（1 で影傾向テクスチャが効かなくなる）。ここの値は、ビューアの絵だけに使う",
                               "##altBias", &alt.biasGain, 0.0f, 1.0f);
                }
        } else {
            for (int i = 0; i < kAltFieldCount; ++i)
                if (AltFieldAt(i).tab == altTab_ && i != kAltDrop2D) // 2Dドロップシャドウは、下の枠で
                    drawField(i);
        }
    }
    if (altTab_ == 0) {
        if (DrawHintMaker(scene, m.text[kAltHint], AltDefaultHint(alt.root), mdsui::HintKind::Alt, full, events))
            events.altChanged = true;
        DrawAltHint(scene, m, full);
    }
    if (altTab_ == 1) {
        if (m.On(kAltHighlight) && !hint_.empty() && !hintLights_)
            wrapped("いまのシェーディングヒントには、ハイライト（アルファ）が描かれていないので、「派手」では変わりません。");
        if (any && m.On(kAltSpecular) && !specular)
            wrapped("このグループの材質は、スペキュラの色が黒なので、スペキュラは変わりません。");
        if (any && m.On(kAltSphere) && !sphere)
            wrapped("このグループの材質には、スフィアがありません。");
    }
    if (altTab_ == 7)
        wrapped("AlternativeFull には無い機能です。書き出すと、お手元の AlternativeFull.fxsub に SDF を足した AlternativeFull_sdf.fxsub も alt フォルダに出ます。");
    if (altTab_ == 4) {
        DrawAltShadowSystem(scene, m, full, events);
        if (mdsui::PillButton("この種類を、全部のグループに入れる###altKindAll", {full, mdsui::Sc(24.0f)}, mdsui::Pill::Soft)) {
            const float kind = m.value[kAltShadowKind][0];
            for (int i = 0; i < static_cast<int>(scene.look.groups.size()); ++i)
                alt.For(i).value[kAltShadowKind][0] = kind;
            events.altChanged = true;
        }
        if (!scene.shadow.On())
            wrapped("いまは「影なし」です。左の「照明」のセルフ影を、モード 1 か 2 にすると出ます。");
        else if (m.value[kAltShadowKind][0] > 0.5f)
            wrapped(m.value[kAltShadowKind][0] > 2.5f && m.value[kAltShadowKind][0] < 3.5f
                        ? "AlternativeFull に付いている ExcellentShadow.x でだけ動きます。光の向きも、MMD の照明ではなく ExcellentShadow.x の角度になります。ほかの ExcellentShadow では「ExcellentShadow」を選んでください。"
                        : m.value[kAltShadowKind][0] > 1.5f && m.value[kAltShadowKind][0] < 2.5f
                            ? "MMD では ExcellentShadow.x を読み込んで出します。"
                            : "この種類の影は、MMD ではそのエフェクトを読み込んで出します。ビューアでは、ぼけた影で代わりに描きます（合わせてありません）。");
        DrawAltDrop(scene, m, full, events);
    }
    mdsui::EndWell();
}

bool ShadingPanel::FitEye(const Scene& scene, LookGroup& group) {
    eyeGroup_ = group_;
    std::vector<int> members;
    std::vector<std::size_t> sizes, starts;
    std::size_t first = 0;
    for (int i = 0; i < static_cast<int>(scene.materials.size()); ++i) {
        starts.push_back(first);
        sizes.push_back(scene.materials[i].indexCount / 3);
        first += scene.materials[i].indexCount;
        if (scene.look.GroupOf(i) == group_)
            members.push_back(i);
    }
    const int material = PickEyeMaterial(members, scene.materialNames, sizes);
    const mdssim::MeshView& mesh = scene.mesh;
    if (material < 0 || mesh.vertices == nullptr || mesh.indices == nullptr || first > mesh.indexCount) {
        eyeMessage_ = "このグループに材質がありません。左で瞳の材質を入れてください";
        return false;
    }
    std::vector<float> uv(mesh.vertexCount * 2);
    for (std::size_t i = 0; i < mesh.vertexCount; ++i)
        std::memcpy(&uv[i * 2], mesh.vertices + i * mesh.vertexStride + offsetof(mdssim::MeshVertex, uv), sizeof(float) * 2);
    std::vector<std::size_t> corners;
    for (std::size_t i = starts[material]; i < starts[material] + sizes[material] * 3; ++i) {
        std::uint32_t index = 0;
        std::memcpy(&index, mesh.indices + i * mesh.indexSize, mesh.indexSize);
        corners.push_back(index);
    }
    const EyeFit fit = FitEyes(uv, corners);
    if (fit.count == 0) {
        eyeMessage_ = "瞳の UV を読めませんでした";
        return false;
    }
    group.value[kLookEyeU][0] = std::clamp(fit.center[0][0], 0.0f, 1.0f);
    group.value[kLookEyeV][0] = std::clamp(fit.center[0][1], 0.0f, 1.0f);
    if (fit.count == 2) {
        group.value[kLookEye2U][0] = std::clamp(fit.center[1][0], 0.0f, 1.0f);
        group.value[kLookEye2V][0] = std::clamp(fit.center[1][1], 0.0f, 1.0f);
    }
    group.value[kLookEyeMirror][0] = fit.count == 2 ? 2.0f : 0.0f;
    group.value[kLookEyeRadius][0] = std::clamp(fit.radius, LookFieldAt(kLookEyeRadius).min, LookFieldAt(kLookEyeRadius).max);
    const bool named = material < static_cast<int>(scene.materialNames.size()) && !scene.materialNames[material].empty();
    eyeMessage_ = "「" + (named ? scene.materialNames[material] : "材質 " + std::to_string(material)) + "」に合わせました（瞳 " +
                  std::to_string(fit.count) + " つ）";
    return true;
}

void ShadingPanel::DrawSections(const Scene& scene, LookGroup& group, Events& events) {
    if (!mdsui::BeginWell("##lookValues", {0.0f, 0.0f})) {
        mdsui::EndWell();
        return;
    }
    const float full = ImGui::GetContentRegionAvail().x;
    const float labelWidth = std::min(mdsui::Sc(150.0f), full * 0.48f);
    for (int s = 0; s < kSectionCount; ++s) {
        const SectionInfo& section = kSections[s];
        bool changed = false;
        for (int field : section.fields)
            changed = changed || (field >= 0 ? Changed(group, field) : !group.text[~field].empty());
        const bool open = Section(s, section.label, changed, events);
        char menu[32];
        SDL_snprintf(menu, sizeof menu, "##sectionMenu%d", s);
        ClipMenu(menu, group, section.fields, "この見出しの値をコピー", "この見出しへ貼り付け", events);
        if (!open)
            continue;
        if (!section.fields.empty() && section.fields[0] == kLookEyeMirror) {
            if (mdsui::PillButton("瞳の場所を自動で合わせる###eyeFit", {full, mdsui::Sc(26.0f)}, mdsui::Pill::Soft))
                events.lookChanged |= FitEye(scene, group);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("このグループの瞳の材質の UV から、中心・半径・数を入れる");
            if (eyeGroup_ == group_ && !eyeMessage_.empty())
                ImGui::TextWrapped("%s", eyeMessage_.c_str());
        }
        if (!section.fields.empty() && section.fields[0] == kLookFakeCast && group.Casts() &&
            scene.look.FakeSource(static_cast<int>(scene.materials.size())) < 0)
            ImGui::TextWrapped("影を受け取るグループがありません。顔・目などのグループで「落とす影を受け取る強度」を上げてください。");
        // 照明を受ける影の板は、このグループの SDF で明暗を決める。SDF が効いていないと、前を向いた板はほぼいつも光が当たる扱いになり、影が消える。
        if (!section.fields.empty() && section.fields[0] == kLookFakeCast && group.Casts() && group.value[kLookFakeLight][0] > 0.5f &&
            (group.text[kTextSdfTexture].empty() || group.value[kLookSdfStrength][0] <= 0.0f))
            ImGui::TextWrapped("「照明を受ける」は、このグループの顔の SDF 影（画像と強度）で明暗を決めます。いまは SDF が効いていないので、板の面の向きだけで決まり、前を向いた板はほとんど影になりません。鼻用などの SDF の画像を入れて、強度を上げてください。");
        // ハイライト: 材質のスペキュラが全部黒なら、倍率を上げても出ない。動かしたら、自分で決める色に切り替える。
        const bool highlight = !section.fields.empty() && section.fields[0] == kLookSpecScale;
        bool noSpecular = false, noSphere = false;
        if (highlight) {
            noSpecular = noSphere = !scene.materials.empty();
            for (int i = 0; i < static_cast<int>(scene.materials.size()); ++i)
                if (scene.look.GroupOf(i) == group_) {
                    const mdssim::MeshMaterial& m = scene.materials[static_cast<std::size_t>(i)];
                    noSpecular = noSpecular && m.specular[0] + m.specular[1] + m.specular[2] <= 0.0f;
                    noSphere = noSphere && m.sphereMode == mdssim::SphereMode::None;
                }
            noSpecular = noSpecular && group.value[kLookSpecOwn][0] < 0.5f;
            if (noSpecular)
                ImGui::TextWrapped("このグループの材質は、スペキュラの色が黒（ハイライトなし）です。ハイライトの値を動かすと、「ハイライトの色を自分で決める」に切り替わります。");
        }
        const float specBefore[3] = {group.value[kLookSpecScale][0], group.value[kLookSpecPower][0], group.value[kLookSpecToon][0]};
        for (int field : section.fields) {
            if (field == kLookSphereScale && noSphere)
                ImGui::TextWrapped("このグループの材質には、スフィアがありません。");
            // 行をひとまとめにして、行のどこを右クリックしてもメニューが出るようにする。
            ImGui::BeginGroup();
            if (field >= 0)
                DrawField(group, field, full, labelWidth, events);
            else
                DrawText(group, ~field, full, labelWidth, events);
            ImGui::EndGroup();
            char id[32];
            SDL_snprintf(id, sizeof id, "##rowMenu%d", field);
            ClipMenu(id, group, {field}, "コピー", "貼り付け", events);
            if (field == ~kTextHintTexture || field == ~kTextRampTexture) {
                // 影のなりやすさマップ（白黒だけ）とランプ画像（色を掛ける）も、AlternativeFull のヒント画像と同じ画面で作れる。
                const int text = ~field;
                Events made;
                if (DrawHintMaker(scene, group.text[text], std::string(), text == kTextRampTexture ? mdsui::HintKind::Ramp : mdsui::HintKind::Grey,
                                  full, made)) {
                    PrepareForImage(group, text);
                    events.lookChanged = true;
                }
                if (!made.hintPixels.empty()) {
                    events.hintPath = made.hintPath;
                    events.hintPixels = made.hintPixels;
                }
            }
        }
        if (highlight && noSpecular &&
            (specBefore[0] != group.value[kLookSpecScale][0] || specBefore[1] != group.value[kLookSpecPower][0] ||
             specBefore[2] != group.value[kLookSpecToon][0])) {
            group.value[kLookSpecOwn][0] = 1.0f;
            events.lookChanged = true;
        }
        if (!section.fields.empty() && section.fields[0] == kLookSssStrength) {
            // ひと押しの値: 肌の表面下散乱（境目に赤みがにじむ）と、白飛び（境目の彩度が上がる）。
            const float half = std::floor((full - mdsui::Sc(6.0f)) * 0.5f);
            const auto preset = [&](float strength, float red, float green, float blue, float width, float vivid,
                                    float bleed) {
                const float color[3] = {red, green, blue};
                group.value[kLookSssStrength][0] = strength;
                std::copy(color, color + 3, group.value[kLookSssColor]);
                group.value[kLookSssWidth][0] = width;
                group.value[kLookSssVivid][0] = vivid;
                group.value[kLookSssBleed][0] = bleed;
                events.lookChanged = true;
            };
            if (mdsui::PillButton("肌（表面下散乱）###sssSkin", {half, mdsui::Sc(26.0f)}, mdsui::Pill::Soft))
                preset(0.65f, 1.0f, 0.70f, 0.60f, 0.06f, 0.0f, 0.60f);
            ImGui::SameLine(0.0f, mdsui::Sc(6.0f));
            if (mdsui::PillButton("白飛び###sssWhite", {half, mdsui::Sc(26.0f)}, mdsui::Pill::Soft))
                preset(0.8f, 1.0f, 0.8f, 0.75f, 0.06f, 1.0f, 0.35f);
        }
        if (!section.fields.empty() && section.fields[0] == kLookSoftMax) {
            // ひと押しの値: 布（くっきりとぼけが混ざり、片側が消える）と、肌（なだらかで、平らな所ほどぼける）。
            const float half = std::floor((full - mdsui::Sc(6.0f)) * 0.5f);
            const auto preset = [&](float most, float vary, float scale, float curve, float fade, float width) {
                group.value[kLookSoftMax][0] = most;
                group.value[kLookSoftVary][0] = vary;
                group.value[kLookSoftVaryScale][0] = scale;
                group.value[kLookSoftCurve][0] = curve;
                group.value[kLookFadeStrength][0] = fade;
                group.value[kLookFadeWidth][0] = width;
                group.value[kLookFadeMode][0] = 0.0f;
                events.lookChanged = true;
            };
            if (mdsui::PillButton("布のぼかし分け###softCloth", {half, mdsui::Sc(26.0f)}, mdsui::Pill::Soft))
                preset(0.4f, 0.9f, 7.0f, 0.2f, 0.4f, 0.35f);
            ImGui::SameLine(0.0f, mdsui::Sc(6.0f));
            if (mdsui::PillButton("肌のぼかし分け###softSkin", {half, mdsui::Sc(26.0f)}, mdsui::Pill::Soft))
                preset(0.3f, 0.35f, 4.0f, 0.7f, 0.2f, 0.4f);
        }
        ImGui::Dummy({0.0f, mdsui::Sc(2.0f)});
    }
    mdsui::EndWell();
}

std::string ShadingPanel::Format() const {
    std::string out = const_cast<ShadingPanel*>(this)->dock_.Layout().Format();
    if (!out.empty() && out.back() != '\n')
        out += '\n';
    out += "open=";
    for (bool open : open_)
        out += open ? '1' : '0';
    return out + "\n";
}

void ShadingPanel::Parse(const std::string& text) {
    dock_.Layout().Parse(text);
    const std::size_t at = text.find("open=");
    // 見出しの数が違うとき（前の版の保存）は、既定のままにする。
    std::vector<bool> open;
    if (at != std::string::npos)
        for (std::size_t k = at + 5; k < text.size() && (text[k] == '0' || text[k] == '1'); ++k)
            open.push_back(text[k] == '1');
    if (open.size() == open_.size())
        open_ = open;
}

} // namespace mdsviewer
