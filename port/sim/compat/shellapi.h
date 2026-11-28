// shellapi.h の差し替え（mds_sim_compat 用）: ドラッグ＆ドロップの型だけ。
// 落とされたファイルの受け取りは新しい窓（SDL3）が自分でやる。
#pragma once
#include "windows.h"

inline UINT DragQueryFileW(HDROP, UINT, LPWSTR, UINT) { return 0; }
inline UINT DragQueryFileA(HDROP, UINT, LPSTR, UINT) { return 0; }
inline void DragFinish(HDROP) {}
inline void DragAcceptFiles(HWND, BOOL) {}
