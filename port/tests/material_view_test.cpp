// 材質の表示・非表示の決まりを確かめる。
#include "material_view.hpp"

#include <cstdio>
#include <string>
#include <vector>

namespace {
int failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    failed += ok ? 0 : 1;
}
} // namespace

int main() {
    using mdsviewer::MaterialView;
    const std::vector<std::string> names{"面", "目", "髪", "服"};
    MaterialView view;
    view.Open("a.pmx", names);
    Check(view.Shown(0) && view.Shown(3) && view.HiddenCount() == 0, "初めは全部見える");
    Check(view.Shown(99) && view.Shown(-1), "無い番号は、見えるものとして扱う");

    view.Set(2, false);
    Check(!view.Shown(2) && view.Shown(1) && view.HiddenCount() == 1, "1 つ隠す");
    view.Set(2, true);
    Check(view.Shown(2) && view.HiddenCount() == 0, "また見せる");
    view.Set(99, false);
    Check(view.HiddenCount() == 0, "無い番号を隠しても、何も起きない");

    view.Only({1, 2});
    Check(!view.Shown(0) && view.Shown(1) && view.Shown(2) && !view.Shown(3), "選んだものだけを見せる");
    Check(view.IsOnly({1, 2}) && !view.IsOnly({1}) && !view.IsOnly({1, 2, 3}), "いま、それだけが見えているか");
    view.ShowAll();
    Check(view.HiddenCount() == 0 && !view.IsOnly({1, 2}), "全部見せる");

    view.Set(2, false);
    view.Open("a.pmx", names);
    Check(!view.Shown(2), "同じモデルの読み直しでは、隠したまま");
    view.Open("a.pmx", {"面", "髪", "目", "服"});
    Check(!view.Shown(1) && view.Shown(2) && view.HiddenCount() == 1, "読み直して並びが変わったら、名前で付いていく");
    view.Open("a.pmx", {"面", "目", "服"});
    Check(view.HiddenCount() == 0, "読み直して無くなった材質の分は、忘れる");

    view.Set(1, false);
    view.Open("b.pmx", {"面", "目", "服"});
    Check(view.HiddenCount() == 0, "別のモデルを開いたら、全部見える");

    view.Open("c.pmx", {"", "", ""});
    view.Set(1, false);
    view.Open("c.pmx", {"", "", ""});
    Check(view.Shown(0) && !view.Shown(1) && view.Shown(2), "名前が無いときは、番号で覚える");
    view.Open("c.pmx", {"", ""});
    Check(view.HiddenCount() == 0, "名前が無くて数が変わったら、全部見せる");

    view.Open("d.pmx", {"服", "服", "髪"});
    view.Set(1, false);
    view.Open("d.pmx", {"髪", "服", "服"});
    Check(view.Shown(0) && view.Shown(1) && !view.Shown(2), "同じ名前がいくつかあるときは、その中の何番目かで付いていく");

    std::printf(failed ? "\n%d 件失敗\n" : "\n全部通った\n", failed);
    return failed ? 1 : 0;
}
