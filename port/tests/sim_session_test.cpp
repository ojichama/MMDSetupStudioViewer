// SimSession の操作（巻き戻し・IK の入り切り・ボーンの値）を、実際のモデルで確かめる。
//   sim_session_test <model.pmx> <motion.vmd>
// 画面は要らない。1 プロセスで作れるセッションは 1 つなので、同じセッションを使い回す。
#include "sim_session.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {
int g_failed = 0;
int g_worstBone = -1;      // 直前の比較で、いちばん差が大きかったボーン
constexpr int kFrames = 90; // 踊りの出だしは動きが小さいので、大きく動く所まで進める

void Check(bool ok, const char* what) {
    std::printf("%s: %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) {
        ++g_failed;
        std::printf("      （直前の比較でいちばん差が大きいボーン: %d）\n", g_worstBone);
    }
}

// 全部のボーンの位置を 1 本の列にする。
std::vector<float> Positions(const mdssim::SimSession& session) {
    std::vector<float> all;
    for (int i = 0; i < session.BoneCount(); ++i) {
        float p[3];
        session.BonePosition(i, p);
        all.insert(all.end(), p, p + 3);
    }
    return all;
}

// 比べないボーン。コアには「どの計算からも書かれない」ボーンがあり（あるモデルの 351・352。
// 親なし・ウェイトなしの付与ボーン）、行列が確保したメモリの中身のままになっている。
// 読み直すとメモリが変わって値も変わるので、読み直しの比較からは外す。
// 見分け方: モーションで動かない（0 フレーム目と 90 フレーム目が同じ）のに、
// 読み直すと値が変わるボーン。
std::vector<bool> g_ignore;

