#include "card_dock.hpp"

#include "ui_theme.hpp"

#include <algorithm>
#include <cmath>

namespace mdsui {

namespace {
constexpr float kGap = 8.0f;       // カードどうし・列と 3D ビューのすき間（論理値）
constexpr float kMinView = 200.0f; // 3D ビューに残す最小の幅（論理値）
constexpr float kTitleBand = 30.0f; // 見出しの、つかめる帯の高さ（論理値）
} // namespace

CardDock::CardDock(DockLayout layout, std::vector<std::string> titles)
    : layout_(std::move(layout)), titles_(std::move(titles)) {
    cardRects_.resize(static_cast<std::size_t>(layout_.CardCount()));
}

void CardDock::SetShown(int card, bool shown) {
    if (card < 0 || card >= layout_.CardCount() || shown == Shown(card))
        return;
    const DockLayout::Side side = layout_.SideOf(card);
    // その列に、ほかに見えているカードがあるなら、動かさずにすぐ切り替える。
    bool alone = true;
    for (int other : layout_.VisibleStack(side))
        alone = alone && other == card;
    if (!alone) {
        layout_.SetShown(card, shown);
        sliding_ = -1;
        changed_ = true;
        return;
    }
    if (shown)
        layout_.SetShown(card, true); // しまうときは、スライドが終わってから外す
    sliding_ = card;
    slideIn_ = shown;
    slideStart_ = ImGui::GetTime();
    changed_ = shown;
}

void CardDock::Arrange(ImVec2 bodyPosition, ImVec2 bodySize) {
    bodyPosition_ = bodyPosition;
    bodySize_ = bodySize;
    const float gap = Sc(kGap);

    // 出し入れの途中なら、その列がどれだけ出ているか（0〜1）。
    float out[2] = {1.0f, 1.0f};
    if (sliding_ >= 0) {
        const float seconds = static_cast<float>(ImGui::GetTime() - slideStart_);
        const float t = std::min(1.0f, seconds / (slideIn_ ? 0.220f : 0.180f));
        const int side = layout_.SideOf(sliding_);
        // 出すときは終わりをゆるやかに、しまうときは始めをゆるやかに。
        out[side] = slideIn_ ? 1.0f - std::pow(1.0f - t, 3.0f) : 1.0f - t * t * t;
        if (t >= 1.0f) {
            if (!slideIn_) {
                layout_.SetShown(sliding_, false);
                changed_ = true;
            }
            sliding_ = -1;
            out[side] = 1.0f;
        }
    }
    const std::vector<int> visible[2] = {layout_.VisibleStack(DockLayout::Left),
                                         layout_.VisibleStack(DockLayout::Right)};
    const bool has[2] = {!visible[0].empty(), !visible[1].empty()};

    // 3D ビューが最小の幅を切らないよう、列の幅を右 → 左の順に縮める（最小 240 までは）。
    float width[2] = {has[0] ? layout_.Width(DockLayout::Left) : 0.0f,
                      has[1] ? layout_.Width(DockLayout::Right) : 0.0f};
    const float room = bodySize.x / Scale() - kMinView - kGap * static_cast<float>(has[0] + has[1]);
    for (int side = 1; side >= 0; --side) {
        const float over = width[0] + width[1] - room;
        if (has[side] && over > 0.0f)
            width[side] = std::max(DockLayout::kMinWidth, width[side] - over);
    }
    columnWidth_[0] = has[0] ? Sc(width[0]) : 0.0f;
    columnWidth_[1] = has[1] ? Sc(width[1]) : 0.0f;
    // 列が取る幅（すき間込み）。出し入れの途中は、その割合だけ。列そのものは端の外から滑り込む。
    const float taken[2] = {has[0] ? (columnWidth_[0] + gap) * out[0] : 0.0f,
                            has[1] ? (columnWidth_[1] + gap) * out[1] : 0.0f};
    columnX_[0] = bodyPosition.x - (has[0] ? (columnWidth_[0] + gap) * (1.0f - out[0]) : 0.0f);
    columnX_[1] = bodyPosition.x + bodySize.x - columnWidth_[1] +
                  (has[1] ? (columnWidth_[1] + gap) * (1.0f - out[1]) : 0.0f);
    viewPosition_ = ImVec2(bodyPosition.x + taken[0], bodyPosition.y);
    viewSize_ = ImVec2(bodySize.x - taken[0] - taken[1], bodySize.y);

    for (Rect& rect : cardRects_)
        rect = Rect{};
    for (int side = 0; side < 2; ++side) {
        const DockLayout::Side which = static_cast<DockLayout::Side>(side);
        const std::vector<int>& stack = visible[side];
        const std::vector<float> heights =
            layout_.Heights(which, bodySize.y / Scale(), kGap);
        float y = bodyPosition.y;
        for (std::size_t i = 0; i < stack.size(); ++i) {
            // 最後のカードは列の下端に合わせる（丸めの端数を残さない）。
            const float height = i + 1 == stack.size() ? bodyPosition.y + bodySize.y - y
                                                       : Sc(heights[i]);
            cardRects_[stack[i]] = Rect{ImVec2(columnX_[side], y), ImVec2(columnWidth_[side], height)};
            y += height + gap;
        }
    }
}

void CardDock::DrawSplitters() {
    const float gap = Sc(kGap);
    for (int side = 0; side < 2; ++side) {
        if (columnWidth_[side] <= 0.0f)
            continue;
        const DockLayout::Side which = static_cast<DockLayout::Side>(side);
        const float x = side == 0 ? columnX_[0] + columnWidth_[0] : columnX_[1] - gap;
        ImGui::SetNextWindowPos(ImVec2(x, bodyPosition_.y));
        ImGui::SetNextWindowSize(ImVec2(gap, bodySize_.y));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1.0f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(0, 0, 0, 0));
        if (ImGui::Begin(side == 0 ? "##splitLeft" : "##splitRight", nullptr,
                         ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking)) {
            ImGui::InvisibleButton("##grip", ImVec2(gap, bodySize_.y));
            const bool hot = ImGui::IsItemHovered() || ImGui::IsItemActive();
            if (hot)
                ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
            if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                layout_.ResetWidth(which);
                changed_ = true;
            } else if (ImGui::IsItemActive() && ImGui::GetIO().MouseDelta.x != 0.0f) {
                // 左の列は右へ引くと広がり、右の列は左へ引くと広がる。
                const float delta = ImGui::GetIO().MouseDelta.x / Scale();
                layout_.SetWidth(which, columnWidth_[side] / Scale() + (side == 0 ? delta : -delta));
            }
            if (ImGui::IsItemDeactivated())
                changed_ = true; // 引き終わったら保存の合図
            if (hot) { // つまめることが分かるよう、真ん中に短い線を出す
                const float middle = bodyPosition_.y + bodySize_.y * 0.5f;
                ImGui::GetWindowDrawList()->AddLine(ImVec2(x + gap * 0.5f, middle - Sc(18.0f)),
                                                    ImVec2(x + gap * 0.5f, middle + Sc(18.0f)),
                                                    Contrast(color::kPage, 0.30f), Sc(2.0f));
            }
        }
        ImGui::End();
        ImGui::PopStyleColor();
        ImGui::PopStyleVar(2);
    }
}

