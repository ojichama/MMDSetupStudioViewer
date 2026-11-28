// ===========================================================================
// Windows.h の差し替え（mds_sim_compat 用）
// ===========================================================================
// 物理・ボーンのコア（mds_sim）が使う Win32 の型・定数・関数だけを持つ。
// - 型の大きさは Windows（x64）と同じにする。コアの構造体はメモリ配置を
//   static_assert で固定していて（本家 MMD と同じ並び）、生のオフセットで読む
//   箇所もあるので、Mac で long が 8 バイトになっても DWORD/LONG は 4 バイトのまま。
// - MMD 本家の画面部品を触る関数（GetDlgItem・SendMessage …）は何もしない。
//   ビューアはそれらの部品を作らないので、Windows 版でも NULL 相手に空振りしている。
// - 実体が要る関数（環境変数・時計・ファイル・文字コード変換）は mdscompat::
//   （sim/compat_impl.cpp）に回す。そちらは Windows では本物の API、Mac では
//   POSIX で実装する。
// ===========================================================================
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cwchar>

// ---- 呼び出し規約・修飾（x64 / arm64 では意味を持たない）----------------
#define WINAPI
#define CALLBACK
#define APIENTRY
#define STDMETHODCALLTYPE
#define STDMETHODVCALLTYPE
#define WINAPIV
#define __stdcall
#define __cdecl
#ifndef _MSC_VER
#define __forceinline inline __attribute__((always_inline))
#endif

// ---- 基本の型（Windows x64 と同じ大きさ）-------------------------------
using BYTE = std::uint8_t;
using WORD = std::uint16_t;
using DWORD = std::uint32_t;
using LONG = std::int32_t;
using ULONG = std::uint32_t;
using BOOL = int;
using BOOLEAN = std::uint8_t;
using INT = int;
using UINT = unsigned int;
using SHORT = std::int16_t;
using USHORT = std::uint16_t;
using CHAR = char;
using UCHAR = unsigned char;
using WCHAR = wchar_t;
using FLOAT = float;
using LONGLONG = std::int64_t;
using ULONGLONG = std::uint64_t;
using LONG_PTR = std::intptr_t;
using ULONG_PTR = std::uintptr_t;
using INT_PTR = std::intptr_t;
using UINT_PTR = std::uintptr_t;
using DWORD_PTR = std::uintptr_t;
using SIZE_T = std::size_t;
using HRESULT = std::int32_t;
using LPARAM = std::intptr_t;
using WPARAM = std::uintptr_t;
using LRESULT = std::intptr_t;
using ATOM = WORD;
using COLORREF = DWORD;
using LPVOID = void*;
using LPCVOID = const void*;
using PVOID = void*;
using LPSTR = char*;
using LPCSTR = const char*;
using LPWSTR = wchar_t*;
using LPCWSTR = const wchar_t*;
using LPDWORD = DWORD*;
using LPBYTE = BYTE*;
using PBYTE = BYTE*;
using LPLONG = LONG*;
using PLONG = LONG*;
using LPBOOL = BOOL*;
using HANDLE = void*;

#define DECLARE_HANDLE(name)                                                                   \
    struct name##__ {                                                                          \
        int unused;                                                                            \
    };                                                                                         \
    typedef struct name##__* name
DECLARE_HANDLE(HWND);
DECLARE_HANDLE(HINSTANCE);
DECLARE_HANDLE(HDC);
DECLARE_HANDLE(HMENU);
DECLARE_HANDLE(HFONT);
DECLARE_HANDLE(HBRUSH);
DECLARE_HANDLE(HBITMAP);
DECLARE_HANDLE(HPEN);
DECLARE_HANDLE(HICON);
DECLARE_HANDLE(HDROP);
DECLARE_HANDLE(HGDIOBJ_);
DECLARE_HANDLE(HKEY);
DECLARE_HANDLE(HRGN);
DECLARE_HANDLE(HPALETTE);
using HMODULE = HINSTANCE;
using HCURSOR = HICON;
using HGDIOBJ = void*;
using HGLOBAL = HANDLE;

