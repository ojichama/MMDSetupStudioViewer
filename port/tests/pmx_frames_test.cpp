// 表示枠が 2 つ（Root と 表情）に満たない PMX を読んで閉じても、メモリを壊さないかを確かめる。
//   pmx_frames_test
// コアの PMX 読み込みは、表示枠の名前の表に「Root と 表情 が必ずある」として書く（pmx_load.cpp）。
// 0 個・1 個の PMX をそのまま渡すと、確保した表の外に書いてヒープを壊し、閉じるときに
// 0xC0000374 で落ちていた（2026-11-28）。
#include "pmx_builder.hpp"
#include "pmx_check.hpp"
#include "sim_session.hpp"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s: %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        ++g_failed;
}

// ヒープが壊れていないか（Windows だけ。ほかでは確かめない）。
bool HeapIntact() {
#if defined(_WIN32)
    return HeapValidate(GetProcessHeap(), 0, nullptr) != 0;
#else
    return true;
#endif
}

void WriteAll(const std::string& path, const std::vector<char>& bytes) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

std::string TempPath(const char* name) {
    const char* dir = std::getenv("TEMP");
    if (dir == nullptr)
        dir = std::getenv("TMPDIR");
#if defined(_WIN32)
    return std::string(dir != nullptr ? dir : ".") + "\\" + name;
#else
    return std::string(dir != nullptr ? dir : "/tmp") + "/" + name;
#endif
}
} // namespace

int main() {
    using namespace pmxbuild;
    std::setvbuf(stdout, nullptr, _IONBF, 0); // 落ちても、どこまで通ったかが残るように

    // ---- 足し方: PMX Editor が書く「Root と 表情 の特殊枠」と同じ並びになる ----
    for (const bool utf8 : {false, true}) {
        const char* label = utf8 ? "（UTF-8）" : "（UTF-16）";
        const auto build = [&](std::vector<Frame> frames, int rigids) {
            return BoxPmx(Options{std::move(frames), utf8, rigids});
        };
        std::vector<char> data = build({}, 1);
        Check(mdssim::PadPmxDisplayFrames(data), (std::string("0 個なら足す") + label).c_str());
        Check(data == build({RootFrame(), FacialFrame()}, 1),
              (std::string("0 個: Root と 表情 を足した PMX と同じ（剛体はそのうしろ）") + label).c_str());

        data = build({RootFrame({{0, 0}})}, 1);
        Check(mdssim::PadPmxDisplayFrames(data), (std::string("1 個なら足す") + label).c_str());
        Check(data == build({RootFrame({{0, 0}}), FacialFrame()}, 1),
              (std::string("1 個: 今の枠のうしろに 表情 を足す") + label).c_str());
    }
    {
        const std::vector<char> two = BoxPmx(Options{{RootFrame({{0, 0}}), FacialFrame()}});
        std::vector<char> data = two;
        Check(!mdssim::PadPmxDisplayFrames(data) && data == two, "2 個あれば何もしない");

        const std::vector<char> cut(two.begin(), two.end() - 3);
        data = cut;
        Check(!mdssim::PadPmxDisplayFrames(data) && data == cut, "途中で切れた PMX は触らない");

        const std::vector<char> vmd = {'V', 'o', 'c', 'a', 'l', 'o', 'i', 'd', ' ', 'M', 'o', 't'};
        data = vmd;
        Check(!mdssim::PadPmxDisplayFrames(data) && data == vmd, "PMX でなければ触らない");
    }

    // ---- セッションで読んで閉じる（0 個 → 読み直しで 1 個 → 閉じる） ----
    {
        const std::string path = TempPath("mds_pmx_frames_test.pmx");
        WriteAll(path, BoxPmx(Options{}));
        auto session = mdssim::SimSession::Create();
        Check(session != nullptr, "セッションを作れる");
        if (session == nullptr)
            return 1;
        Check(session->LoadModel(path), "表示枠 0 個の PMX を読める");
        Check(session->BoneCount() == 1, "表示枠 0 個: ボーンは 1 本");
        Check(HeapIntact(), "表示枠 0 個: 読んだあともヒープが壊れていない");

        WriteAll(path, BoxPmx(Options{{RootFrame({{0, 0}})}}));
        Check(session->Reload(), "表示枠 1 個の PMX に読み直せる");
        Check(HeapIntact(), "表示枠 1 個: 読み直したあともヒープが壊れていない");

        session.reset();
        Check(HeapIntact(), "閉じたあともヒープが壊れていない");
        std::remove(path.c_str());
    }

    std::printf(g_failed == 0 ? "all passed\n" : "%d failed\n", g_failed);
    return g_failed == 0 ? 0 : 1;
}
