// FileWatch（ファイルの見張り）の決まりを、にせの「ファイルの状態」で確かめる。
#include "file_watch.hpp"

#include <SDL3/SDL_main.h>

#include <SDL3/SDL.h>

#include <cstdint>
#include <cstdio>

using mdsviewer::FileStamp;
using mdsviewer::FileWatch;

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s: %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        ++g_failed;
}

// テストが好きに書き換えられる、にせのファイル。
struct FakeFile {
    bool readable = true;
    FileStamp stamp{100, 1000};
    int looks = 0; // 何回見られたか
};
} // namespace

int main(int, char**) {
    FakeFile file;
    const auto stat = [&file](const std::string&, FileStamp& out) {
        ++file.looks;
        out = file.stamp;
        return file.readable;
    };

    {
        FileWatch watch("model.pmx", 200, stat);
        watch.Acknowledge();
        Check(!watch.Poll(0) && !watch.Poll(200) && !watch.Poll(400), "変わっていなければ知らせない");

        file.stamp = {101, 1200};
        Check(!watch.Poll(600), "変わった 1 回目は、まだ知らせない");
        Check(watch.Poll(800), "2 回続けて同じ値なら知らせる");
        Check(!watch.Poll(1000) && !watch.Poll(1200), "同じ版は二度は知らせない");

        // 書き込みの途中: 見るたびに大きさが変わる
        file.stamp = {102, 300};
        Check(!watch.Poll(1400), "書き込み中（1 回目）");
        file.stamp = {102, 900};
        Check(!watch.Poll(1600), "書き込み中（大きさが変わった）は知らせない");
        file.stamp = {103, 1500};
        Check(!watch.Poll(1800), "書き込み中（時刻も変わった）は知らせない");
        Check(watch.Poll(2000), "落ち着いたら知らせる");

        // 読めない・空のあいだは待つ。途中で途切れたら数え直す
        file.stamp = {104, 1600};
        Check(!watch.Poll(2200), "新しい版の 1 回目");
        file.readable = false;
        Check(!watch.Poll(2400), "読めないあいだは知らせない");
        file.readable = true;
        Check(!watch.Poll(2600), "読めるようになった 1 回目は数え直し");
        Check(watch.Poll(2800), "その次で知らせる");
        file.stamp = {105, 0};
        Check(!watch.Poll(3000) && !watch.Poll(3200), "大きさ 0 は書き込み中として待つ");
    }
    {
        // 間隔より早く呼んでも、ファイルは見に行かない
        file = FakeFile{};
        FileWatch watch("model.pmx", 200, stat);
        watch.Acknowledge();
        const int before = file.looks;
        watch.Poll(1000);
        watch.Poll(1050);
        watch.Poll(1199);
        Check(file.looks == before + 1, "間隔のあいだは見に行かない");
        watch.Poll(1200);
        Check(file.looks == before + 2, "間隔が過ぎたら見に行く");
    }
    {
        Check(FileWatch("a", 10, stat).IntervalMs() == 200 &&
                  FileWatch("a", 20000, stat).IntervalMs() == 200 &&
                  FileWatch("a", 50, stat).IntervalMs() == 50,
              "間隔は 50〜10000ms。外れたら既定の 200ms");
    }
    {
        // 最初に読めなかった（まだ無い）ファイルは、現れて落ち着いたら知らせる
        file = FakeFile{};
        file.readable = false;
        FileWatch watch("model.pmx", 200, stat);
        watch.Acknowledge();
        file.readable = true;
        Check(!watch.Poll(0) && watch.Poll(200), "あとから現れたファイルは、落ち着いたら知らせる");
    }
    {
        // ほかのプログラムが、まだ書き込み用に開いている間は知らせない（落ち着いて見えても）。
        // Blender は PMX を書き終えたあとも、写し（.ref.pmx）を作ったりする。
        FakeFile busyFile;
        bool writing = false;
        int asked = 0;
        const auto busyStat = [&busyFile](const std::string&, FileStamp& out) {
            out = busyFile.stamp;
            return busyFile.readable;
        };
        FileWatch watch("model.pmx", 200, busyStat, [&](const std::string&) {
            ++asked;
            return writing;
        });
        watch.Acknowledge();
        busyFile.stamp = {200, 5000};
        writing = true;
        Check(!watch.Poll(0) && !watch.Poll(200), "書き込み用に開かれている間は、落ち着いて見えても知らせない");
        Check(!watch.Poll(400) && asked > 0, "開かれているかどうかを尋ねている");
        writing = false;
        Check(watch.Poll(600), "閉じられたら、すぐ知らせる（同じ版を数え直さない）");
        Check(!watch.Poll(800), "知らせた版は、二度は知らせない");
        asked = 0;
        Check(!watch.Poll(1000) && asked == 0, "変わっていない間は、開かれているかを尋ねない");
    }
#if defined(_WIN32)
    {
        // 本物のファイルで: 書き込み用に開いたままの間は知らせず、閉じたら知らせる。
        char folder[512] = {};
        const char* temp = SDL_getenv("TEMP");
        SDL_snprintf(folder, sizeof folder, "%s\\file_watch_test_%u.bin", temp ? temp : ".",
                     static_cast<unsigned>(SDL_GetTicks()));
        std::FILE* f = std::fopen(folder, "wb");
        std::fputs("first", f);
        std::fflush(f);
        FileWatch watch(folder, 50); // stat・busy とも本物
        std::fclose(f);
        watch.Acknowledge();
        SDL_Delay(1100); // 更新時刻が確実に変わるように
        f = std::fopen(folder, "wb"); // 書き込み用に開いたまま
        std::fputs("second version", f);
        std::fflush(f);
        bool fired = false;
        for (std::uint64_t t = 0; t < 2000; t += 50)
            fired = fired || watch.Poll(t);
        Check(!fired, "本物のファイル: 書き込み用に開かれている間は知らせない");
        std::fclose(f);
        for (std::uint64_t t = 2000; t < 2400 && !fired; t += 50)
            fired = watch.Poll(t);
        Check(fired, "本物のファイル: 閉じられたら知らせる");
        std::remove(folder);
    }
#endif
    std::printf(g_failed == 0 ? "file_watch_test: ALL OK\n" : "file_watch_test: %d FAILED\n",
                g_failed);
    return g_failed == 0 ? 0 : 1;
}