using WNDPROC = LRESULT (*)(HWND, UINT, WPARAM, LPARAM);
using DLGPROC = INT_PTR (*)(HWND, UINT, WPARAM, LPARAM);
using TIMERPROC = void (*)(HWND, UINT, UINT_PTR, DWORD);
using FARPROC = INT_PTR (*)();

#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
#ifndef MAX_PATH
#define MAX_PATH 260
#endif
#define CONST const
#define VOID void

// ---- HRESULT ------------------------------------------------------------
#define S_OK ((HRESULT)0)
#define S_FALSE ((HRESULT)1)
#define E_FAIL ((HRESULT)0x80004005L)
#define E_NOTIMPL ((HRESULT)0x80004001L)
#define E_NOINTERFACE ((HRESULT)0x80004002L)
#define E_OUTOFMEMORY ((HRESULT)0x8007000EL)
#define E_INVALIDARG ((HRESULT)0x80070057L)
#define SUCCEEDED(hr) (((HRESULT)(hr)) >= 0)
#define FAILED(hr) (((HRESULT)(hr)) < 0)
#define MAKE_HRESULT(sev, fac, code)                                                           \
    ((HRESULT)(((unsigned long)(sev) << 31) | ((unsigned long)(fac) << 16) | ((unsigned long)(code))))

// ---- 小さなマクロ -------------------------------------------------------
#define LOWORD(l) ((WORD)(((DWORD_PTR)(l)) & 0xffff))
#define HIWORD(l) ((WORD)((((DWORD_PTR)(l)) >> 16) & 0xffff))
#define LOBYTE(w) ((BYTE)(((DWORD_PTR)(w)) & 0xff))
#define HIBYTE(w) ((BYTE)((((DWORD_PTR)(w)) >> 8) & 0xff))
#define MAKELONG(a, b) ((LONG)(((WORD)(((DWORD_PTR)(a)) & 0xffff)) | ((DWORD)((WORD)(((DWORD_PTR)(b)) & 0xffff))) << 16))
#define MAKEWPARAM(l, h) ((WPARAM)(DWORD)MAKELONG(l, h))
#define MAKELPARAM(l, h) ((LPARAM)(DWORD)MAKELONG(l, h))
#define RGB(r, g, b) ((COLORREF)(((BYTE)(r) | ((WORD)((BYTE)(g)) << 8)) | (((DWORD)(BYTE)(b)) << 16)))
#define GetRValue(rgb) (LOBYTE(rgb))
#define GetGValue(rgb) (LOBYTE(((WORD)(rgb)) >> 8))
#define GetBValue(rgb) (LOBYTE((rgb) >> 16))
#define MAKEINTRESOURCEA(i) ((LPSTR)((ULONG_PTR)((WORD)(i))))
#define MAKEINTRESOURCEW(i) ((LPWSTR)((ULONG_PTR)((WORD)(i))))
#define UNREFERENCED_PARAMETER(P) (void)(P)

