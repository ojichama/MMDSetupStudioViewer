#include "hint_editor.hpp"

#include "imgui.h"
#include "ui_theme.hpp"
#include "value_edit.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace mdsui {

using mdsviewer::HintRamp;
using mdsviewer::HintStop;

namespace {
constexpr float kBar = 26.0f, kHandles = 17.0f; // 帯と、点の高さ

ImU32 Color(float r, float g, float b) {
    return ImGui::ColorConvertFloat4ToU32({std::clamp(r, 0.0f, 1.0f), std::clamp(g, 0.0f, 1.0f), std::clamp(b, 0.0f, 1.0f), 1.0f});
}

// 帯 1 本。row は、いまの画像の 1 行（RGBA）。
bool Track(const char* id, int track, std::vector<HintStop>& stops, const HintRamp& ramp, HintEditState& state,
           const std::vector<std::uint8_t>& row, float width) {
    bool changed = false;
    // 端の点が欠けないように、帯は左右を少し空ける。
    const float full = width, pad = Sc(8.0f);
    const ImVec2 corner = ImGui::GetCursorScreenPos(), origin(corner.x + pad, corner.y);
    width = full - 2.0f * pad;
    ImGui::InvisibleButton(id, {full, Sc(kBar + kHandles)}, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
    const bool hovered = ImGui::IsItemHovered();
    const ImVec2 mouse = ImGui::GetIO().MousePos;
    const auto place = [&](float at) { return origin.x + at * width; };
    int near = -1;
    float best = Sc(9.0f);
    for (int i = 0; i < static_cast<int>(stops.size()); ++i) {
        const float away = std::fabs(place(stops[static_cast<std::size_t>(i)].at) - mouse.x);
        if (hovered && away < best) {
            best = away;
            near = i;
        }
    }
    const bool onHandle = near >= 0;
    if (ImGui::IsItemActivated() && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        state.track = track;
        if (onHandle) {
            state.index = near;
        } else { // 空いている所を押すと、その場所の色の点を足す
            HintStop stop;
            stop.at = std::clamp((mouse.x - origin.x) / width, 0.0f, 1.0f);
            const auto value = mdsviewer::EvalHint(ramp, stop.at);
            for (int c = 0; c < 3; ++c)
                stop.value[c] = track == 0 ? value[static_cast<std::size_t>(c)] : 0.0f;
            if (track == 1) {
                stop.value[0] = 1.0f - value[3];
                if (stops.empty()) { // はじめの 1 つ: 左に、光らない点も置く
                    HintStop dark = stop;
                    dark.at = std::max(0.0f, stop.at - 0.1f);
                    dark.join = mdsviewer::kHintSmooth;
                    stops.push_back(dark);
                    stop.value[0] = 1.0f;
                }
            }
            auto at = stops.begin();
            while (at != stops.end() && at->at <= stop.at)
                ++at;
            if (at != stops.begin())
                stop.join = (at - 1)->join;
            state.index = static_cast<int>(stops.insert(at, stop) - stops.begin());
            changed = true;
        }
        state.dragging = true;
    }
    if (!ImGui::IsItemActive() && state.track == track)
        state.dragging = false;
    if (state.dragging && state.track == track && ImGui::IsMouseDown(ImGuiMouseButton_Left) && state.index < static_cast<int>(stops.size()) &&
        (ImGui::GetIO().MouseDelta.x != 0.0f)) {
        HintStop& stop = stops[static_cast<std::size_t>(state.index)];
        const float low = state.index > 0 ? stops[static_cast<std::size_t>(state.index - 1)].at : 0.0f;
        const float high = state.index + 1 < static_cast<int>(stops.size()) ? stops[static_cast<std::size_t>(state.index + 1)].at : 1.0f;
        const float next = std::clamp((mouse.x - origin.x) / width, low, high);
        changed |= next != stop.at;
        stop.at = next;
    }
    // 消す: 右クリック（点の上）か、選んでいる点で Delete。明暗は 1 つは残す。
    const auto remove = [&](int which) {
        if (which < 0 || which >= static_cast<int>(stops.size()) || (track == 0 && stops.size() < 2))
            return;
        stops.erase(stops.begin() + which);
        state.index = std::max(0, std::min(state.index, static_cast<int>(stops.size()) - 1));
        changed = true;
    };
    if (hovered && onHandle && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        state.track = track;
        remove(near);
    } else if (hovered && state.track == track && !ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Delete, false)) {
        remove(state.index);
    }
    if (hovered)
        ImGui::SetTooltip("%s", onHandle ? "引いて動かす。右クリックか Delete で消す" : "押すと、ここに点を足す");

    // 描く
    ImDrawList* list = ImGui::GetWindowDrawList();
    const int parts = static_cast<int>(row.size() / 4);
    for (int i = 0; i < parts; ++i) {
        const std::uint8_t* p = row.data() + i * 4;
        const float x0 = std::floor(origin.x + width * static_cast<float>(i) / static_cast<float>(parts)),
                    x1 = std::floor(origin.x + width * static_cast<float>(i + 1) / static_cast<float>(parts));
        const float light = 1.0f - p[3] / 255.0f;
        list->AddRectFilled({x0, origin.y}, {x1, origin.y + Sc(kBar)},
                            track == 0 ? IM_COL32(p[0], p[1], p[2], 255) : Color(light, light, light));
    }
    list->AddRect(origin, {origin.x + width, origin.y + Sc(kBar)}, Contrast(color::kWell, 0.35f));
    for (int i = 0; i < static_cast<int>(stops.size()); ++i) {
        const HintStop& stop = stops[static_cast<std::size_t>(i)];
        const bool chosen = state.track == track && state.index == i;
        const float x = place(stop.at), y = origin.y + Sc(kBar), half = Sc(chosen ? 7.0f : 6.0f), top = Sc(6.0f), bottom = Sc(kHandles);
        const ImU32 rim = chosen ? color::kAccent : Contrast(color::kWell, 0.55f);
        const ImVec2 points[] = {{x, y - Sc(1.0f)}, {x + half, y + top}, {x + half, y + bottom}, {x - half, y + bottom}, {x - half, y + top}};
        list->AddConvexPolyFilled(points, 5, rim);
        const float in = Sc(chosen ? 2.5f : 1.5f);
        list->AddRectFilled({x - half + in, y + top}, {x + half - in, y + bottom - in},
                            track == 0 ? Color(stop.value[0], stop.value[1], stop.value[2]) : Color(stop.value[0], stop.value[0], stop.value[0]));
    }
    return changed;
}
} // namespace

