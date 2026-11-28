#include "value_edit.hpp"

#include "imgui.h"
#include "value_text.hpp"

#include <algorithm>
#include <cmath>

namespace mdsui {

namespace {
ImGuiID wanted = 0;  // メニューの「数値を入力」で選ばれたスライダー
ImGuiID pressed = 0; // 最後に押されたスライダーと、押す前の値
float pressedValue = 0.0f;
std::string privateClipboard;

std::string ClipboardText() {
    const char* text = ImGui::GetClipboardText();
    return text != nullptr ? text : "";
}

// 数字を打てるスライダー。draw は、ImGui のスライダーを 1 回描くもの。
template <typename Value, typename Draw>
bool Typed(const char* id, Value* value, Draw draw) {
    ImGuiIO& io = ImGui::GetIO();
    const ImGuiID key = ImGui::GetID(id);
    if (wanted == key) {
        ImGui::SetKeyboardFocusHere();
        wanted = 0;
    }
    const Value before = *value;
    const bool ctrl = io.KeyCtrl;
    // ダブルクリックの 2 回目の押しを、ImGui の「Ctrl+クリックで入力」として渡す。1 回目の押しで動いた値は戻す。
    bool restored = false;
    if (pressed == key && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
        io.KeyCtrl = true;
        restored = *value != static_cast<Value>(pressedValue);
        *value = static_cast<Value>(pressedValue);
    }
    const bool changed = draw();
    io.KeyCtrl = ctrl;
    if (ImGui::IsItemActivated() && !io.WantTextInput && ImGui::IsMouseClicked(ImGuiMouseButton_Left) &&
        !ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
        pressed = key;
        pressedValue = static_cast<float>(before);
    }
    return changed || restored;
}
} // namespace

bool SliderFloat(const char* id, float* value, float low, float high, const char* format) {
    return Typed(id, value, [&] { return ImGui::SliderFloat(id, value, low, high, format, ImGuiSliderFlags_AlwaysClamp); });
}

bool SliderInt(const char* id, int* value, int low, int high, const char* format) {
    return Typed(id, value, [&] { return ImGui::SliderInt(id, value, low, high, format, ImGuiSliderFlags_AlwaysClamp); });
}

bool Menu(const char* id, const MenuItems& items) {
    bool changed = false;
    ImGuiIO& io = ImGui::GetIO();
    // 重ねて Ctrl+C・Ctrl+V（欄に文字を打っている間は、欄に任せる）。
    if (!io.WantTextInput && io.KeyCtrl && ImGui::IsItemHovered()) {
        if (ImGui::IsKeyPressed(ImGuiKey_C, false))
            ImGui::SetClipboardText(items.copy().c_str());
        if (ImGui::IsKeyPressed(ImGuiKey_V, false)) {
            const std::string text = ClipboardText();
            changed = items.canPaste(text) && items.paste(text);
        }
    }
    const ImGuiID slider = *items.sliderId != 0 ? ImGui::GetID(items.sliderId) : 0;
    if (!ImGui::BeginPopupContextItem(id))
        return changed;
    if (slider != 0) {
        if (ImGui::MenuItem("数値を入力", "ダブルクリック"))
            wanted = slider;
        ImGui::Separator();
    }
    if (ImGui::MenuItem(items.copyLabel, "Ctrl+C"))
        ImGui::SetClipboardText(items.copy().c_str());
    static std::string text; // 開いたときに 1 回だけ読む（毎フレーム読むと、ほかのアプリのコピーの邪魔になる）
    if (ImGui::IsWindowAppearing())
        text = ClipboardText();
    if (ImGui::MenuItem(items.pasteLabel, "Ctrl+V", false, items.canPaste(text)))
        changed = items.paste(text) || changed;
    if (items.reset && ImGui::MenuItem("既定に戻す"))
        changed = items.reset() || changed;
    ImGui::EndPopup();
    return changed;
}

bool ValueMenu(const char* id, float* values, int count, float low, float high, const float* initial, bool slider) {
    MenuItems items;
    items.copy = [=] { return mdsviewer::ValuesToText(values, count); };
    items.canPaste = [=](const std::string& text) {
        float read[4];
        return mdsviewer::TextToValues(text, read, count, low, high);
    };
    items.paste = [=](const std::string& text) {
        float read[4];
        if (!mdsviewer::TextToValues(text, read, count, low, high) || std::equal(read, read + count, values))
            return false;
        std::copy(read, read + count, values);
        return true;
    };
    if (initial != nullptr)
        items.reset = [=] {
            const bool changed = !std::equal(initial, initial + count, values);
            std::copy(initial, initial + count, values);
            return changed;
        };
    items.sliderId = count == 1 && slider ? id : "";
    const std::string menu = std::string(id) + "##menu";
    return Menu(menu.c_str(), items);
}

bool ValueMenu(const char* id, bool* value, const bool* initial) {
    float number = *value ? 1.0f : 0.0f;
    const float first = initial != nullptr && *initial ? 1.0f : 0.0f;
    MenuItems items;
    items.copy = [&] { return mdsviewer::ValuesToText(&number, 1); };
    items.canPaste = [&](const std::string& text) {
        float read;
        return mdsviewer::TextToValues(text, &read, 1, 0.0f, 1.0f);
    };
    items.paste = [&](const std::string& text) {
        float read;
        if (!mdsviewer::TextToValues(text, &read, 1, 0.0f, 1.0f) || (read > 0.5f) == *value)
            return false;
        *value = read > 0.5f;
        return true;
    };
    if (initial != nullptr)
        items.reset = [&] {
            const bool changed = *value != (first > 0.5f);
            *value = first > 0.5f;
            return changed;
        };
    const std::string menu = std::string(id) + "##menu";
    return Menu(menu.c_str(), items);
}

bool TextMenu(const char* id, std::string* value) {
    const auto line = [](const std::string& text) {
        const std::size_t first = text.find_first_not_of(" \t\r\n\"");
        const std::size_t end = first == std::string::npos ? first : text.find_first_of("\r\n\"", first);
        return first == std::string::npos ? std::string() : text.substr(first, end == std::string::npos ? end : end - first);
    };
    MenuItems items;
    items.copy = [=] { return *value; };
    items.canPaste = [=](const std::string& text) { return !line(text).empty() && line(text).size() < 500; };
    items.paste = [=](const std::string& text) {
        const std::string next = line(text);
        const bool changed = next != *value;
        *value = next;
        return changed;
    };
    items.reset = [=] {
        const bool changed = !value->empty();
        value->clear();
        return changed;
    };
    const std::string menu = std::string(id) + "##menu";
    return Menu(menu.c_str(), items);
}

void UsePrivateClipboard() {
    ImGuiPlatformIO& platform = ImGui::GetPlatformIO();
    platform.Platform_SetClipboardTextFn = [](ImGuiContext*, const char* text) { privateClipboard = text; };
    platform.Platform_GetClipboardTextFn = [](ImGuiContext*) -> const char* { return privateClipboard.c_str(); };
}

} // namespace mdsui