// ---- 構造体（大きさは Windows x64 で実測した値）-------------------------
struct RECT {
    LONG left, top, right, bottom;
};
using LPRECT = RECT*;
using LPCRECT = const RECT*;
struct POINT {
    LONG x, y;
};
using LPPOINT = POINT*;
struct SIZE {
    LONG cx, cy;
};
struct MSG {
    HWND hwnd;
    UINT message;
    WPARAM wParam;
    LPARAM lParam;
    DWORD time;
    POINT pt;
    DWORD lPrivate;
};
using LPMSG = MSG*;
struct WINDOWPLACEMENT {
    UINT length;
    UINT flags;
    UINT showCmd;
    POINT ptMinPosition;
    POINT ptMaxPosition;
    RECT rcNormalPosition;
};
struct FILETIME {
    DWORD dwLowDateTime;
    DWORD dwHighDateTime;
};
union LARGE_INTEGER {
    struct {
        DWORD LowPart;
        LONG HighPart;
    } u;
    LONGLONG QuadPart;
};
struct PALETTEENTRY {
    BYTE peRed, peGreen, peBlue, peFlags;
};
struct RGNDATAHEADER {
    DWORD dwSize, iType, nCount, nRgnSize;
    RECT rcBound;
};
struct RGNDATA {
    RGNDATAHEADER rdh;
    char Buffer[1];
};
struct MENUITEMINFOA {
    UINT cbSize;
    UINT fMask;
    UINT fType;
    UINT fState;
    UINT wID;
    HMENU hSubMenu;
    HBITMAP hbmpChecked;
    HBITMAP hbmpUnchecked;
    ULONG_PTR dwItemData;
    LPSTR dwTypeData;
    UINT cch;
    HBITMAP hbmpItem;
};
struct CRITICAL_SECTION {
    void* opaque[5];
};
static_assert(sizeof(RECT) == 16 && sizeof(POINT) == 8 && sizeof(WINDOWPLACEMENT) == 44 &&
                  sizeof(FILETIME) == 8 && sizeof(LARGE_INTEGER) == 8 &&
                  sizeof(PALETTEENTRY) == 4 && sizeof(RGNDATA) == 36,
              "compat struct sizes must match Windows");
static_assert(sizeof(void*) != 8 || (sizeof(MSG) == 48 && sizeof(MENUITEMINFOA) == 80),
              "compat struct sizes must match Windows x64");
static_assert(sizeof(DWORD) == 4 && sizeof(LONG) == 4 && sizeof(BOOL) == 4,
              "Win32 integer widths");

// ---- 定数（値は SDK と同じ）---------------------------------------------
// ウィンドウメッセージとコントロール
#define WM_NULL 0x0000
#define WM_SETREDRAW 0x000B
#define WM_SETTEXT 0x000C
#define WM_PAINT 0x000F
#define WM_CLOSE 0x0010
#define WM_QUIT 0x0012
#define WM_SETFONT 0x0030
#define WM_COMMAND 0x0111
#define WM_TIMER 0x0113
#define WM_HSCROLL 0x0114
#define WM_VSCROLL 0x0115
#define WM_USER 0x0400
#define SB_LINEUP 0
#define SB_LINEDOWN 1
#define BM_GETCHECK 0x00F0
#define BM_SETCHECK 0x00F1
#define BST_UNCHECKED 0x0000
#define BST_CHECKED 0x0001
#define EM_SETSEL 0x00B1
#define EM_REPLACESEL 0x00C2
#define EM_SETREADONLY 0x00CF
#define CB_ADDSTRING 0x0143
#define CB_DELETESTRING 0x0144
#define CB_GETCOUNT 0x0146
#define CB_GETCURSEL 0x0147
#define CB_GETLBTEXT 0x0148
#define CB_RESETCONTENT 0x014B
#define CB_SETCURSEL 0x014E
#define CB_ERR (-1)
#define LB_ADDSTRING 0x0180
#define LB_RESETCONTENT 0x0184
#define LB_SETCURSEL 0x0186
#define LB_GETCURSEL 0x0188
#define LB_GETCOUNT 0x018B
#define LB_ERR (-1)
#define PM_NOREMOVE 0x0000
#define PM_REMOVE 0x0001
#define MB_OK 0x00000000L
#define MB_OKCANCEL 0x00000001L
#define MB_YESNO 0x00000004L
#define MB_ICONERROR 0x00000010L
#define MB_ICONWARNING 0x00000030L
#define MB_ICONINFORMATION 0x00000040L
#define IDOK 1
#define IDCANCEL 2
#define IDYES 6
#define IDNO 7
#define MF_ENABLED 0x00000000L
#define MF_GRAYED 0x00000001L
#define MF_DISABLED 0x00000002L
#define MF_BYCOMMAND 0x00000000L
#define MF_BYPOSITION 0x00000400L
#define MF_CHECKED 0x00000008L
#define MF_UNCHECKED 0x00000000L
#define MFS_ENABLED MF_ENABLED
#define MFS_GRAYED 0x00000003L
#define MFS_DISABLED MFS_GRAYED
#define MFS_CHECKED MF_CHECKED
#define MIIM_STATE 0x00000001
#define SW_HIDE 0
#define SW_SHOW 5
#define SW_SHOWNORMAL 1

