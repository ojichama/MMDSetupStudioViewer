#pragma once

// テスト用: 人型のマッスルのクリップ（.anim、YAML の文字）を組み立てる。

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace animtest {

// クリップの中身（YAML）を組み立てる。曲線ごとに 0・1・2 フレーム目（30 fps）の値。
// 書き方は 2 通りある（「- curve:」で始まるものと、「- serializedVersion: 2」の次に「curve:」）。
inline std::string MakeAnim(const std::vector<std::pair<std::string, std::vector<float>>>& curves) {
    std::string s = "%YAML 1.1\n--- !u!74 &7400000\nAnimationClip:\n  m_Name: test\n  m_RotationCurves: []\n"
                    "  m_FloatCurves:\n";
    for (std::size_t c = 0; c < curves.size(); ++c) {
        s += c % 2 == 0 ? "  - curve:\n      serializedVersion: 2\n"
                        : "  - serializedVersion: 2\n    curve:\n      serializedVersion: 2\n";
        s += "      m_Curve:\n";
        for (std::size_t k = 0; k < curves[c].second.size(); ++k) {
            char key[256];
            std::snprintf(key, sizeof key,
                          "      - serializedVersion: 3\n        time: %.9g\n        value: %.9g\n"
                          "        inSlope: 0\n        outSlope: 0\n        tangentMode: 0\n",
                          static_cast<double>(k) / 30.0, curves[c].second[k]);
            s += key;
        }
        s += "      m_PreInfinity: 2\n      m_PostInfinity: 2\n      m_RotationOrder: 4\n    attribute: " +
             curves[c].first + "\n    path: \n    classID: 95\n    script: {fileID: 0}\n";
    }
    s += "  m_PPtrCurves: []\n  m_SampleRate: 30\n";
    return s;
}

} // namespace animtest
