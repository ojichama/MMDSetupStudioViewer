#include "toggle_stroke.hpp"

#include <algorithm>

namespace mdsui {

bool ToggleStroke::Step(unsigned kind, unsigned item, bool current, bool pressed, bool over, bool held,
                        bool* next) {
    if (pressed) { // 引きの始まり: 押した部品を反転し、その値で続ける
        active_ = true;
        kind_ = kind;
        target_ = !current;
        done_.assign(1, item);
        *next = target_;
        return true;
    }
    if (!held) { // 離したら終わり
        active_ = false;
        done_.clear();
        return false;
    }
    if (!active_ || kind != kind_ || !over || std::find(done_.begin(), done_.end(), item) != done_.end())
        return false;
    done_.push_back(item);
    if (current == target_)
        return false; // もうその値（反転はしない）
    *next = target_;
    return true;
}

} // namespace mdsui