// 仮想キー
#define VK_LBUTTON 0x01
#define VK_RBUTTON 0x02
#define VK_MBUTTON 0x04
#define VK_BACK 0x08
#define VK_TAB 0x09
#define VK_RETURN 0x0D
#define VK_SHIFT 0x10
#define VK_CONTROL 0x11
#define VK_MENU 0x12
#define VK_ESCAPE 0x1B
#define VK_SPACE 0x20
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#define VK_END 0x23
#define VK_HOME 0x24
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_DELETE 0x2E
#define VK_NUMPAD0 0x60

// コードページ
#define CP_ACP 0
#define CP_UTF8 65001

// ファイル
#define GENERIC_READ 0x80000000u
#define GENERIC_WRITE 0x40000000u
#define FILE_SHARE_READ 0x00000001
#define FILE_SHARE_WRITE 0x00000002
#define CREATE_NEW 1
#define CREATE_ALWAYS 2
#define OPEN_EXISTING 3
#define OPEN_ALWAYS 4
#define FILE_ATTRIBUTE_DIRECTORY 0x00000010
#define FILE_ATTRIBUTE_NORMAL 0x00000080
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
#define INVALID_HANDLE_VALUE ((HANDLE)(LONG_PTR)-1)
#define FILE_BEGIN 0
#define FILE_CURRENT 1
#define FILE_END 2
#define INVALID_SET_FILE_POINTER ((DWORD)-1)

// ---- 実体のある関数（sim/compat_impl.cpp）--------------------------------
namespace mdscompat {
DWORD GetEnvironmentVariableA(const char* name, char* buffer, DWORD size);
DWORD GetEnvironmentVariableW(const wchar_t* name, wchar_t* buffer, DWORD size);
int MultiByteToWideChar(UINT codePage, DWORD flags, const char* src, int srcLen, wchar_t* dst,
                        int dstLen);
int WideCharToMultiByte(UINT codePage, DWORD flags, const wchar_t* src, int srcLen, char* dst,
                        int dstLen, const char* defaultChar, BOOL* usedDefault);
DWORD TickMilliseconds();
LONGLONG PerformanceCounter();
LONGLONG PerformanceFrequency();
void SleepMilliseconds(DWORD ms);
HANDLE CreateFileA(const char* path, DWORD access, DWORD share, DWORD creation);
BOOL WriteFile(HANDLE file, const void* data, DWORD size, DWORD* written);
BOOL ReadFile(HANDLE file, void* data, DWORD size, DWORD* read);
DWORD SetFilePointer(HANDLE file, LONG distance, LONG* high, DWORD method);
BOOL CloseHandle(HANDLE handle);
BOOL DeleteFileA(const char* path);
DWORD GetFileAttributesA(const char* path);
BOOL CreateDirectoryA(const char* path);
BOOL SetCurrentDirectoryW(const wchar_t* path);
DWORD GetModuleFileNameW(wchar_t* buffer, DWORD size);
int MessageBoxW(const wchar_t* text, const wchar_t* caption, UINT type);
int MessageBoxA(const char* text, const char* caption, UINT type);
LONG InterlockedCompareExchange(volatile LONG* target, LONG exchange, LONG comparand);
LONG InterlockedExchange(volatile LONG* target, LONG value);
LONG InterlockedIncrement(volatile LONG* target);
LONG InterlockedDecrement(volatile LONG* target);
} // namespace mdscompat

