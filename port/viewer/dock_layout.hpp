// ===========================================================================
// DockLayout: カードを左右どちらの列に、どの順で積むか（画面の部品に依らないデータ）
// ===========================================================================
// 決まりは Win32 版（src/main/viewer_ui.cpp の「カードの配置」）と同じ:
//   - カードは左か右の列に縦に積む。列が空ならその列は無い（3D ビューが広がる）。
//   - 列の幅は既定 420・最小 240（96dpi 基準の論理値）。
//   - 高さは、決まった高さのカードを先に取り、残りを取り分（weight）で分ける。
//     どのカードも最小の高さは下回らない。
//   - 保存の形は dock.txt と同じ行（left= / right= / leftw= / rightw=）。
//     知らない名前は捨て、書かれていないカードは既定の列の末尾に足す。
//   - カードはしまえる（しまったカードは列に数えない）。"vmd" という名前のカードと、しまえる印
//     （hideable）のカードは、その出し入れを <名前>=0/1 の行で覚える（Win32 版の VMD リストと同じ）。
// ===========================================================================
// 読むときだけ、前の版の名前 "panel"（ボーン・制御・IK・モーフの 4 枚まとめて）も受ける。
#pragma once
#include <string>
#include <vector>

namespace mdsui {

struct DockCard {
    std::string key;   // 保存するときの名前
    float fixedHeight; // 0 なら伸び縮みする
    float weight;      // 伸び縮みするカードどうしの高さの取り分
    float minHeight;
    // しまえるカード: 出し入れを <key>=0/1 の行で覚える（"vmd" は印が無くても同じ扱い）。
    bool hideable = false;
};

class DockLayout {
public:
    enum Side { Left = 0, Right = 1 };
    static constexpr float kDefaultWidth = 420.0f;
    static constexpr float kMinWidth = 240.0f;

    // 最初は全部のカードを defaultSide に、渡した順で積む。
    DockLayout(std::vector<DockCard> cards, Side defaultSide);

    int CardCount() const { return static_cast<int>(cards_.size()); }
    const DockCard& Card(int card) const { return cards_[card]; }
    const std::vector<int>& Stack(Side side) const { return stack_[side]; } // 上から順のカード番号
    // しまっていないカードだけの並び。画面に出すのはこちら。
    std::vector<int> VisibleStack(Side side) const;
    bool Shown(int card) const { return card >= 0 && card < CardCount() && shown_[card]; }
    void SetShown(int card, bool shown);

    // カードがいまどちらの列にあるか。
    Side SideOf(int card) const;
    // 決まった高さを変える（幅が狭いと行を折り返して高くなるカード用）。
    void SetFixedHeight(int card, float height);

    float Width(Side side) const { return width_[side]; }
    void SetWidth(Side side, float width); // 最小の幅より狭くはならない
    void ResetWidth(Side side) { width_[side] = kDefaultWidth; }

    // card を side の列の position 番目（0 が一番上）へ動かす。
    // position は「動かすカードを抜いたあとの列」での位置。範囲外は端に丸める。
    void Move(int card, Side side, int position);

    // 列の高さ columnHeight を、すき間 gap を空けてカードに配る。返すのは上からの高さ。
    std::vector<float> Heights(Side side, float columnHeight, float gap) const;

    std::string Format() const;
    void Parse(const std::string& text);

private:
    std::vector<DockCard> cards_;
    Side defaultSide_;
    std::vector<int> stack_[2];
    float width_[2] = {kDefaultWidth, kDefaultWidth};
    std::vector<bool> shown_;
};

} // namespace mdsui