bool HintEditor(HintRamp& ramp, HintEditState& state, float width, float labelWidth, HintKind kind) {
    bool changed = false;
    const bool grey = kind == HintKind::Grey, lights = kind == HintKind::Alt;
    const auto label = [&](const char* text, const char* tip) {
        const float start = ImGui::GetCursorPosX();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", text);
        if (*tip != 0 && ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", tip);
        ImGui::SameLine();
        ImGui::SetCursorPosX(start + labelWidth);
        ImGui::SetNextItemWidth(width - labelWidth);
    };
    ImGui::SetNextItemWidth(width);
    if (ImGui::BeginCombo("##hintPreset", "ひな形を入れる...", ImGuiComboFlags_HeightLarge)) {
        for (const mdsviewer::HintPreset& preset : kind == HintKind::Ramp ? mdsviewer::RampPresets() : mdsviewer::HintPresets())
            if ((lights || preset.ramp.light.empty()) && ImGui::Selectable(preset.name)) {
                ramp = preset.ramp;
                state = HintEditState();
                changed = true;
            }
        ImGui::EndCombo();
    }
    const std::vector<std::uint8_t> row = mdsviewer::RenderHint(ramp, 192, 1);
    ImGui::TextDisabled("明暗（左が影、右が光）");
    changed |= Track("##hintShade", 0, ramp.shade, ramp, state, row, width);
    if (lights) {
        ImGui::TextDisabled(ramp.light.empty() ? "ハイライト（押すと、点を足す）" : "ハイライト（白いほど光る）");
        changed |= Track("##hintLight", 1, ramp.light, ramp, state, row, width);
    }
    if (!lights)
        state.track = 0;
    std::vector<HintStop>& stops = state.track == 0 ? ramp.shade : ramp.light;
    if (state.index >= 0 && state.index < static_cast<int>(stops.size())) {
        HintStop& stop = stops[static_cast<std::size_t>(state.index)];
        char title[64];
        std::snprintf(title, sizeof title, "%s の点 %d / %d", state.track == 0 ? "明暗" : "ハイライト", state.index + 1, static_cast<int>(stops.size()));
        ImGui::TextDisabled("%s", title);
        const float low = state.index > 0 ? stops[static_cast<std::size_t>(state.index - 1)].at : 0.0f;
        const float high = state.index + 1 < static_cast<int>(stops.size()) ? stops[static_cast<std::size_t>(state.index + 1)].at : 1.0f;
        label("位置", "0 が影の側、1 が光の側");
        changed |= SliderFloat("##hintAt", &stop.at, low, high, "%.3f");
        changed |= ValueMenu("##hintAt", &stop.at, 1, low, high);
        if (state.track == 1) {
            label("強さ", "1 でいちばん光る（画像のアルファは 1 − 強さ）");
            changed |= SliderFloat("##hintLightValue", &stop.value[0], 0.0f, 1.0f, "%.2f");
            changed |= ValueMenu("##hintLightValue", &stop.value[0], 1, 0.0f, 1.0f);
        } else {
            float bright = std::max(stop.value[0], std::max(stop.value[1], stop.value[2]));
            label("明るさ", kind == HintKind::Ramp ? "材質の色に掛ける明るさ。0 で黒、1 で材質の色のまま。色は、比を保ったまま明るさが変わる"
                                                   : "0 で影の色、1 で材質の色。色は、比を保ったまま明るさが変わる");
            bool moved = SliderFloat("##hintBright", &bright, 0.0f, 1.0f, "%.2f");
            moved |= ValueMenu("##hintBright", &bright, 1, 0.0f, 1.0f);
            if (moved) {
                const float before = std::max(stop.value[0], std::max(stop.value[1], stop.value[2]));
                for (float& c : stop.value)
                    c = before > 0.001f ? std::clamp(c * bright / before, 0.0f, 1.0f) : bright;
                changed = true;
            }
            if (!grey) {
                label("色", kind == HintKind::Ramp ? "材質の色に掛ける色（影の側を赤紫・青紫に寄せるなど）"
                                                   : "赤・緑・青で、影から光への変わり方をずらせる（影の縁に赤みを残すなど）");
                changed |= ImGui::ColorEdit3("##hintColor", stop.value, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoOptions);
                changed |= ValueMenu("##hintColor", stop.value, 3, 0.0f, 1.0f, nullptr, false);
            }
        }
        if (state.index + 1 < static_cast<int>(stops.size())) {
            label("右の点まで", "この点から、右の点までのつなぎ方");
            if (ImGui::BeginCombo("##hintJoin", mdsviewer::kHintJoins[std::clamp(stop.join, 0, 2)])) {
                for (int i = 0; i < 3; ++i)
                    if (ImGui::Selectable(mdsviewer::kHintJoins[i], i == stop.join)) {
                        stop.join = i;
                        changed = true;
                    }
                ImGui::EndCombo();
            }
            float join = static_cast<float>(stop.join);
            if (ValueMenu("##hintJoin", &join, 1, 0.0f, 2.0f, nullptr, false)) {
                stop.join = static_cast<int>(join + 0.5f);
                changed = true;
            }
        }
    }
    label("全体のぼかし", "帯全体をぼかす（くっきりの境目も、なだらかになる）");
    changed |= SliderFloat("##hintBlur", &ramp.blur, 0.0f, 0.3f, "%.3f");
    static const float kNoBlur = 0.0f;
    changed |= ValueMenu("##hintBlur", &ramp.blur, 1, 0.0f, 0.3f, &kNoBlur);
    const float gap = Sc(4.0f), half = std::floor((width - gap) * 0.5f);
    ImGui::BeginDisabled(stops.empty() || (state.track == 0 && stops.size() < 2));
    if (PillButton("この点を消す###hintRemove", {half, Sc(24.0f)}, Pill::Soft) && state.index < static_cast<int>(stops.size())) {
        stops.erase(stops.begin() + state.index);
        state.index = std::max(0, std::min(state.index, static_cast<int>(stops.size()) - 1));
        changed = true;
    }
    ImGui::EndDisabled();
    ImGui::SameLine(0.0f, gap);
    if (PillButton("左右を入れ替える###hintFlip", {half, Sc(24.0f)}, Pill::Soft)) {
        ramp = mdsviewer::FlipHint(ramp);
        state = HintEditState();
        changed = true;
    }
    return changed;
}

} // namespace mdsui
