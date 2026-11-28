// VMD を読み込む前の検査（sim/vmd_check）を、組み立てたデータで確かめる。
#include "vmd_check.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s: %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        ++g_failed;
}

using Bytes = std::vector<std::uint8_t>;
void Put(Bytes& b, const void* data, std::size_t n) {
    const auto* p = static_cast<const std::uint8_t*>(data);
    b.insert(b.end(), p, p + n);
}
void PutU32(Bytes& b, std::uint32_t v) { Put(b, &v, 4); }
void PutZeros(Bytes& b, std::size_t n) { b.insert(b.end(), n, 0); }

Bytes Header() {
    Bytes b;
    char head[30] = "Vocaloid Motion Data 0002";
    Put(b, head, 30);
    PutZeros(b, 20); // モデル名
    return b;
}
// ボーンのキー bones 個・モーフのキー morphs 個・カメラ/照明/影 0・IK のキー iks 個（各 1 本）
Bytes Motion(std::uint32_t bones, std::uint32_t morphs, std::uint32_t iks) {
    Bytes b = Header();
    PutU32(b, bones);
    PutZeros(b, static_cast<std::size_t>(bones) * 111);
    PutU32(b, morphs);
    PutZeros(b, static_cast<std::size_t>(morphs) * 23);
    PutU32(b, 0);
    PutU32(b, 0);
    PutU32(b, 0);
    PutU32(b, iks);
    for (std::uint32_t i = 0; i < iks; ++i) {
        PutU32(b, i); // フレーム
        b.push_back(1);
        PutU32(b, 1); // IK 1 本
        PutZeros(b, 20);
        b.push_back(1);
    }
    return b;
}
using mdssim::CheckVmd;
using mdssim::VmdCheck;
} // namespace

int main() {
    {
        const Bytes ok = Motion(3, 2, 2);
        Check(CheckVmd(ok.data(), ok.size()) == VmdCheck::Ok, "ふつうの VMD は通る");
    }
    {
        Bytes old = Header();
        PutU32(old, 1);
        PutZeros(old, 111);
        PutU32(old, 0); // モーフ 0 で終わる（カメラ以降の区画が無い古い形）
        Check(CheckVmd(old.data(), old.size()) == VmdCheck::Ok, "カメラ以降の区画が無い古い VMD も通る");
        Bytes bonesOnly = Header();
        PutU32(bonesOnly, 1);
        PutZeros(bonesOnly, 111);
        Check(CheckVmd(bonesOnly.data(), bonesOnly.size()) == VmdCheck::Ok, "モーフの区画も無い VMD も通る");
    }
    {
        Bytes v1;
        char head[30] = "Vocaloid Motion Data file";
        Put(v1, head, 30);
        PutZeros(v1, 10);
        PutU32(v1, 1);
        PutZeros(v1, 111);
        PutU32(v1, 0);
        Check(CheckVmd(v1.data(), v1.size()) == VmdCheck::Ok, "古い見出し（Vocaloid Motion Data file）も通る");
    }
    {
        const Bytes header = Header();
        Check(CheckVmd(header.data(), header.size()) == VmdCheck::Ok, "見出しだけ（キーなし）は通る");
    }
    {
        const char* text = "this is not a motion file";
        Check(CheckVmd(reinterpret_cast<const std::uint8_t*>(text), std::strlen(text)) == VmdCheck::NotVmd,
              "VMD でない中身は NotVmd");
        Check(CheckVmd(nullptr, 0) == VmdCheck::NotVmd, "空のファイルは NotVmd");
    }
    {
        Bytes b = Header();
        PutU32(b, 0xFFFFFFF0u);
        Check(CheckVmd(b.data(), b.size()) == VmdCheck::Broken, "ボーンのキーの数がファイルに入りきらないなら Broken");
    }
    {
        Bytes b = Header();
        PutU32(b, 0);
        PutU32(b, 0xFFFFFFF0u);
        Check(CheckVmd(b.data(), b.size()) == VmdCheck::Broken, "モーフのキーの数がファイルに入りきらないなら Broken");
    }
    {
        Bytes b = Motion(1, 0, 0);
        b.resize(b.size() - 4); // IK の数を消す
        PutU32(b, 0xFFFFFFF0u);
        Check(CheckVmd(b.data(), b.size()) == VmdCheck::Broken, "IK のキーの数がファイルに入りきらないなら Broken");
    }
    {
        Bytes b = Motion(100, 10, 0);
        b.resize(b.size() / 2);
        Check(CheckVmd(b.data(), b.size()) == VmdCheck::Broken, "途中で切れた VMD は Broken");
    }
    std::printf("vmd_check_test: %s\n", g_failed == 0 ? "ALL OK" : "FAILED");
    return g_failed == 0 ? 0 : 1;
}
