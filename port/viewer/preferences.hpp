// ===========================================================================
// PreferencesWindow: プリファレンスの窓（配色を 1 色ずつ・大きさと文字）
// ===========================================================================
// Blender の「プリファレンス」のように、左に項目、右に中身を並べた窓を、アプリの窓の中に浮かべる
// （動かせて、閉じられる）。変えるとその場で全体に反映する（mdsui::UseColors / ApplySettings を
// ここで呼ぶ）。ファイルへの保存は呼ぶ側の仕事で、Draw が返す印を見て書く。
//
// 組み込みの配色の色を変えようとすると、先にコピーを作ってそちらを変える（組み込みは元のまま）。
// ===========================================================================
#pragma once

#include "effect_paths.hpp"
#include "theme_store.hpp"
#include "ui_settings.hpp"

#include <mutex>
#include <string>

struct SDL_Window;

namespace mdsviewer {

struct PreferencesChange {
    bool themes = false;   // ユーザーの配色の一覧が変わった（themes_sdl.txt を書く）
    bool current = false;  // 選んでいる配色が変わった（palette.txt を書く）
    bool settings = false; // 大きさ・文字などが変わった（ui_settings.txt を書く）
    bool effects = false;  // エフェクトの場所が変わった（effect_paths_sdl.txt を書き、いまのモデルへ反映する）
};

class PreferencesWindow {
public:
    void Open(int page = -1); // page: 0 = テーマ、1 = 大きさ・文字、2 = エフェクトの場所（-1 は前のまま）
    void Close() { open_ = false; }
    bool IsOpen() const { return open_; }

    // 1 フレームぶん描く（開いていなければ何もしない）。current は選んでいる配色の番号。
    // effects はビューアで決めるエフェクトの場所、launch は Blender から渡された場所（そちらが先に使われる）。
    // window はフォルダを選ぶ窓の親。
    PreferencesChange Draw(ThemeStore& themes, int& current, UiSettings& settings, EffectPaths& effects,
                           const EffectPaths& launch, SDL_Window* window);

private:
    void DrawThemePage(ThemeStore& themes, int& current, PreferencesChange& change);
    void DrawSizePage(ThemeStore& themes, int& current, UiSettings& settings, PreferencesChange& change);
    void DrawEffectPage(EffectPaths& effects, const EffectPaths& launch, SDL_Window* window, PreferencesChange& change);
    static void OnFolderPicked(void* self, const char* const* files, int filter);

    // フォルダを選ぶ窓の結果（別のスレッドから届く）。0 = ray-mmd、1 = AlternativeFull。
    std::mutex pickLock_;
    int picking_ = -1;
    std::string picked_;
    bool pickedReady_ = false;
    char editing_[2][520] = {}; // 場所の入力欄
    bool editingActive_[2] = {};

    bool open_ = false;
    bool justOpened_ = false;
    int page_ = 0;
    int renaming_ = -1;      // 名前を変えている配色の番号
    char name_[128] = {};    // 名前の入力欄
    std::string notice_;     // 窓の下に出す一言（コピーを作ったときなど）
};

} // namespace mdsviewer
