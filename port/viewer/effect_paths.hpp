// エフェクト（ray-mmd・AlternativeFull）のフォルダの場所。ビューアのプリファレンスで決め、
// 設定のフォルダの effect_paths_sdl.txt に書く（ray=…・alt=… の行）。
//
// 使う場所の決まり（ChooseRoot）: Blender のアドオンの設定から渡された場所 > ビューアのプリファレンス >
// モデルごとに覚えた場所（.ray.txt・.alt.txt の root）。
#pragma once

#include <string>

namespace mdsviewer {

struct EffectPaths {
    std::string ray; // ray-mmd のフォルダ（中に Materials・Skybox・Shader がある所）
    std::string alt; // AlternativeFull のフォルダ（AlternativeFull.fxsub がある所）
};

EffectPaths ParseEffectPaths(const std::string& text);
std::string FormatEffectPaths(const EffectPaths& paths);
// 貼り付けた場所を整える（前後の空白・引用符、末尾の区切りを落とす。ドライブだけのときは区切りを残す）。
std::string CleanFolder(const std::string& folder);
// 使う場所。launch は Blender から渡された場所、pref はビューアのプリファレンス、saved はモデルごとに覚えた場所。
std::string ChooseRoot(const std::string& launch, const std::string& pref, const std::string& saved);

} // namespace mdsviewer
