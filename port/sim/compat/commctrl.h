// commctrl.h の差し替え（mds_sim_compat 用）: コアが送るメッセージの定数だけ。
// 送り先の部品は無いので、値は SDK と同じにしておくだけで意味は持たない。
// （ソースには CommCtrl.h という綴りもある。大文字小文字を区別するファイル
//   システムでは CMake が同じ中身の別名を作る。）
#pragma once
#include "windows.h"

#define TBM_GETPOS (WM_USER)
#define TBM_SETPOS (WM_USER + 5)
#define TBM_SETRANGE (WM_USER + 6)
#define TBM_SETRANGEMIN (WM_USER + 7)
#define TBM_SETRANGEMAX (WM_USER + 8)
#define UDM_SETRANGE (WM_USER + 101)
#define UDM_SETPOS (WM_USER + 103)
#define UDM_GETPOS (WM_USER + 104)
#define LVM_FIRST 0x1000
#define TVM_FIRST 0x1100
#define TCM_FIRST 0x1300
#define TCM_GETCURSEL (TCM_FIRST + 11)
#define TCM_SETCURSEL (TCM_FIRST + 12)

inline void InitCommonControls() {}
