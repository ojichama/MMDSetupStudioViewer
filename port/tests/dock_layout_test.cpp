// DockLayout（カードの配置のデータ）の決まりを確かめる。画面は要らない。
#include "dock_layout.hpp"

#include <cmath>
#include <cstdio>

using mdsui::DockLayout;

namespace {
int g_failed = 0;

void Check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what);
        ++g_failed;
    }
}
bool Is(const std::vector<int>& got, std::vector<int> want) { return got == want; }
bool Near(float a, float b) { return std::fabs(a - b) < 0.01f; }

DockLayout Make() {
    // 取り分と最小の高さは Win32 版のカード表と同じ（ボーン・制御・IK・モーフ）。
    return DockLayout({{"bone", 0, 34, 120}, {"control", 196, 0, 196}, {"ik", 0, 26, 110},
                       {"morph", 0, 40, 170}},
                      DockLayout::Right);
}
} // namespace

int main() {
    {
        DockLayout d = Make();
        Check(Is(d.Stack(DockLayout::Right), {0, 1, 2, 3}), "最初は全部が右に、渡した順で並ぶ");
        Check(d.Stack(DockLayout::Left).empty(), "最初は左が空");
        Check(Near(d.Width(DockLayout::Right), 420), "幅の既定は 420");
    }
    {
        DockLayout d = Make();
        d.Move(2, DockLayout::Left, 0);
        Check(Is(d.Stack(DockLayout::Left), {2}) && Is(d.Stack(DockLayout::Right), {0, 1, 3}),
              "反対の列へ動かせる");
        d.Move(3, DockLayout::Right, 0);
        Check(Is(d.Stack(DockLayout::Right), {3, 0, 1}), "同じ列の中で先頭へ動かせる");
        d.Move(3, DockLayout::Right, 99);
        Check(Is(d.Stack(DockLayout::Right), {0, 1, 3}), "範囲外の位置は末尾に丸める");
        d.Move(0, DockLayout::Right, 1);
        Check(Is(d.Stack(DockLayout::Right), {1, 0, 3}), "位置は、抜いたあとの列で数える");
        d.Move(9, DockLayout::Left, 0);
        Check(Is(d.Stack(DockLayout::Left), {2}), "無いカードの番号は何もしない");
    }
    {
        DockLayout d = Make();
        d.SetWidth(DockLayout::Left, 100);
        Check(Near(d.Width(DockLayout::Left), 240), "幅は 240 より狭くならない");
        d.SetWidth(DockLayout::Left, 500);
        d.ResetWidth(DockLayout::Left);
        Check(Near(d.Width(DockLayout::Left), 420), "幅を既定に戻せる");
    }
    {
        DockLayout d = Make();
        const std::vector<float> h = d.Heights(DockLayout::Right, 1000, 8);
        float sum = 0;
        for (float v : h)
            sum += v;
        Check(h.size() == 4 && Near(sum + 3 * 8, 1000), "高さとすき間の合計が列の高さになる");
        Check(Near(h[1], 196), "決まった高さのカードはその高さ");
        Check(Near(h[0] / h[3], 34.0f / 40.0f), "残りは取り分の比で分ける");
        const std::vector<float> tight = d.Heights(DockLayout::Right, 700, 8);
        Check(tight[0] >= 120 && tight[2] >= 110 && tight[3] >= 170, "最小の高さを下回らない");
        Check(d.Heights(DockLayout::Left, 1000, 8).empty(), "空の列は高さも空");
    }
    {
        DockLayout d = Make();
        d.Move(3, DockLayout::Left, 0);
        d.Move(0, DockLayout::Left, 1);
        d.SetWidth(DockLayout::Left, 300);
        const std::string text = d.Format();
        Check(text == "left=morph,bone\nright=control,ik\nleftw=300\nrightw=420\n",
              "保存の形は dock.txt と同じ行");
        DockLayout e = Make();
        e.Parse(text);
        Check(e.Format() == text, "保存したものを読むと同じ配置に戻る");
    }
    {
        DockLayout d = Make();
        d.Parse("left=ik,unknown,ik\r\nright=bone\r\nvmd=1\r\nleftw=10\r\nrightw=abc\r\n");
        Check(Is(d.Stack(DockLayout::Left), {2}), "知らない名前と 2 回目の名前は捨てる");
        Check(Is(d.Stack(DockLayout::Right), {0, 1, 3}), "書かれていないカードは既定の列の末尾に足す");
        Check(Near(d.Width(DockLayout::Left), 240), "読んだ幅も最小で止める");
        Check(Near(d.Width(DockLayout::Right), 420), "読めない幅は元のまま");
        DockLayout e = Make();
        e.Move(1, DockLayout::Left, 0);
        e.Parse("leftw=300\n");
        Check(Is(e.Stack(DockLayout::Left), {1}), "列の行が無ければ並びは変えない");
        e.Parse("");
        Check(Is(e.Stack(DockLayout::Left), {1}), "空の文字列でも壊れない");
    }
    {
        // しまえるカード（VMD リスト）: 左に置いて、しまった状態から。
        DockLayout d({{"bone", 0, 34, 120}, {"morph", 0, 40, 170}, {"vmd", 0, 60, 340}},
                     DockLayout::Right);
        d.Move(2, DockLayout::Left, 0);
        d.SetShown(2, false);
        Check(d.VisibleStack(DockLayout::Left).empty() && Is(d.Stack(DockLayout::Left), {2}),
              "しまったカードは、見える並びに入らない（置き場所は覚えている）");
        Check(d.Heights(DockLayout::Left, 1000, 8).empty(), "しまったカードは高さを取らない");
        Check(d.Format() == "left=vmd\nright=bone,morph\nvmd=0\nleftw=420\nrightw=420\n",
              "vmd という名前のカードがあれば、出し入れを vmd= の行で書く");
        d.SetShown(2, true);
        Check(Is(d.VisibleStack(DockLayout::Left), {2}) && d.Shown(2), "出すと見える並びに入る");
        DockLayout e({{"bone", 0, 34, 120}, {"morph", 0, 40, 170}, {"vmd", 0, 60, 340}},
                     DockLayout::Right);
        e.Parse("left=vmd,bone\nright=morph\nvmd=0\n");
        Check(!e.Shown(2) && Is(e.VisibleStack(DockLayout::Left), {0}), "vmd=0 を読むと、しまった状態になる");
        e.Parse("left=vmd,bone\nright=morph\nvmd=1\n");
        Check(e.Shown(2) && Is(e.VisibleStack(DockLayout::Left), {2, 0}), "vmd=1 を読むと、出た状態になる");
        Check(Make().Format().find("vmd=") == std::string::npos,
              "vmd という名前のカードが無ければ、vmd= の行は書かない");
    }
    {
        // しまえる印（hideable）のカードは、vmd と同じく <名前>=0/1 の行で出し入れを覚える。
        DockLayout d({{"bone", 0, 34, 120}, {"group", 104, 0, 104, true}}, DockLayout::Right);
        Check(d.Shown(1), "しまえるカードも、最初は出ている");
        d.SetShown(1, false);
        Check(d.Format() == "left=\nright=bone,group\ngroup=0\nleftw=420\nrightw=420\n",
              "しまえるカードの出し入れを、<名前>= の行で書く");
        DockLayout e({{"bone", 0, 34, 120}, {"group", 104, 0, 104, true}}, DockLayout::Right);
        e.Parse("left=\nright=bone,group\ngroup=0\n");
        Check(!e.Shown(1) && Is(e.VisibleStack(DockLayout::Right), {0}), "group=0 を読むと、しまった状態になる");
        DockLayout f({{"bone", 0, 34, 120}, {"group", 104, 0, 104, true}}, DockLayout::Right);
        f.Parse("left=\nright=bone\n");
        Check(f.Shown(1) && Is(f.Stack(DockLayout::Right), {0, 1}),
              "前の保存に無いしまえるカードは、出た状態で既定の列の末尾に入る");
        DockLayout g({{"bone", 0, 34, 120}, {"ik", 0, 26, 110}}, DockLayout::Right);
        g.Parse("left=\nright=bone,ik\nik=0\n");
        Check(g.Shown(1), "しまえる印の無いカードは、<名前>=0 を読んでもしまわない");
    }
    {
        // 前の版の保存: "panel" は、ボーン・制御・IK・モーフの 4 枚をまとめた名前。
        DockLayout d = Make();
        d.Parse("left=panel\nright=\n");
        Check(Is(d.Stack(DockLayout::Left), {0, 1, 2, 3}) && d.Stack(DockLayout::Right).empty(),
              "前の版の panel は、ボーン・制御・IK・モーフの 4 枚に読み替える");
        DockLayout e({{"bone", 0, 34, 120}, {"control", 196, 0, 196}, {"ik", 0, 26, 110},
                      {"morph", 0, 40, 170}, {"vmd", 0, 60, 340}},
                     DockLayout::Right);
        e.Parse("left=vmd\nright=panel\nvmd=1\n");
        Check(Is(e.Stack(DockLayout::Left), {4}) && Is(e.Stack(DockLayout::Right), {0, 1, 2, 3}) &&
                  e.Shown(4),
              "panel と vmd が別の列にある保存も読める");
        DockLayout g = Make();
        g.Parse("left=ik,panel\nright=\n");
        Check(Is(g.Stack(DockLayout::Left), {2, 0, 1, 3}),
              "panel より前に出たカードは、2 回は入らない");
        Check(Make().Format().find("panel") == std::string::npos, "書くときは panel を使わない");
    }
    std::printf(g_failed == 0 ? "dock_layout_test: ALL OK\n" : "dock_layout_test: %d FAILED\n",
                g_failed);
    return g_failed == 0 ? 0 : 1;
}