bool CardDock::BeginCard(int card) {
    const Rect& rect = cardRects_[static_cast<std::size_t>(card)];
    began_ = rect.size.x > 0.0f && rect.size.y > 0.0f;
    if (!began_)
        return false;
    const bool open = mdsui::BeginCard(titles_[static_cast<std::size_t>(card)].c_str(),
                                       rect.position, rect.size);
    if (open) {
        // 見出しの帯をつかめるようにする。押したまま少し動かしたらドラッグ開始。
        const ImVec2 resume = ImGui::GetCursorScreenPos();
        ImGui::SetCursorScreenPos(rect.position);
        ImGui::InvisibleButton("##title", ImVec2(rect.size.x, Sc(kTitleBand)));
        if (ImGui::IsItemHovered() || ImGui::IsItemActive())
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        if (ImGui::IsItemActive()) {
            pressed_ = card;
            if (dragging_ < 0 && ImGui::IsMouseDragging(ImGuiMouseButton_Left, Sc(4.0f))) {
                dragging_ = card;
                hintStart_ = ImGui::GetTime();
            }
        }
        ImGui::SetCursorScreenPos(resume);
        if (dragging_ == card) { // つかんでいる間は元のカードを薄くして、動かしていることを見せる
            ImGui::GetWindowDrawList()->AddRectFilled(
                rect.position, ImVec2(rect.position.x + rect.size.x, rect.position.y + rect.size.y),
                (color::kCard & 0x00FFFFFFu) | 0x99000000u, Sc(kCardRadius));
        }
    }
    return open;
}

void CardDock::EndCard() {
    if (began_)
        mdsui::EndCard();
    began_ = false;
}

