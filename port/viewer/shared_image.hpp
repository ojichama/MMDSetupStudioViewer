// モードをまたいで同じ意味の画像欄（SDF マップ・ノーマルマップなど）の対応。
// 「調整した見た目」「ray-mmd モード」「AlternativeFull モード」で、ほかのモードに入れた画像を、同じ役目の欄へ使うために使う。
// 画像の場所は、どのモードもモデルの隣のフォルダ（fx・ray・alt）から見た場所なので、そのまま写してよい。
#pragma once

#include "alt_look.hpp"
#include "ray_look.hpp"
#include "shader_look.hpp"

#include <string>
#include <vector>

namespace mdsviewer {

enum class ShadeMode { Look, Ray, Alt };

// そのモードの欄（Look は LookTextId、Ray は RayMapSlot、Alt は AltTextId）の役目の番号。共有しない欄は -1。
int SharedRole(ShadeMode mode, int slot);

struct SharedPick {
    ShadeMode mode;   // どのモードの画像か（同じ画像が複数のモードにあれば、先のモード）
    std::string path; // 画像の場所
};
// group の、role の画像を、mode 以外のモードから集める。空のもの・current と同じもの・重なりは除く。
// 並びは Look・Ray・Alt の順。どのモードの設定にも、グループを足さない。
std::vector<SharedPick> SharedPicks(const Look& look, const RayLook& ray, const AltLook& alt, int group, ShadeMode mode,
                                    int role, const std::string& current);

const char* ShadeModeName(ShadeMode mode);

} // namespace mdsviewer