inline DWORD GetEnvironmentVariableA(LPCSTR name, LPSTR buffer, DWORD size) {
    return mdscompat::GetEnvironmentVariableA(name, buffer, size);
}
inline DWORD GetEnvironmentVariableW(LPCWSTR name, LPWSTR buffer, DWORD size) {
    return mdscompat::GetEnvironmentVariableW(name, buffer, size);
}
inline int MultiByteToWideChar(UINT cp, DWORD flags, LPCSTR src, int srcLen, LPWSTR dst,
                               int dstLen) {
    return mdscompat::MultiByteToWideChar(cp, flags, src, srcLen, dst, dstLen);
}
inline int WideCharToMultiByte(UINT cp, DWORD flags, LPCWSTR src, int srcLen, LPSTR dst,
                               int dstLen, LPCSTR defaultChar, LPBOOL usedDefault) {
    return mdscompat::WideCharToMultiByte(cp, flags, src, srcLen, dst, dstLen, defaultChar,
                                          usedDefault);
}
inline DWORD GetTickCount() { return mdscompat::TickMilliseconds(); }
inline ULONGLONG GetTickCount64() { return mdscompat::TickMilliseconds(); }
inline BOOL QueryPerformanceCounter(LARGE_INTEGER* v) {
    v->QuadPart = mdscompat::PerformanceCounter();
    return TRUE;
}
inline BOOL QueryPerformanceFrequency(LARGE_INTEGER* v) {
    v->QuadPart = mdscompat::PerformanceFrequency();
    return TRUE;
}
inline void Sleep(DWORD ms) { mdscompat::SleepMilliseconds(ms); }
inline HANDLE CreateFileA(LPCSTR path, DWORD access, DWORD share, void* /*security*/,
                          DWORD creation, DWORD /*flags*/, HANDLE /*templateFile*/) {
    return mdscompat::CreateFileA(path, access, share, creation);
}
inline BOOL WriteFile(HANDLE f, LPCVOID data, DWORD size, LPDWORD written, void* /*overlapped*/) {
    return mdscompat::WriteFile(f, data, size, written);
}
inline BOOL ReadFile(HANDLE f, LPVOID data, DWORD size, LPDWORD read, void* /*overlapped*/) {
    return mdscompat::ReadFile(f, data, size, read);
}
inline DWORD SetFilePointer(HANDLE f, LONG distance, PLONG high, DWORD method) {
    return mdscompat::SetFilePointer(f, distance, high, method);
}
inline BOOL CloseHandle(HANDLE h) { return mdscompat::CloseHandle(h); }
inline BOOL DeleteFileA(LPCSTR path) { return mdscompat::DeleteFileA(path); }
inline DWORD GetFileAttributesA(LPCSTR path) { return mdscompat::GetFileAttributesA(path); }
inline BOOL CreateDirectoryA(LPCSTR path, void* /*security*/) {
    return mdscompat::CreateDirectoryA(path);
}
inline BOOL SetCurrentDirectoryW(LPCWSTR path) { return mdscompat::SetCurrentDirectoryW(path); }
inline DWORD GetModuleFileNameW(HMODULE, LPWSTR buffer, DWORD size) {
    return mdscompat::GetModuleFileNameW(buffer, size);
}
inline int MessageBoxW(HWND, LPCWSTR text, LPCWSTR caption, UINT type) {
    return mdscompat::MessageBoxW(text, caption, type);
}
inline int MessageBoxA(HWND, LPCSTR text, LPCSTR caption, UINT type) {
    return mdscompat::MessageBoxA(text, caption, type);
}
inline LONG InterlockedCompareExchange(volatile LONG* t, LONG x, LONG c) {
    return mdscompat::InterlockedCompareExchange(t, x, c);
}
inline LONG InterlockedExchange(volatile LONG* t, LONG v) {
    return mdscompat::InterlockedExchange(t, v);
}
inline LONG InterlockedIncrement(volatile LONG* t) { return mdscompat::InterlockedIncrement(t); }
inline LONG InterlockedDecrement(volatile LONG* t) { return mdscompat::InterlockedDecrement(t); }

