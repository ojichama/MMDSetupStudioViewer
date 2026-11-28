// 見た目の調整（Look）から、MMD＋MME 用のファイル一式を書き出す。
// モデルの隣に <モデル名>.emd（材質ごとの割り当て）、fx フォルダにグループごとの .fx を作る。
//
// 中身は、Blender のアドオンの fx_shader.py（build_files）と 1 文字も違わない。ひな形は
// fx_templates.inc（tools/gen_fx_templates.py がアドオンから写す）で、組み立て方だけをここに持つ。
// 違いが無いことは tools/fx_export_parity.py で確かめる。
#pragma once

#include "shader_look.hpp"

#include <map>
#include <set>
#include <string>

namespace mdsviewer {

// {モデルのフォルダから見た場所: 中身（UTF-8・LF）}。stem はモデルの名前（拡張子なし）。
std::map<std::string, std::string> BuildFxFiles(const Look& look, const std::string& stem);

// MME が読む形（Shift_JIS・CRLF）に直す。Shift_JIS に無い字は ? にする。
std::string ToMmeText(const std::string& utf8);
// MME が開ける場所の名前か（Shift_JIS に無い字があると、.emd も .fx も読めない）。
bool MmeCanOpen(const std::string& path);
// 開けないときに、書き出しの結果に足す知らせ（開けるなら空）。
std::string MmeNameNote(const std::string& modelPath);
// MME が開けない場所の画像（中国語の字など）を、.fx の隣へ、開ける名前で写す。1 枚でも開けないと、.fx ごと読めなくなるため。
class ReadableImages {
public:
    // modelPath: 画像の場所の元（モデル）。folder: .fx を置くフォルダ（終わりは /）。
    ReadableImages(const std::string& modelPath, const std::string& folder) : modelPath_(modelPath), folder_(folder) {}
    // .fx に書く場所。写せないときは空（Note に出る）。
    std::string Use(const std::string& image);
    std::string Note() const; // 書き出しの結果に足す知らせ（無ければ空）
private:
    std::string modelPath_, folder_, failed_, missing_;
    std::map<std::string, std::string> names_; // 元の場所 → 写した名前
    std::set<std::string> taken_;
};
// Shift_JIS（MME の .fx）の文字を UTF-8 に直す。
std::string FromMmeText(const std::string& bytes);
// .fx の文字列の中に書く、ファイルの場所（円記号を / に、" を除き、2 バイト目が円記号の字を守る）。
std::string FxResource(const std::string& path);
// グループの名前から .fx のファイル名（拡張子なし）を作る（MME が読めない字を避ける）。taken に入れた名前とは重ならない。
std::string FxFileStem(const std::string& name, int index, std::set<std::string>& taken);

struct FxWriteResult {
    bool ok = false;
    std::string message; // 画面に出す文（成功でも失敗でも）
};
// modelPath（.pmx でも .emd でもよい）の隣へ書き出す。前からある .emd と、このソフトが作ったのではない
// .fx は、最初の 1 回だけ <名前>.bak に控える。
FxWriteResult WriteFxFiles(const Look& look, const std::string& modelPath);

} // namespace mdsviewer
