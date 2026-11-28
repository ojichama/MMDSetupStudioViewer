// 読み込みにかかる時間を測り、決まったフレームの全部のボーンの位置を書き出す（調べもの用）。
//   load_timing <model.pmx> <motion> <out.txt>
// 読み込みの作りを変えたとき、変える前と後の out.txt が一致すれば、読んだ中身は同じ。
#include "sim_session.hpp"

#include <chrono>
#include <cstdio>
#include <string>

int main(int argc, char** argv) {
    if (argc != 4) {
        std::fprintf(stderr, "usage: load_timing <model.pmx> <motion> <out.txt>\n");
        return 64;
    }
    using Clock = std::chrono::steady_clock;
    const auto seconds = [](Clock::time_point from) {
        return std::chrono::duration<double>(Clock::now() - from).count();
    };
    auto session = mdssim::SimSession::Create();
    auto t = Clock::now();
    if (!session || !session->LoadModel(argv[1])) {
        std::fprintf(stderr, "model load failed\n");
        return 2;
    }
    const double model = seconds(t);
    t = Clock::now();
    if (!session->LoadMotion(argv[2])) {
        std::fprintf(stderr, "motion load failed\n");
        return 2;
    }
    const double motion = seconds(t);
    session->SetPhysicsMode(0); // 物理なし（揺れの差が混ざらないように）
    std::FILE* out = std::fopen(argv[3], "w");
    if (out == nullptr)
        return 3;
    std::fprintf(out, "bones %d end %d\n", session->BoneCount(), session->MotionEndFrame());
    for (int frame : {0, 30, 90, 500, 2000}) {
        session->Seek(frame);
        std::fprintf(out, "frame %d\n", frame);
        for (int i = 0; i < session->BoneCount(); ++i) {
            float p[3];
            session->BonePosition(i, p);
            std::fprintf(out, "%d %.6f %.6f %.6f\n", i, p[0], p[1], p[2]);
        }
    }
    std::fclose(out);
    std::printf("model %.3f s  motion %.3f s\n", model, motion);
    return 0;
}
