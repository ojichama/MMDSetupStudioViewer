// 選択のファイル（<モデル名>.sel.json）と、ボーン・剛体の情報を確かめる。
//   selection_test <model.pmx> <out.sel.json>
// 書いたファイルは、あとで Python の json で読んで中身を突き合わせる（tools/selection_check.py）。
#include "sim_session.hpp"

#include <cmath>
#include <cstdio>

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s: %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        ++g_failed;
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: selection_test <model.pmx> <out.sel.json>\n");
        return 64;
    }
    auto session = mdssim::SimSession::Create();
    if (!session || !session->LoadModel(argv[1]))
        return 2;

    // ---- ボーンの情報 ----
    const std::vector<mdssim::BoneInfo> bones = session->Bones();
    Check(static_cast<int>(bones.size()) == session->BoneCount(), "ボーンの情報が全部ある");
    int visible = 0, badParent = 0;
    for (int i = 0; i < static_cast<int>(bones.size()); ++i) {
        visible += bones[i].visible ? 1 : 0;
        badParent += bones[i].parent >= static_cast<int>(bones.size()) || bones[i].parent == i ? 1 : 0;
    }
    Check(visible > 0 && visible <= static_cast<int>(bones.size()), "表示するボーンがある");
    Check(badParent == 0, "親の番号は範囲の中で、自分自身ではない");

    // ---- 剛体の情報 ----
    const std::vector<mdssim::RigidInfo> rigids = session->Rigids();
    Check(static_cast<int>(rigids.size()) == session->RigidCount(), "剛体の情報が全部ある");
    int badShape = 0, badAxes = 0, badSize = 0;
    for (const mdssim::RigidInfo& r : rigids) {
        badShape += r.shape < 0 || r.shape > 2 || r.group < 0 || r.group > 15 ? 1 : 0;
        badSize += !(r.size[0] > 0.0f) ? 1 : 0;
        for (int axis = 0; axis < 3; ++axis) { // 軸は長さ 1
            const float length = std::sqrt(r.axes[axis][0] * r.axes[axis][0] +
                                           r.axes[axis][1] * r.axes[axis][1] +
                                           r.axes[axis][2] * r.axes[axis][2]);
            badAxes += std::fabs(length - 1.0f) > 1e-3f ? 1 : 0;
        }
    }
    Check(badShape == 0, "形は 0〜2、グループは 0〜15");
    Check(badSize == 0, "大きさは正の値");
    Check(badAxes == 0, "向きの 3 軸はどれも長さ 1");

    // ---- 選択のファイル ----
    const std::string expected = session->SelectionPath();
    Check(expected.size() > 9 && expected.compare(expected.size() - 9, 9, ".sel.json") == 0 &&
              expected.find(".pmx") == std::string::npos,
          "置き場所は、モデルの拡張子を .sel.json に替えたもの");

    mdssim::Selection selection;
    selection.vertices = {0, 5, 99999999, -3, 17}; // 範囲外は飛ばされる
    Check(session->WriteSelection(argv[2], selection) == 3, "頂点 3 つ（範囲外の 2 つは除く）を書ける");
    std::printf("wrote vertex selection\n");

    const std::string boneFile = std::string(argv[2]) + ".bone.json";
    selection.bones = {0, 1, 2};
    selection.rigids = {0};
    Check(session->WriteSelection(boneFile, selection) == 3 + 3 + 1, "頂点・ボーン・剛体を一緒に書ける");

    const std::string rigidFile = std::string(argv[2]) + ".rigid.json";
    selection.vertices.clear();
    selection.bones.clear();
    Check(session->WriteSelection(rigidFile, selection) == 1, "剛体だけを書ける");

    // ジョイントと面。mode の欄で見分ける。
    const auto modeOf = [](const std::string& path) {
        std::string text;
        if (std::FILE* f = std::fopen(path.c_str(), "rb")) {
            char buffer[256] = {};
            text.assign(buffer, std::fread(buffer, 1, sizeof buffer - 1, f));
            std::fclose(f);
        }
        const std::size_t at = text.find("\"mode\": \"");
        return at == std::string::npos ? std::string()
                                       : text.substr(at + 9, text.find('"', at + 9) - at - 9);
    };
    Check(modeOf(rigidFile) == "rigid" && modeOf(boneFile) == "bone" && modeOf(argv[2]) == "vertex",
          "mode は、入っているものから決まる（ボーン > 剛体 > 頂点）");
    Check(!session->Joints().empty(), "ジョイントがある");
    const std::string jointFile = std::string(argv[2]) + ".joint.json";
    mdssim::Selection jointsOnly;
    jointsOnly.joints = {0, 1, 99999999};
    Check(session->WriteSelection(jointFile, jointsOnly) == 2 && modeOf(jointFile) == "joint",
          "ジョイントだけを書くと 2 件で、mode は joint");
    const std::string faceFile = std::string(argv[2]) + ".face.json";
    mdssim::Selection faceSelection;
    faceSelection.vertices = {0, 1, 2};
    faceSelection.faces = true;
    Check(session->WriteSelection(faceFile, faceSelection) == 3 && modeOf(faceFile) == "face",
          "面として選んだ頂点を書くと、mode は face");

    mdssim::Selection empty;
    Check(session->WriteSelection(std::string(argv[2]) + ".empty.json", empty) == 0,
          "何も選んでいなければ 0 件");
    std::printf(g_failed == 0 ? "selection_test: ALL OK\n" : "selection_test: %d FAILED\n", g_failed);
    return g_failed == 0 ? 0 : 1;
}
