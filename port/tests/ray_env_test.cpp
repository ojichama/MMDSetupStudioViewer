// ray モードの空の画像（DDS）の読み取りを確かめる。
#include "ray_env.hpp"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {
int g_failed = 0;

void Check(bool ok, const char* what) {
    std::printf("%s: %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        ++g_failed;
}

void Put32(std::vector<unsigned char>& data, std::size_t at, unsigned value) {
    for (int i = 0; i < 4; ++i)
        data[at + i] = static_cast<unsigned char>(value >> (i * 8));
}

// 圧縮なし・1 画素 4 バイト（B G R A の順）の DDS。画素の値は、縮小版の番号と場所で決める。
std::vector<unsigned char> MakeDds(unsigned width, unsigned height, unsigned levels) {
    std::vector<unsigned char> data(128, 0);
    std::memcpy(data.data(), "DDS ", 4);
    Put32(data, 4, 124);
    Put32(data, 12, height);
    Put32(data, 16, width);
    Put32(data, 28, levels);
    Put32(data, 76, 32);
    Put32(data, 80, 0x41); // RGB + アルファ
    Put32(data, 88, 32);
    Put32(data, 92, 0x00FF0000);
    Put32(data, 96, 0x0000FF00);
    Put32(data, 100, 0x000000FF);
    Put32(data, 104, 0xFF000000);
    for (unsigned level = 0; level < levels; ++level) {
        const unsigned w = width >> level ? width >> level : 1, h = height >> level ? height >> level : 1;
        for (unsigned p = 0; p < w * h; ++p) {
            data.push_back(static_cast<unsigned char>(30 + level)); // 青
            data.push_back(static_cast<unsigned char>(20 + level)); // 緑
            data.push_back(static_cast<unsigned char>(10 + p));     // 赤
            data.push_back(static_cast<unsigned char>(200 + level)); // アルファ
        }
    }
    return data;
}
} // namespace

int main() {
    std::string error;
    {
        const std::vector<unsigned char> file = MakeDds(8, 4, 3);
        const mdsviewer::DdsImage image = mdsviewer::ParseDds(file.data(), file.size(), error);
        Check(image.width == 8 && image.height == 4 && image.levels.size() == 3, "大きさと、縮小版の数が読める");
        Check(image.levels.size() == 3 && image.levels[0].size() == 8 * 4 * 4 && image.levels[1].size() == 4 * 2 * 4 &&
                  image.levels[2].size() == 2 * 1 * 4,
              "縮小版は、半分ずつの大きさ");
        Check(image.levels.size() == 3 && image.levels[0][0] == 10 && image.levels[0][1] == 20 && image.levels[0][2] == 30 &&
                  image.levels[0][3] == 200 && image.levels[0][4] == 11,
              "B G R A の並びを、R G B A に直す");
        Check(image.levels.size() == 3 && image.levels[2][1] == 22 && image.levels[2][3] == 202, "縮小版の中身が、その番号のもの");
    }
    {
        std::vector<unsigned char> file = MakeDds(8, 4, 3);
        file.resize(128 + 8 * 4 * 4 + 5); // 2 つ目の縮小版の途中で切れている
        const mdsviewer::DdsImage image = mdsviewer::ParseDds(file.data(), file.size(), error);
        Check(image.levels.size() == 1, "途中で切れていたら、読めた所まで使う");
    }
    {
        std::vector<unsigned char> file = MakeDds(8, 4, 1);
        Put32(file, 80, 0x4); // 圧縮あり（FourCC）
        Check(mdsviewer::ParseDds(file.data(), file.size(), error).levels.empty() && !error.empty(), "圧縮ありの DDS は読まない（理由を返す）");
        const char junk[8] = "notdds";
        Check(mdsviewer::ParseDds(junk, sizeof junk, error).levels.empty(), "DDS でなければ読まない");
    }
    {
        // 大きい絵を縮める（8k の空の画像）。
        std::vector<std::uint8_t> big(8 * 4 * 4);
        for (std::size_t p = 0; p < 8 * 4; ++p) {
            big[p * 4 + 0] = static_cast<std::uint8_t>(p % 8 < 4 ? 100 : 200); // 左半分 100、右半分 200
            big[p * 4 + 1] = static_cast<std::uint8_t>(p / 8 * 40);
            big[p * 4 + 3] = 255;
        }
        std::uint32_t width = 8, height = 4;
        const std::vector<std::uint8_t> half = mdsviewer::ShrinkRgba(big, width, height, 4);
        Check(width == 4 && height == 2 && half.size() == 4 * 2 * 4, "横が上限以下になるまで、半分に縮める");
        Check(half.size() == 32 && half[0] == 100 && half[3 * 4] == 200 && half[1] == 20 && half[4 * 4 + 1] == 100 && half[3] == 255,
              "縮めた画素は、2×2 の平均");
        width = 8;
        height = 4;
        Check(mdsviewer::ShrinkRgba(big, width, height, 8).size() == big.size() && width == 8, "上限以下なら、そのまま");
    }
    std::printf(g_failed == 0 ? "\n全部通った\n" : "\n%d 件失敗\n", g_failed);
    return g_failed == 0 ? 0 : 1;
}
