// 読み直し（Blender から書き出すたびに起きる）を繰り返しても、メモリが増え続けないかを確かめる。
//   reload_memory_test <model.pmx> <motion>
// 始めの数回は確保の使い回しが落ち着くまで待ち、そのあと 30 回読み直して増えた量を見る。
#include "sim_session.hpp"

#include <cstdio>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>

namespace {
double PrivateMegabytes() {
    PROCESS_MEMORY_COUNTERS_EX counters{};
    GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),
                         sizeof counters);
    return static_cast<double>(counters.PrivateUsage) / (1024.0 * 1024.0);
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: reload_memory_test <model.pmx> <motion>\n");
        return 64;
    }
    auto session = mdssim::SimSession::Create();
    if (!session || !session->LoadModel(argv[1]) || !session->LoadMotion(argv[2]))
        return 2;
    // SetMotion で、読み直しにモーションも入るようにする（画面の読み直しと同じ）。
    if (!session->SetMotion(argv[2]))
        return 2;
    for (int i = 0; i < 5; ++i)
        session->Reload();
    const double before = PrivateMegabytes();
    constexpr int kRounds = 30;
    for (int i = 0; i < kRounds; ++i)
        session->Reload();
    const double after = PrivateMegabytes();
    const double perReload = (after - before) / kRounds;
    std::printf("private %.1f MB -> %.1f MB (%.2f MB per reload)\n", before, after, perReload);
    const bool ok = perReload < 0.5;
    std::printf("%s: 読み直しを繰り返しても、メモリが増え続けない（1 回 0.5 MB 未満）\n", ok ? "ok  " : "FAIL");
    std::printf("reload_memory_test: %s\n", ok ? "ALL OK" : "FAILED");
    return ok ? 0 : 1;
}
