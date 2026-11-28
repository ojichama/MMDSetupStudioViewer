// VMD（Vocaloid Motion Data 0002）を書く。ボーンのキーと、IK の入り切り（表示・IK の枠）だけ。
// 補間は直線（x1 = y1 = 20、x2 = y2 = 107）。コアの読み込み（vmd_load.cpp）は 64 バイトの補間を
// 4 バイトずつ読んで下の 1 バイトだけ使うので、4 チャンネル × (x1, y1, x2, y2) を 4 バイトずつ書く。
// チャンネル 0 の最初の 4 バイトの上 2 バイトは「物理を切る」印（3939）なので 0 にしておく。

#include "humanoid_motion.hpp"

#include <cstring>

namespace mdsmotion {
namespace {

void Put(std::vector<std::uint8_t>& b, const void* p, std::size_t n) {
    const auto* c = static_cast<const std::uint8_t*>(p);
    b.insert(b.end(), c, c + n);
}
void PutU32(std::vector<std::uint8_t>& b, std::uint32_t v) {
    for (int i = 0; i < 4; ++i)
        b.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
}
void PutF32(std::vector<std::uint8_t>& b, float v) {
    std::uint32_t u;
    std::memcpy(&u, &v, 4);
    PutU32(b, u);
}
void PutName(std::vector<std::uint8_t>& b, const std::string& name, std::size_t width) {
    std::size_t n = std::min(name.size(), width);
    // Shift_JIS の 2 バイト文字を途中で切らない（先頭バイトだけ残ると名前が合わなくなる）。
    std::size_t i = 0;
    while (i < n) {
        const auto c = static_cast<std::uint8_t>(name[i]);
        const bool lead = (c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFC);
        if (lead && i + 1 >= n)
            break;
        i += lead ? 2 : 1;
    }
    n = std::min(i, n);
    Put(b, name.data(), n);
    b.insert(b.end(), width - n, 0);
}

} // namespace

std::vector<std::uint8_t> WriteVmd(const VmdMotion& motion, const std::string& modelRawName) {
    std::vector<std::uint8_t> b;
    PutName(b, "Vocaloid Motion Data 0002", 30);
    PutName(b, modelRawName, 20);

    PutU32(b, static_cast<std::uint32_t>(motion.bones.size()));
    for (const VmdBoneKey& k : motion.bones) {
        PutName(b, k.rawName, 15);
        PutU32(b, k.frame);
        PutF32(b, k.position.x);
        PutF32(b, k.position.y);
        PutF32(b, k.position.z);
        PutF32(b, k.rotation.x);
        PutF32(b, k.rotation.y);
        PutF32(b, k.rotation.z);
        PutF32(b, k.rotation.w);
        for (int ch = 0; ch < 4; ++ch) {
            PutU32(b, 20);  // x1（チャンネル 0 は u16 20 と u16 0）
            PutU32(b, 20);  // y1
            PutU32(b, 107); // x2
            PutU32(b, 107); // y2
        }
    }
    PutU32(b, 0); // モーフ
    PutU32(b, 0); // カメラ
    PutU32(b, 0); // 照明
    PutU32(b, 0); // セルフシャドウ
    if (motion.ikOff.empty()) {
        PutU32(b, 0);
    } else {
        PutU32(b, 1);
        PutU32(b, 0); // 0 フレーム目
        b.push_back(1); // 表示する
        PutU32(b, static_cast<std::uint32_t>(motion.ikOff.size()));
        for (const std::string& name : motion.ikOff) {
            PutName(b, name, 20);
            b.push_back(0); // 切る
        }
    }
    return b;
}

} // namespace mdsmotion
