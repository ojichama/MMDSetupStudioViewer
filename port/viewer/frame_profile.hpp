// ===========================================================================
// FrameProfile: 1 周の中の段階ごとの時間を測る（確認用。MDS_VIEWER_PROFILE のときだけ）
// ===========================================================================
// 周の初めに Begin()、段階の終わりごとに Mark("名前")。前の印からの時間がその名前に足される。
// 2 秒ごとに、1 周あたりの平均（ミリ秒）を 1 行にまとめて report へ渡す。
// 名前は呼ぶ側が持ち続ける文字列（文字列の定数）。
// ===========================================================================
#pragma once

#include <SDL3/SDL.h>

#include <cstdio>
#include <cstring>

namespace mdsviewer {

class FrameProfile {
public:
    explicit FrameProfile(bool on) : on_(on) {}
    bool On() const { return on_; }

    void Begin() {
        if (!on_)
            return;
        const Uint64 now = SDL_GetTicksNS();
        if (frames_ == 0)
            windowStart_ = now;
        last_ = now;
    }

    void Mark(const char* name) {
        if (!on_)
            return;
        const Uint64 now = SDL_GetTicksNS();
        int slot = 0;
        while (slot < count_ && std::strcmp(names_[slot], name) != 0)
            ++slot;
        if (slot == count_) {
            if (count_ == kMax)
                return;
            names_[count_++] = name;
        }
        totals_[slot] += now - last_;
        last_ = now;
    }

    // 周の終わりに呼ぶ。2 秒たっていたら report に 1 行渡して数え直す。
    void End(void (*report)(const char* line)) {
        if (!on_)
            return;
        ++frames_;
        const Uint64 now = SDL_GetTicksNS();
        if (now - windowStart_ < 2000000000ull)
            return;
        char line[512];
        const double seconds = static_cast<double>(now - windowStart_) * 1e-9;
        int used = std::snprintf(line, sizeof line, "profile: %.1f fps, ms/frame:",
                                 frames_ / seconds);
        for (int i = 0; i < count_ && used < static_cast<int>(sizeof line); ++i) {
            used += std::snprintf(line + used, sizeof line - used, " %s %.2f", names_[i],
                                  static_cast<double>(totals_[i]) * 1e-6 / frames_);
            totals_[i] = 0;
        }
        report(line);
        frames_ = 0;
    }

private:
    static constexpr int kMax = 16;
    bool on_;
    const char* names_[kMax] = {};
    Uint64 totals_[kMax] = {};
    int count_ = 0;
    int frames_ = 0;
    Uint64 windowStart_ = 0, last_ = 0;
};

} // namespace mdsviewer