// いまのマウスの位置に落としたら、どの列の何番目に入るか。slot は目印を出す場所。
void CardDock::DropTarget(DockLayout::Side& side, int& position, Rect& slot) const {
    const ImVec2 mouse = ImGui::GetIO().MousePos;
    const float gap = Sc(kGap);
    side = mouse.x < bodyPosition_.x + bodySize_.x * 0.5f ? DockLayout::Left : DockLayout::Right;
    position = 0;
    // 落とす列の、つかんでいるカード以外を上から見て、中心より下なら次の位置。
    float y = bodyPosition_.y - gap * 0.5f; // 目印の高さ（カードとカードの間）
    for (int card : layout_.VisibleStack(side)) {
        if (card == dragging_)
            continue;
        const Rect& rect = cardRects_[static_cast<std::size_t>(card)];
        if (mouse.y > rect.position.y + rect.size.y * 0.5f) {
            ++position;
            y = rect.position.y + rect.size.y + gap * 0.5f;
        }
    }
    // 列がまだ無い側なら、既定の幅の列ができる場所に出す。
    float width = columnWidth_[side];
    float x = columnX_[side];
    if (width <= 0.0f) {
        width = Sc(layout_.Width(side));
        x = side == DockLayout::Left ? bodyPosition_.x : bodyPosition_.x + bodySize_.x - width;
    }
    y = std::max(bodyPosition_.y, std::min(y, bodyPosition_.y + bodySize_.y));
    slot = Rect{ImVec2(x, y), ImVec2(width, 0.0f)};
}

bool CardDock::Finish() {
    if (dragging_ >= 0) {
        DockLayout::Side side;
        int position;
        Rect slot;
        DropTarget(side, position, slot);

        // 落とす先の目印: スレートの帯。150ms でフェードして出る（Win32 版と同じ長さ）。
        const float fade =
            std::min(1.0f, static_cast<float>(ImGui::GetTime() - hintStart_) / 0.150f);
        const ImU32 alpha = static_cast<ImU32>(fade * 255.0f + 0.5f) << 24;
        ImDrawList* list = ImGui::GetForegroundDrawList();
        const float half = Sc(3.0f);
        list->AddRectFilled(ImVec2(slot.position.x, slot.position.y - half),
                            ImVec2(slot.position.x + slot.size.x, slot.position.y + half),
                            (color::kAccent & 0x00FFFFFFu) | alpha, half);
        // 列がまだ無い側へ落とすときは、列ができる範囲も薄く見せる。
        if (columnWidth_[side] <= 0.0f)
            list->AddRectFilled(
                ImVec2(slot.position.x, bodyPosition_.y),
                ImVec2(slot.position.x + slot.size.x, bodyPosition_.y + bodySize_.y),
                (color::kAccent & 0x00FFFFFFu) | (static_cast<ImU32>(fade * 40.0f) << 24),
                Sc(kCardRadius));
        // つかんでいるカードの名前を、マウスのそばに出す。
        const std::string& title = titles_[static_cast<std::size_t>(dragging_)];
        const ImVec2 mouse = ImGui::GetIO().MousePos;
        const ImVec2 text = ImGui::CalcTextSize(title.c_str());
        const ImVec2 lo(mouse.x + Sc(12.0f), mouse.y + Sc(10.0f));
        const ImVec2 hi(lo.x + text.x + Sc(20.0f), lo.y + text.y + Sc(10.0f));
        list->AddRectFilled(lo, hi, (color::kAccent & 0x00FFFFFFu) | alpha, Sc(kPillRadius));
        list->AddText(ImVec2(lo.x + Sc(10.0f), lo.y + Sc(5.0f)),
                      (color::kCard & 0x00FFFFFFu) | alpha, title.c_str());
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);

        if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            // position は見えているカードだけで数えた位置。しまってあるカードを含む並びでの位置に直す。
            const std::vector<int>& all = layout_.Stack(side);
            int seen = 0, insertAt = 0;
            for (; insertAt < static_cast<int>(all.size()) && seen < position; ++insertAt)
                if (all[insertAt] != dragging_ && layout_.Shown(all[insertAt]))
                    ++seen;
            int before = 0; // 動かすカードを抜いたあとの並びでの位置
            for (int k = 0; k < insertAt; ++k)
                before += all[k] != dragging_ ? 1 : 0;
            position = before;
            layout_.Move(dragging_, side, position);
            dragging_ = -1;
            changed_ = true;
        }
    }
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
        pressed_ = -1;
    const bool changed = changed_;
    changed_ = false;
    return changed;
}

} // namespace mdsui
