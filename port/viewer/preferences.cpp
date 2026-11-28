#include "preferences.hpp"
#include "value_edit.hpp"

#include "ui_theme.hpp"

#include "imgui_internal.h" // BringWindowToDisplayFront

#include <SDL3/SDL.h>

#include <cstdio>
#include <cstring>

namespace mdsviewer {

namespace {
const char* const kPages[] = {"テーマ", "大きさ・文字", "エフェクトの場所"};
constexpr int kPageCount = 3;

ImVec4 ToFloat(std::uint32_t c) { return ImGui::ColorConvertU32ToFloat4(c); }
std::uint32_t ToU32(const float rgb[3]) {
    return ImGui::ColorConvertFloat4ToU32(ImVec4(rgb[0], rgb[1], rgb[2], 1.0f));
}

// 補足の一文（窓の幅で折り返す）。
void Hint(const char* text) {
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextDisabled("%s", text);
    ImGui::PopTextWrapPos();
}

void Heading(const char* text) {
    if (mdsui::TitleFont() != nullptr)
        ImGui::PushFont(mdsui::TitleFont());
    ImGui::TextUnformatted(text);
    if (mdsui::TitleFont() != nullptr)
        ImGui::PopFont();
}
} // namespace

void PreferencesWindow::Open(int page) {
    open_ = true;
    justOpened_ = true;
    if (page >= 0 && page < kPageCount)
        page_ = page;
}

PreferencesChange PreferencesWindow::Draw(ThemeStore& themes, int& current, UiSettings& settings, EffectPaths& effects,
                                          const EffectPaths& launch, SDL_Window* window) {
    PreferencesChange change;
    {
        // フォルダを選ぶ窓の結果は、窓を閉じていても受け取る。
        std::lock_guard<std::mutex> guard(pickLock_);
        if (pickedReady_) {
            std::string& into = picking_ == 0 ? effects.ray : effects.alt;
            into = CleanFolder(picked_);
            SDL_strlcpy(editing_[picking_ == 0 ? 0 : 1], into.c_str(), sizeof editing_[0]);
            pickedReady_ = false;
            change.effects = true;
        }
    }
    if (!open_)
        return change;
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const ImVec2 size(mdsui::Sc(620.0f), mdsui::Sc(560.0f));
    if (justOpened_) {
        // 開くたびに、窓の真ん中へ（窓より大きければ窓に合わせる）。
        const ImVec2 fit(size.x < viewport->Size.x - mdsui::Sc(40.0f) ? size.x : viewport->Size.x - mdsui::Sc(40.0f),
                         size.y < viewport->Size.y - mdsui::Sc(40.0f) ? size.y : viewport->Size.y - mdsui::Sc(40.0f));
        ImGui::SetNextWindowSize(fit);
        ImGui::SetNextWindowPos(ImVec2(viewport->Pos.x + (viewport->Size.x - fit.x) * 0.5f,
                                       viewport->Pos.y + (viewport->Size.y - fit.y) * 0.5f));
        ImGui::SetNextWindowFocus();
        justOpened_ = false;
    }
    ImGui::SetNextWindowSizeConstraints(ImVec2(mdsui::Sc(420.0f), mdsui::Sc(320.0f)), ImVec2(1e6f, 1e6f));
    // 浮かべる窓なので、カードと違って縁を付ける（地の色が近い配色でも、窓の端が分かるように）。
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_Border, mdsui::Contrast(mdsui::color::kCard, 0.25f));
    const bool visible = ImGui::Begin("プリファレンス###preferences", &open_,
                                      ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings |
                                          ImGuiWindowFlags_NoDocking);
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
    // カード（毎フレーム描き直す固定の窓）より、いつも手前に出す。色を選ぶ窓などのポップアップが
    // 開いている間は、そちらを隠さないよう動かさない。
    if (!ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId))
        ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
    if (visible) {
        // 左: 項目（Blender のプリファレンスと同じく、縦に並べる）。
        const float navWidth = mdsui::Sc(130.0f);
        if (mdsui::BeginWell("##prefsNav", ImVec2(navWidth, 0.0f))) {
            for (int i = 0; i < kPageCount; ++i)
                if (mdsui::ListRow(kPages[i], page_ == i))
                    page_ = i;
        }
        mdsui::EndWell();
        ImGui::SameLine(0.0f, mdsui::Sc(10.0f));
        // 右: 中身（下に一言を出す分だけ空ける）。
        const float noticeHeight = ImGui::GetTextLineHeightWithSpacing();
        ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(0, 0, 0, 0)); // 中身は窓の地のまま
        ImGui::BeginChild("##prefsBody", ImVec2(0.0f, -noticeHeight), ImGuiChildFlags_None);
        ImGui::PopStyleColor();
        if (page_ == 0)
            DrawThemePage(themes, current, change);
        else if (page_ == 1)
            DrawSizePage(themes, current, settings, change);
        else
            DrawEffectPage(effects, launch, window, change);
        ImGui::EndChild();
        ImGui::TextDisabled("%s", notice_.c_str());
    }
    ImGui::End();
    return change;
}