// ---- 画面部品（何もしない）----------------------------------------------
// ビューアは MMD 本家のコントロールを作らないので、相手はいつも NULL。
inline HWND GetDlgItem(HWND, int) { return nullptr; }
inline LRESULT SendMessageA(HWND, UINT, WPARAM, LPARAM) { return 0; }
inline LRESULT SendMessageW(HWND, UINT, WPARAM, LPARAM) { return 0; }
inline LRESULT SendMessage(HWND, UINT, WPARAM, LPARAM) { return 0; }
inline LRESULT SendDlgItemMessageA(HWND, int, UINT, WPARAM, LPARAM) { return 0; }
inline LRESULT SendDlgItemMessageW(HWND, int, UINT, WPARAM, LPARAM) { return 0; }
inline BOOL PostMessageA(HWND, UINT, WPARAM, LPARAM) { return TRUE; }
inline BOOL PostMessageW(HWND, UINT, WPARAM, LPARAM) { return TRUE; }
inline BOOL SetWindowTextA(HWND, LPCSTR) { return TRUE; }
inline BOOL SetWindowTextW(HWND, LPCWSTR) { return TRUE; }
inline int GetWindowTextA(HWND, LPSTR buffer, int size) {
    if (buffer && size > 0)
        buffer[0] = '\0';
    return 0;
}
inline int GetWindowTextW(HWND, LPWSTR buffer, int size) {
    if (buffer && size > 0)
        buffer[0] = L'\0';
    return 0;
}
inline int GetWindowTextLengthA(HWND) { return 0; }
inline int GetWindowTextLengthW(HWND) { return 0; }
inline BOOL SetDlgItemTextA(HWND, int, LPCSTR) { return TRUE; }
inline BOOL SetDlgItemTextW(HWND, int, LPCWSTR) { return TRUE; }
inline BOOL EnableWindow(HWND, BOOL) { return FALSE; }
inline BOOL ShowWindow(HWND, int) { return FALSE; }
inline BOOL IsWindowVisible(HWND) { return FALSE; }
inline BOOL InvalidateRect(HWND, const RECT*, BOOL) { return TRUE; }
inline BOOL UpdateWindow(HWND) { return TRUE; }
inline BOOL DestroyWindow(HWND) { return TRUE; }
inline BOOL GetClientRect(HWND, LPRECT r) {
    if (r)
        *r = RECT{};
    return FALSE;
}
inline BOOL GetWindowRect(HWND, LPRECT r) {
    if (r)
        *r = RECT{};
    return FALSE;
}
inline BOOL MoveWindow(HWND, int, int, int, int, BOOL) { return TRUE; }
inline BOOL CheckRadioButton(HWND, int, int, int) { return TRUE; }
inline UINT IsDlgButtonChecked(HWND, int) { return 0; }
inline BOOL CheckDlgButton(HWND, int, UINT) { return TRUE; }
inline HMENU GetMenu(HWND) { return nullptr; }
inline HMENU GetSubMenu(HMENU, int) { return nullptr; }
inline BOOL EnableMenuItem(HMENU, UINT, UINT) { return 0; }
inline DWORD CheckMenuItem(HMENU, UINT, UINT) { return 0; }
inline BOOL DrawMenuBar(HWND) { return TRUE; }
inline BOOL SetMenuItemInfoA(HMENU, UINT, BOOL, const MENUITEMINFOA*) { return TRUE; }
inline UINT_PTR SetTimer(HWND, UINT_PTR id, UINT, TIMERPROC) { return id; }
inline BOOL KillTimer(HWND, UINT_PTR) { return TRUE; }
inline SHORT GetKeyState(int) { return 0; }
inline SHORT GetAsyncKeyState(int) { return 0; }
inline BOOL PeekMessageA(LPMSG, HWND, UINT, UINT, UINT) { return FALSE; }
inline BOOL PeekMessageW(LPMSG, HWND, UINT, UINT, UINT) { return FALSE; }
inline BOOL TranslateMessage(const MSG*) { return FALSE; }
inline LRESULT DispatchMessageA(const MSG*) { return 0; }
inline LRESULT DispatchMessageW(const MSG*) { return 0; }
inline HWND SetFocus(HWND) { return nullptr; }
inline HWND GetFocus() { return nullptr; }
inline int ReleaseDC(HWND, HDC) { return 1; }
inline HDC GetDC(HWND) { return nullptr; }
