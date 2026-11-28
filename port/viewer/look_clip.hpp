// 項目の値のコピー・貼り付け（クリップボードの文字との行き来）。
// 1 つの項目は値だけ、まとめたもの（見出し・タブ・材質全体）は「名前=値」の行。名前は、保存するファイルと同じ。
#pragma once

#include "alt_look.hpp"
#include "ray_look.hpp"
#include "shader_look.hpp"

#include <string>
#include <vector>

namespace mdsviewer {

// 調整した見た目。fields は LookField、文字の項目は ~LookText。
std::string LookToText(const LookGroup& group, const std::vector<int>& fields);
// 入れられる項目があるか（値が同じでも true）。
bool LookCanPaste(const std::string& text, const std::vector<int>& fields);
// 値が変わったら true。fields に無い項目は入れない。
bool LookFromText(LookGroup& group, const std::string& text, const std::vector<int>& fields);
std::vector<int> AllLookFields();

// AlternativeFull。tab が負なら、全部のタブ。
std::string AltToText(const AltMaterial& material, int tab);
bool AltCanPaste(const std::string& text, int tab);
bool AltFromText(AltMaterial& material, const std::string& text, int tab);

// ray の材質（全部）。
std::string RayToText(const RayMaterial& material);
bool RayCanPaste(const std::string& text);
bool RayFromText(RayMaterial& material, const std::string& text);

} // namespace mdsviewer