void PreferencesWindow::DrawThemePage(ThemeStore& themes, int& current, PreferencesChange& change) {
    Heading("配色");
    // 一覧（組み込みの 6 種類と、自分で作ったもの）。
    const float rowHeight = ImGui::GetTextLineHeight() + mdsui::Sc(4.0f) + mdsui::Sc(1.0f);
    const int rows = themes.Count() < 9 ? themes.Count() : 9;
    if (mdsui::BeginWell("##themes", ImVec2(0.0f, rowHeight * rows + mdsui::Sc(14.0f)))) {
        for (int i = 0; i < themes.Count(); ++i) {
            const Theme& t = themes.At(i);
            char label[192];
            std::snprintf(label, sizeof label, "%s%s###theme%d", t.name.c_str(), t.builtIn ? "" : "　（自作）", i);
            if (mdsui::ListRow(label, i == current) && i != current) {
                current = i;
                renaming_ = -1;
                mdsui::UseColors(themes.At(current).colors);
                change.current = true;
            }
        }
    }
    mdsui::EndWell();

    // 一覧の下のボタン。組み込みは複製だけ（名前・色を戻す・削除は自作のものだけ）。
    const Theme selected = themes.At(current); // 写しを持つ（複製で一覧が伸びると参照は使えない）
    const ImVec2 button(0.0f, mdsui::Sc(24.0f));
    if (mdsui::PillButton("複製", button, mdsui::Pill::Soft)) {
        current = themes.Duplicate(current);
        mdsui::UseColors(themes.At(current).colors);
        change.themes = change.current = true;
        notice_ = "コピーを作りました。色はこのコピーで変えられます。";
    }
    ImGui::BeginDisabled(selected.builtIn);
    ImGui::SameLine();
    if (mdsui::PillButton("名前を変える", button, mdsui::Pill::Soft)) {
        renaming_ = current;
        std::snprintf(name_, sizeof name_, "%s", selected.name.c_str());
    }
    ImGui::SameLine();
    if (mdsui::PillButton("元の色に戻す", button, mdsui::Pill::Soft) && themes.ResetColors(current)) {
        mdsui::UseColors(themes.At(current).colors);
        change.themes = true;
        notice_ = "複製元の色に戻しました。";
    }
    ImGui::SameLine();
    if (mdsui::PillButton("削除", button, mdsui::Pill::Soft)) {
        const std::string name = selected.name;
        if (themes.Remove(current)) {
            current = 0;
            mdsui::UseColors(themes.At(current).colors);
            change.themes = change.current = true;
            notice_ = "「" + name + "」を消しました。";
        }
    }
    ImGui::EndDisabled();
    if (renaming_ == current && !themes.At(current).builtIn) {
        ImGui::SetNextItemWidth(mdsui::Sc(220.0f));
        const bool enter = ImGui::InputText("##themeName", name_, sizeof name_, ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine();
        if (mdsui::PillButton("決定", button, mdsui::Pill::Primary) || enter) {
            if (themes.Rename(current, name_)) {
                change.themes = true;
                renaming_ = -1;
                notice_.clear();
            } else {
                notice_ = "その名前は使えません（空、またはほかと同じ）。";
            }
        }
        ImGui::SameLine();
        if (mdsui::PillButton("やめる", button, mdsui::Pill::Soft))
            renaming_ = -1;
    }

    ImGui::Dummy(ImVec2(0.0f, mdsui::Sc(6.0f)));
    Heading("色");
    if (selected.builtIn)
        Hint("組み込みの配色です。色を変えると、自動でコピーを作ってそちらを変えます。");
    // 14 色。見本を押すと色を選ぶ窓が開く（16 進も入れられる）。
    if (ImGui::BeginTable("##colors", 3, ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("見本", ImGuiTableColumnFlags_WidthFixed, mdsui::Sc(34.0f));
        ImGui::TableSetupColumn("名前", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("値", ImGuiTableColumnFlags_WidthFixed, mdsui::Sc(70.0f));
        for (int which = 0; which < palette::kColorCount; ++which) {
            const std::uint32_t value = palette::ColorAt(themes.At(current).colors, which);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            const ImVec4 f = ToFloat(value);
            float rgb[3] = {f.x, f.y, f.z};
            ImGui::PushID(which);
            const bool edited = ImGui::ColorEdit3("##color", rgb,
                                                  ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel |
                                                      ImGuiColorEditFlags_DisplayHex);
            ImGui::PopID();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(palette::ColorLabel(which));
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled("#%s", palette::FormatHex(value).c_str());
            if (edited) {
                if (themes.At(current).builtIn) {
                    const std::string from = themes.At(current).name;
                    current = themes.Duplicate(current);
                    change.current = true;
                    notice_ = "「" + from + "」は元のまま残し、コピーを作って色を変えています。";
                }
                themes.SetColor(current, which, ToU32(rgb));
                mdsui::UseColors(themes.At(current).colors);
                change.themes = true;
            }
        }
        ImGui::EndTable();
    }
}

void PreferencesWindow::DrawSizePage(ThemeStore& themes, int& current, UiSettings& settings,
                                     PreferencesChange& change) {
    Heading("大きさ・文字");
    const float labelWidth = mdsui::Sc(130.0f), valueWidth = mdsui::Sc(62.0f);
    static UiSettings defaults;
    for (int which = 0; which < kUiSettingCount; ++which) {
        const UiSettingInfo& info = UiSettingAt(which);
        float& value = UiSettingValue(settings, which);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(info.label);
        ImGui::SameLine(labelWidth);
        float t = (value - info.min) / (info.max - info.min);
        const float width = ImGui::GetContentRegionAvail().x - valueWidth - mdsui::Sc(8.0f);
        char id[32];
        std::snprintf(id, sizeof id, "##setting%d", which);
        if (mdsui::Slider(id, &t, width > mdsui::Sc(80.0f) ? width : mdsui::Sc(80.0f))) {
            // 5% 刻み（細かすぎると、同じ値に戻しにくい）。
            float next = info.min + t * (info.max - info.min);
            next = static_cast<float>(static_cast<int>(next * 20.0f + 0.5f)) / 20.0f;
            if (next != value) {
                value = next;
                change.settings = true;
            }
        }
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        // 数字を打てる欄（打ち終えたら、範囲に丸めて入れる）。
        static int typing = -1;
        static float percent = 100.0f;
        float shown = typing == which ? percent : value * 100.0f;
        ImGui::SetNextItemWidth(valueWidth);
        std::snprintf(id, sizeof id, "##settingNumber%d", which);
        ImGui::InputFloat(id, &shown, 0.0f, 0.0f, "%.0f%%", ImGuiInputTextFlags_AutoSelectAll);
        if (ImGui::IsItemActive()) {
            typing = which;
            percent = shown;
        } else if (typing == which) {
            typing = -1;
        }
        bool entered = ImGui::IsItemDeactivatedAfterEdit();
        const float first = UiSettingValue(defaults, which) * 100.0f;
        entered |= mdsui::ValueMenu(id, &shown, 1, info.min * 100.0f, info.max * 100.0f, &first, false);
        if (entered) {
            value = std::min(std::max(shown * 0.01f, info.min), info.max);
            change.settings = true;
        }
    }
    if (change.settings)
        mdsui::ApplySettings(settings);
    Hint("UI の大きさと文字は、窓の大きさから決まる倍率にさらに掛けます。"
         "すりガラスを上げると、カードとバーが透けて後ろの光が見え、縁が白く光ります。");

    ImGui::Dummy(ImVec2(0.0f, mdsui::Sc(8.0f)));
    Heading("まとめて変える");
    const ImVec2 button(0.0f, mdsui::Sc(24.0f));
    if (mdsui::PillButton("標準に戻す", button, mdsui::Pill::Soft)) {
        settings = UiSettings();
        mdsui::ApplySettings(settings);
        change.settings = true;
        notice_ = "大きさ・文字・角の丸み・グラデーション・すりガラス・スクロールバーの幅を標準に戻しました"
                  "（配色はそのまま）。";
    }
}

void PreferencesWindow::OnFolderPicked(void* self, const char* const* files, int) {
    if (files == nullptr || files[0] == nullptr)
        return; // やめた・失敗
    PreferencesWindow& window = *static_cast<PreferencesWindow*>(self);
    std::lock_guard<std::mutex> guard(window.pickLock_);
    window.picked_ = files[0];
    window.pickedReady_ = true;
}

// エフェクト（ray-mmd・AlternativeFull）のフォルダ。ここで決めた場所は、すべてのモデルで使う。
void PreferencesWindow::DrawEffectPage(EffectPaths& effects, const EffectPaths& launch, SDL_Window* window,
                                       PreferencesChange& change) {
    struct Item {
        const char* heading;
        const char* mark;    // フォルダの中にあるはずのもの（無ければ知らせる）
        const char* example; // 欄が空のときに薄く出す例
    };
    static const Item kItems[2] = {
        {"ray-mmd", "Materials", "ray-mmd-1.5.2 のフォルダ（中に Materials・Skybox・Shader がある所）"},
        {"AlternativeFull", "AlternativeFull.fxsub", "AlternativeFull のフォルダ（AlternativeFull.fxsub がある所）"},
    };
    const ImVec2 button(mdsui::Sc(52.0f), mdsui::Sc(24.0f));
    const float gap = mdsui::Sc(4.0f);
    for (int i = 0; i < 2; ++i) {
        std::string& value = i == 0 ? effects.ray : effects.alt;
        const std::string& given = i == 0 ? launch.ray : launch.alt;
        ImGui::PushID(i);
        if (i > 0)
            ImGui::Dummy(ImVec2(0.0f, mdsui::Sc(6.0f)));
        Heading(kItems[i].heading);
        // 入力欄（打っている間は欄の中身を使い、離したら整えて入れる）。
        if (!editingActive_[i])
            SDL_strlcpy(editing_[i], value.c_str(), sizeof editing_[i]);
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 2.0f * (button.x + gap));
        ImGui::InputTextWithHint("##folder", kItems[i].example, editing_[i], sizeof editing_[i]);
        editingActive_[i] = ImGui::IsItemActive();
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            value = CleanFolder(editing_[i]);
            change.effects = true;
        }
        if (ImGui::IsItemHovered() && !value.empty())
            ImGui::SetTooltip("%s", value.c_str());
        if (mdsui::TextMenu("##folder", &value)) {
            value = CleanFolder(value);
            change.effects = true;
        }
        ImGui::SameLine(0.0f, gap);
        if (mdsui::PillButton("選ぶ", button, mdsui::Pill::Soft)) {
            {
                std::lock_guard<std::mutex> guard(pickLock_);
                picking_ = i;
            }
            const std::string start = value.empty() ? std::string() : value + "/";
            SDL_ShowOpenFolderDialog(OnFolderPicked, this, window, start.empty() ? nullptr : start.c_str(), false);
        }
        ImGui::SameLine(0.0f, gap);
        ImGui::BeginDisabled(value.empty());
        if (mdsui::PillButton("外す", button, mdsui::Pill::Soft)) {
            value.clear();
            editing_[i][0] = 0;
            change.effects = true;
        }
        ImGui::EndDisabled();
        // いまの状態の一言。
        if (!given.empty()) {
            Hint("いまは、Blender のアドオンの設定で決めた、次の場所を使っています。ここの場所は、Blender の設定が空のときに使います。");
            ImGui::TextDisabled("  %s", given.c_str());
        } else if (value.empty()) {
            Hint("空のときは、シェーディングの画面でモデルごとに選んだ場所を使います。");
        } else if (!SDL_GetPathInfo((value + "/" + kItems[i].mark).c_str(), nullptr)) {
            const std::string text = std::string("このフォルダに ") + kItems[i].mark + " がありません。場所を確かめてください。";
            ImGui::PushStyleColor(ImGuiCol_Text, mdsui::color::kAccent);
            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextUnformatted(text.c_str());
            ImGui::PopTextWrapPos();
            ImGui::PopStyleColor();
        } else {
            Hint("すべてのモデルで、この場所を使います（モデルごとに選んだ場所より先）。");
        }
        ImGui::PopID();
    }
    ImGui::Dummy(ImVec2(0.0f, mdsui::Sc(8.0f)));
    Hint("ray-mmd・AlternativeFull はビューアに入っていません。お手元のフォルダを指してください。"
         "使う順は、Blender のアドオンの設定 → ここ → モデルごとに選んだ場所 です。");
}

} // namespace mdsviewer