float MaxDifference(const std::vector<float>& a, const std::vector<float>& b) {
    float worst = 0.0f;
    g_worstBone = -1;
    for (std::size_t i = 0; i < a.size() && i < b.size(); ++i) {
        if (i / 3 < g_ignore.size() && g_ignore[i / 3])
            continue;
        const float difference = std::fabs(a[i] - b[i]);
        if (difference > worst || difference != difference) { // 非数も差として数える
            worst = difference != difference ? 1e30f : difference;
            g_worstBone = static_cast<int>(i / 3);
        }
    }
    return worst;
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: sim_session_test <model.pmx> <motion.vmd>\n");
        return 64;
    }
    auto session = mdssim::SimSession::Create();
    if (!session || !session->LoadModel(argv[1]) || !session->LoadMotion(argv[2])) {
        std::fprintf(stderr, "load failed\n");
        return 2;
    }
    // 物理は切る（物理ありだと、同じ操作でも末尾の差が増幅されて一致を比べられない）。
    session->SetPhysicsMode(0);

    // ---- 巻き戻し: 90 フレーム進めた姿勢が、巻き戻してもう一度進めたときと同じになる ----
    session->Rewind();
    for (int i = 0; i < kFrames; ++i)
        session->Step();
    const std::vector<float> first = Positions(*session);
    const std::vector<float> start = [&] {
        session->Rewind();
        return Positions(*session);
    }();
    Check(session->Frame() == 0, "巻き戻すとフレームが 0 になる");
    for (int i = 0; i < kFrames; ++i)
        session->Step();
    const std::vector<float> second = Positions(*session);
    Check(session->Frame() == kFrames, "進めた回数がフレームになる");
    // 完全な一致にはならないモデルがある（裾の IK の 4 本が 1e-5 ほど違う。IK の反復が
    // 前の姿勢から始まるため）。見た目に出ない大きさなので、1e-4 未満なら同じとみなす。
    Check(MaxDifference(first, second) < 1e-4f, "巻き戻して進め直すと、同じ姿勢になる（差 1e-4 未満）");
    Check(MaxDifference(first, start) > 0.1f, "90 フレーム目の姿勢は 0 フレーム目と違う（動いている）");

    // ---- モーションの終わり: 最後のフレームを過ぎたら頭へ戻る（Win32 版と同じく繰り返す）----
    {
        const int end = session->MotionEndFrame();
        Check(end > kFrames, "モーションの最後のフレームが分かる（90 より後）");
        session->Seek(end - 1);
        session->StepOrLoop();
        Check(session->Frame() == end, "最後のフレームまでは、ふつうに 1 つ進む");
        session->StepOrLoop();
        Check(session->Frame() == 0, "最後のフレームを過ぎると、0 フレーム目へ戻る");
        Check(MaxDifference(Positions(*session), start) < 1e-4f, "戻った姿勢は 0 フレーム目と同じ");
        session->StepOrLoop();
        Check(session->Frame() == 1, "戻ったあとは、また 1 つずつ進む");
        session->Seek(end + 50); // 止めている間に末尾より先へ送ってあっても
        session->StepOrLoop();
        Check(session->Frame() == 0, "末尾より先から進めても、0 フレーム目へ戻る");
        // 同じセッションでモーションを読み直しても、最後のフレームは前の値を引きずらない。
        session->LoadMotion(argv[2]);
        Check(session->MotionEndFrame() == end, "読み直しても最後のフレームは同じ（足し込まれない）");
        session->Rewind();
    }

    // ---- IK: 切ると姿勢が変わり、入れ直して進め直すと元に戻る ----
    const std::vector<mdssim::IkChainInfo> chains = session->IkChains();
    Check(!chains.empty(), "IK の一覧が取れる");
    if (!chains.empty()) {
        std::printf("      IK %d 本。先頭: %s loop=%d angle=%.3f\n", static_cast<int>(chains.size()),
                    chains[0].name.c_str(), chains[0].iterations, chains[0].maxAngle);
        Check(chains[0].enabled, "IK は最初は入っている");
        for (int i = 0; i < static_cast<int>(chains.size()); ++i)
            session->SetIkEnabled(i, false);
        Check(!session->IkChains()[0].enabled, "切ったことが一覧に出る");
        session->Rewind();
        Check(!session->IkChains()[0].enabled, "巻き戻しても、切った IK は切れたまま");
        for (int i = 0; i < kFrames; ++i)
            session->Step();
        Check(!session->IkChains()[0].enabled, "進めても、モーションのキーに書き戻されない");
        const std::vector<float> withoutIk = Positions(*session);
        Check(MaxDifference(first, withoutIk) > 0.01f, "IK を全部切ると姿勢が変わる");
        for (int i = 0; i < static_cast<int>(chains.size()); ++i)
            session->SetIkEnabled(i, true);
        session->Rewind();
        for (int i = 0; i < kFrames; ++i)
            session->Step();
        Check(MaxDifference(first, Positions(*session)) < 1e-4f,
              "IK を入れ直して進め直すと、元の姿勢に戻る（差 1e-4 未満）");
        session->SetIkEnabled(-1, false);
        session->SetIkEnabled(9999, false);
        Check(session->IkChains()[0].enabled, "範囲外の番号は何もしない");
    }

    // ---- ボーンの値 ----
    mdssim::BoneReadout readout{};
    Check(!session->Bone(-1, readout) && !session->Bone(session->BoneCount(), readout),
          "範囲外のボーンは false");
    const int follow = session->FollowBone();
    Check(follow >= 0 && follow < session->BoneCount(), "追従の基準のボーンが決まる");
    if (follow >= 0) {
        Check(session->Bone(follow, readout), "基準のボーンの値が取れる");
        bool finite = true;
        for (int c = 0; c < 3; ++c)
            finite = finite && std::isfinite(readout.translation[c]) &&
                     std::isfinite(readout.rotationDegrees[c]) &&
                     std::fabs(readout.rotationDegrees[c]) <= 180.0f;
        Check(finite, "移動と回転は有限で、回転は ±180 度の中");
        std::printf("      基準のボーン %d: 移動 %.2f %.2f %.2f  回転 %.1f %.1f %.1f\n", follow,
                    readout.translation[0], readout.translation[1], readout.translation[2],
                    readout.rotationDegrees[0], readout.rotationDegrees[1],
                    readout.rotationDegrees[2]);
    }
    // ---- モーフ: 決めた値は形に出て、モーションに書き戻されず、外すと元に戻る ----
    {
        const float eye[3] = {0.0f, 10.0f, -45.0f};
        const auto vertices = [&] { // いまの姿勢の、全部の頂点の位置
            session->UpdateMesh(eye);
            const mdssim::MeshView mesh = session->Mesh();
            std::vector<float> positions(mesh.vertexCount * 3);
            for (std::size_t i = 0; i < mesh.vertexCount; ++i)
                std::memcpy(&positions[i * 3], mesh.vertices + i * mesh.vertexStride,
                            3 * sizeof(float));
            return positions;
        };
        // 頂点の位置が同じか。巻き戻しのたびに 1e-5 ほど揺れるボーンがある（上の巻き戻しの項）
        // ので、1e-3 未満の差は同じとみなす。モーフでの変化はこれよりずっと大きい。
        const auto same = [](const std::vector<float>& a, const std::vector<float>& b) {
            if (a.size() != b.size())
                return false;
            for (std::size_t i = 0; i < a.size(); ++i)
                if (!(std::fabs(a[i] - b[i]) < 1e-3f))
                    return false;
            return true;
        };
        const std::vector<std::string> names = session->MorphNames();
        Check(!names.empty(), "モーフの一覧が取れる");
        session->Rewind();
        session->Seek(kFrames);
        const std::vector<float> plain = vertices();
        // 形が変わるモーフを探す（頂点モーフ。ボーンモーフなどは、止めたままでは頂点が変わらない）。
        int morph = -1;
        for (int i = 0; i < static_cast<int>(names.size()) && morph < 0; ++i) {
            session->SetMorphValue(i, 1.0f);
            if (!same(vertices(), plain))
                morph = i;
            session->ClearMorphValue(i);
            session->Seek(kFrames);
        }
        Check(morph >= 0, "値を 1 にすると頂点が変わるモーフがある（止めたままでも形に出る）");
        if (morph >= 0) {
            std::printf("      使ったモーフ: %d %s\n", morph, names[morph].c_str());
            Check(!session->MorphValueIsSet(morph), "最初は、値を決めていない");
            session->SetMorphValue(morph, 1.0f);
            Check(session->MorphValueIsSet(morph) && session->MorphValue(morph) == 1.0f,
                  "決めた値が読める");
            const std::vector<float> shaped = vertices();
            for (int i = 0; i < 5; ++i)
                session->Step();
            Check(session->MorphValue(morph) == 1.0f, "進めても、モーションに書き戻されない");
            session->Rewind();
            session->Seek(kFrames);
            Check(session->MorphValue(morph) == 1.0f, "巻き戻しても、決めた値のまま");
            Check(same(vertices(), shaped) && !same(shaped, plain), "同じフレームなら、決めた値での形も同じ");
            session->SetMorphValue(morph, 5.0f);
            Check(session->MorphValue(morph) == 1.0f, "値は 0〜1 に丸める");
            session->ClearMorphValue(morph);
            session->Seek(kFrames);
            Check(!session->MorphValueIsSet(morph) && same(vertices(), plain),
                  "値を外すと、元の形（モーションの値）に戻る");
            // 止めたまま（進めも巻き戻しもしない）でも、外したらその場で元の形に戻る。
            session->SetMorphValue(morph, 0.6f);
            session->ClearMorphValue(morph);
            Check(same(vertices(), plain), "止めたままでも、値を外すとその場で元の形に戻る");
            session->SetMorphValue(morph, 0.6f);
            session->SetMorphValue(morph, 0.9f);
            session->ClearMorphValue(-1);
            Check(same(vertices(), plain), "全部まとめて外しても、その場で元の形に戻る");
            session->SetMorphValue(-1, 1.0f);
            session->SetMorphValue(99999, 1.0f);
            Check(session->MorphValue(-1) == 0.0f && session->MorphValue(99999) == 0.0f,
                  "範囲外の番号は何もしない");
        }
    }

    // ---- ボーンの編集: 書いた値が読め、止めたままで姿勢に出る ----
    {
        session->Rewind();
        session->Seek(kFrames);
        const std::vector<float> before = Positions(*session);
        // 子のボーンを持つものを探す: 回すとほかのボーンの位置が動くボーン。
        const std::vector<std::string> names = session->BoneNames();
        int edited = -1;
        for (int i = 0; i < session->BoneCount() && edited < 0; ++i) {
            mdssim::BoneReadout original{}, turned{};
            session->Bone(i, original);
            turned = original;
            turned.rotationDegrees[0] = 30.0f;
            turned.rotationDegrees[1] = -20.0f;
            turned.rotationDegrees[2] = 10.0f;
            turned.translation[1] += 1.5f;
            session->SetBone(i, turned);
            session->RefreshPose();
            if (MaxDifference(before, Positions(*session)) > 0.5f)
                edited = i;
            else {
                session->SetBone(i, original);
                session->RefreshPose();
            }
        }
        Check(edited >= 0, "数値を書き換えると、止めたままで姿勢が変わるボーンがある");
        if (edited >= 0) {
            std::printf("      書き換えたボーン: %d %s\n", edited, names[edited].c_str());
            mdssim::BoneReadout back{};
            session->Bone(edited, back);
            Check(std::fabs(back.rotationDegrees[0] - 30.0f) < 0.01f &&
                      std::fabs(back.rotationDegrees[1] + 20.0f) < 0.01f &&
                      std::fabs(back.rotationDegrees[2] - 10.0f) < 0.01f,
                  "書いた回転（度）が、そのまま読める");
            Check(session->Frame() == kFrames, "姿勢を計算し直しても、フレームは進まない");
            const std::vector<float> posed = Positions(*session);
            session->RefreshPose();
            Check(MaxDifference(posed, Positions(*session)) < 1e-3f,
                  "もう一度計算し直しても、姿勢は変わらない");
            session->Seek(kFrames);
            Check(MaxDifference(before, Positions(*session)) < 1e-3f,
                  "シークし直すと、モーションの姿勢に戻る");
        }
        mdssim::BoneReadout any{};
        session->SetBone(-1, any);
        session->SetBone(99999, any);
        Check(true, "範囲外の番号への書き込みで落ちない");
    }

    // ---- ボーンの印: 表示枠に載っているか、物理で動くか ----
    {
        int listed = 0, physics = 0;
        for (const mdssim::BoneInfo& bone : session->Bones()) {
            listed += bone.inDisplayFrame ? 1 : 0;
            physics += bone.physics ? 1 : 0;
        }
        std::printf("      表示枠に載っているボーン %d、物理で動くボーン %d（全 %d）\n", listed, physics,
                    session->BoneCount());
        Check(listed > 0 && listed < session->BoneCount(), "表示枠に載っているボーンと、いないボーンがある");
        Check(physics > 0 && physics < session->BoneCount(), "物理で動くボーンと、動かないボーンがある");
    }

    // ---- ジョイント ----
    {
        const std::vector<mdssim::JointInfo> joints = session->Joints();
        bool sane = !joints.empty() && static_cast<int>(joints.size()) == session->JointCount();
        for (const mdssim::JointInfo& joint : joints)
            sane = sane && std::isfinite(joint.position[0]) && std::isfinite(joint.position[1]) &&
                   std::isfinite(joint.position[2]) && joint.rigidA < session->RigidCount() &&
                   joint.rigidB < session->RigidCount();
        std::printf("      ジョイント %d 個\n", session->JointCount());
        Check(sane, "ジョイントの一覧が取れ、位置は有限で、剛体の番号は範囲の中");
    }

    // ---- ギズモ: ローカル軸に沿って動かす・軸のまわりに回す ----
    {
        session->Rewind();
        session->Seek(kFrames);
        const auto dot = [](const float a[3], const float b[3]) {
            return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
        };
        mdssim::BoneGizmo none{};
        Check(!session->Gizmo(-1, none) && !session->Gizmo(99999, none), "範囲外の番号では、ギズモは無い");
        // 親のあるボーンで、移動も回転もできるものを探す（親の向きで測り直す所を通すため）。
        const std::vector<mdssim::BoneInfo> bones = session->Bones();
        int bone = -1;
        for (int i = 0; i < session->BoneCount() && bone < 0; ++i)
            if (bones[i].parent >= 0 && bones[i].movable && bones[i].rotatable && !bones[i].physics &&
                !(static_cast<std::size_t>(i) < g_ignore.size() && g_ignore[i]))
                bone = i;
        Check(bone >= 0, "親があって、移動も回転もできるボーンがある");
        if (bone >= 0) {
            std::printf("      動かすボーン: %d %s\n", bone, session->BoneNames()[bone].c_str());
            // 親を先に回しておく（親の向きが初期のままだと、測り直しの間違いに気づけない）。
            mdssim::BoneReadout parentPose{};
            session->Bone(bones[bone].parent, parentPose);
            parentPose.rotationDegrees[0] = 35.0f;
            parentPose.rotationDegrees[1] = 50.0f;
            session->SetBone(bones[bone].parent, parentPose);
            session->RefreshPose();
            mdssim::BoneGizmo before{};
            Check(session->Gizmo(bone, before) && before.movable && before.rotatable,
                  "ギズモの置き場所と軸が取れる");
            bool unit = true;
            for (int a = 0; a < 3; ++a)
                unit = unit && std::fabs(dot(before.axis[a], before.axis[a]) - 1.0f) < 1e-3f &&
                       std::fabs(dot(before.axis[a], before.axis[(a + 1) % 3])) < 1e-3f;
            Check(unit, "3 本の軸は、長さ 1 で互いに直角");
            float position[3];
            session->BonePosition(bone, position);
            Check(std::fabs(position[0] - before.origin[0]) + std::fabs(position[1] - before.origin[1]) +
                          std::fabs(position[2] - before.origin[2]) < 1e-4f,
                  "ギズモの置き場所は、ボーンの位置");
            for (int axis = 0; axis < 3; ++axis) {
                mdssim::BoneGizmo start{};
                session->Gizmo(bone, start);
                session->MoveBoneAlong(bone, axis, 1.5f);
                session->RefreshPose();
                mdssim::BoneGizmo moved{};
                session->Gizmo(bone, moved);
                float error = 0.0f;
                for (int c = 0; c < 3; ++c)
                    error += std::fabs(moved.origin[c] - (start.origin[c] + start.axis[axis][c] * 1.5f));
                char what[96];
                std::snprintf(what, sizeof what, "軸 %d に沿って 1.5 動かすと、位置がその軸の向きに 1.5 動く", axis);
                Check(error < 2e-3f, what);
            }
            for (int axis = 0; axis < 3; ++axis) {
                mdssim::BoneGizmo start{};
                session->Gizmo(bone, start);
                const float angle = 0.6f;
                session->RotateBoneAround(bone, axis, angle);
                session->RefreshPose();
                mdssim::BoneGizmo turned{};
                session->Gizmo(bone, turned);
                float shift = 0.0f;
                for (int c = 0; c < 3; ++c)
                    shift += std::fabs(turned.origin[c] - start.origin[c]);
                const int next = (axis + 1) % 3, last = (axis + 2) % 3;
                char what[128];
                std::snprintf(what, sizeof what, "軸 %d のまわりに回すと、その軸は動かず、ほかの 2 本が同じ角度だけ回る", axis);
                Check(shift < 2e-3f && dot(turned.axis[axis], start.axis[axis]) > 0.9999f &&
                          std::fabs(dot(turned.axis[next], start.axis[next]) - std::cos(angle)) < 2e-3f &&
                          std::fabs(dot(turned.axis[last], start.axis[last]) - std::cos(angle)) < 2e-3f,
                      what);
                // 回る向き: 軸の先から見て、次の軸が「その次の軸」の側へ倒れる（左手系の正の回転）。
                std::snprintf(what, sizeof what, "軸 %d のまわりの正の回転は、次の軸を、その次の軸の側へ倒す", axis);
                Check(std::fabs(dot(turned.axis[next], start.axis[last]) - std::sin(angle)) < 2e-3f, what);
            }
            session->MoveBoneAlong(bone, 7, 1.0f);
            session->RotateBoneAround(-1, 0, 1.0f);
            Check(true, "範囲外の軸・ボーンで落ちない");
        }
        session->Seek(kFrames);
    }

    // ---- ギズモ: 軸制限のあるボーン（捩りなど）は、決まった軸のまわりにしか回らない ----
    {
        session->Rewind();
        session->Seek(kFrames);
        const auto dot = [](const float a[3], const float b[3]) {
            return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
        };
        const std::vector<mdssim::BoneInfo> bones = session->Bones();
        const auto under = [&](int bone, int ancestor) { // bone が ancestor の子孫か
            for (int guard = 0; guard < 64 && bone >= 0; ++guard) {
                bone = bones[bone].parent;
                if (bone == ancestor)
                    return true;
            }
            return false;
        };
        // 軸制限のあるボーンのうち、軸から離れた所に子孫のボーンを持つものを探す。
        int limited = -1, follower = -1, limitedCount = 0;
        float best = 0.5f;
        for (int i = 0; i < session->BoneCount(); ++i) {
            mdssim::BoneGizmo gizmo{};
            if (!session->Gizmo(i, gizmo) || !gizmo.axisLimited)
                continue;
            ++limitedCount;
            for (int j = 0; j < session->BoneCount(); ++j) {
                if (bones[j].physics || !under(j, i))
                    continue;
                float p[3];
                session->BonePosition(j, p);
                const float v[3] = {p[0] - gizmo.origin[0], p[1] - gizmo.origin[1], p[2] - gizmo.origin[2]};
                const float along = dot(v, gizmo.axis[0]);
                const float away = std::sqrt(std::max(0.0f, dot(v, v) - along * along));
                if (away > best) {
                    best = away;
                    limited = i;
                    follower = j;
                }
            }
        }
        std::printf("      軸制限のあるボーン %d 本\n", limitedCount);
        mdssim::BoneGizmo free{};
        session->Gizmo(session->FollowBone(), free);
        Check(!free.axisLimited, "ふつうのボーンは、軸制限なし");
        if (limited < 0) {
            std::printf("      （このモデルには、確かめられる軸制限のボーンが無い）\n");
        } else {
            const std::vector<std::string> names = session->BoneNames();
            std::printf("      回すボーン: %d %s、動きを見るボーン: %d %s（軸から %.2f）\n", limited,
                        names[limited].c_str(), follower, names[follower].c_str(), best);
            mdssim::BoneGizmo gizmo{};
            session->Gizmo(limited, gizmo);
            Check(gizmo.rotatable && std::fabs(dot(gizmo.axis[0], gizmo.axis[0]) - 1.0f) < 1e-3f &&
                      std::fabs(dot(gizmo.axis[0], gizmo.axis[1])) < 1e-3f &&
                      std::fabs(dot(gizmo.axis[0], gizmo.axis[2])) < 1e-3f,
                  "軸制限の軸は長さ 1 で、残りの 2 本はそれに直角");
            const auto offset = [&](float along[1], float away[3]) {
                float p[3];
                session->BonePosition(follower, p);
                const float v[3] = {p[0] - gizmo.origin[0], p[1] - gizmo.origin[1], p[2] - gizmo.origin[2]};
                along[0] = dot(v, gizmo.axis[0]);
                for (int c = 0; c < 3; ++c)
                    away[c] = v[c] - gizmo.axis[0][c] * along[0];
            };
            float alongBefore[1], awayBefore[3];
            offset(alongBefore, awayBefore);
            const float angle = 0.5f;
            // どの輪の番号で回しても、制限の軸のまわりに回る。
            for (int ring = 0; ring < 3; ++ring) {
                session->RotateBoneAround(limited, ring, angle);
                session->RefreshPose();
                float alongAfter[1], awayAfter[3];
                offset(alongAfter, awayAfter);
                const float before = std::sqrt(dot(awayBefore, awayBefore));
                const float after = std::sqrt(dot(awayAfter, awayAfter));
                const float cosine = dot(awayBefore, awayAfter) / (before * after);
                char what[128];
                std::snprintf(what, sizeof what,
                              "輪 %d で回すと、子孫のボーンが制限の軸のまわりに、その角度だけ回る", ring);
                Check(std::fabs(alongAfter[0] - alongBefore[0]) < 5e-3f && std::fabs(after - before) < 5e-3f &&
                          std::fabs(cosine - std::cos(angle)) < 5e-3f,
                      what);
                session->RotateBoneAround(limited, ring, -angle);
                session->RefreshPose();
                offset(alongAfter, awayAfter);
                float back = 0.0f;
                for (int c = 0; c < 3; ++c)
                    back += std::fabs(awayAfter[c] - awayBefore[c]);
                std::snprintf(what, sizeof what, "輪 %d で逆に回すと、元の位置に戻る", ring);
                Check(back < 5e-3f, what);
            }
        }
        session->Seek(kFrames);
    }

    // ---- 元に戻す・やり直す ----
    {
        session->Rewind();
        session->Seek(kFrames);
        const std::vector<float> before = Positions(*session);
        Check(!session->Undo() && !session->Redo(), "控えが無ければ、元に戻す・やり直すは何もしない");
        const int bone = session->FollowBone();
        mdssim::BoneReadout value{};
        session->Bone(bone, value);
        session->PushUndo();
        value.translation[0] += 3.0f;
        session->SetBone(bone, value);
        session->RefreshPose();
        const std::vector<float> edited = Positions(*session);
        Check(MaxDifference(before, edited) > 1.0f, "基準のボーンを動かすと姿勢が変わる");
        Check(session->Undo() && MaxDifference(before, Positions(*session)) < 1e-3f,
              "元に戻すと、編集の前の姿勢になる");
        Check(session->Redo() && MaxDifference(edited, Positions(*session)) < 1e-3f,
              "やり直すと、編集したあとの姿勢になる");
        Check(session->Undo() && !session->Undo(), "控えは 1 つずつ減る");
    }

    // ---- 初期ポーズに戻す ----
    {
        session->Rewind();
        session->Seek(kFrames);
        session->SetMorphValue(0, 1.0f);
        session->ResetPose();
        bool zero = true;
        for (int i = 0; i < session->BoneCount(); ++i) {
            mdssim::BoneReadout value{};
            session->Bone(i, value);
            for (int c = 0; c < 3; ++c)
                zero = zero && value.translation[c] == 0.0f && value.rotationDegrees[c] == 0.0f;
        }
        Check(zero, "初期ポーズに戻すと、全部のボーンの移動と回転が 0 になる");
        Check(session->Frame() == 0, "初期ポーズに戻すと、フレームは 0 になる");
        Check(session->MorphValue(0) == 0.0f && !session->MorphValueIsSet(0),
              "初期ポーズに戻すと、モーフも 0 になる（画面で決めた値も外れる）");
        const std::vector<float> rest = Positions(*session);
        float p[3] = {};
        session->BonePosition(session->FollowBone(), p);
        std::printf("      初期ポーズでの基準のボーンの位置 %.3f %.3f %.3f\n", p[0], p[1], p[2]);
        Check(MaxDifference(first, rest) > 0.1f, "初期ポーズは、踊っている姿勢と違う");
        session->RefreshPose();
        Check(MaxDifference(rest, Positions(*session)) < 1e-3f, "計算し直しても、初期ポーズのまま");
        Check(session->Undo() && session->Frame() == 0, "初期ポーズに戻す前の姿勢を、元に戻すで取り戻せる");
        session->Seek(kFrames);
        Check(MaxDifference(first, Positions(*session)) < 1e-3f, "シークすると、またモーションの姿勢になる");
    }

    // ---- 再生して初期ポーズに戻し、また再生する: 頭から再生したときと同じ姿勢になる ----
    // コアはボーンごとの「次のキー」を前へ進めるだけなので、戻したときに置き直さないと、
    // 途中のフレームが先のキーで補間される（最後は追いつくので、途中で比べる）。
    {
        constexpr int kMiddle = 30;
        session->Rewind();
        for (int i = 0; i < kMiddle; ++i)
            session->Step();
        const std::vector<float> middle = Positions(*session);
        for (int i = kMiddle; i < kFrames; ++i)
            session->Step();
        session->ResetPose();
        for (int i = 0; i < kMiddle; ++i)
            session->Step();
        Check(session->Frame() == kMiddle, "初期ポーズから 30 回進めると、フレームは 30");
        Check(MaxDifference(middle, Positions(*session)) < 1e-3f,
              "初期ポーズに戻してから再生し直すと、途中のフレームも頭から再生したときと同じ姿勢");
        for (int i = kMiddle; i < kFrames; ++i)
            session->Step();
        Check(MaxDifference(first, Positions(*session)) < 1e-3f,
              "初期ポーズに戻してから再生し直すと、90 フレーム目も頭から再生したときと同じ姿勢");
    }

    // ---- モーフだけ適用（顔追従用）: 体は初期ポーズのまま、進めても動かない ----
    {
        session->Rewind();
        session->Seek(kFrames);
        Check(!session->MorphOnly(), "最初は、モーションを全部適用する");
        session->SetMorphOnly(true);
        for (int i = 0; i < 10; ++i)
            session->Step();
        mdssim::BoneReadout value{};
        session->Bone(session->FollowBone(), value);
        Check(session->MorphOnly() && value.translation[0] == 0.0f && value.translation[1] == 0.0f &&
                  value.translation[2] == 0.0f,
              "モーフだけ適用の間は、進めても体のボーンは動かない");
        float focus[3] = {}, basis[9] = {};
        Check(session->FacePose(focus, basis), "顔の中心と頭の向きが取れる");
        bool orthonormal = true;
        for (int r = 0; r < 3; ++r)
            for (int q = 0; q < 3; ++q) {
                float dot = 0.0f;
                for (int c = 0; c < 3; ++c)
                    dot += basis[r * 3 + c] * basis[q * 3 + c];
                orthonormal = orthonormal && std::fabs(dot - (r == q ? 1.0f : 0.0f)) < 1e-3f;
            }
        Check(orthonormal, "頭の向きは、長さ 1 で直角な 3 本の軸");
        std::printf("      顔の中心 %.2f %.2f %.2f\n", focus[0], focus[1], focus[2]);
        Check(focus[1] > 5.0f, "顔の中心は、足元より上にある");
        session->SetMorphOnly(false);
        session->Seek(kFrames);
        Check(MaxDifference(first, Positions(*session)) < 1e-3f, "やめてシークすると、モーションの姿勢に戻る");
    }

    // ---- モーションの保存 ----
    {
        const std::string out = std::string(argv[2]) + ".saved.vmd";
        std::remove(out.c_str());

        Check(session->SaveMotion(out), "モーションを VMD に保存できる");
        std::FILE* f = std::fopen(out.c_str(), "rb");
        char head[30] = {};
        unsigned char count[4] = {};
        bool readable = f != nullptr && std::fread(head, 1, 30, f) == 30 &&
                        std::fseek(f, 50, SEEK_SET) == 0 && std::fread(count, 1, 4, f) == 4;
        if (f != nullptr)
            std::fclose(f);
        const unsigned keys = count[0] | (count[1] << 8) | (count[2] << 16) |
                              (static_cast<unsigned>(count[3]) << 24);
        std::printf("      保存した VMD のボーンのキー数 %u\n", keys);
        Check(readable && std::strncmp(head, "Vocaloid Motion Data 0002", 25) == 0 && keys > 100,
              "保存したファイルは VMD の形で、ボーンのキーが入っている");
        std::remove(out.c_str());
    }

    // ---- 干渉: メッシュの交差と、剛体の接触 ----
    {
        session->Rewind();
        session->Seek(kFrames);
        const float eye[3] = {0.0f, 10.0f, -45.0f};
        session->UpdateMesh(eye);
        const mdssim::MeshView mesh = session->Mesh();
        const mdssim::ClashResult none = session->FindClashes(false, false);
        Check(none.hitFaces.empty() && none.contactFaces.empty() && none.hitCount == 0 &&
                  none.contactPairs == 0,
              "どちらも切なら、何も調べない");
        const mdssim::ClashResult clash = session->FindClashes(true, true);
        int marked = 0;
        for (unsigned char face : clash.hitFaces)
            marked += face ? 1 : 0;
        std::printf("      交差した面 %d、接している剛体の組 %d（物理なし）\n", clash.hitCount,
                    clash.contactPairs);
        Check(clash.hitFaces.size() == mesh.indexCount / 3 && marked == clash.hitCount,
              "交差の印は面ごとに 1 つで、数が合う");
        Check(clash.contactPairs == 0, "物理を切っている間は、剛体の接触は調べない");
        session->SetPhysicsMode(2);
        session->Seek(kFrames);
        session->UpdateMesh(eye);
        const mdssim::ClashResult live = session->FindClashes(false, true);
        int touching = 0;
        for (unsigned char rigid : live.contactRigids)
            touching += rigid ? 1 : 0;
        std::printf("      接している剛体の組 %d、剛体 %d（物理あり）\n", live.contactPairs, touching);
        Check(static_cast<int>(live.contactRigids.size()) == session->RigidCount(),
              "接触の印は剛体ごとに 1 つ");
        Check((live.contactPairs == 0) == (touching == 0) && touching <= 2 * live.contactPairs,
              "組の数と、印の付いた剛体の数のつじつまが合う");
        Check(live.hitFaces.empty(), "調べなかったほうの印は空");
        session->SetPhysicsMode(0);
    }

    // ---- シーク: 90 フレーム目へ直接移ると、0 から進めたときと同じ姿勢になる ----
    session->Rewind();
    session->Seek(kFrames);
    Check(session->Frame() == kFrames, "シークするとフレームがその値になる");
    Check(MaxDifference(first, Positions(*session)) < 1e-4f,
          "90 フレーム目へ直接移っても、進めたときと同じ姿勢（差 1e-4 未満）");

    // ---- 読み直し: フレームと姿勢がそのまま、何度やっても同じ ----
    const int bonesBefore = session->BoneCount();
    session->SetIkEnabled(0, false);
    for (int round = 0; round < 3; ++round) {
        const bool ok = session->Reload();
        if (round == 0) {
            // 書かれないボーンを見つけて外す（上の g_ignore の説明）。
            const std::vector<float> reloaded = Positions(*session);
            g_ignore.assign(static_cast<std::size_t>(session->BoneCount()), false);
            int ignored = 0;
            for (std::size_t bone = 0; bone * 3 + 2 < first.size() && bone * 3 + 2 < reloaded.size();
                 ++bone) {
                bool still = true, changed = false;
                for (std::size_t k = bone * 3; k < bone * 3 + 3; ++k) {
                    still = still && first[k] == start[k];
                    changed = changed || first[k] != reloaded[k];
                }
                if (still && changed) {
                    g_ignore[bone] = true;
                    ++ignored;
                    std::printf("      比べないボーン（どの計算からも書かれない）: %d\n",
                                static_cast<int>(bone));
                }
            }
            Check(ignored <= 2, "比べないボーンは 2 本まで（増えたら読み直しの不具合を疑う）");
            Check(ok && session->HasModel(), "読み直しが成功する");
            Check(session->Frame() == kFrames, "読み直しても、見ていたフレームのまま");
            Check(session->BoneCount() == bonesBefore, "同じファイルなら、ボーンの数は同じ");
            Check(session->IkChains()[0].enabled, "画面で決めた IK の入り切りは捨てられる");
            Check(MaxDifference(first, Positions(*session)) < 1e-4f,
                  "読み直したあとの姿勢は、読み直す前と同じ（差 1e-4 未満）");
        }
    }
    Check(MaxDifference(first, Positions(*session)) < 1e-4f, "3 回読み直しても同じ姿勢");
    for (int i = 0; i < 10; ++i)
        session->Step();
    Check(session->Frame() == kFrames + 10, "読み直したあとも、続きから進められる");

    Check(session->Reload() && session->Frame() == kFrames + 10,
          "進めたあとに読み直しても、そのフレームのまま");

    // ---- 別のモデルを開く（「モデルを開く...」）----
    {
        session->Seek(kFrames);
        Check(session->ModelPath() == argv[1], "いま読んでいるモデルのパスが分かる");
        Check(!session->OpenModel(""), "空のパスでは開かない");
        Check(session->HasModel() && session->ModelPath() == argv[1], "空のパスを渡しても、いまのモデルはそのまま");
        Check(session->OpenModel(argv[1]) && session->HasModel(), "開き直せる");
        Check(session->Frame() == 0, "開いたモデルは 0 フレーム目から");
        session->Seek(kFrames);
        Check(MaxDifference(first, Positions(*session)) < 1e-3f, "モーションはそのまま（90 フレーム目が同じ姿勢）");
        const std::string missing = std::string(argv[1]) + ".missing.pmx";
        Check(!session->OpenModel(missing) && !session->HasModel(), "無いファイルは開けず、モデルは無い状態になる");
        Check(session->ModelPath() == missing, "開けなかったパスを覚えている（書き出されたら読み直せるように）");
        Check(session->OpenModel(argv[1]) && session->HasModel(), "そのあと、ちゃんとしたモデルを開ける");
        session->Seek(kFrames);
        Check(MaxDifference(first, Positions(*session)) < 1e-3f, "開き直したあとも、モーションの姿勢になる");
    }

    // ---- 保存の往復: 保存したモーションを読み直すと、同じ動きになる ----
    // モデルを読み直す操作なので、「比べないボーン」が決まったあと（ここ）で確かめる。
    {
        const int sampleFrames[3] = {30, kFrames, 200};
        std::vector<float> original[3];
        for (int i = 0; i < 3; ++i) {
            session->Seek(sampleFrames[i]);
            original[i] = Positions(*session);
        }
        const std::string out = std::string(argv[2]) + ".roundtrip.vmd";
        Check(session->SaveMotion(out) && session->SetMotion(out), "保存した VMD を読み込める");
        Check(session->Frame() == 0, "モーションを入れ替えると、0 フレーム目から始まる");
        float worst = 0.0f;
        for (int i = 0; i < 3; ++i) {
            session->Seek(sampleFrames[i]);
            worst = std::max(worst, MaxDifference(original[i], Positions(*session)));
        }
        std::printf("      読み直したモーションとの、ボーンの位置の最大の差 %g（ボーン %d）\n", worst,
                    g_worstBone);
        Check(worst < 1e-3f, "保存して読み直すと、30・90・200 フレーム目が元と同じ姿勢になる");
        Check(session->SetMotion(argv[2]), "元のモーションに戻せる");
        session->Seek(kFrames);
        Check(MaxDifference(first, Positions(*session)) < 1e-3f, "元のモーションの姿勢に戻る");
        std::remove(out.c_str());
    }

    // ---- 読めないモーション: 失敗を返す（画面が知らせを出せるように）。モデルは残り、元に戻せる ----
    {
        session->Seek(kFrames);
        const int endBefore = session->MotionEndFrame();
        const std::vector<float> poseBefore = Positions(*session);
        for (const char* suffix : {".bad.vmd", ".bad.bvh", ".hugebones.vmd", ".hugemorphs.vmd"}) {
            const std::string bad = std::string(argv[2]) + suffix;
            if (std::FILE* f = std::fopen(bad.c_str(), "wb")) {
                if (std::strstr(suffix, "huge") == nullptr) {
                    std::fputs("this is not a motion file\n", f);
                } else {
                    // 見出しは正しいが、キーの数が壊れている（コアはこの数を信じて、落ちる・止まる）
                    char head[50] = "Vocaloid Motion Data 0002";
                    std::fwrite(head, 1, sizeof head, f);
                    const std::uint32_t zero = 0, huge = 0xFFFFFFF0u;
                    if (std::strstr(suffix, "morphs") != nullptr)
                        std::fwrite(&zero, 4, 1, f);
                    std::fwrite(&huge, 4, 1, f);
                }
                std::fclose(f);
            }
            char what[96];
            std::snprintf(what, sizeof what, "読めないモーション（%s）は、失敗を返す", suffix);
            Check(!session->SetMotion(bad), what);
            Check(session->HasModel() && session->BoneCount() > 0, "読めなくても、モデルは残る");
            Check(session->MotionEndFrame() == endBefore && session->Frame() == kFrames &&
                      MaxDifference(poseBefore, Positions(*session)) < 1e-3f,
                  "読めなければ、前のモーションと見ていたフレームのまま");
            std::remove(bad.c_str());
        }
        Check(session->SetMotion(argv[2]) && session->MotionEndFrame() > kFrames, "そのあと元のモーションを読める");
    }

    std::printf(g_failed == 0 ? "sim_session_test: ALL OK\n" : "sim_session_test: %d FAILED\n",
                g_failed);
    return g_failed == 0 ? 0 : 1;
}
