// ===========================================================================
// FileWatch: ファイルが書き換わったことを、書き込みが終わってから 1 回だけ知らせる
// ===========================================================================
// Blender のアドオンが PMX を書き出し直したら、ビューアがモデルを読み直す。そのための見張り。
// 決まりは Win32 版（src/app/live_reload.cpp、viewer_main.cpp の ReloadWatch）と同じ:
//   - 決まった間隔（既定 200ms、50〜10000ms）でファイルの更新時刻と大きさを見る。
//   - 読めない・大きさ 0 のときは、書き込みの途中とみなして待つ。
//   - いま読み込んでいるものと違っていて、かつ 2 回続けて同じ値だったら「変わった」と知らせる
//     （書き込みの途中のファイルを読まないため）。
//   - 知らせた版は、読み込みに失敗しても二度は知らせない（壊れたファイルを毎回読み直さない）。
//   - 落ち着いて見えても、ほかのプログラムがまだ書き込み用に開いている間は知らせない
//     （Windows。Blender は PMX を書き終えたあとも、写しを作るなどで触っている）。閉じたら知らせる。
// ===========================================================================
#pragma once
#include <cstdint>
#include <functional>
#include <string>

namespace mdsviewer {

struct FileStamp {
    std::int64_t modified = 0; // 更新時刻
    std::uint64_t size = 0;
    bool operator==(const FileStamp& other) const {
        return modified == other.modified && size == other.size;
    }
};

class FileWatch {
public:
    // ファイルの時刻と大きさを調べる関数。読めなければ false。
    using Stat = std::function<bool(const std::string& path, FileStamp& stamp)>;
    // ほかのプログラムが、まだ書き込み用に開いているか。
    using Busy = std::function<bool(const std::string& path)>;

    static constexpr int kDefaultIntervalMs = 200;

    // stat・busy を省くと実際のファイルを見る（busy は Windows だけ。ほかの OS では見ない）。
    // intervalMs が範囲外なら既定の間隔にする。
    explicit FileWatch(std::string path, int intervalMs = kDefaultIntervalMs, Stat stat = {},
                       Busy busy = {});

    // いまのファイルを「読み込み済み」として覚える。モデルを読む直前に呼ぶ。
    void Acknowledge();

    // nowMs は単調に増える時刻（ミリ秒）。読み直すべきときに 1 回だけ true。
    bool Poll(std::uint64_t nowMs);

    const std::string& Path() const { return path_; }
    int IntervalMs() const { return intervalMs_; }

private:
    std::string path_;
    int intervalMs_;
    Stat stat_;
    Busy busy_;
    std::uint64_t nextPoll_ = 0;
    FileStamp loaded_{};  // 読み込み済みの版（全部 0 なら、まだ何も読んでいない）
    FileStamp pending_{}; // 前の回に見えた版
    bool havePending_ = false;
};

} // namespace mdsviewer
