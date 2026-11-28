#include "dock_layout.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace mdsui {

DockLayout::DockLayout(std::vector<DockCard> cards, Side defaultSide)
    : cards_(std::move(cards)), defaultSide_(defaultSide) {
    for (int i = 0; i < CardCount(); ++i)
        stack_[defaultSide_].push_back(i);
    shown_.assign(cards_.size(), true);
}

std::vector<int> DockLayout::VisibleStack(Side side) const {
    std::vector<int> visible;
    for (int card : stack_[side])
        if (shown_[card])
            visible.push_back(card);
    return visible;
}

void DockLayout::SetShown(int card, bool shown) {
    if (card >= 0 && card < CardCount())
        shown_[card] = shown;
}

DockLayout::Side DockLayout::SideOf(int card) const {
    for (int other : stack_[Left])
        if (other == card)
            return Left;
    return Right;
}

void DockLayout::SetFixedHeight(int card, float height) {
    if (card >= 0 && card < CardCount()) {
        cards_[card].fixedHeight = height;
        cards_[card].minHeight = height;
    }
}

void DockLayout::SetWidth(Side side, float width) {
    width_[side] = std::max(kMinWidth, width);
}

void DockLayout::Move(int card, Side side, int position) {
    if (card < 0 || card >= CardCount())
        return;
    for (std::vector<int>& stack : stack_)
        stack.erase(std::remove(stack.begin(), stack.end(), card), stack.end());
    std::vector<int>& target = stack_[side];
    position = std::max(0, std::min(position, static_cast<int>(target.size())));
    target.insert(target.begin() + position, card);
}

std::vector<float> DockLayout::Heights(Side side, float columnHeight, float gap) const {
    const std::vector<int> stack = VisibleStack(side);
    std::vector<float> heights(stack.size(), 0.0f);
    if (stack.empty())
        return heights;
    float left = columnHeight - gap * static_cast<float>(stack.size() - 1);
    // 決まった高さのカードを先に取る。
    std::vector<bool> settled(stack.size(), false);
    for (std::size_t i = 0; i < stack.size(); ++i) {
        const DockCard& card = cards_[stack[i]];
        if (card.fixedHeight > 0.0f) {
            heights[i] = std::max(card.fixedHeight, card.minHeight);
            left -= heights[i];
            settled[i] = true;
        }
    }
    // 残りを取り分で分ける。最小の高さを下回るカードは最小に固定して、残りで分け直す。
    for (;;) {
        float weights = 0.0f;
        for (std::size_t i = 0; i < stack.size(); ++i)
            if (!settled[i])
                weights += std::max(cards_[stack[i]].weight, 1.0f);
        if (weights <= 0.0f)
            break;
        bool clamped = false;
        for (std::size_t i = 0; i < stack.size(); ++i) {
            if (settled[i])
                continue;
            const DockCard& card = cards_[stack[i]];
            const float share = left * std::max(card.weight, 1.0f) / weights;
            if (share < card.minHeight) {
                heights[i] = card.minHeight;
                left -= card.minHeight;
                settled[i] = true;
                clamped = true;
                break;
            }
        }
        if (clamped)
            continue;
        for (std::size_t i = 0; i < stack.size(); ++i)
            if (!settled[i])
                heights[i] = left * std::max(cards_[stack[i]].weight, 1.0f) / weights;
        break;
    }
    return heights;
}

std::string DockLayout::Format() const {
    std::string out;
    const char* names[2] = {"left", "right"};
    for (int side = 0; side < 2; ++side) {
        out += names[side];
        out += '=';
        for (std::size_t i = 0; i < stack_[side].size(); ++i) {
            if (i > 0)
                out += ',';
            out += cards_[stack_[side][i]].key;
        }
        out += '\n';
    }
    for (int card = 0; card < CardCount(); ++card)
        if (cards_[card].key == "vmd" || cards_[card].hideable)
            out += cards_[card].key + (shown_[card] ? "=1\n" : "=0\n");
    char line[64];
    std::snprintf(line, sizeof line, "leftw=%d\nrightw=%d\n", static_cast<int>(width_[Left] + 0.5f),
                  static_cast<int>(width_[Right] + 0.5f));
    out += line;
    return out;
}

void DockLayout::Parse(const std::string& text) {
    std::vector<int> parsed[2];
    std::vector<bool> seen(cards_.size(), false);
    float widths[2] = {width_[Left], width_[Right]};
    bool any = false;

    std::size_t start = 0;
    while (start < text.size()) {
        std::size_t end = text.find('\n', start);
        if (end == std::string::npos)
            end = text.size();
        std::string line = text.substr(start, end - start);
        start = end + 1;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' '))
            line.pop_back();
        const std::size_t equals = line.find('=');
        if (equals == std::string::npos)
            continue;
        const std::string name = line.substr(0, equals), value = line.substr(equals + 1);
        if (name == "leftw" || name == "rightw") {
            const float width = static_cast<float>(std::atoi(value.c_str()));
            if (width > 0.0f)
                widths[name == "leftw" ? Left : Right] = std::max(kMinWidth, width);
            continue;
        }
        {
            bool shownLine = false; // 出し入れの行（vmd= か、しまえるカードの <名前>=）
            for (int card = 0; card < CardCount(); ++card)
                if (cards_[card].key == name && (name == "vmd" || cards_[card].hideable)) {
                    shown_[card] = value == "1";
                    shownLine = true;
                }
            if (shownLine)
                continue;
        }
        if (name != "left" && name != "right")
            continue; // 知らない行は読み飛ばす
        any = true;
        const Side side = name == "left" ? Left : Right;
        std::size_t at = 0;
        while (at <= value.size()) {
            std::size_t comma = value.find(',', at);
            if (comma == std::string::npos)
                comma = value.size();
            const std::string key = value.substr(at, comma - at);
            at = comma + 1;
            // 前の版の "panel" は、ボーン・制御・IK・モーフの 4 枚をまとめた名前（Win32 版の ParseStack）。
            static const char* const kPanel[] = {"bone", "control", "ik", "morph"};
            const bool panel = key == "panel";
            for (int part = 0; part < (panel ? 4 : 1); ++part) {
                const std::string name = panel ? kPanel[part] : key;
                for (int card = 0; card < CardCount(); ++card)
                    if (cards_[card].key == name && !seen[card]) { // 2 回目に出た名前は捨てる
                        parsed[side].push_back(card);
                        seen[card] = true;
                    }
            }
        }
    }
    width_[Left] = widths[Left];
    width_[Right] = widths[Right];
    if (!any)
        return; // 列の行が無ければ並びは変えない
    for (int card = 0; card < CardCount(); ++card)
        if (!seen[card])
            parsed[defaultSide_].push_back(card);
    stack_[Left] = parsed[Left];
    stack_[Right] = parsed[Right];
}

} // namespace mdsui
