// ToggleStroke（押したまま引いて入り切りを続けて替える）の決まりを確かめる。
#include "toggle_stroke.hpp"

#include <cstdio>
#include <vector>

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s: %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        ++g_failed;
}

// 並んだ部品（値の列）の上をマウスが動く、を 1 フレームずつ流す。
struct Row {
    std::vector<bool> values;
    mdsui::ToggleStroke stroke;
    unsigned kind = 1;
    // over: マウスの下の部品（-1 は無し）。pressedAt: このフレームで押した部品（-1 は無し）。
    void Frame(int over, int pressedAt, bool held) {
        for (int i = 0; i < static_cast<int>(values.size()); ++i) {
            bool next = false;
            if (stroke.Step(kind, static_cast<unsigned>(i), values[i], i == pressedAt, i == over, held, &next))
                values[i] = next;
        }
    }
};
} // namespace

int main() {
    {
        Row r{{true, true, true, true}};
        r.Frame(0, 0, true);
        Check(!r.values[0] && r.values[1], "押した部品は、押したときにすぐ反転する");
        r.Frame(1, -1, true);
        r.Frame(2, -1, true);
        Check(!r.values[1] && !r.values[2] && r.values[3], "押したまま引くと、通った部品も同じ値になる");
        r.Frame(3, -1, false);
        Check(r.values[3] && !r.stroke.Active(), "離したあとは、上を通っても替わらない");
    }
    {
        Row r{{true, false, true}};
        r.Frame(0, 0, true); // 0 を消す → 引きの値は「消す」
        r.Frame(1, -1, true);
        Check(!r.values[1], "もう消えている部品は、消えたまま（反転しない）");
        r.Frame(2, -1, true);
        Check(!r.values[2], "引きの値（消す）にそろえる");
    }
    {
        Row r{{false, false, false}};
        r.Frame(0, 0, true);
        r.Frame(1, -1, true);
        r.Frame(0, -1, true); // 戻ってくる
        r.Frame(1, -1, true);
        Check(r.values[0] && r.values[1], "行き来しても、1 回の引きで同じ部品は 1 度しか替えない");
    }
    {
        Row eyes{{true, true}};
        Row checks{{true, true}};
        checks.kind = 2;
        mdsui::ToggleStroke shared;
        // 同じ ToggleStroke を、種類の違う 2 つの列で使う。目の印で始めた引きは、チェックを替えない。
        bool next = false;
        Check(shared.Step(1, 0, true, true, true, true, &next) && !next, "目の印で引き始める");
        Check(!shared.Step(2, 0, true, false, true, true, &next), "種類の違う部品の上を通っても替えない");
        Check(shared.Step(1, 1, true, false, true, true, &next) && !next, "同じ種類の部品は替える");
    }
    {
        Row r{{true, true}};
        r.Frame(-1, -1, true); // 部品の外で押して、上へ引いてくる
        r.Frame(0, -1, true);
        Check(r.values[0], "部品の外で押した引きでは、何も替えない");
    }
    std::printf("toggle_stroke_test: %s\n", g_failed == 0 ? "ALL OK" : "FAILED");
    return g_failed == 0 ? 0 : 1;
}
