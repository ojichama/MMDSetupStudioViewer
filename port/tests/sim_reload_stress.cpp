// 読み直しが壊れたファイルで落ちないかを確かめる。
//   sim_reload_stress <good.pmx> <work.pmx> <mode> [rounds]
//     mode: garbage  … PMX でない中身に書き換えて読み直す
//           cut:N    … 元のファイルの先頭 N% だけを書いて読み直す
//           drop:N   … 元のファイルの末尾 N バイトを削って読み直す
// work.pmx は作業用の写し（毎回書き換える）。good.pmx と同じフォルダに置くこと。
// 各回のあと、正しい中身に戻して読み直せることも確かめる。
#include "sim_session.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace {
std::vector<char> ReadAll(const char* path) {
    std::ifstream in(path, std::ios::binary);
    return std::vector<char>(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}
void WriteAll(const char* path, const char* data, std::size_t size) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(data, static_cast<std::streamsize>(size));
}
} // namespace

int main(int argc, char** argv) {
    if (argc < 4) {
        std::fprintf(stderr, "usage: sim_reload_stress <good.pmx> <work.pmx> <garbage|cut:N> [rounds]\n");
        return 64;
    }
    const std::vector<char> good = ReadAll(argv[1]);
    const char* work = argv[2];
    const std::string mode = argv[3];
    const int rounds = argc > 4 ? std::atoi(argv[4]) : 10;
    if (good.empty())
        return 2;

    WriteAll(work, good.data(), good.size());
    auto session = mdssim::SimSession::Create();
    if (!session || !session->LoadModel(work)) {
        std::fprintf(stderr, "first load failed\n");
        return 3;
    }
    const int bones = session->BoneCount();
    int failedLoads = 0, wrong = 0;
    for (int round = 0; round < rounds; ++round) {
        if (mode == "garbage") {
            const char text[] = "this is not a pmx file at all";
            WriteAll(work, text, sizeof text - 1);
        } else if (mode.compare(0, 5, "drop:") == 0) {
            const std::size_t drop = static_cast<std::size_t>(std::atoi(mode.c_str() + 5));
            WriteAll(work, good.data(), good.size() > drop ? good.size() - drop : 0);
        } else {
            const int percent = std::atoi(mode.c_str() + 4);
            WriteAll(work, good.data(), good.size() * static_cast<std::size_t>(percent) / 100);
        }
        std::printf("round %d: bad file ...", round);
        std::fflush(stdout);
        const bool loadedBad = session->Reload();
        std::printf(" %s", loadedBad ? "loaded" : "refused");
        failedLoads += loadedBad ? 0 : 1;
        for (int i = 0; i < 3; ++i)
            session->Step(); // モデルが無くても落ちないこと
        const float eye[3] = {0, 10, -45};
        session->UpdateMesh(eye);
        (void)session->Mesh();

        WriteAll(work, good.data(), good.size());
        std::printf(", good file ...");
        std::fflush(stdout);
        const bool ok = session->Reload();
        std::printf(" %s (bones %d)\n", ok ? "loaded" : "FAILED", session->BoneCount());
        std::fflush(stdout);
        if (!ok || session->BoneCount() != bones)
            ++wrong;
        for (int i = 0; i < 3; ++i)
            session->Step();
    }
    // 壊れたファイルは毎回断られ、正しいファイルは毎回読めること。
    const bool pass = wrong == 0 && failedLoads == rounds;
    std::printf("sim_reload_stress %s: rounds=%d refused=%d wrong=%d -> %s\n", mode.c_str(), rounds,
                failedLoads, wrong, pass ? "OK" : "FAILED");
    return pass ? 0 : 1;
}
