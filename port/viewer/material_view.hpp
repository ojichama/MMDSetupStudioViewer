// 材質の表示・非表示（ビューアの中だけ。書き出す .fx や .emd には入らない）。
// 隠した材質は、本体・輪郭線・地面の影・セルフシャドウ・落とす影・髪ごしのマスクの、どれにも描かない。
#pragma once

#include <string>
#include <vector>

namespace mdsviewer {

class MaterialView {
public:
    // モデルを開いた・読み直したときに呼ぶ。同じモデルの読み直しでは、隠した材質を名前で引き継ぐ
    //（名前が無ければ番号で。数が変わっていたら忘れる）。別のモデルなら全部見せる。
    void Open(const std::string& modelPath, const std::vector<std::string>& names);

    bool Shown(int material) const; // 無い番号は true
    void Set(int material, bool shown);
    void Only(const std::vector<int>& materials); // これだけ見せる
    bool IsOnly(const std::vector<int>& materials) const; // いま、ちょうどこれだけが見えているか
    void ShowAll();
    int HiddenCount() const;

private:
    std::string modelPath_;
    std::vector<std::string> names_;
    std::vector<bool> hidden_; // names_ と同じ数
};

} // namespace mdsviewer
