// VMD の一覧と、VMD の概要の読み取りを確かめる。
//   vmd_list_test <motion.vmd>
// 概要は 1 行で出すので、別の道具（tools/vmd_info_check.py）で読み直した値と突き合わせる。
#include "vmd_list.hpp"

#include <SDL3/SDL_main.h>

#include <cstdio>

using mdsviewer::VmdList;

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s: %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        ++g_failed;
}
} // namespace

int main(int argc, char** argv) {
    {
        VmdList list;
        Check(list.Remember("C:\\a\\one.vmd") == 0 && list.Remember("D:/b/two.vmd") == 1,
              "足したものは末尾に付く");
        Check(list.Remember("C:\\a\\one.vmd") == 0 && list.Paths().size() == 2,
              "同じパスは 1 回しか入れない（すでにある行の番号が返る）");
        Check(list.Remember("") == -1 && list.Paths().size() == 2, "空のパスは入れない");
        Check(list.Format() == "C:\\a\\one.vmd\nD:/b/two.vmd\n", "保存の形は 1 行 1 パス");
        list.Remove(0);
        Check(list.Paths().size() == 1 && list.Paths()[0] == "D:/b/two.vmd", "行を外せる");
        list.Remove(7);
        list.Remove(-1);
        Check(list.Paths().size() == 1, "範囲外の行は何もしない");
    }
    {
        VmdList list;
        list.Parse("\xEF\xBB\xBF" "C:\\x\\a.vmd\r\n\r\nD:\\y\\b.vmd\r\nC:\\x\\a.vmd\r\n");
        Check(list.Paths().size() == 2 && list.Paths()[0] == "C:\\x\\a.vmd" &&
                  list.Paths()[1] == "D:\\y\\b.vmd",
              "BOM・空の行・改行コード・重複があっても読める");
        VmdList again;
        again.Parse(list.Format());
        Check(again.Paths() == list.Paths(), "保存したものを読むと同じ一覧に戻る");
    }
    Check(VmdList::BaseName("C:\\dir\\sub\\dance.vmd") == "dance.vmd" &&
              VmdList::BaseName("/home/a/b.vmd") == "b.vmd" && VmdList::BaseName("c.vmd") == "c.vmd",
          "表示の名前は、フォルダを除いたファイル名");
    Check(!mdsviewer::ReadVmdInfo("no/such/file.vmd").ok, "無いファイルは読めない扱い");

    if (argc > 1) {
        const mdsviewer::VmdInfo info = mdsviewer::ReadVmdInfo(argv[1]);
        Check(info.ok, "渡された VMD が読める");
        std::printf("INFO version=%s bones=%u morphs=%u cameras=%u lights=%u display=%u last=%u\n",
                    info.version.c_str(), info.bones, info.morphs, info.cameras, info.lights,
                    info.display, info.lastFrame);
        std::printf("NAME %s\n", info.modelName.c_str());
    }
    std::printf(g_failed == 0 ? "vmd_list_test: ALL OK\n" : "vmd_list_test: %d FAILED\n", g_failed);
    return g_failed == 0 ? 0 : 1;
}
