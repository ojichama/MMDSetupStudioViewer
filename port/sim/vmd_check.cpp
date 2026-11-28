#include "vmd_check.hpp"

#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <vector>

namespace mdssim {
namespace {
// キー 1 つの大きさ（コアが読むバイト数）。
constexpr std::uint64_t kBoneKey = 111;  // 名前 15 + フレーム 4 + 位置 12 + 回転 16 + 補間 64
constexpr std::uint64_t kMorphKey = 23;  // 名前 15 + フレーム 4 + 値 4
constexpr std::uint64_t kIkKeyMin = 9;   // フレーム 4 + 表示 1 + IK の数 4（IK 1 本ごとに 21 足す）
constexpr std::uint64_t kIkEntry = 21;   // 名前 20 + 入り切り 1
constexpr std::uint32_t kIkEntryMax = 0x2710; // これより多いと、コアは IK の区画を読むのをやめる

struct Reader {
    const std::uint8_t* data;
    std::size_t size, at = 0;
    std::size_t Left() const { return size - at; }
    // 4 バイトの数。残りが足りなければ false（区画が無い = 古い形の終わり）。
    bool U32(std::uint32_t& out) {
        if (Left() < 4)
            return false;
        std::memcpy(&out, data + at, 4);
        at += 4;
        return true;
    }
    bool Skip(std::uint64_t n) {
        if (n > Left())
            return false;
        at += static_cast<std::size_t>(n);
        return true;
    }
};
} // namespace

VmdCheck CheckVmd(const std::uint8_t* data, std::size_t size) {
    if (data == nullptr || size < 30)
        return VmdCheck::NotVmd;
    std::size_t nameLength = 0;
    if (std::memcmp(data, "Vocaloid Motion Data 0002", 26) == 0)
        nameLength = 20;
    else if (std::memcmp(data, "Vocaloid Motion Data file", 26) == 0)
        nameLength = 10;
    else
        return VmdCheck::NotVmd;
    Reader in{data, size, 30};
    if (!in.Skip(nameLength))
        return VmdCheck::Broken;

    std::uint32_t count = 0;
    if (!in.U32(count)) // ボーン
        return VmdCheck::Ok;
    if (!in.Skip(count * kBoneKey))
        return VmdCheck::Broken;
    if (!in.U32(count)) // モーフ
        return VmdCheck::Ok;
    if (!in.Skip(count * kMorphKey))
        return VmdCheck::Broken;
    // コアは、カメラ・照明・影の数を読んで捨てる（モデルのモーションでは 0 のはず。キーは読まない）。
    for (int i = 0; i < 3; ++i)
        if (!in.U32(count))
            return VmdCheck::Ok;
    if (!in.U32(count)) // IK
        return VmdCheck::Ok;
    if (count * kIkKeyMin > in.Left())
        return VmdCheck::Broken;
    for (std::uint32_t k = 0; k < count; ++k) {
        std::uint32_t entries = 0;
        if (!in.Skip(5) || !in.U32(entries))
            return VmdCheck::Broken;
        if (entries > kIkEntryMax)
            return VmdCheck::Ok; // コアはここで読むのをやめる
        if (!in.Skip(entries * kIkEntry))
            return VmdCheck::Broken;
    }
    return VmdCheck::Ok;
}

VmdCheck CheckVmdFile(const std::string& path) {
    std::ifstream file(std::filesystem::u8path(path), std::ios::binary);
    if (!file)
        return VmdCheck::NotVmd;
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    return CheckVmd(bytes.data(), bytes.size());
}

} // namespace mdssim
