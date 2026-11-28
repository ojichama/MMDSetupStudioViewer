// ===========================================================================
// ToggleStroke: 押したまま引いて、入り切りを続けて替える（Blender のアウトライナーの目の印と同じ）
// ===========================================================================
// 使う側が知っていればよいこと:
//   - 入り切りの部品（目の印・チェック・グループのボタン）は、毎フレーム自分の番で Step を呼ぶ。
//   - 押した部品はその場で反転し、その値が「この引きの値」になる。
//   - ボタンを押したまま、同じ種類（kind）の別の部品の上へ来ると、その部品をこの引きの値にする。
//     1 回の引きで、同じ部品は 1 度しか替えない（行き来しても、ばたつかない）。
//   - ボタンを離すと引きは終わる。
// 画面の部品（ImGui）には依らない。kind と item は呼ぶ側が決める番号。
// ===========================================================================
#pragma once
#include <vector>

namespace mdsui {

class ToggleStroke {
public:
    // current: いまの値。pressed: この部品の上でボタンを押したフレームか。over: マウスがこの部品の上か。
    // held: 左ボタンを押したままか。値を替えるときは true を返し、*next に新しい値。
    bool Step(unsigned kind, unsigned item, bool current, bool pressed, bool over, bool held, bool* next);
    bool Active() const { return active_; }

private:
    bool active_ = false;
    unsigned kind_ = 0;
    bool target_ = false;
    std::vector<unsigned> done_; // この引きで、もう替えた（か、通った）部品
};

} // namespace mdsui
