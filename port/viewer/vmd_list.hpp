// ===========================================================================
// VMD の一覧（よく使うモーションのパスの控え）と、VMD ファイルの概要の読み取り
// ===========================================================================
// 画面に依らない部分だけをここに置く。決まりは Win32 版（viewer_ui.cpp の vmdlist）と同じ:
//   - 一覧は 1 行 1 パスの UTF-8 のテキストファイルに覚える（先頭に BOM があってもよい）。
//   - 同じパスは 1 回しか入れない。足したものは末尾に付く。
//   - 概要は、ヘッダ・モデル名・キーの数・最後のフレームの位置。
// ===========================================================================
#pragma once
#include <string>
#include <vector>

namespace mdsviewer {

struct VmdInfo {
    bool ok = false;
    std::string modelName; // UTF-8
    std::string version;   // "2.0 (MMD3)" か "1.0"
    unsigned bones = 0, morphs = 0, cameras = 0, lights = 0, display = 0; // キーの数
    unsigned lastFrame = 0;
};
// path は UTF-8。読めなければ ok が false。
VmdInfo ReadVmdInfo(const std::string& path);

class VmdList {
public:
    const std::vector<std::string>& Paths() const { return paths_; }
    // 無ければ末尾に足す。足した・すでにあった行の番号を返す（空のパスは -1）。
    int Remember(const std::string& path);
    void Remove(int row);

    std::string Format() const;
    void Parse(const std::string& text);

    // 画面に出す名前（フォルダを除いたファイル名）。
    static std::string BaseName(const std::string& path);

private:
    std::vector<std::string> paths_;
};

} // namespace mdsviewer
