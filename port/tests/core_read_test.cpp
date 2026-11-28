// コアの読み込み（_read を細かく呼ぶ）を、まとめて読んでから渡す mdscoreio を確かめる。
// 返す値と中身は、_read を直接呼んだときと同じでなければならない。
#include "core_read.hpp"

#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>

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

int Open(const std::string& path) {
    int fd = -1;
    _sopen_s(&fd, path.c_str(), _O_BINARY | _O_RDONLY, _SH_DENYNO, _S_IREAD);
    return fd;
}
} // namespace

int main() {
    // 中身が位置で決まるファイル（1 バイト目 0、2 バイト目 1、…）を作る。大きさは読み込みの区切りより大きく。
    const std::string path = std::string(std::getenv("TEMP") ? std::getenv("TEMP") : ".") + "\\mds_core_read_test.bin";
    constexpr int kSize = 3 * 1024 * 1024 + 123;
    {
        std::vector<unsigned char> bytes(kSize);
        for (int i = 0; i < kSize; ++i)
            bytes[i] = static_cast<unsigned char>(i * 7 + (i >> 8));
        std::FILE* f = std::fopen(path.c_str(), "wb");
        std::fwrite(bytes.data(), 1, bytes.size(), f);
        std::fclose(f);
    }
    const auto expected = [](int i) { return static_cast<unsigned char>(i * 7 + (i >> 8)); };

    // 1. いろいろな大きさで読むと、_read と同じ中身・同じ戻り値
    {
        const int fd = Open(path);
        Check(fd >= 0, "開ける");
        int at = 0;
        bool same = true;
        const unsigned sizes[] = {30, 4, 1, 15, 64, 4096, 100000, 3, 2};
        for (int round = 0; at < kSize - 200000; ++round) {
            const unsigned n = sizes[round % 9];
            unsigned char buffer[100000];
            const int got = mdscoreio::Read(fd, buffer, n);
            same = same && got == static_cast<int>(n);
            for (int i = 0; i < got && same; ++i)
                same = buffer[i] == expected(at + i);
            at += got;
        }
        Check(same, "細かく読んでも、まとめて読んでも、ファイルの中身どおり");
        Check(mdscoreio::Tell(fd) == at, "読んだ位置が分かる（_tell と同じ）");
        // 2. 終わりをまたぐと、残りだけ返し、そのあとは 0
        std::vector<unsigned char> rest(kSize);
        const int last = mdscoreio::Read(fd, rest.data(), static_cast<unsigned>(kSize));
        Check(last == kSize - at, "終わりをまたぐ読み込みは、残りの大きさだけ返す");
        Check(rest[last - 1] == expected(kSize - 1), "最後のバイトも正しい");
        unsigned char one = 0;
        Check(mdscoreio::Read(fd, &one, 1) == 0, "終わりのあとは 0 を返す");
        Check(mdscoreio::Close(fd) == 0, "閉じられる");
    }
    // 3. 閉じて開き直す（同じ番号が使い回される）と、前のファイルの中身を引きずらず頭から読む
    {
        const int fd = Open(path);
        unsigned char head[8] = {};
        Check(mdscoreio::Read(fd, head, 8) == 8 && head[0] == expected(0) && head[7] == expected(7),
              "開き直すと、頭から読む（前の読みかけを引きずらない）");
        mdscoreio::Close(fd);
    }
    // 4. 書き換えたファイルを開き直すと、新しい中身を読む（ライブリロードで同じ名前を読み直す）
    {
        std::FILE* f = std::fopen(path.c_str(), "wb");
        std::fputs("new", f);
        std::fclose(f);
        const int fd = Open(path);
        char text[8] = {};
        Check(mdscoreio::Read(fd, text, 8) == 3 && std::strcmp(text, "new") == 0,
              "書き換えたあとに開き直すと、新しい中身を読む");
        mdscoreio::Close(fd);
    }
    // （開いていない番号は確かめない。本物の _read は、MSVC の CRT では -1 を返さずにプロセスを止める。
    //   差し替えでも同じく本物へ渡す。）
    std::remove(path.c_str());
    std::printf("core_read_test: %s\n", g_failed == 0 ? "ALL OK" : "FAILED");
    return g_failed == 0 ? 0 : 1;
}
