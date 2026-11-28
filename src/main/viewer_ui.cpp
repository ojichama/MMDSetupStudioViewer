// ===========================================================================
// MikuDanceViewer - PMXE トランスフォームビュー風のパネル群
// ===========================================================================
// 契約は viewer_ui.hpp を参照。ここは純粋な Win32 のガワで、モデルの状態は
// ModelRecord を直接読み書きする（移植コードの経路は触らない）。
// ===========================================================================
#include "viewer_ui.hpp"

#include <commctrl.h>
#include <commdlg.h>
#include <dwmapi.h>
#include <timeapi.h>

#include <algorithm>
// WIN32_LEAN_AND_MEAN だと windows.h が objidl.h を外すので、GDI+ が使う
// IStream や PROPID が無くなる。gdiplus.h より先に入れておく。
#include <objidl.h>
// gdiplus.h は min/max を使うが、こちらは NOMINMAX なので標準のものを渡す。
namespace Gdiplus {
using std::max;
using std::min;
} // namespace Gdiplus
#include <gdiplus.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <string>
#include <vector>

#include "mikudancestudio/d3dx_dyn.hpp"
#include "mikudancestudio/mmd_app.hpp"
#include "mikudancestudio/model.hpp"
#include "mikudancestudio/ported_funcs.hpp"

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "dwmapi.lib")
namespace viewerui {
namespace {

using mikudancestudio::MMDApp;
namespace mdl = mikudancestudio::mdl;

enum : int {
    kIdBoneList = 2001,
    kIdIkList = 2002,
    kIdMorphList = 2003,
    kIdMorphSlider = 2004,
    kIdPlayButton = 2010,
    kIdResetCameraButton = 2011,
    kIdFollowCheck = 2015,
    kIdMorph0 = 2012,
    kIdMorphHalf = 2013,
    kIdMorph1 = 2014,
    kIdBoneReadout = 2020,
    kIdGroupBone = 2030,
    kIdGroupControl = 2031,
    kIdGroupIk = 2032,
    kIdGroupMorph = 2033,
    kIdPosX = 2040,
    kIdPosY = 2041,
    kIdPosZ = 2042,
    kIdRotX = 2043,
    kIdRotY = 2044,
    kIdRotZ = 2045,
    kIdBoneResetButton = 2046,
    kIdLabelMove = 2047,
    kIdLabelRot = 2048,
    kIdFrameEdit = 2049,
    kIdLabelFrame = 2050,
    kIdRewindButton = 2051,
    kIdSendSelection = 2058,
    kIdClearSelection = 2059,
    kIdPmxeBoneCheck = 2060,
    // 上部ツールバー
    kIdShapeSingle = 2070,
    kIdShapeBox = 2071,
    kIdShapeCircle = 2072,
    kIdTargetVertex = 2073,
    kIdTargetFace = 2074,
    kIdTargetBone = 2075,
    kIdTargetRigid = 2076,
    kIdTargetJoint = 2077,
    kIdFocusSelection = 2080,
    kIdPhysicsToggle = 2081,
    kIdPlayToggle = 2082,
    kIdResetPose = 2083,
    kIdMotionList = 2084,
    kIdMotionSave = 2085,
    kIdThemeToggle = 2086,

    // 下部バー。対象の切り替えは上部バーと同じ状態を共有する。
    kIdBottomVertex = 2090,
    kIdBottomFace = 2091,
    kIdBottomBone = 2092,
    kIdBottomRigid = 2093,
    kIdBottomJoint = 2094,
    kIdProjToggle = 2095,
    kIdBackgroundToggle = 2096,
    kIdQuadToggle = 2097,
    kIdFaceFollow = 2098,
    kIdMeshClash = 2099,
    kIdRigidContact = 2104,

    // モーフの順次再生
    kIdMorphPlay = 2100,
    kIdMorphInterval = 2101,
    kIdLabelInterval = 2102,
    kIdLabelSeconds = 2103,

    // 剛体グループの表示（kIdRigidGroup0 + 0..15）
    kIdRigidGroupAll = 2105,
    kIdRigidGroupInvert = 2106,
    kIdRigidGroup0 = 2110,
};

constexpr int kRigidGroupCount = 16;

bool IsRigidGroupId(int id) {
    return (id >= kIdRigidGroup0 && id < kIdRigidGroup0 + kRigidGroupCount) ||
           id == kIdRigidGroupAll || id == kIdRigidGroupInvert;
}

HWND g_panel = nullptr; // 右パネル（コントロールの親）
HWND g_boneList = nullptr;
HWND g_ikList = nullptr;
HWND g_morphList = nullptr;
HWND g_morphSlider = nullptr;
HWND g_morphPlay = nullptr;
HWND g_morphInterval = nullptr;
HWND g_labelInterval = nullptr;
HWND g_labelSeconds = nullptr;
HWND g_rigidGroupButtons[kRigidGroupCount]{};
HWND g_rigidGroupAll = nullptr;
HWND g_rigidGroupInvert = nullptr;
HWND g_followCheck = nullptr;
HWND g_frameEdit = nullptr;
HWND g_labelFrame = nullptr;
HWND g_rewindButton = nullptr;
HWND g_sendSelButton = nullptr;
HWND g_clearSelButton = nullptr;
HWND g_pmxeBoneCheck = nullptr;
HWND g_boneReadout = nullptr;
HWND g_labelMove = nullptr;
HWND g_labelRot = nullptr;
HWND g_posEdit[3]{};
HWND g_rotEdit[3]{};
HWND g_groupBone = nullptr;
HWND g_groupControl = nullptr;
HWND g_groupIk = nullptr;
HWND g_groupMorph = nullptr;
HFONT g_font = nullptr;
HFONT g_smallFont = nullptr;

mdl::ModelRecord* g_model = nullptr;
std::vector<int> g_ikBoneOfRow;  // IK一覧の行 -> ikChains の添字
std::vector<int> g_morphOfRow;   // モーフ一覧の行 -> morphs の添字
std::vector<int> g_boneOfRow;      // 一覧の行 -> ボーン番号
std::vector<int> g_rowOfBone;      // ボーン番号 -> 一覧の行
bool g_suppressBoneNotify = false; // 自分で選び直すときの再入防止
viewerapp::SelectShape g_shape = viewerapp::SelectShape::Single;
// 選択対象は複数同時に有効にできる。既定はボーンだけ。
unsigned g_targetMask = 1u << static_cast<unsigned>(viewerapp::SelectTarget::Bone);
bool g_suppressIkNotify = false; // 一覧構築中の LVN_ITEMCHANGED を無視する

// モデル内の名前は SJIS。表示用にワイドへ。
void SjisToWide(const char* src, wchar_t* dst, int cap) {
    if (src == nullptr || *src == '\0') {
        dst[0] = L'\0';
        return;
    }
    const int n = MultiByteToWideChar(932, 0, src, -1, dst, cap);
    if (n <= 0)
        dst[0] = L'\0';
}

HWND MakeChild(const wchar_t* cls, const wchar_t* text, DWORD style, int id, HWND parent,
               DWORD exStyle = 0) {
    HWND h = CreateWindowExW(exStyle, cls, text, WS_CHILD | WS_VISIBLE | style, 0, 0, 10, 10,
                             parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                             reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(parent, GWLP_HINSTANCE)),
                             nullptr);
    if (h != nullptr && g_font != nullptr)
        SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(g_font), TRUE);
    return h;
}

void Place(HWND h, int x, int y, int w, int cy) {
    if (h != nullptr)
        SetWindowPos(h, nullptr, x, y, w, cy, SWP_NOZORDER | SWP_NOACTIVATE);
}

// ---------------------------------------------------------------------------
// 見た目（角丸カード・MP072 配色）
// ---------------------------------------------------------------------------
// Win32 の標準コントロールは角丸にならないので、親が角丸のカードと受け皿を
// 描き、その内側にコントロールを少し小さく置いて角丸に見せる。ボタンと一覧は
// オーナードローにして配色をこちらで決める。
namespace theme {
// 配色は上部バーの「配色」ボタンから選べる（形や動きはどれも同じで、色だけが変わる）。
// Use が下の k* を書き換える。描く側はいつも theme::k* を読むだけでよい。
struct Palette {
    const char* key;      // palette.txt に書く名前
    const wchar_t* name;  // メニューに出す名前
    COLORREF page;        // ウィンドウの地（カードの隙間）
    COLORREF card;        // カードの地
    COLORREF well;        // 入力欄・一覧の受け皿
    COLORREF bar;         // 上下のバー
    COLORREF barItem;     // バーの中のボタン
    COLORREF barItemDown; // バーの中のボタン（押し込み）
    COLORREF onBar;       // バーの上の文字・アイコン
    COLORREF accent;      // 選択・主ボタン
    COLORREF accentDown;  // 主ボタン（押し込み）
    COLORREF onAccent;    // 差し色の上の文字・チェック
    COLORREF soft;        // 控えめなボタン
    COLORREF softDown;    // 控えめなボタン（押し込み）
    COLORREF ink;         // 本文・見出し
    COLORREF inkMuted;    // ラベルなど補足の文字
};

constexpr Palette kPalettes[] = {
    // グレージュの地に生成りのカード、バーはチャコール、選択はスレート。
    {"greige", L"グレージュ", RGB(0xD7, 0xCC, 0xC8), RGB(0xF3, 0xEB, 0xE7), RGB(0xE5, 0xDA, 0xD4),
     RGB(0x36, 0x36, 0x3E), RGB(0x4A, 0x4A, 0x53), RGB(0x2B, 0x2C, 0x31), RGB(0xE6, 0xDC, 0xD7),
     RGB(0x3C, 0x40, 0x4C), RGB(0x29, 0x2C, 0x35), RGB(0xF3, 0xEB, 0xE7), RGB(0xDD, 0xCF, 0xC6),
     RGB(0xC9, 0xBB, 0xB2), RGB(0x2E, 0x2E, 0x35), RGB(0x6B, 0x65, 0x67)},
    // 夕暮れの青い山：地は #174871、カードは #F2F3F4、バーは #0F2D4D、差し色は藤色 #A77693。
    {"dusk", L"ダスクブルー", RGB(0x17, 0x48, 0x71), RGB(0xF2, 0xF3, 0xF4), RGB(0xE4, 0xDC, 0xD6),
     RGB(0x0F, 0x2D, 0x4D), RGB(0x1F, 0x41, 0x66), RGB(0x0A, 0x20, 0x38), RGB(0xDE, 0xD1, 0xC6),
     RGB(0xA7, 0x76, 0x93), RGB(0x8A, 0x5F, 0x7A), RGB(0xFF, 0xFF, 0xFF), RGB(0xDE, 0xD1, 0xC6),
     RGB(0xCD, 0xBD, 0xB0), RGB(0x0F, 0x2D, 0x4D), RGB(0x5A, 0x6B, 0x80)},
    // 暗いスレートにビビッドなピンク #FF096C。カードは #2A3843、地は #192731。
    {"pinkgray", L"ピンクグレー（暗）", RGB(0x19, 0x27, 0x31), RGB(0x2A, 0x38, 0x43),
     RGB(0x22, 0x2F, 0x39), RGB(0x12, 0x1C, 0x24), RGB(0x2A, 0x38, 0x43), RGB(0x0E, 0x16, 0x1D),
     RGB(0xD5, 0xDC, 0xE3), RGB(0xFF, 0x09, 0x6C), RGB(0xD1, 0x00, 0x58), RGB(0xFF, 0xFF, 0xFF),
     RGB(0x3A, 0x4A, 0x57), RGB(0x4F, 0x61, 0x72), RGB(0xE8, 0xED, 0xF1), RGB(0x8B, 0x9A, 0xA8)},
    // 紺 #0D222F の地に白いカード、差し色はピンク #F178A1、受け皿は淡いピンク。
    {"pink", L"ピンク", RGB(0x0D, 0x22, 0x2F), RGB(0xFB, 0xF8, 0xF9), RGB(0xF6, 0xE3, 0xEA),
     RGB(0x15, 0x30, 0x3F), RGB(0x24, 0x40, 0x4F), RGB(0x0A, 0x1A, 0x24), RGB(0xF1, 0xC8, 0xD6),
     RGB(0xF1, 0x78, 0xA1), RGB(0xD9, 0x64, 0x8B), RGB(0x0D, 0x22, 0x2F), RGB(0xF1, 0xC8, 0xD6),
     RGB(0xE3, 0xAF, 0xC1), RGB(0x0D, 0x22, 0x2F), RGB(0x4D, 0x59, 0x63)},
    // 水色 #B6DCEF の地に白いカード、差し色は赤みのピンク #E94D71。
    {"lightblue", L"ライトブルー", RGB(0xB6, 0xDC, 0xEF), RGB(0xF2, 0xF5, 0xFD),
     RGB(0xCB, 0xE0, 0xEB), RGB(0x4A, 0x7C, 0x99), RGB(0x5B, 0x8D, 0xAA), RGB(0x3B, 0x6A, 0x85),
     RGB(0xF2, 0xF5, 0xFD), RGB(0xE9, 0x4D, 0x71), RGB(0xCC, 0x3A, 0x5E), RGB(0xFF, 0xFF, 0xFF),
     RGB(0xDC, 0xEA, 0xF3), RGB(0xC2, 0xD9, 0xE6), RGB(0x1F, 0x3B, 0x4D), RGB(0x64, 0x87, 0xA0)},
    // 黒に近い紺 #101D26 と #1F2F40 のカード、差し色はオレンジ #F8500A。
    {"orange", L"オレンジ（暗）", RGB(0x10, 0x1D, 0x26), RGB(0x1F, 0x2F, 0x40), RGB(0x17, 0x24, 0x33),
     RGB(0x0B, 0x14, 0x1B), RGB(0x1F, 0x2F, 0x40), RGB(0x07, 0x0D, 0x12), RGB(0xDD, 0xE2, 0xE5),
     RGB(0xF8, 0x50, 0x0A), RGB(0xD4, 0x40, 0x00), RGB(0xFF, 0xFF, 0xFF), RGB(0x2B, 0x3D, 0x50),
     RGB(0x34, 0x49, 0x5E), RGB(0xDD, 0xE2, 0xE5), RGB(0x8E, 0x9A, 0xA5)},
};
constexpr int kPaletteCount = static_cast<int>(sizeof(kPalettes) / sizeof(kPalettes[0]));

int gPalette = 0;               // kPalettes の添字
Palette gBase = kPalettes[0];   // いまの配色

COLORREF kPage = kPalettes[0].page;
COLORREF kCard = kPalettes[0].card;
COLORREF kWell = kPalettes[0].well;
COLORREF kBar = kPalettes[0].bar;
COLORREF kBarItem = kPalettes[0].barItem;
COLORREF kBarItemDown = kPalettes[0].barItemDown;
COLORREF kOnBar = kPalettes[0].onBar;
COLORREF kAccent = kPalettes[0].accent;
COLORREF kAccentDown = kPalettes[0].accentDown;
COLORREF kOnAccent = kPalettes[0].onAccent;
COLORREF kSoft = kPalettes[0].soft;
COLORREF kSoftDown = kPalettes[0].softDown;
COLORREF kInk = kPalettes[0].ink;
COLORREF kInkMuted = kPalettes[0].inkMuted;

void Use(int index) {
    if (index < 0 || index >= kPaletteCount)
        index = 0;
    gPalette = index;
    gBase = kPalettes[index];
    kPage = gBase.page;
    kCard = gBase.card;
    kWell = gBase.well;
    kBar = gBase.bar;
    kBarItem = gBase.barItem;
    kBarItemDown = gBase.barItemDown;
    kOnBar = gBase.onBar;
    kAccent = gBase.accent;
    kAccentDown = gBase.accentDown;
    kOnAccent = gBase.onAccent;
    kSoft = gBase.soft;
    kSoftDown = gBase.softDown;
    kInk = gBase.ink;
    kInkMuted = gBase.inkMuted;
}

constexpr int kCardRound = 32; // RoundRect の楕円径（角の半径はこの半分）
constexpr int kWellRound = 12;
constexpr int kPillRound = 16;
} // namespace theme

} // namespace
// 下の「動き」の節（viewerui の直下）で定義。
COLORREF Mix(COLORREF a, COLORREF b, float t);
COLORREF Shade(COLORREF base, float amount);
namespace {

// 以下の寸法はすべて 96dpi を基準にした論理値。実際に置くときは Sc() を通す。
int g_dpi = 96;

int Sc(int value) {
    return MulDiv(value, g_dpi, 96);
}

// タイトルバーを上下のバーと同じチャコールにする。Windows 11 の DWM 属性で、
// それより前の Windows では何も起きない（失敗は無視する）。番号は古い SDK に
// 定義が無いことがあるので数値で書く。
void ThemeTitleBar(HWND hwnd) {
    if (hwnd == nullptr)
        return;
    constexpr DWORD kUseDarkMode = 20; // DWMWA_USE_IMMERSIVE_DARK_MODE（ボタンの記号を白に）
    constexpr DWORD kBorderColor = 34; // DWMWA_BORDER_COLOR
    constexpr DWORD kCaptionColor = 35; // DWMWA_CAPTION_COLOR
    constexpr DWORD kTextColor = 36;    // DWMWA_TEXT_COLOR
    const BOOL dark = TRUE;
    const COLORREF caption = theme::kBar;
    const COLORREF text = theme::kOnBar;
    DwmSetWindowAttribute(hwnd, kUseDarkMode, &dark, sizeof(dark));
    DwmSetWindowAttribute(hwnd, kCaptionColor, &caption, sizeof(caption));
    DwmSetWindowAttribute(hwnd, kBorderColor, &caption, sizeof(caption));
    DwmSetWindowAttribute(hwnd, kTextColor, &text, sizeof(text));
}

ULONG_PTR g_gdiplusToken = 0;

HBRUSH g_pageBrush = nullptr; // kPage
HBRUSH g_cardBrush = nullptr; // kCard
HBRUSH g_wellBrush = nullptr; // kWell
HBRUSH g_barBrush = nullptr;  // kBar
HFONT g_titleFont = nullptr;

struct Card {
    RECT rc;
    const wchar_t* title; // nullptr ならタイトル無し
};

std::vector<Card> g_cards;  // 明るいカード
std::vector<RECT> g_wells;  // 入力欄・一覧の下敷き
RECT g_topBar{};
RECT g_bottomBar{};
RECT g_viewCard{}; // 3Dビューの下敷き（ほとんど D3D に覆われる）

// GDI の RoundRect はアンチエイリアスされず角が階段になる。かといって全面を
// GDI+ で塗ると面積に比例して重い（実測でカード1枚が数ms）。滑らかにしたいのは
// 四隅だけなので、中身は GDI の矩形で塗り、角だけ GDI+ のパスで塗る。
// round は 96dpi 基準の角の直径。
void FillRound(HDC dc, const RECT& r, int round, COLORREF fill) {
    const int w = r.right - r.left;
    const int h = r.bottom - r.top;
    if (w <= 0 || h <= 0)
        return;

    int d = Sc(round);
    if (d > w)
        d = w;
    if (d > h)
        d = h;
    const int c = d / 2; // 角の半径

    HBRUSH brush = CreateSolidBrush(fill);
    RECT middle{r.left + c, r.top, r.right - c, r.bottom};
    RECT left{r.left, r.top + c, r.left + c, r.bottom - c};
    RECT right{r.right - c, r.top + c, r.right, r.bottom - c};
    FillRect(dc, &middle, brush);
    if (c > 0) {
        FillRect(dc, &left, brush);
        FillRect(dc, &right, brush);
    }
    DeleteObject(brush);
    if (c < 1)
        return;

    Gdiplus::Graphics graphics(dc);
    graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    // 四隅だけに切り取ると、ラスタライズもその範囲で済む。
    Gdiplus::Region clip(Gdiplus::Rect(r.left, r.top, c, c));
    clip.Union(Gdiplus::Rect(r.right - c, r.top, c, c));
    clip.Union(Gdiplus::Rect(r.left, r.bottom - c, c, c));
    clip.Union(Gdiplus::Rect(r.right - c, r.bottom - c, c, c));
    graphics.SetClip(&clip, Gdiplus::CombineModeReplace);

    Gdiplus::GraphicsPath path;
    path.AddArc(r.left, r.top, d, d, 180.0f, 90.0f);
    path.AddArc(r.right - d, r.top, d, d, 270.0f, 90.0f);
    path.AddArc(r.right - d, r.bottom - d, d, d, 0.0f, 90.0f);
    path.AddArc(r.left, r.bottom - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
    Gdiplus::SolidBrush gdipBrush(
        Gdiplus::Color(255, GetRValue(fill), GetGValue(fill), GetBValue(fill)));
    graphics.FillPath(&gdipBrush, &path);
}

void AddCard(int x, int y, int w, int h, const wchar_t* title) {
    g_cards.push_back(Card{RECT{x, y, x + w, y + h}, title});
}

// 線や枠を地から浮かせる色。明るい配色では暗く、暗い配色では明るくずらす
// （グレージュの見た目は Shade(c, -amount) のまま変わらない）。
COLORREF Contrast(COLORREF c, float amount) {
    const int luma = (GetRValue(c) * 3 + GetGValue(c) * 6 + GetBValue(c)) / 10;
    return luma < 110 ? Shade(c, amount * 1.3f) : Shade(c, -amount);
}

// 受け皿つきで置く。コントロールの外側に角丸の下敷きを敷く。座標は実ピクセル。
void PlaceInWell(HWND h, int x, int y, int w, int cy) {
    const int pad = Sc(4);
    g_wells.push_back(RECT{x - pad, y - pad, x + w + pad, y + cy + pad});
    Place(h, x, y, w, cy);
}

// 一覧の細いスクロールバー（標準のスクロールバーは色を変えられないので自前）。
// AttachScrollStrip で一覧の隣に作り、PlaceListWithStrip で一覧と並べて置く。
// 一覧は WS_VSCROLL なしで作ること。
HWND AttachScrollStrip(HWND list);
void PlaceListWithStrip(HWND list, int x, int y, int w, int cy);
void ShowListWithStrip(HWND list, bool show);

void PlaceListInWell(HWND list, int x, int y, int w, int cy) {
    const int pad = Sc(4);
    g_wells.push_back(RECT{x - pad, y - pad, x + w + pad, y + cy + pad});
    PlaceListWithStrip(list, x, y, w, cy);
}

// そのコントロールの後ろにある色。オーナードローで角の外を塗るのに使う。
COLORREF Backdrop(int id);

// 列の配置（下の「列の配置」の節で定義）。
bool VmdColumnShown();
bool IsDockGrip(HWND hwnd);
bool IsDockSplitter(HWND hwnd);
void CreateDockGrips(HWND parent);
void CreateDockSplitters(HWND parent);
void LoadDock();


// ---------------------------------------------------------------------------
// 上部ツールバー
// ---------------------------------------------------------------------------
// PMXE のトランスフォームビューに合わせて、選択の「形」（単独/ボックス/
// サークル）と「対象」（頂点/面/ボーン/剛体/ジョイント）、それにボーンの
// 操作（移動/回転）をアイコン付きのボタンで並べる。アイコン画像は持たず、
// オーナードローで描く。
// ---------------------------------------------------------------------------
// アイコンだけの小さなボタン。名前はツールチップで出す。
constexpr int kToolBarHeight = 36;
constexpr int kToolButtonWidth = 30;
constexpr int kToolButtonHeight = 28;
constexpr int kToolGroupGap = 10;

enum class Glyph {
    Focus,
    Physics,
    Play,
    Reset,
    List,
    Save,
    Single,
    Box,
    Circle,
    Vertex,
    Face,
    Bone,
    Rigid,
    Joint,
    Move,
    Rotate,
    Projection,
    Background,
    Quad,
    FaceCam,
    MeshClash,
    RigidContact,
    Theme,
};

struct ToolButton {
    int id;
    Glyph glyph;
    const wchar_t* label;
    HWND hwnd;
    bool shownActive; // 最後に描いたときの状態。無駄な描き直しを省くため。
};

ToolButton g_toolButtons[] = {
    {kIdShapeSingle, Glyph::Single, L"単独", nullptr},
    {kIdShapeBox, Glyph::Box, L"ボックス", nullptr},
    {kIdShapeCircle, Glyph::Circle, L"サークル", nullptr},
    {kIdTargetVertex, Glyph::Vertex, L"頂点", nullptr},
    {kIdTargetFace, Glyph::Face, L"面", nullptr},
    {kIdTargetBone, Glyph::Bone, L"ボーン", nullptr},
    {kIdTargetRigid, Glyph::Rigid, L"剛体", nullptr},
    {kIdTargetJoint, Glyph::Joint, L"ジョイント", nullptr},
    {kIdFocusSelection, Glyph::Focus, L"注視", nullptr},
    {kIdPhysicsToggle, Glyph::Physics, L"物", nullptr},
    {kIdPlayToggle, Glyph::Play, L"M", nullptr},
    {kIdResetPose, Glyph::Reset, L"R", nullptr},
    {kIdMotionList, Glyph::List, L"VMDリスト（表示／非表示）", nullptr},
    {kIdMotionSave, Glyph::Save, L"保存", nullptr},
    {kIdThemeToggle, Glyph::Theme, L"配色", nullptr},
};

// 下部バー。選択対象（複数可）と、表示の切り替え。
ToolButton g_bottomButtons[] = {
    {kIdBottomVertex, Glyph::Vertex, L"頂点", nullptr},
    {kIdBottomFace, Glyph::Face, L"面", nullptr},
    {kIdBottomBone, Glyph::Bone, L"ボーン", nullptr},
    {kIdBottomRigid, Glyph::Rigid, L"剛体", nullptr},
    {kIdBottomJoint, Glyph::Joint, L"ジョイント", nullptr},
    {kIdProjToggle, Glyph::Projection, L"パース", nullptr},
    {kIdBackgroundToggle, Glyph::Background, L"背景", nullptr},
    {kIdQuadToggle, Glyph::Quad, L"4画面", nullptr},
    {kIdFaceFollow, Glyph::FaceCam, L"顔追従カメラ（モーションはモーフだけ適用）", nullptr},
    {kIdMeshClash, Glyph::MeshClash, L"メッシュの干渉を表示", nullptr},
    {kIdRigidContact, Glyph::RigidContact, L"剛体の接触を表示", nullptr},
};

// グループの切れ目（この id の前に隙間を空ける）
bool IsGroupStart(int id) {
    return id == kIdTargetVertex || id == kIdFocusSelection || id == kIdMotionList ||
           id == kIdThemeToggle || id == kIdProjToggle || id == kIdMeshClash;
}

ToolButton* FindToolButton(int id) {
    for (ToolButton& b : g_toolButtons)
        if (b.id == id)
            return &b;
    for (ToolButton& b : g_bottomButtons)
        if (b.id == id)
            return &b;
    return nullptr;
}

// 状態で文言が変わるボタンだけここで差し替える。
const wchar_t* ToolButtonLabel(const ToolButton& b) {
    if (b.id == kIdProjToggle)
        return viewerapp::Perspective() ? L"パース" : L"正投影";
    if (b.id == kIdBackgroundToggle)
        return viewerapp::BlackBackground() ? L"背景黒" : L"背景白";
    if (b.id == kIdThemeToggle) {
        static wchar_t text[64];
        std::swprintf(text, 64, L"配色：%s（クリックで選ぶ）", theme::gBase.name);
        return text;
    }
    if (b.id == kIdMeshClash) {
        static wchar_t text[96];
        if (viewerapp::MeshClashShown())
            std::swprintf(text, 96, L"メッシュの干渉を表示（布・髪と体が交差した面 %d 枚を赤で）",
                          viewerapp::MeshClashFaceCount());
        else
            std::swprintf(text, 96, L"メッシュの干渉を表示（布・髪と体が交差した面を赤で）");
        return text;
    }
    if (b.id == kIdRigidContact) {
        static wchar_t text[96];
        if (viewerapp::RigidContactShown())
            std::swprintf(text, 96, L"剛体の接触を表示（接している組 %d、剛体とメッシュを橙で）",
                          viewerapp::RigidContactPairCount());
        else
            std::swprintf(text, 96, L"剛体の接触を表示（接している剛体とメッシュを橙で）");
        return text;
    }
    return b.label;
}

// 対象ボタン（上下どちらのバーでも同じ対象を指す）。対象でなければ false。
bool TargetOfButton(int id, viewerapp::SelectTarget* out) {
    switch (id) {
    case kIdTargetVertex:
    case kIdBottomVertex:
        *out = viewerapp::SelectTarget::Vertex;
        return true;
    case kIdTargetFace:
    case kIdBottomFace:
        *out = viewerapp::SelectTarget::Face;
        return true;
    case kIdTargetBone:
    case kIdBottomBone:
        *out = viewerapp::SelectTarget::Bone;
        return true;
    case kIdTargetRigid:
    case kIdBottomRigid:
        *out = viewerapp::SelectTarget::Rigid;
        return true;
    case kIdTargetJoint:
    case kIdBottomJoint:
        *out = viewerapp::SelectTarget::Joint;
        return true;
    default:
        return false;
    }
}

bool ToolButtonActive(int id) {
    viewerapp::SelectTarget target{};
    if (TargetOfButton(id, &target))
        return viewerapp::TargetEnabled(target);
    switch (id) {
    case kIdShapeSingle:
        return viewerapp::Shape() == viewerapp::SelectShape::Single;
    case kIdShapeBox:
        return viewerapp::Shape() == viewerapp::SelectShape::Box;
    case kIdShapeCircle:
        return viewerapp::Shape() == viewerapp::SelectShape::Circle;
    case kIdProjToggle:
        return viewerapp::Perspective();
    case kIdBackgroundToggle:
        return viewerapp::BlackBackground();
    case kIdQuadToggle:
        return viewerapp::QuadView();
    case kIdFaceFollow:
        return viewerapp::FaceFollowing();
    case kIdMeshClash:
        return viewerapp::MeshClashShown();
    case kIdRigidContact:
        return viewerapp::RigidContactShown();
    case kIdFocusSelection:
        return viewerapp::FocusFollowsSelection();
    case kIdPhysicsToggle:
        return viewerapp::PhysicsEnabled();
    case kIdPlayToggle:
        return viewerapp::Playing();
    case kIdMotionList:
        return VmdColumnShown();
    default:
        return false;
    }
}

void DrawGlyphRaw(HDC dc, Glyph glyph, const RECT& box, COLORREF ink) {
    HPEN pen = CreatePen(PS_SOLID, 2, ink);
    // 破線は幾何ペンにする。コスメティックペン（幅1）は常に1デバイスピクセル
    // なので、4倍で描いたときに細すぎて縮小後に消えてしまう。
    LOGBRUSH dashBrush{BS_SOLID, ink, 0};
    HPEN dashed = ExtCreatePen(PS_GEOMETRIC | PS_DOT | PS_ENDCAP_FLAT, 1, &dashBrush, 0, nullptr);
    HBRUSH fill = CreateSolidBrush(ink);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(NULL_BRUSH));
    const int cx = (box.left + box.right) / 2;
    const int cy = (box.top + box.bottom) / 2;
    const int w = (box.right - box.left) / 2;
    const int h = (box.bottom - box.top) / 2;

    switch (glyph) {
    case Glyph::Physics: {
        // 跳ねるボール
        SelectObject(dc, fill);
        Ellipse(dc, cx - w / 2, cy - h, cx + w / 2, cy);
        SelectObject(dc, pen);
        MoveToEx(dc, cx - w, cy + h, nullptr);
        LineTo(dc, cx + w, cy + h);
        break;
    }
    case Glyph::Play: {
        SelectObject(dc, fill);
        const POINT tri[] = {{cx - w / 2, cy - h}, {cx + w, cy}, {cx - w / 2, cy + h}};
        Polygon(dc, tri, 3);
        break;
    }
    case Glyph::Reset: {
        // 巻き戻しの矢印
        Arc(dc, cx - w, cy - h, cx + w, cy + h, cx, cy - h, cx + w, cy);
        Arc(dc, cx - w, cy - h, cx + w, cy + h, cx + w, cy, cx, cy + h);
        Arc(dc, cx - w, cy - h, cx + w, cy + h, cx, cy + h, cx - w, cy);
        SelectObject(dc, fill);
        const POINT head[] = {{cx - w, cy - 2}, {cx - w - 5, cy + 5}, {cx - w + 5, cy + 5}};
        Polygon(dc, head, 3);
        break;
    }
    case Glyph::List: {
        // 箇条書き
        SelectObject(dc, fill);
        for (int r = 0; r < 3; ++r) {
            const int y = cy - h / 2 + r * (h / 2);
            Ellipse(dc, cx - w, y - 2, cx - w + 4, y + 2);
            SelectObject(dc, pen);
            MoveToEx(dc, cx - w / 2, y, nullptr);
            LineTo(dc, cx + w, y);
            SelectObject(dc, fill);
        }
        break;
    }
    case Glyph::Save: {
        Rectangle(dc, cx - w, cy - h, cx + w, cy + h);
        SelectObject(dc, fill);
        Rectangle(dc, cx - w / 2, cy - h, cx + w / 2, cy - h / 4);
        break;
    }
    case Glyph::Focus: {
        // 照準
        Ellipse(dc, cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2);
        MoveToEx(dc, cx - w, cy, nullptr);
        LineTo(dc, cx - w / 3, cy);
        MoveToEx(dc, cx + w / 3, cy, nullptr);
        LineTo(dc, cx + w, cy);
        MoveToEx(dc, cx, cy - h, nullptr);
        LineTo(dc, cx, cy - h / 3);
        MoveToEx(dc, cx, cy + h / 3, nullptr);
        LineTo(dc, cx, cy + h);
        break;
    }
    case Glyph::Single: {
        // 矢印カーソル
        const POINT pts[] = {{cx - w / 2, cy - h},     {cx - w / 2, cy + h},
                             {cx, cy + h / 3},         {cx + w / 3, cy + h},
                             {cx + w / 2, cy + h / 2}, {cx + w / 8, cy},
                             {cx + w / 2, cy - h / 4}};
        SelectObject(dc, fill);
        Polygon(dc, pts, 7);
        break;
    }
    case Glyph::Box:
        SelectObject(dc, dashed);
        Rectangle(dc, cx - w, cy - h, cx + w, cy + h);
        break;
    case Glyph::Circle:
        SelectObject(dc, dashed);
        Ellipse(dc, cx - w, cy - h, cx + w, cy + h);
        break;
    case Glyph::Vertex: {
        SelectObject(dc, fill);
        const int r = 2;
        const int ox[] = {-w / 2, w / 2, -w / 2, w / 2, 0};
        const int oy[] = {-h / 2, -h / 2, h / 2, h / 2, 0};
        for (int i = 0; i < 5; ++i)
            Ellipse(dc, cx + ox[i] - r, cy + oy[i] - r, cx + ox[i] + r, cy + oy[i] + r);
        break;
    }
    case Glyph::Face: {
        const POINT pts[] = {
            {cx, cy - h}, {cx + w, cy - h / 4}, {cx + w * 2 / 3, cy + h},
            {cx - w * 2 / 3, cy + h}, {cx - w, cy - h / 4}};
        SelectObject(dc, fill);
        Polygon(dc, pts, 5);
        break;
    }
    case Glyph::Bone: {
        // 丸・棒・丸
        SelectObject(dc, fill);
        Ellipse(dc, cx - w, cy + h / 3, cx - w / 3, cy + h);
        Ellipse(dc, cx + w / 3, cy - h, cx + w, cy - h / 3);
        HPEN bar = CreatePen(PS_SOLID, 4, ink);
        HGDIOBJ prev = SelectObject(dc, bar);
        MoveToEx(dc, cx - w / 2, cy + h / 2, nullptr);
        LineTo(dc, cx + w / 2, cy - h / 2);
        SelectObject(dc, prev);
        DeleteObject(bar);
        break;
    }
    case Glyph::Rigid:
        // カプセル
        RoundRect(dc, cx - w, cy - h / 2, cx + w, cy + h / 2, h, h);
        break;
    case Glyph::Joint: {
        // 2点を結ぶばね
        SelectObject(dc, fill);
        Ellipse(dc, cx - w, cy - 3, cx - w + 6, cy + 3);
        Ellipse(dc, cx + w - 6, cy - 3, cx + w, cy + 3);
        SelectObject(dc, pen);
        MoveToEx(dc, cx - w + 6, cy, nullptr);
        for (int i = 0; i < 4; ++i) {
            LineTo(dc, cx - w + 8 + i * 4, cy + ((i % 2) ? h / 2 : -h / 2));
        }
        LineTo(dc, cx + w - 6, cy);
        break;
    }
    case Glyph::Move: {
        // 十字矢印
        MoveToEx(dc, cx - w, cy, nullptr);
        LineTo(dc, cx + w, cy);
        MoveToEx(dc, cx, cy - h, nullptr);
        LineTo(dc, cx, cy + h);
        SelectObject(dc, fill);
        const POINT right[] = {{cx + w, cy}, {cx + w - 5, cy - 4}, {cx + w - 5, cy + 4}};
        const POINT left[] = {{cx - w, cy}, {cx - w + 5, cy - 4}, {cx - w + 5, cy + 4}};
        const POINT up[] = {{cx, cy - h}, {cx - 4, cy - h + 5}, {cx + 4, cy - h + 5}};
        const POINT down[] = {{cx, cy + h}, {cx - 4, cy + h - 5}, {cx + 4, cy + h - 5}};
        Polygon(dc, right, 3);
        Polygon(dc, left, 3);
        Polygon(dc, up, 3);
        Polygon(dc, down, 3);
        break;
    }
    case Glyph::Rotate: {
        Arc(dc, cx - w, cy - h, cx + w, cy + h, cx + w, cy, cx, cy - h);
        Arc(dc, cx - w, cy - h, cx + w, cy + h, cx - w, cy, cx, cy + h);
        SelectObject(dc, fill);
        const POINT head[] = {{cx + w, cy + 2}, {cx + w - 5, cy - 5}, {cx + w + 5, cy - 5}};
        Polygon(dc, head, 3);
        break;
    }
    case Glyph::Projection: {
        // パースなら台形、正投影なら長方形。今の状態をそのまま形で出す。
        if (viewerapp::Perspective()) {
            const POINT pts[] = {{cx - w / 2, cy - h}, {cx + w / 2, cy - h},
                                 {cx + w, cy + h}, {cx - w, cy + h}};
            Polygon(dc, pts, 4);
        } else {
            Rectangle(dc, cx - w * 3 / 4, cy - h, cx + w * 3 / 4, cy + h);
        }
        break;
    }
    case Glyph::Background: {
        // 左半分だけ塗る。黒背景なら塗りを反転させる。
        Rectangle(dc, cx - w, cy - h, cx + w, cy + h);
        SelectObject(dc, fill);
        if (viewerapp::BlackBackground())
            Rectangle(dc, cx, cy - h + 1, cx + w - 1, cy + h - 1);
        else
            Rectangle(dc, cx - w + 1, cy - h + 1, cx, cy + h - 1);
        break;
    }
    case Glyph::Quad: {
        // 田の字
        Rectangle(dc, cx - w, cy - h, cx + w, cy + h);
        MoveToEx(dc, cx, cy - h, nullptr);
        LineTo(dc, cx, cy + h);
        MoveToEx(dc, cx - w, cy, nullptr);
        LineTo(dc, cx + w, cy);
        break;
    }
    case Glyph::FaceCam: {
        // 顔と両目
        Ellipse(dc, cx - w, cy - h, cx + w, cy + h);
        SelectObject(dc, fill);
        Ellipse(dc, cx - w / 2 - 2, cy - h / 4 - 2, cx - w / 2 + 2, cy - h / 4 + 2);
        Ellipse(dc, cx + w / 2 - 2, cy - h / 4 - 2, cx + w / 2 + 2, cy - h / 4 + 2);
        SelectObject(dc, GetStockObject(NULL_BRUSH));
        Arc(dc, cx - w / 2, cy - h / 4, cx + w / 2, cy + h * 2 / 3, cx - w / 2, cy + h / 5,
            cx + w / 2, cy + h / 5);
        break;
    }
    case Glyph::MeshClash: {
        // 寝た板を、立てた板が貫く。貫いた所を塗る。
        const POINT floor[] = {{cx - w, cy + h / 3}, {cx - w / 3, cy - h / 4},
                               {cx + w, cy - h / 4}, {cx + w / 3, cy + h / 3}};
        Polygon(dc, floor, 4);
        Rectangle(dc, cx - w / 5, cy - h, cx + w / 5, cy + h);
        SelectObject(dc, fill);
        Rectangle(dc, cx - w / 5, cy - h / 4, cx + w / 5, cy + h / 3);
        break;
    }
    case Glyph::RigidContact: {
        // 重なった 2 つの球と、接した所の点
        Ellipse(dc, cx - w, cy - h * 2 / 3, cx + w / 4, cy + h * 2 / 3);
        Ellipse(dc, cx - w / 4, cy - h * 2 / 3, cx + w, cy + h * 2 / 3);
        SelectObject(dc, fill);
        Ellipse(dc, cx - 3, cy - 3, cx + 3, cy + 3);
        break;
    }
    case Glyph::Theme: {
        // 色見本：2×2 に並べた角丸の四角。左上と右下だけ塗る（配色の切り替え）。
        const int g = w / 5 > 1 ? w / 5 : 1;
        RoundRect(dc, cx + g / 2, cy - h, cx + w, cy - g / 2, 4, 4);
        RoundRect(dc, cx - w, cy + g / 2, cx - g / 2, cy + h, 4, 4);
        SelectObject(dc, fill);
        RoundRect(dc, cx - w, cy - h, cx - g / 2, cy - g / 2, 4, 4);
        RoundRect(dc, cx + g / 2, cy + g / 2, cx + w, cy + h, 4, 4);
        break;
    }
    }

    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(pen);
    DeleteObject(dashed);
    DeleteObject(fill);
}

// GDI の図形はアンチエイリアスされないので、4倍の大きさの裏画面へ描いてから
// HALFTONE で縮める。座標系は写像モードでずらすだけなので、上の描画コードは
// そのまま使える。back は下地の色（縮小時に混ざる相手）。
void DrawGlyph(HDC dc, Glyph glyph, const RECT& box, COLORREF ink, COLORREF back) {
    constexpr int kSuper = 4;
    const int w = box.right - box.left;
    const int h = box.bottom - box.top;
    if (w <= 0 || h <= 0)
        return;
    HDC mem = CreateCompatibleDC(dc);
    HBITMAP bmp = mem != nullptr ? CreateCompatibleBitmap(dc, w * kSuper, h * kSuper) : nullptr;
    if (bmp == nullptr) {
        if (mem != nullptr)
            DeleteDC(mem);
        DrawGlyphRaw(dc, glyph, box, ink); // 作れなければそのまま描く
        return;
    }
    HGDIOBJ oldBmp = SelectObject(mem, bmp);
    RECT all{0, 0, w * kSuper, h * kSuper};
    HBRUSH backBrush = CreateSolidBrush(back);
    FillRect(mem, &all, backBrush);
    DeleteObject(backBrush);

    // 論理座標は元の box のまま、実際には kSuper 倍の大きさで描かれる。
    SetMapMode(mem, MM_ANISOTROPIC);
    SetWindowExtEx(mem, w, h, nullptr);
    SetViewportExtEx(mem, w * kSuper, h * kSuper, nullptr);
    SetWindowOrgEx(mem, box.left, box.top, nullptr);
    DrawGlyphRaw(mem, glyph, box, ink);

    // StretchBlt の転送元座標は「元DCの論理座標」なので、写像を戻してから。
    SetMapMode(mem, MM_TEXT);
    SetWindowOrgEx(mem, 0, 0, nullptr);
    SetViewportOrgEx(mem, 0, 0, nullptr);

    SetStretchBltMode(dc, HALFTONE);
    SetBrushOrgEx(dc, 0, 0, nullptr);
    StretchBlt(dc, box.left, box.top, w, h, mem, 0, 0, w * kSuper, h * kSuper, SRCCOPY);

    SelectObject(mem, oldBmp);
    DeleteObject(bmp);
    DeleteDC(mem);
}

HWND g_toolTip = nullptr;

void AddToolTip(HWND parent, HWND button) {
    if (g_toolTip == nullptr || button == nullptr)
        return;
    TOOLINFOW info{};
    info.cbSize = sizeof(info);
    info.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
    info.hwnd = parent;
    info.uId = reinterpret_cast<UINT_PTR>(button);
    // パース／背景は状態で文言が変わるので、表示のたびに聞きに来てもらう。
    info.lpszText = LPSTR_TEXTCALLBACKW;
    SendMessageW(g_toolTip, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&info));
}

void CreateToolBar(HWND parent) {
    g_toolTip = CreateWindowExW(
        WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr, WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP,
        CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, parent, nullptr,
        reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(parent, GWLP_HINSTANCE)), nullptr);
    if (g_toolTip != nullptr && g_font != nullptr)
        SendMessageW(g_toolTip, WM_SETFONT, reinterpret_cast<WPARAM>(g_font), TRUE);

    for (ToolButton& b : g_toolButtons) {
        b.hwnd = MakeChild(L"BUTTON", b.label, BS_OWNERDRAW, b.id, parent);
        AddToolTip(parent, b.hwnd);
    }
    for (ToolButton& b : g_bottomButtons) {
        b.hwnd = MakeChild(L"BUTTON", b.label, BS_OWNERDRAW, b.id, parent);
        AddToolTip(parent, b.hwnd);
    }
    for (int i = 0; i < kRigidGroupCount; ++i) {
        g_rigidGroupButtons[i] =
            MakeChild(L"BUTTON", L"", BS_OWNERDRAW, kIdRigidGroup0 + i, parent);
        AddToolTip(parent, g_rigidGroupButtons[i]);
    }
    g_rigidGroupAll = MakeChild(L"BUTTON", L"全", BS_OWNERDRAW, kIdRigidGroupAll, parent);
    AddToolTip(parent, g_rigidGroupAll);
    g_rigidGroupInvert = MakeChild(L"BUTTON", L"反", BS_OWNERDRAW, kIdRigidGroupInvert, parent);
    AddToolTip(parent, g_rigidGroupInvert);
}

// ツールチップに出す文字。ボタンの hwnd から引く。
const wchar_t* ToolTipTextFor(HWND button) {
    for (const ToolButton& b : g_toolButtons)
        if (b.hwnd == button)
            return ToolButtonLabel(b);
    for (const ToolButton& b : g_bottomButtons)
        if (b.hwnd == button)
            return ToolButtonLabel(b);
    for (int i = 0; i < kRigidGroupCount; ++i) {
        if (g_rigidGroupButtons[i] == button) {
            static wchar_t text[64];
            std::swprintf(text, 64, L"剛体グループ %d（%d個）  Shift+クリックでこれだけ表示", i + 1,
                          viewerapp::RigidGroupCount(i));
            return text;
        }
    }
    if (IsDockGrip(button))
        return L"ドラッグで左右どちらにも移動できます";
    if (IsDockSplitter(button))
        return L"ドラッグで幅を変更（ダブルクリックで元の幅）";
    if (button == g_rigidGroupAll)
        return L"剛体グループをすべて表示";
    if (button == g_rigidGroupInvert)
        return L"剛体グループの表示を反転";
    return nullptr;
}

// 1本ぶん、バーの中に縦中央で並べる。戻り値は並べ終えた右端。
int LayoutBar(ToolButton* buttons, size_t count, const RECT& bar) {
    const int bw = Sc(kToolButtonWidth);
    const int bh = Sc(kToolButtonHeight);
    int x = bar.left + Sc(8);
    const int y = (bar.top + bar.bottom) / 2 - bh / 2;
    for (size_t i = 0; i < count; ++i) {
        if (IsGroupStart(buttons[i].id))
            x += Sc(kToolGroupGap);
        Place(buttons[i].hwnd, x, y, bw, bh);
        x += bw + Sc(4);
    }
    return x;
}

void LayoutToolBar(const RECT& bar) {
    LayoutBar(g_toolButtons, sizeof(g_toolButtons) / sizeof(g_toolButtons[0]), bar);
}

void LayoutBottomBar(const RECT& bar) {
    int x = LayoutBar(g_bottomButtons, sizeof(g_bottomButtons) / sizeof(g_bottomButtons[0]), bar);
    // 続けて剛体グループの列。16個並ぶので通常のボタンより細い。
    const int bw = Sc(22);
    const int bh = Sc(kToolButtonHeight);
    const int y = (bar.top + bar.bottom) / 2 - bh / 2;
    x += Sc(kToolGroupGap);
    Place(g_rigidGroupAll, x, y, bw, bh);
    x += bw + Sc(2);
    Place(g_rigidGroupInvert, x, y, bw, bh);
    x += bw + Sc(6);
    for (int i = 0; i < kRigidGroupCount; ++i) {
        Place(g_rigidGroupButtons[i], x, y, bw, bh);
        x += bw + Sc(2);
    }
}

COLORREF Backdrop(int id) {
    if (IsRigidGroupId(id))
        return theme::kBar;
    // 上下のバーに乗っているボタンだけ濃色、ほかはカードの地。
    for (const ToolButton& b : g_toolButtons)
        if (b.id == id)
            return theme::kBar;
    for (const ToolButton& b : g_bottomButtons)
        if (b.id == id)
            return theme::kBar;
    return theme::kCard;
}

} // namespace

// ---------------------------------------------------------------------------
// VMDリスト
// ---------------------------------------------------------------------------
// 読み込んだモーションをプリセットとして覚えておき、一覧から選び直せる
// ようにする。一覧は %APPDATA%\MikuDanceViewer\vmd_presets.txt に1行1パスで
// 置く。右側にはVMDのヘッダから読んだ情報を出す。
// ---------------------------------------------------------------------------
COLORREF Shade(COLORREF base, float amount); // 下のオーナードローの節で定義

namespace vmdlist {

enum : int {
    kIdList = 3001,
    kIdLoadButton = 3002,
    kIdInfo = 3003,
    kIdAddButton = 3004,
    kIdRemoveButton = 3005,
};

// 一覧は本体の窓の列の1つ（ドラッグで左右どちらにも置ける。Dock の節を参照）。
HWND g_list = nullptr;
HWND g_info = nullptr;
HWND g_loadButton = nullptr;
HWND g_addButton = nullptr;
HWND g_removeButton = nullptr;
std::vector<std::wstring> g_paths;

struct VmdInfo {
    bool ok = false;
    wchar_t modelName[64]{};
    wchar_t version[32]{};
    unsigned bones = 0, morphs = 0, cameras = 0, lights = 0, display = 0;
    unsigned lastFrame = 0;
};

void PresetsPath(wchar_t* out, size_t cap) {
    wchar_t appdata[MAX_PATH]{};
    const DWORD n = GetEnvironmentVariableW(L"APPDATA", appdata, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) {
        out[0] = 0;
        return;
    }
    swprintf_s(out, cap, L"%s\\MikuDanceViewer", appdata);
    CreateDirectoryW(out, nullptr);
    swprintf_s(out, cap, L"%s\\MikuDanceViewer\\vmd_presets.txt", appdata);
}

void SavePresets() {
    wchar_t path[MAX_PATH]{};
    PresetsPath(path, MAX_PATH);
    if (path[0] == 0)
        return;
    FILE* f = nullptr;
    if (_wfopen_s(&f, path, L"wt, ccs=UTF-8") != 0 || f == nullptr)
        return;
    for (const std::wstring& p : g_paths)
        std::fwprintf(f, L"%s\n", p.c_str());
    std::fclose(f);
}

void LoadPresets() {
    wchar_t path[MAX_PATH]{};
    PresetsPath(path, MAX_PATH);
    if (path[0] == 0)
        return;
    FILE* f = nullptr;
    if (_wfopen_s(&f, path, L"rt, ccs=UTF-8") != 0 || f == nullptr)
        return;
    wchar_t line[MAX_PATH * 2];
    g_paths.clear();
    while (std::fgetws(line, static_cast<int>(std::size(line)), f) != nullptr) {
        size_t len = wcslen(line);
        while (len > 0 && (line[len - 1] == L'\n' || line[len - 1] == L'\r'))
            line[--len] = 0;
        if (len > 0)
            g_paths.emplace_back(line);
    }
    std::fclose(f);
}

// VMDのヘッダとキー数を読む。最終フレームはボーン・モーフを走査して求める。
VmdInfo ReadVmdInfo(const wchar_t* path) {
    VmdInfo info;
    FILE* f = nullptr;
    if (_wfopen_s(&f, path, L"rb") != 0 || f == nullptr)
        return info;
    char head[30]{};
    if (std::fread(head, 1, 30, f) != 30) {
        std::fclose(f);
        return info;
    }
    // "Vocaloid Motion Data 0002" か旧形式
    const bool v2 = std::strncmp(head, "Vocaloid Motion Data 0002", 25) == 0;
    wcscpy_s(info.version, 32, v2 ? L"2.0 (MMD3)" : L"1.0");
    char name[21]{};
    std::fread(name, 1, v2 ? 20 : 10, f);
    MultiByteToWideChar(932, 0, name, -1, info.modelName, 64);

    const auto u32 = [&]() -> unsigned {
        unsigned v = 0;
        if (std::fread(&v, 4, 1, f) != 1)
            v = 0;
        return v;
    };
    const auto skipAndScan = [&](unsigned count, int recordBytes, int nameBytes) {
        for (unsigned i = 0; i < count; ++i) {
            if (nameBytes)
                std::fseek(f, nameBytes, SEEK_CUR);
            unsigned frame = 0;
            if (std::fread(&frame, 4, 1, f) != 1)
                return;
            if (frame > info.lastFrame)
                info.lastFrame = frame;
            std::fseek(f, recordBytes, SEEK_CUR);
        }
    };

    info.bones = u32();
    skipAndScan(info.bones, 12 + 16 + 64, 15);
    info.morphs = u32();
    skipAndScan(info.morphs, 4, 15);
    info.cameras = u32();
    skipAndScan(info.cameras, 4 + 12 + 12 + 24 + 4 + 1, 0);
    info.lights = u32();
    skipAndScan(info.lights, 12 + 12, 0);
    // セルフ影
    const unsigned shadows = u32();
    skipAndScan(shadows, 1 + 4, 0);
    info.display = u32();
    std::fclose(f);
    info.ok = true;
    return info;
}

void ShowInfo(int row) {
    if (g_info == nullptr)
        return;
    if (row < 0 || row >= static_cast<int>(g_paths.size())) {
        SetWindowTextW(g_info, L"");
        return;
    }
    const VmdInfo v = ReadVmdInfo(g_paths[static_cast<size_t>(row)].c_str());
    wchar_t text[768];
    if (!v.ok) {
        std::swprintf(text, 768, L"読めません\n%s", g_paths[static_cast<size_t>(row)].c_str());
    } else {
        std::swprintf(text, 768,
                      L"VMD名：  %s\nバージョン：  %s\n最終フレーム位置：  %u\n\n"
                      L"キー数\n  ボーン：  %u\n  モーフ：  %u\n  カメラ：  %u\n"
                      L"  照明：  %u\n  表示／IK：  %u",
                      v.modelName, v.version, v.lastFrame, v.bones, v.morphs, v.cameras,
                      v.lights, v.display);
    }
    SetWindowTextW(g_info, text);
}

void RefreshList(int select) {
    if (g_list == nullptr)
        return;
    SendMessageW(g_list, LB_RESETCONTENT, 0, 0);
    for (size_t i = 0; i < g_paths.size(); ++i) {
        const wchar_t* full = g_paths[i].c_str();
        const wchar_t* base = wcsrchr(full, L'\\');
        base = base != nullptr ? base + 1 : full;
        wchar_t label[MAX_PATH];
        std::swprintf(label, MAX_PATH, L"%d : %s", static_cast<int>(i), base);
        SendMessageW(g_list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
    }
    if (select >= 0 && select < static_cast<int>(g_paths.size())) {
        SendMessageW(g_list, LB_SETCURSEL, static_cast<WPARAM>(select), 0);
        ShowInfo(select);
    } else {
        ShowInfo(-1);
    }
}

// 読み込んだVMDを一覧に足す（重複は足さない）。
void Remember(const wchar_t* path) {
    for (const std::wstring& p : g_paths) {
        if (_wcsicmp(p.c_str(), path) == 0)
            return;
    }
    g_paths.emplace_back(path);
    SavePresets();
    RefreshList(static_cast<int>(g_paths.size()) - 1);
}

void AddByDialog(HWND owner) {
    wchar_t path[MAX_PATH]{};
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = L"VMD motion (*.vmd)\0*.vmd\0All files (*.*)\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameW(&ofn))
        Remember(path);
}

void LoadSelected() {
    const int row = static_cast<int>(SendMessageW(g_list, LB_GETCURSEL, 0, 0));
    if (row < 0 || row >= static_cast<int>(g_paths.size()))
        return;
    viewerapp::LoadMotionFile(g_paths[static_cast<size_t>(row)].c_str());
}

void RemoveSelected() {
    const int row = static_cast<int>(SendMessageW(g_list, LB_GETCURSEL, 0, 0));
    if (row < 0 || row >= static_cast<int>(g_paths.size()))
        return;
    g_paths.erase(g_paths.begin() + row);
    SavePresets();
    RefreshList(row < static_cast<int>(g_paths.size()) ? row
                                                       : static_cast<int>(g_paths.size()) - 1);
}

// 部品は本体の窓の子として最初に作っておき、列を出すかどうかは表示で切り替える。
void CreateControls(HWND parent) {
    g_list = MakeChild(L"LISTBOX", L"",
                       LBS_NOTIFY | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS | LBS_NOINTEGRALHEIGHT,
                       kIdList, parent);
    AttachScrollStrip(g_list);
    g_info = MakeChild(L"STATIC", L"", 0, kIdInfo, parent);
    g_addButton = MakeChild(L"BUTTON", L"追加...", BS_OWNERDRAW, kIdAddButton, parent);
    g_removeButton = MakeChild(L"BUTTON", L"一覧から外す", BS_OWNERDRAW, kIdRemoveButton, parent);
    g_loadButton = MakeChild(L"BUTTON", L"読み込み", BS_OWNERDRAW, kIdLoadButton, parent);
    LoadPresets();
    RefreshList(g_paths.empty() ? -1 : 0);
}

void ShowControls(bool show) {
    for (HWND h : {g_info, g_addButton, g_removeButton, g_loadButton}) {
        if (h != nullptr)
            ShowWindow(h, show ? SW_SHOWNA : SW_HIDE);
    }
    ShowListWithStrip(g_list, show);
}

// 列1本ぶん。上から一覧、VMDの情報、ボタンの行。
void LayoutColumn(int x, int top, int w, int h) {
    const int head = Sc(30);
    const int foot = Sc(12);
    const int cx = x + Sc(14);
    const int cw = w - Sc(28);
    AddCard(x, top, w, h, L"VMDリスト");
    const int buttonH = Sc(28);
    // 細い列では3つ並ぶと文字が切れるので、読み込みを下の段へ回す。
    const bool twoRows = cw < Sc(300);
    const int lastY = top + h - foot - buttonH;
    const int buttonsY = twoRows ? lastY - buttonH - Sc(8) : lastY;
    const int infoH = Sc(156);
    const int infoY = buttonsY - Sc(12) - infoH;
    int listH = infoY - Sc(14) - (top + head);
    if (listH < Sc(60))
        listH = Sc(60);
    PlaceListInWell(g_list, cx, top + head, cw, listH);
    Place(g_info, cx, infoY, cw, infoH);
    if (twoRows) {
        const int bw = (cw - Sc(8)) / 2;
        Place(g_addButton, cx, buttonsY, bw, buttonH);
        Place(g_removeButton, cx + bw + Sc(8), buttonsY, cw - bw - Sc(8), buttonH);
        Place(g_loadButton, cx, lastY, cw, buttonH);
        return;
    }
    const int bw = (cw - Sc(16)) / 3;
    Place(g_addButton, cx, buttonsY, bw, buttonH);
    Place(g_removeButton, cx + bw + Sc(8), buttonsY, bw, buttonH);
    Place(g_loadButton, cx + (bw + Sc(8)) * 2, buttonsY, cw - (bw + Sc(8)) * 2, buttonH);
}

bool OnCommand(int id, int code) {
    switch (id) {
    case kIdAddButton:
        AddByDialog(GetParent(g_list));
        return true;
    case kIdRemoveButton:
        RemoveSelected();
        return true;
    case kIdLoadButton:
        LoadSelected();
        return true;
    case kIdList:
        if (code == LBN_SELCHANGE)
            ShowInfo(static_cast<int>(SendMessageW(g_list, LB_GETCURSEL, 0, 0)));
        else if (code == LBN_DBLCLK)
            LoadSelected();
        return true;
    default:
        return false;
    }
}

} // namespace vmdlist

void RememberMotion(const wchar_t* path) {
    if (path == nullptr || path[0] == 0)
        return;
    // 一覧ウィンドウをまだ開いていなくても記録だけはしておく。
    if (vmdlist::g_paths.empty())
        vmdlist::LoadPresets();
    vmdlist::Remember(path);
}

// --- 動き（トゥイーン） ---------------------------------------------------------
// ホバー・押下・オンオフの切り替えを 100〜250ms で滑らかにつなぐ。値は時刻から
// その場で計算し、動いている間だけ 15ms ごとのタイマーで描き直しを頼む。
// （止まっている UI は何も描かないので、アイドル時の負荷は増えない）
namespace anim {

enum class Ease { Out, InOut, In };

float Apply(Ease e, float t) {
    if (t <= 0.0f)
        return 0.0f;
    if (t >= 1.0f)
        return 1.0f;
    switch (e) {
    case Ease::Out: {
        const float u = 1.0f - t;
        return 1.0f - u * u * u;
    }
    case Ease::In:
        return t * t * t;
    case Ease::InOut:
    default:
        return t < 0.5f ? 4.0f * t * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) / 2.0f;
    }
}

void StartTicker();

struct Tween {
    float from = 0.0f;
    float to = 0.0f;
    DWORD start = 0;
    DWORD duration = 0;
    Ease ease = Ease::Out;
    bool pending = false; // 最後の値をまだ描いていない

    float Value() const {
        if (duration == 0)
            return to;
        const DWORD elapsed = timeGetTime() - start;
        if (elapsed >= duration)
            return to;
        const float t = static_cast<float>(elapsed) / static_cast<float>(duration);
        return from + (to - from) * Apply(ease, t);
    }
    // target へ ms かけて動かす。途中からでも今の値から滑らかに向きを変える。
    void Go(float target, DWORD ms, Ease e = Ease::Out) {
        if (target == to)
            return;
        from = Value();
        to = target;
        start = timeGetTime();
        duration = ms;
        ease = e;
        pending = true;
        StartTicker();
    }
    void Snap(float v) {
        from = to = v;
        duration = 0;
        pending = false;
    }
    // 描き直しが要るか。終わった直後の1回も true を返す。
    bool Tick() {
        if (!pending)
            return false;
        if (timeGetTime() - start >= duration)
            pending = false;
        return true;
    }
};

} // namespace anim

COLORREF Mix(COLORREF a, COLORREF b, float t) {
    if (t <= 0.0f)
        return a;
    if (t >= 1.0f)
        return b;
    const auto ch = [t](int x, int y) {
        return static_cast<int>(static_cast<float>(x) + (static_cast<float>(y - x)) * t + 0.5f);
    };
    return RGB(ch(GetRValue(a), GetRValue(b)), ch(GetGValue(a), GetGValue(b)),
               ch(GetBValue(a), GetBValue(b)));
}

// 色を明るく(amount>0)／暗く(amount<0)する。
COLORREF Shade(COLORREF base, float amount) {
    const auto ch = [amount](int v) {
        const float f = static_cast<float>(v) +
                        (amount >= 0.0f ? (255.0f - static_cast<float>(v)) * amount
                                        : static_cast<float>(v) * amount);
        const int r = static_cast<int>((f < 0.0f ? 0.0f : (f > 255.0f ? 255.0f : f)) + 0.5f);
        return r;
    };
    return RGB(ch(GetRValue(base)), ch(GetGValue(base)), ch(GetBValue(base)));
}

// ホバー時の塗り。暗い面は明るく、明るい面は少し沈める。
COLORREF HoverFill(COLORREF fill) {
    const int luma = (GetRValue(fill) * 3 + GetGValue(fill) * 6 + GetBValue(fill)) / 10;
    return luma < 128 ? Shade(fill, 0.12f) : Shade(fill, -0.07f);
}

// オーナードローのボタン1つぶんの動き。ボタンをサブクラス化して受け取る。
struct ButtonAnim {
    HWND hwnd = nullptr;
    anim::Tween hover;
    anim::Tween press;
    anim::Tween on; // オン／オフのあるボタンの切り替え
    bool tracking = false;
    bool onKnown = false; // 最初の描画ではオンオフを動かさずに合わせる
};
std::vector<ButtonAnim> g_buttonAnims;

ButtonAnim* AnimOf(HWND hwnd) {
    for (ButtonAnim& a : g_buttonAnims)
        if (a.hwnd == hwnd)
            return &a;
    return nullptr;
}

// オンオフの値を target へ向ける（最初の1回は動かさずに合わせる）。
float OnValue(HWND hwnd, bool target) {
    ButtonAnim* a = AnimOf(hwnd);
    const float t = target ? 1.0f : 0.0f;
    if (a == nullptr)
        return t;
    if (!a->onKnown) {
        a->on.Snap(t);
        a->onKnown = true;
    }
    a->on.Go(t, 180);
    return a->on.Value();
}

LRESULT CALLBACK ButtonAnimSubclass(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR,
                                    DWORD_PTR) {
    if (ButtonAnim* a = AnimOf(hwnd)) {
        switch (msg) {
        case WM_MOUSEMOVE:
            if (!a->tracking) {
                TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, hwnd, 0};
                TrackMouseEvent(&tme);
                a->tracking = true;
                a->hover.Go(1.0f, 150);
            }
            break;
        case WM_MOUSELEAVE:
            a->tracking = false;
            a->hover.Go(0.0f, 200, anim::Ease::InOut);
            a->press.Go(0.0f, 150);
            break;
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
            a->press.Go(1.0f, 90);
            break;
        case WM_LBUTTONUP:
        case WM_CAPTURECHANGED:
            a->press.Go(0.0f, 160);
            break;
        default:
            break;
        }
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

// 親の子のうちオーナードローのボタンすべてに動きを付ける。
void AttachButtonAnims(HWND parent) {
    EnumChildWindows(
        parent,
        [](HWND h, LPARAM) -> BOOL {
            wchar_t cls[16]{};
            GetClassNameW(h, cls, 16);
            const LONG_PTR style = GetWindowLongPtrW(h, GWL_STYLE);
            if (lstrcmpiW(cls, L"Button") == 0 && (style & BS_TYPEMASK) == BS_OWNERDRAW &&
                AnimOf(h) == nullptr) {
                ButtonAnim a;
                a.hwnd = h;
                g_buttonAnims.push_back(a);
                SetWindowSubclass(h, ButtonAnimSubclass, 3, 0);
            }
            return TRUE;
        },
        0);
}

// 一覧の行のホバー。今の行は濃く、離れた行は薄れていく。
struct ListHover {
    HWND list = nullptr;
    int hot = -1;
    int prev = -1;
    anim::Tween hotT;
    anim::Tween prevT;
    bool tracking = false;
};
std::vector<ListHover> g_listHovers;

ListHover* ListHoverOf(HWND list, bool create) {
    for (ListHover& h : g_listHovers)
        if (h.list == list)
            return &h;
    if (!create)
        return nullptr;
    ListHover h;
    h.list = list;
    g_listHovers.push_back(h);
    return &g_listHovers.back();
}

float ListHoverValue(HWND list, int row) {
    const ListHover* h = ListHoverOf(list, false);
    if (h == nullptr)
        return 0.0f;
    if (row == h->hot)
        return h->hotT.Value();
    if (row == h->prev)
        return h->prevT.Value();
    return 0.0f;
}

void InvalidateRow(HWND list, int row) {
    if (row < 0)
        return;
    RECT r{};
    if (SendMessageW(list, LB_GETITEMRECT, static_cast<WPARAM>(row), reinterpret_cast<LPARAM>(&r)) !=
        LB_ERR)
        InvalidateRect(list, &r, FALSE);
}

void SetHotRow(ListHover& h, int row) {
    if (row == h.hot)
        return;
    if (h.hot >= 0) {
        InvalidateRow(h.list, h.prev); // 消えかけの行は打ち切る
        h.prev = h.hot;
        h.prevT.Snap(h.hotT.Value());
        h.prevT.Go(0.0f, 200, anim::Ease::InOut);
    }
    h.hot = row;
    h.hotT.Snap(0.0f);
    if (row >= 0)
        h.hotT.Go(1.0f, 150);
}

// 一覧のサブクラスから呼ぶ。
void ListHoverMouse(HWND list, UINT msg, LPARAM lParam) {
    if (msg == WM_MOUSEMOVE) {
        ListHover* h = ListHoverOf(list, true);
        if (!h->tracking) {
            TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, list, 0};
            TrackMouseEvent(&tme);
            h->tracking = true;
        }
        const LRESULT hit = SendMessageW(list, LB_ITEMFROMPOINT, 0, lParam);
        SetHotRow(*h, HIWORD(hit) != 0 ? -1 : static_cast<int>(LOWORD(hit)));
    } else if (msg == WM_MOUSELEAVE) {
        if (ListHover* h = ListHoverOf(list, false)) {
            h->tracking = false;
            SetHotRow(*h, -1);
        }
    }
}

// 列の出し入れ（VMDリスト）とドラッグの目印。定義は「カードの配置」の節。
bool DrawerTick();
bool HintTick();

constexpr UINT_PTR kAnimTimer = 0x4D44;
bool g_tickerOn = false;

void CALLBACK AnimTick(HWND hwnd, UINT, UINT_PTR id, DWORD) {
    bool any = false;
    for (ButtonAnim& a : g_buttonAnims) {
        const bool h = a.hover.Tick();
        const bool p = a.press.Tick();
        const bool o = a.on.Tick();
        if (h || p || o) {
            InvalidateRect(a.hwnd, nullptr, FALSE);
            any = true;
        }
    }
    for (ListHover& l : g_listHovers) {
        if (l.hotT.Tick()) {
            InvalidateRow(l.list, l.hot);
            any = true;
        }
        if (l.prevT.Tick()) {
            InvalidateRow(l.list, l.prev);
            any = true;
        }
    }
    if (DrawerTick())
        any = true;
    if (HintTick())
        any = true;
    if (!any) {
        KillTimer(hwnd, id);
        g_tickerOn = false;
    }
}

void anim::StartTicker() {
    if (g_tickerOn || g_panel == nullptr)
        return;
    if (SetTimer(g_panel, kAnimTimer, 15, AnimTick) != 0)
        g_tickerOn = true;
}

// --- オーナードロー ---------------------------------------------------------
// ボタンも一覧も自前で描く。角丸は「下地を backdrop で塗ってから角丸を塗る」
// ことで出す（Win32 のボタンは矩形にしかならないため）。

struct PillDraw {
    RECT body;    // 描いた本体（文字やアイコンはこの中央に置く）
    COLORREF fill;
    float press;  // 0..1。アイコンも同じだけ縮める
};

// 平らなボタン。触れると塗りが変わり 1px 浮いて下に薄い影、押すと 5% 縮んで沈む。
// 上下を 1px ずつ内側に入れて、浮きと影の分の場所にする。
PillDraw DrawPill(HDC dc, const RECT& rc, int id, HWND hwnd, COLORREF fill, COLORREF pressedFill,
                  int round) {
    const ButtonAnim* a = AnimOf(hwnd);
    const float hover = a != nullptr ? a->hover.Value() : 0.0f;
    const float press = a != nullptr ? a->press.Value() : 0.0f;
    const COLORREF back = Backdrop(id);
    HBRUSH backBrush = CreateSolidBrush(back);
    RECT all = rc;
    FillRect(dc, &all, backBrush);
    DeleteObject(backBrush);

    RECT body = rc;
    const int inset = Sc(1) < 1 ? 1 : Sc(1);
    body.top += inset;
    body.bottom -= inset;
    if (body.bottom <= body.top)
        body = rc;
    const int dx = static_cast<int>((body.right - body.left) * 0.025f * press + 0.5f);
    const int dy = static_cast<int>((body.bottom - body.top) * 0.025f * press + 0.5f);
    InflateRect(&body, -dx, -dy);

    const float lift = hover * (1.0f - press);
    if (lift > 0.02f) {
        RECT shadow = body;
        OffsetRect(&shadow, 0, inset);
        FillRound(dc, shadow, round, Mix(back, Shade(back, -0.20f), lift));
        OffsetRect(&body, 0, -static_cast<int>(lift * static_cast<float>(inset) + 0.5f));
    }
    const COLORREF c = Mix(Mix(fill, HoverFill(fill), hover), pressedFill, press);
    FillRound(dc, body, round, c);
    return PillDraw{body, c, press};
}

void DrawToolButton(DRAWITEMSTRUCT* di, ToolButton& button) {
    const bool active = ToolButtonActive(button.id);
    button.shownActive = active;
    HDC dc = di->hDC;

    // オンのボタンは暗いバーの上で生成りに抜く。いちばん目に入る差にする。
    const float on = OnValue(di->hwndItem, active);
    const COLORREF fill = Mix(theme::kBarItem, theme::kCard, on);
    const COLORREF pressed = Mix(theme::kBarItemDown, theme::kSoft, on);
    const COLORREF ink = Mix(theme::kOnBar, theme::kAccent, on);
    const PillDraw p = DrawPill(dc, di->rcItem, button.id, di->hwndItem, fill, pressed,
                                theme::kPillRound);

    // ボタンが小さいので名前は描かない（ツールチップで出す）。
    const int cx = (p.body.left + p.body.right) / 2;
    const int cy = (p.body.top + p.body.bottom) / 2;
    const int half = static_cast<int>(static_cast<float>(Sc(8)) * (1.0f - 0.05f * p.press) + 0.5f);
    RECT glyphBox{cx - half, cy - half, cx + half, cy + half};
    DrawGlyph(dc, button.glyph, glyphBox, ink, p.fill);
}

void DrawPushButton(DRAWITEMSTRUCT* di, bool accent) {
    HDC dc = di->hDC;
    const int id = static_cast<int>(di->CtlID);
    // 主ボタンはスレート、ほかはトープ。暗いバーに乗るもの（剛体の全/反）は
    // バーのボタンと同じ塗りにそろえる。
    COLORREF fill = theme::kSoft;
    COLORREF pressed = theme::kSoftDown;
    COLORREF ink = theme::kInk;
    if (accent) {
        fill = theme::kAccent;
        pressed = theme::kAccentDown;
        ink = theme::kOnAccent;
    } else if (Backdrop(id) == theme::kBar) {
        fill = theme::kBarItem;
        pressed = theme::kBarItemDown;
        ink = theme::kOnBar;
    }
    const PillDraw p = DrawPill(dc, di->rcItem, id, di->hwndItem, fill, pressed,
                                theme::kPillRound);

    wchar_t text[128]{};
    GetWindowTextW(di->hwndItem, text, 128);
    RECT r = di->rcItem;
    r.top = p.body.top;
    r.bottom = p.body.bottom;
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, ink);
    HGDIOBJ oldFont = SelectObject(dc, g_font);
    DrawTextW(dc, text, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, oldFont);
}

// 剛体グループのボタン。表示中はグループ色で塗り、隠すと枠の色だけ残す。
// モデルに無いグループは暗く沈める。
void DrawRigidGroupButton(DRAWITEMSTRUCT* di, int group) {
    const bool visible = ((viewerapp::RigidGroupMask() >> group) & 1u) != 0;
    const bool used = viewerapp::RigidGroupCount(group) > 0;
    const COLORREF color = viewerapp::RigidGroupRgb(group);
    const float on = OnValue(di->hwndItem, visible);
    const COLORREF shownFill = used ? color : Shade(color, -0.65f);
    const COLORREF fill = Mix(theme::kBarItem, shownFill, on);
    const COLORREF pressed = Mix(theme::kBarItemDown, Shade(shownFill, -0.2f), on);
    const COLORREF hiddenInk = used ? color : Shade(theme::kBarItem, 0.25f);
    const COLORREF shownInk = used ? RGB(0x2E, 0x2E, 0x35) : Shade(color, -0.25f);
    const COLORREF ink = Mix(hiddenInk, shownInk, on);
    HDC dc = di->hDC;
    const PillDraw p = DrawPill(dc, di->rcItem, static_cast<int>(di->CtlID), di->hwndItem, fill,
                                pressed, theme::kWellRound);

    wchar_t text[8];
    std::swprintf(text, 8, L"%d", group + 1);
    RECT r = p.body;
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, ink);
    HGDIOBJ oldFont = SelectObject(dc, g_smallFont);
    DrawTextW(dc, text, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, oldFont);
}

void DrawCheckBox(DRAWITEMSTRUCT* di, bool checked) {
    HDC dc = di->hDC;
    const int id = static_cast<int>(di->CtlID);
    HBRUSH back = CreateSolidBrush(Backdrop(id));
    RECT all = di->rcItem;
    FillRect(dc, &all, back);
    DeleteObject(back);

    const ButtonAnim* a = AnimOf(di->hwndItem);
    const float hover = a != nullptr ? a->hover.Value() : 0.0f;
    const float press = a != nullptr ? a->press.Value() : 0.0f;
    const float on = OnValue(di->hwndItem, checked);

    const int side = Sc(16);
    const int step = Sc(1) < 1 ? 1 : Sc(1);
    const int cy = (di->rcItem.top + di->rcItem.bottom) / 2;
    RECT box{di->rcItem.left + step, cy - side / 2, di->rcItem.left + step + side, cy + side / 2};
    const int shrink = static_cast<int>(static_cast<float>(side) * 0.05f * press + 0.5f);
    InflateRect(&box, -shrink, -shrink);
    const float boxSide = static_cast<float>(box.right - box.left);

    // 未チェックは淡い箱に1pxの縁、チェックはスレート。その間を on で溶かす。
    const COLORREF accent = Mix(theme::kAccent, Shade(theme::kAccent, 0.14f), hover);
    const COLORREF rimOff = Mix(Contrast(theme::kWell, 0.18f), Contrast(theme::kWell, 0.34f), hover);
    const COLORREF rim = Mix(rimOff, accent, on);
    const COLORREF inside = Mix(theme::kWell, accent, on);
    FillRound(dc, box, 8, rim);
    RECT inner = box;
    InflateRect(&inner, -step, -step);
    FillRound(dc, inner, 6, inside);
    if (on > 0.05f) {
        // チェックの線も階段にしたくないので GDI+ で引く。
        const COLORREF mark = Mix(inside, theme::kOnAccent, on);
        Gdiplus::Graphics graphics(dc);
        graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        Gdiplus::Pen pen(Gdiplus::Color(255, GetRValue(mark), GetGValue(mark), GetBValue(mark)),
                         boxSide * 0.13f);
        pen.SetStartCap(Gdiplus::LineCapRound);
        pen.SetEndCap(Gdiplus::LineCapRound);
        pen.SetLineJoin(Gdiplus::LineJoinRound);
        const float bx = static_cast<float>(box.left);
        const Gdiplus::PointF pts[3] = {{bx + boxSide * 0.26f, cy + boxSide * 0.02f},
                                        {bx + boxSide * 0.44f, cy + boxSide * 0.22f},
                                        {bx + boxSide * 0.76f, cy - boxSide * 0.24f}};
        graphics.DrawLines(&pen, pts, 3);
    }

    wchar_t text[128]{};
    GetWindowTextW(di->hwndItem, text, 128);
    RECT r{di->rcItem.left + step + side + Sc(8), di->rcItem.top, di->rcItem.right,
           di->rcItem.bottom};
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, theme::kInk);
    HGDIOBJ oldFont = SelectObject(dc, g_font);
    DrawTextW(dc, text, -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, oldFont);
}

// 一覧の行。選択とホバーは行の左右を少し空けた角丸の帯で見せる。
bool DrawListItem(DRAWITEMSTRUCT* di) {
    if (di->itemID == static_cast<UINT>(-1))
        return true;
    HDC dc = di->hDC;
    const bool sel = (di->itemState & ODS_SELECTED) != 0;
    RECT r = di->rcItem;
    HBRUSH back = CreateSolidBrush(theme::kCard);
    FillRect(dc, &r, back);
    DeleteObject(back);

    RECT band = r;
    InflateRect(&band, -Sc(3), 0);
    band.top += 1;
    band.bottom -= 1;
    if (sel) {
        FillRound(dc, band, 12, theme::kAccent);
    } else {
        const float hot = ListHoverValue(di->hwndItem, static_cast<int>(di->itemID));
        if (hot > 0.01f)
            FillRound(dc, band, 12, Mix(theme::kCard, Contrast(theme::kCard, 0.08f), hot));
    }

    const LRESULT len = SendMessageW(di->hwndItem, LB_GETTEXTLEN, di->itemID, 0);
    std::wstring text;
    if (len > 0 && len < 1024) {
        text.resize(static_cast<size_t>(len) + 1);
        SendMessageW(di->hwndItem, LB_GETTEXT, di->itemID,
                     reinterpret_cast<LPARAM>(&text[0]));
        text.resize(static_cast<size_t>(len));
    }
    r.left += Sc(10);
    r.right -= Sc(4);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, sel ? theme::kOnAccent : theme::kInk);
    HGDIOBJ oldFont = SelectObject(dc, g_font);
    DrawTextW(dc, text.c_str(), -1, &r,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    SelectObject(dc, oldFont);
    return true;
}

bool OnDrawItem(LPARAM lParam) {
    auto* di = reinterpret_cast<DRAWITEMSTRUCT*>(lParam);
    if (di == nullptr)
        return false;
    if (di->CtlType == ODT_LISTBOX)
        return DrawListItem(di);
    if (di->CtlType != ODT_BUTTON)
        return false;
    const int id = static_cast<int>(di->CtlID);
    if (ToolButton* button = FindToolButton(id)) {
        DrawToolButton(di, *button);
        return true;
    }
    if (id >= kIdRigidGroup0 && id < kIdRigidGroup0 + kRigidGroupCount) {
        DrawRigidGroupButton(di, id - kIdRigidGroup0);
        return true;
    }
    if (id == kIdFollowCheck) {
        DrawCheckBox(di, viewerapp::FollowModel());
        return true;
    }
    if (id == kIdPmxeBoneCheck) {
        DrawCheckBox(di, viewerapp::PmxeBoneDisplay());
        return true;
    }
    // 主な操作だけ濃い色にして、押す場所を分かりやすくする。
    DrawPushButton(di, id == kIdSendSelection || id == vmdlist::kIdLoadButton);
    return true;
}

bool OnMeasureItem(LPARAM lParam) {
    auto* mi = reinterpret_cast<MEASUREITEMSTRUCT*>(lParam);
    if (mi == nullptr || mi->CtlType != ODT_LISTBOX)
        return false;
    mi->itemHeight = Sc(19);
    return true;
}

// --- 地の塗り ---------------------------------------------------------------
void PaintBackgroundTo(HDC dc, const RECT& rc);

// 列の出し入れや幅のドラッグでは毎フレーム塗り直すので、裏の画像に描いてから
// 一度に転送する（途中の状態が見えてチラつかないように）。3Dビューの矩形は
// D3D がすぐ上書きするので転送しない（地色が一瞬見えるのを防ぐ）。
void PaintBackground(HWND parent, HDC dc) {
    RECT rc{};
    GetClientRect(parent, &rc);
    if (rc.right <= 0 || rc.bottom <= 0)
        return;
    HDC mem = CreateCompatibleDC(dc);
    HBITMAP bmp = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
    if (mem == nullptr || bmp == nullptr) {
        if (bmp != nullptr)
            DeleteObject(bmp);
        if (mem != nullptr)
            DeleteDC(mem);
        PaintBackgroundTo(dc, rc);
        return;
    }
    HGDIOBJ oldBmp = SelectObject(mem, bmp);
    PaintBackgroundTo(mem, rc);
    const int saved = SaveDC(dc);
    if (g_viewCard.right > g_viewCard.left && g_viewCard.bottom > g_viewCard.top)
        ExcludeClipRect(dc, g_viewCard.left, g_viewCard.top, g_viewCard.right, g_viewCard.bottom);
    BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    RestoreDC(dc, saved);
    SelectObject(mem, oldBmp);
    DeleteObject(bmp);
    DeleteDC(mem);
}

void PaintBackgroundTo(HDC dc, const RECT& rc) {
    if (g_pageBrush != nullptr)
        FillRect(dc, &rc, g_pageBrush);
    SetBkMode(dc, TRANSPARENT);

    // g_viewCard は D3D の転送で丸ごと覆われるので塗らない（いちばん広い）。
    // 角の丸みは PaintViewCorners が毎フレーム地色で隠して作る。
    FillRound(dc, g_topBar, theme::kCardRound, theme::kBar);
    FillRound(dc, g_bottomBar, theme::kCardRound, theme::kBar);

    // カードの下にうっすら影を落として地から浮かせる。下へずらした角丸を
    // 濃い順に2枚重ねるだけ（隙間は 8px あるので 2px までなら隣に届かない）。
    const int shadowStep = Sc(1) < 1 ? 1 : Sc(1);
    for (const Card& card : g_cards) {
        RECT soft = card.rc;
        OffsetRect(&soft, 0, shadowStep * 2);
        FillRound(dc, soft, theme::kCardRound, Shade(theme::kPage, -0.05f));
        RECT tight = card.rc;
        OffsetRect(&tight, 0, shadowStep);
        FillRound(dc, tight, theme::kCardRound, Shade(theme::kPage, -0.10f));
    }

    for (const Card& card : g_cards) {
        FillRound(dc, card.rc, theme::kCardRound, theme::kCard);
        if (card.title == nullptr)
            continue;
        RECT title{card.rc.left + Sc(16), card.rc.top + Sc(8), card.rc.right - Sc(12),
                   card.rc.top + Sc(30)};
        SetTextColor(dc, theme::kInk);
        HGDIOBJ oldFont = SelectObject(dc, g_titleFont != nullptr ? g_titleFont : g_font);
        DrawTextW(dc, card.title, -1, &title, DT_LEFT | DT_SINGLELINE | DT_VCENTER);
        SelectObject(dc, oldFont);
    }
    for (const RECT& well : g_wells)
        FillRound(dc, well, theme::kWellRound, theme::kWell);
}

COLORREF BackdropColorAt(int x, int y) {
    (void)x;
    (void)y;
    return theme::kPage;
}

void ViewFrameColors(COLORREF* outer, COLORREF* inner) {
    if (outer != nullptr)
        *outer = theme::kCard;
    if (inner != nullptr)
        *inner = theme::kAccent;
}

int ViewCornerRadius() {
    return Sc(theme::kCardRound) / 2;
}

void PaintViewCorners(HWND parent, const RECT& view) {
    if (g_pageBrush == nullptr || view.right <= view.left || view.bottom <= view.top)
        return;
    HDC dc = GetDC(parent);
    if (dc == nullptr)
        return;
    // 「矩形 － 角丸矩形」＝四隅だけの領域。そこを地色で塗る。
    HRGN corners = CreateRectRgn(view.left, view.top, view.right, view.bottom);
    const int round = Sc(theme::kCardRound);
    HRGN rounded = CreateRoundRectRgn(view.left, view.top, view.right + 1, view.bottom + 1,
                                      round, round);
    CombineRgn(corners, corners, rounded, RGN_DIFF);
    FillRgn(dc, corners, g_pageBrush);
    DeleteObject(rounded);
    DeleteObject(corners);
    ReleaseDC(parent, dc);
}

HBRUSH OnCtlColor(UINT msg, HDC dc, HWND child) {
    (void)child;
    SetBkMode(dc, OPAQUE);
    if (msg == WM_CTLCOLOREDIT) {
        SetTextColor(dc, theme::kInk);
        SetBkColor(dc, theme::kWell);
        return g_wellBrush;
    }
    if (msg == WM_CTLCOLORLISTBOX) {
        SetTextColor(dc, theme::kInk);
        SetBkColor(dc, theme::kCard);
        return g_cardBrush;
    }
    // STATIC とトラックバー。どれもカードの上に乗っている。ラベルは本文より一段淡く。
    SetTextColor(dc, theme::kInkMuted);
    SetBkColor(dc, theme::kCard);
    return g_cardBrush;
}

// --- 標準コントロールの塗り替え -----------------------------------------------
// トラックバーのつまみ、IK一覧の見出しとチェックは OS の青・白で描かれ、配色から
// 浮く。カスタムドローの返り値は WM_NOTIFY の戻り値で渡す必要があるが、本体の
// WndProc は 0 しか返さないので、親をサブクラス化してここで受ける。
namespace {

Gdiplus::Color ToGdip(COLORREF c) {
    return Gdiplus::Color(255, GetRValue(c), GetGValue(c), GetBValue(c));
}

// 角丸の四角（半径 r）のパス。
void AddRoundRect(Gdiplus::GraphicsPath& path, Gdiplus::REAL x, Gdiplus::REAL y, Gdiplus::REAL w,
                  Gdiplus::REAL h, Gdiplus::REAL r) {
    const Gdiplus::REAL d = r * 2.0f;
    path.AddArc(x, y, d, d, 180.0f, 90.0f);
    path.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    path.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    path.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
}

// オーナードローのチェック（DrawCheckBox）と同じ見た目を GDI+ だけで描く。
// GDI の塗りはアルファを 0 にしてしまうので、透過の画像にはこちらを使う。
void PaintCheckGlyph(Gdiplus::Graphics& g, Gdiplus::REAL x, Gdiplus::REAL y, Gdiplus::REAL side,
                     bool checked) {
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    const Gdiplus::REAL r = side * 0.25f;
    const Gdiplus::REAL line = side / 16.0f < 1.0f ? 1.0f : side / 16.0f;
    Gdiplus::GraphicsPath outer;
    AddRoundRect(outer, x, y, side, side, r);
    if (checked) {
        Gdiplus::SolidBrush fill(ToGdip(theme::kAccent));
        g.FillPath(&fill, &outer);
        Gdiplus::Pen pen(ToGdip(theme::kOnAccent), side * 0.13f);
        pen.SetStartCap(Gdiplus::LineCapRound);
        pen.SetEndCap(Gdiplus::LineCapRound);
        pen.SetLineJoin(Gdiplus::LineJoinRound);
        const Gdiplus::REAL cy = y + side * 0.5f;
        const Gdiplus::PointF pts[3] = {{x + side * 0.26f, cy + side * 0.02f},
                                        {x + side * 0.44f, cy + side * 0.22f},
                                        {x + side * 0.76f, cy - side * 0.24f}};
        g.DrawLines(&pen, pts, 3);
        return;
    }
    Gdiplus::SolidBrush rim(ToGdip(Contrast(theme::kWell, 0.18f)));
    g.FillPath(&rim, &outer);
    Gdiplus::GraphicsPath inner;
    AddRoundRect(inner, x + line, y + line, side - line * 2.0f, side - line * 2.0f, r - line);
    Gdiplus::SolidBrush well(ToGdip(theme::kWell));
    g.FillPath(&well, &inner);
}

// IK一覧のチェック画像（状態1=未チェック、2=チェック）を差し替える。
void ReplaceIkCheckImages() {
    HIMAGELIST old = reinterpret_cast<HIMAGELIST>(
        SendMessageW(g_ikList, LVM_GETIMAGELIST, LVSIL_STATE, 0));
    int cx = Sc(16), cy = Sc(16);
    if (old != nullptr)
        ImageList_GetIconSize(old, &cx, &cy);
    HIMAGELIST list = ImageList_Create(cx, cy, ILC_COLOR32, 2, 0);
    if (list == nullptr)
        return;
    const Gdiplus::REAL side = static_cast<Gdiplus::REAL>(Sc(14) < cx ? Sc(14) : cx);
    for (int checked = 0; checked < 2; ++checked) {
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
        bi.bmiHeader.biWidth = cx;
        bi.bmiHeader.biHeight = -cy;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        HBITMAP bmp = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (bmp == nullptr || bits == nullptr)
            continue;
        std::memset(bits, 0, static_cast<size_t>(cx) * static_cast<size_t>(cy) * 4u);
        {
            Gdiplus::Bitmap canvas(cx, cy, cx * 4, PixelFormat32bppPARGB,
                                   static_cast<BYTE*>(bits));
            Gdiplus::Graphics g(&canvas);
            PaintCheckGlyph(g, (cx - side) * 0.5f, (cy - side) * 0.5f, side, checked != 0);
        }
        ImageList_Add(list, bmp, nullptr);
        DeleteObject(bmp);
    }
    SendMessageW(g_ikList, LVM_SETIMAGELIST, LVSIL_STATE, reinterpret_cast<LPARAM>(list));
    if (old != nullptr)
        ImageList_Destroy(old);
}

// モーフのスライダー。細い溝に、つまみまでをスレートで満たし、つまみは丸。
LRESULT DrawSliderPart(NMCUSTOMDRAW* cd) {
    if (cd->dwDrawStage == CDDS_PREPAINT)
        return CDRF_NOTIFYITEMDRAW;
    if (cd->dwDrawStage != CDDS_ITEMPREPAINT)
        return CDRF_DODEFAULT;
    if (cd->dwItemSpec == TBCD_TICS)
        return CDRF_SKIPDEFAULT;

    Gdiplus::Graphics g(cd->hdc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    RECT thumb{};
    SendMessageW(cd->hdr.hwndFrom, TBM_GETTHUMBRECT, 0, reinterpret_cast<LPARAM>(&thumb));
    const Gdiplus::REAL thumbX = (thumb.left + thumb.right) * 0.5f;

    if (cd->dwItemSpec == TBCD_CHANNEL) {
        const RECT& c = cd->rc;
        const Gdiplus::REAL h = static_cast<Gdiplus::REAL>(Sc(4));
        const Gdiplus::REAL y = (c.top + c.bottom) * 0.5f - h * 0.5f;
        const Gdiplus::REAL x = static_cast<Gdiplus::REAL>(c.left);
        const Gdiplus::REAL w = static_cast<Gdiplus::REAL>(c.right - c.left);
        Gdiplus::GraphicsPath track;
        AddRoundRect(track, x, y, w, h, h * 0.5f);
        Gdiplus::SolidBrush trackBrush(ToGdip(Contrast(theme::kWell, 0.08f)));
        g.FillPath(&trackBrush, &track);
        const Gdiplus::REAL filled = thumbX - x;
        if (filled > h) {
            Gdiplus::GraphicsPath done;
            AddRoundRect(done, x, y, filled, h, h * 0.5f);
            Gdiplus::SolidBrush doneBrush(ToGdip(theme::kAccent));
            g.FillPath(&doneBrush, &done);
        }
        return CDRF_SKIPDEFAULT;
    }
    if (cd->dwItemSpec == TBCD_THUMB) {
        // つまみの矩形の外に描くと、動かしたときに跡が残る。内側に収める。
        const RECT& t = cd->rc;
        const int w = t.right - t.left;
        const int h = t.bottom - t.top;
        const Gdiplus::REAL d = static_cast<Gdiplus::REAL>((w < h ? w : h) - 1);
        const Gdiplus::REAL x = (t.left + t.right) * 0.5f - d * 0.5f;
        const Gdiplus::REAL y = (t.top + t.bottom) * 0.5f - d * 0.5f;
        Gdiplus::SolidBrush ring(ToGdip(theme::kAccent));
        g.FillEllipse(&ring, x, y, d, d);
        const Gdiplus::REAL inset = d * 0.3f;
        Gdiplus::SolidBrush dot(ToGdip(theme::kCard));
        g.FillEllipse(&dot, x + inset, y + inset, d - inset * 2.0f, d - inset * 2.0f);
        return CDRF_SKIPDEFAULT;
    }
    return CDRF_DODEFAULT;
}

// IK一覧の行。選択行は OS の青ではなくスレートで塗る。
LRESULT DrawIkRow(NMLVCUSTOMDRAW* cd) {
    if (cd->nmcd.dwDrawStage == CDDS_PREPAINT)
        return CDRF_NOTIFYITEMDRAW;
    if (cd->nmcd.dwDrawStage != CDDS_ITEMPREPAINT)
        return CDRF_DODEFAULT;
    const int row = static_cast<int>(cd->nmcd.dwItemSpec);
    const bool selected =
        (SendMessageW(g_ikList, LVM_GETITEMSTATE, static_cast<WPARAM>(row), LVIS_SELECTED) &
         LVIS_SELECTED) != 0;
    if (selected) {
        cd->nmcd.uItemState &= ~static_cast<UINT>(CDIS_SELECTED | CDIS_FOCUS);
        cd->clrText = theme::kOnAccent;
        cd->clrTextBk = theme::kAccent;
    } else {
        cd->clrText = theme::kInk;
        cd->clrTextBk = theme::kCard;
    }
    return CDRF_DODEFAULT;
}

// IK一覧の見出し。白い帯をやめ、カードの地に淡い文字と下線だけにする。
// 見出しのカスタムドローは CDDS_PREPAINT での描画省略を受け付けないので、
// 見出しの窓をサブクラス化して WM_PAINT ごと引き受ける。
void PaintIkHeader(HWND header, HDC dc) {
    RECT all{};
    GetClientRect(header, &all);
    HBRUSH back = CreateSolidBrush(theme::kCard);
    FillRect(dc, &all, back);
    DeleteObject(back);

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, theme::kInkMuted);
    HGDIOBJ oldFont = SelectObject(dc, g_font);
    const int count = static_cast<int>(SendMessageW(header, HDM_GETITEMCOUNT, 0, 0));
    for (int i = 0; i < count; ++i) {
        RECT r{};
        SendMessageW(header, HDM_GETITEMRECT, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(&r));
        wchar_t text[64]{};
        HDITEMW item{};
        item.mask = HDI_TEXT;
        item.pszText = text;
        item.cchTextMax = 64;
        SendMessageW(header, HDM_GETITEMW, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(&item));
        r.left += Sc(6);
        DrawTextW(dc, text, -1, &r,
                  DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    }
    SelectObject(dc, oldFont);

    RECT rule{all.left, all.bottom - 1, all.right, all.bottom};
    HBRUSH ruleBrush = CreateSolidBrush(Contrast(theme::kWell, 0.12f));
    FillRect(dc, &rule, ruleBrush);
    DeleteObject(ruleBrush);
}

LRESULT CALLBACK ParentSubclass(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR,
                                DWORD_PTR) {
    if (msg == WM_NOTIFY) {
        auto* hdr = reinterpret_cast<NMHDR*>(lParam);
        if (hdr != nullptr && hdr->code == NM_CUSTOMDRAW) {
            if (hdr->hwndFrom == g_morphSlider && g_morphSlider != nullptr)
                return DrawSliderPart(reinterpret_cast<NMCUSTOMDRAW*>(lParam));
            if (hdr->hwndFrom == g_ikList && g_ikList != nullptr)
                return DrawIkRow(reinterpret_cast<NMLVCUSTOMDRAW*>(lParam));
        }
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK IkHeaderSubclass(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR,
                                  DWORD_PTR) {
    if (msg == WM_ERASEBKGND)
        return 1;
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(hwnd, &ps);
        if (dc != nullptr)
            PaintIkHeader(hwnd, dc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

// --- 一覧の細いスクロールバー -------------------------------------------------
// 一覧（LISTBOX）の右に置く別の子ウィンドウ。溝と丸いつまみを描き、ドラッグと
// クリックで LB_SETTOPINDEX を送る。一覧の側はサブクラス化して、先頭行や行数が
// 変わったらバーを描き直す。ホイールも一覧のサブクラスで受けて自分で送る。
constexpr wchar_t kStripClass[] = L"MikuDanceScrollStrip";
constexpr int kStripWidth = 12; // 96dpi 基準
constexpr int kStripBar = 6;    // 溝とつまみの太さ

struct ScrollStrip {
    HWND strip;
    HWND list;
    int shownTop;
    int shownCount;
    bool hot;
    bool dragging;
    int dragOffset; // つまみの上端からつかんだ位置まで
    int wheelRest;  // 1行に満たないホイール量の持ち越し
};
std::vector<ScrollStrip> g_strips; // 一覧は3つだけ。AttachScrollStrip で先に場所を取る

ScrollStrip* StripOf(HWND hwnd) {
    for (ScrollStrip& s : g_strips)
        if (s.strip == hwnd || s.list == hwnd)
            return &s;
    return nullptr;
}

struct StripMetrics {
    RECT track;
    RECT thumb;
    int maxTop;
};

// 全部が見えているときは false（バーは何も描かない）。
bool MeasureStrip(const ScrollStrip& s, StripMetrics* m) {
    const int count = static_cast<int>(SendMessageW(s.list, LB_GETCOUNT, 0, 0));
    const int itemH = static_cast<int>(SendMessageW(s.list, LB_GETITEMHEIGHT, 0, 0));
    RECT listRc{};
    GetClientRect(s.list, &listRc);
    if (count <= 0 || itemH <= 0)
        return false;
    int visible = (listRc.bottom - listRc.top) / itemH;
    if (visible < 1)
        visible = 1;
    if (count <= visible)
        return false;
    RECT rc{};
    GetClientRect(s.strip, &rc);
    const int bar = Sc(kStripBar);
    const int x = (rc.left + rc.right) / 2 - bar / 2;
    m->track = RECT{x, rc.top + Sc(4), x + bar, rc.bottom - Sc(4)};
    const int trackH = m->track.bottom - m->track.top;
    int thumbH = trackH * visible / count;
    if (thumbH < Sc(24))
        thumbH = Sc(24);
    if (thumbH > trackH)
        thumbH = trackH;
    m->maxTop = count - visible;
    int top = static_cast<int>(SendMessageW(s.list, LB_GETTOPINDEX, 0, 0));
    if (top > m->maxTop)
        top = m->maxTop;
    const int y = m->track.top + (trackH - thumbH) * top / m->maxTop;
    m->thumb = RECT{x, y, x + bar, y + thumbH};
    return true;
}

void PaintStrip(ScrollStrip& s, HDC dc) {
    RECT rc{};
    GetClientRect(s.strip, &rc);
    // チラつかないよう裏で描いてから一度に転送する。
    HDC mem = CreateCompatibleDC(dc);
    HBITMAP bmp = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
    HGDIOBJ oldBmp = SelectObject(mem, bmp);
    HBRUSH back = CreateSolidBrush(theme::kCard);
    FillRect(mem, &rc, back);
    DeleteObject(back);
    StripMetrics m{};
    if (MeasureStrip(s, &m)) {
        FillRound(mem, m.track, kStripBar, Contrast(theme::kWell, 0.04f));
        const COLORREF thumb = (s.dragging || s.hot) ? theme::kAccent
                                                    : Contrast(theme::kWell, 0.28f);
        FillRound(mem, m.thumb, kStripBar, thumb);
    }
    BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, oldBmp);
    DeleteObject(bmp);
    DeleteDC(mem);
    s.shownTop = static_cast<int>(SendMessageW(s.list, LB_GETTOPINDEX, 0, 0));
    s.shownCount = static_cast<int>(SendMessageW(s.list, LB_GETCOUNT, 0, 0));
}

void ScrollListTo(ScrollStrip& s, int top) {
    SendMessageW(s.list, LB_SETTOPINDEX, static_cast<WPARAM>(top < 0 ? 0 : top), 0);
    InvalidateRect(s.strip, nullptr, FALSE);
}

LRESULT CALLBACK StripProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    ScrollStrip* s = StripOf(hwnd);
    if (s == nullptr)
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(hwnd, &ps);
        if (dc != nullptr)
            PaintStrip(*s, dc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN: {
        StripMetrics m{};
        if (!MeasureStrip(*s, &m))
            return 0;
        const int y = static_cast<short>(HIWORD(lParam));
        if (y >= m.thumb.top && y < m.thumb.bottom) {
            s->dragging = true;
            s->dragOffset = y - m.thumb.top;
            SetCapture(hwnd);
            InvalidateRect(hwnd, nullptr, FALSE);
        } else {
            // 溝をクリックしたら、その位置につまみの中心が来るまで送る。
            const int thumbH = m.thumb.bottom - m.thumb.top;
            const int room = (m.track.bottom - m.track.top) - thumbH;
            const int want = y - thumbH / 2 - m.track.top;
            ScrollListTo(*s, room > 0 ? (want * m.maxTop + room / 2) / room : 0);
        }
        return 0;
    }
    case WM_MOUSEMOVE: {
        if (!s->hot) {
            s->hot = true;
            TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, hwnd, 0};
            TrackMouseEvent(&tme);
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        if (s->dragging) {
            StripMetrics m{};
            if (MeasureStrip(*s, &m)) {
                const int thumbH = m.thumb.bottom - m.thumb.top;
                const int room = (m.track.bottom - m.track.top) - thumbH;
                const int y = static_cast<short>(HIWORD(lParam)) - s->dragOffset - m.track.top;
                ScrollListTo(*s, room > 0 ? (y * m.maxTop + room / 2) / room : 0);
            }
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        s->hot = false;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_LBUTTONUP:
    case WM_CAPTURECHANGED:
        if (s->dragging) {
            s->dragging = false;
            if (msg == WM_LBUTTONUP)
                ReleaseCapture();
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_MOUSEWHEEL:
        return SendMessageW(s->list, msg, wParam, lParam);
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK StripListSubclass(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR,
                                   DWORD_PTR) {
    ScrollStrip* s = StripOf(hwnd);
    if (msg == WM_MOUSEMOVE || msg == WM_MOUSELEAVE)
        ListHoverMouse(hwnd, msg, lParam);
    if (s != nullptr && msg == WM_MOUSEWHEEL) {
        // WS_VSCROLL なしの一覧はホイールで動かないので自分で送る。
        UINT lines = 3;
        SystemParametersInfoW(SPI_GETWHEELSCROLLLINES, 0, &lines, 0);
        if (lines == WHEEL_PAGESCROLL || lines == 0)
            lines = 3;
        s->wheelRest += GET_WHEEL_DELTA_WPARAM(wParam);
        const int steps = s->wheelRest / WHEEL_DELTA;
        s->wheelRest -= steps * WHEEL_DELTA;
        if (steps != 0) {
            const int top = static_cast<int>(SendMessageW(hwnd, LB_GETTOPINDEX, 0, 0));
            ScrollListTo(*s, top - steps * static_cast<int>(lines));
        }
        return 0;
    }
    const LRESULT r = DefSubclassProc(hwnd, msg, wParam, lParam);
    s = StripOf(hwnd); // 処理の間に g_strips が伸びて動いていることがある
    // 下で送る LB_GETTOPINDEX / LB_GETCOUNT もこのサブクラスを通るので、
    // その中でまた調べると無限に再入する。調べている間は素通しにする。
    static bool checking = false;
    if (s != nullptr && s->strip != nullptr && !checking) {
        checking = true;
        // キー操作・選択・項目の出し入れで先頭行が動いたらバーも追う。
        const int top = static_cast<int>(SendMessageW(hwnd, LB_GETTOPINDEX, 0, 0));
        const int count = static_cast<int>(SendMessageW(hwnd, LB_GETCOUNT, 0, 0));
        checking = false;
        if (top != s->shownTop || count != s->shownCount || msg == WM_SIZE)
            InvalidateRect(s->strip, nullptr, FALSE);
    }
    return r;
}

HWND AttachScrollStrip(HWND list) {
    if (list == nullptr)
        return nullptr;
    HWND parent = GetParent(list);
    HINSTANCE inst = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(parent, GWLP_HINSTANCE));
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    if (!GetClassInfoExW(inst, kStripClass, &wc)) {
        wc = WNDCLASSEXW{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = StripProc;
        wc.hInstance = inst;
        wc.hCursor = LoadCursorW(nullptr, reinterpret_cast<LPCWSTR>(IDC_ARROW));
        wc.lpszClassName = kStripClass;
        RegisterClassExW(&wc);
    }
    // 先に登録しておくと、作った直後の WM_PAINT からこの一覧を引ける。
    if (g_strips.capacity() < 8)
        g_strips.reserve(8);
    g_strips.push_back(ScrollStrip{nullptr, list, -1, -1, false, false, 0, 0});
    HWND strip = CreateWindowExW(0, kStripClass, L"", WS_CHILD | WS_VISIBLE, 0, 0, 1, 1, parent,
                                 nullptr, inst, nullptr);
    g_strips.back().strip = strip;
    SetWindowSubclass(list, StripListSubclass, 2, 0);
    return strip;
}

void PlaceListWithStrip(HWND list, int x, int y, int w, int cy) {
    ScrollStrip* s = StripOf(list);
    if (s == nullptr || s->strip == nullptr) {
        Place(list, x, y, w, cy);
        return;
    }
    const int sw = Sc(kStripWidth);
    Place(list, x, y, w - sw, cy);
    Place(s->strip, x + w - sw, y, sw, cy);
    InvalidateRect(s->strip, nullptr, FALSE);
}

void ShowListWithStrip(HWND list, bool show) {
    if (list != nullptr)
        ShowWindow(list, show ? SW_SHOWNA : SW_HIDE);
    if (ScrollStrip* s = StripOf(list); s != nullptr && s->strip != nullptr)
        ShowWindow(s->strip, show ? SW_SHOWNA : SW_HIDE);
}

} // namespace

void RefreshToolBar() {
    // 状態が変わったボタンだけ描き直す。角丸をアンチエイリアスにしたぶん
    // 1個あたりの塗りが重くなったので、21個まとめて無効化すると体感で分かる。
    const auto refresh = [](ToolButton& b) {
        if (b.hwnd == nullptr || ToolButtonActive(b.id) == b.shownActive)
            return;
        InvalidateRect(b.hwnd, nullptr, FALSE);
    };
    for (ToolButton& b : g_toolButtons)
        refresh(b);
    for (ToolButton& b : g_bottomButtons)
        refresh(b);
}

void RefreshRigidGroups() {
    for (HWND button : g_rigidGroupButtons) {
        if (button != nullptr)
            InvalidateRect(button, nullptr, FALSE);
    }
}

// --- 配色の切り替え ---------------------------------------------------------
// 選んだ配色は %APPDATA%\MikuDanceViewer\palette.txt に1語（kPalettes の key）で覚える。
namespace {

void PaletteFilePath(wchar_t* out, size_t cap) {
    wchar_t appdata[MAX_PATH]{};
    const DWORD n = GetEnvironmentVariableW(L"APPDATA", appdata, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) {
        out[0] = 0;
        return;
    }
    swprintf_s(out, cap, L"%s\\MikuDanceViewer", appdata);
    CreateDirectoryW(out, nullptr);
    swprintf_s(out, cap, L"%s\\MikuDanceViewer\\palette.txt", appdata);
}

int LoadPaletteChoice() {
    wchar_t path[MAX_PATH]{};
    PaletteFilePath(path, MAX_PATH);
    FILE* f = nullptr;
    if (path[0] == 0 || _wfopen_s(&f, path, L"rt") != 0 || f == nullptr)
        return 0;
    char word[64]{};
    const bool got = std::fgets(word, sizeof(word), f) != nullptr;
    std::fclose(f);
    if (!got)
        return 0;
    word[std::strcspn(word, "\r\n ")] = 0;
    for (int i = 0; i < theme::kPaletteCount; ++i)
        if (std::strcmp(word, theme::kPalettes[i].key) == 0)
            return i;
    return 0;
}

void SavePaletteChoice() {
    wchar_t path[MAX_PATH]{};
    PaletteFilePath(path, MAX_PATH);
    FILE* f = nullptr;
    if (path[0] == 0 || _wfopen_s(&f, path, L"wt") != 0 || f == nullptr)
        return;
    std::fprintf(f, "%s\n", theme::gBase.key);
    std::fclose(f);
}

void CreateThemeBrushes() {
    for (HBRUSH* b : {&g_pageBrush, &g_cardBrush, &g_wellBrush, &g_barBrush}) {
        if (*b != nullptr)
            DeleteObject(*b);
    }
    g_pageBrush = CreateSolidBrush(theme::kPage);
    g_cardBrush = CreateSolidBrush(theme::kCard);
    g_wellBrush = CreateSolidBrush(theme::kWell);
    g_barBrush = CreateSolidBrush(theme::kBar);
}

// IK一覧は ListView なので地の色を自分で持っている。配色が変わったら合わせ直す。
// チェックの画像も同じ色で作る。
COLORREF g_ikShownCard = CLR_INVALID;

// トラックバーは描いた絵を内部に持っていて、親が無効化しただけでは描き直さない。
// 範囲を設定し直すと絵を作り直すので、色が変わったときにそうする。
COLORREF g_sliderShownCard = CLR_INVALID;

void SyncSliderColors(bool force) {
    if (g_morphSlider == nullptr)
        return;
    if (!force && theme::kCard == g_sliderShownCard)
        return;
    g_sliderShownCard = theme::kCard;
    const LRESULT maxPos = SendMessageW(g_morphSlider, TBM_GETRANGEMAX, 0, 0);
    SendMessageW(g_morphSlider, TBM_SETRANGEMAX, TRUE, maxPos);
    InvalidateRect(g_morphSlider, nullptr, TRUE);
}

void SyncIkColors(bool force) {
    SyncSliderColors(force);
    if (g_ikList == nullptr)
        return;
    if (!force && theme::kCard == g_ikShownCard)
        return;
    g_ikShownCard = theme::kCard;
    ListView_SetBkColor(g_ikList, theme::kCard);
    ListView_SetTextBkColor(g_ikList, theme::kCard);
    ListView_SetTextColor(g_ikList, theme::kInk);
    ReplaceIkCheckImages();
    InvalidateRect(g_ikList, nullptr, TRUE);
}

} // namespace

void ApplyPalette(int index, bool save); // 定義は「カードの配置」の節のあと
void ShowPaletteMenu(HWND button);


bool Create(HWND parent, HINSTANCE instance) {
    INITCOMMONCONTROLSEX icc{};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_TREEVIEW_CLASSES | ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES |
                ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);

    // プロセスは DPI 対応なので、文字も実ピクセルの大きさで作る。
    // 引き伸ばされないぶん ClearType がそのまま効く。
    if (HDC dc = GetDC(parent)) {
        const int dpi = GetDeviceCaps(dc, LOGPIXELSY);
        if (dpi > 0)
            g_dpi = dpi;
        ReleaseDC(parent, dc);
    }
    Gdiplus::GdiplusStartupInput gdiplusInput;
    Gdiplus::GdiplusStartup(&g_gdiplusToken, &gdiplusInput, nullptr);

    g_smallFont = CreateFontW(-Sc(10), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                              OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                              DEFAULT_PITCH | FF_DONTCARE, L"Meiryo UI");
    g_font = CreateFontW(-Sc(12), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                         OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                         VARIABLE_PITCH | FF_DONTCARE, L"Meiryo UI");
    g_titleFont = CreateFontW(-Sc(13), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                              OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                              VARIABLE_PITCH | FF_DONTCARE, L"Meiryo UI");
    // 前回選んだテーマで始める（ブラシと色はここで決まる）。
    theme::Use(LoadPaletteChoice());
    CreateThemeBrushes();

    // 右パネルは親のクライアントに直接子を置くだけにする（別ウィンドウにしない）
    g_panel = parent;
    ThemeTitleBar(parent);
    // 地を塗るときに子コントロールの上を塗らない（塗ってから子が描き直すとチラつく）。
    SetWindowLongPtrW(parent, GWL_STYLE, GetWindowLongPtrW(parent, GWL_STYLE) | WS_CLIPCHILDREN);

    // グループ枠（BS_GROUPBOX）は角が立つので作らない。代わりに親が角丸の
    // カードを描き、その見出しも一緒に出す（PaintBackground）。
    // 階層ではなく通し番号順の一覧。640本あるので探すのは番号と名前で足りる。
    g_boneList = MakeChild(L"LISTBOX", L"",
                           LBS_NOTIFY | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS |
                               LBS_NOINTEGRALHEIGHT,
                           kIdBoneList, parent);
    AttachScrollStrip(g_boneList);

    g_boneReadout = MakeChild(L"STATIC", L"ボーン未選択", 0, kIdBoneReadout, parent);
    g_labelMove = MakeChild(L"STATIC", L"移動", 0, kIdLabelMove, parent);
    g_labelRot = MakeChild(L"STATIC", L"回転", 0, kIdLabelRot, parent);
    // WS_TABSTOP + メッセージループの IsDialogMessageW で Tab 移動できる。
    // 枠（WS_EX_CLIENTEDGE）は角丸にできないので付けず、親が角丸の受け皿を描く。
    for (int c = 0; c < 3; ++c) {
        g_posEdit[c] = MakeChild(L"EDIT", L"-----", ES_AUTOHSCROLL | ES_RIGHT | WS_TABSTOP,
                                 kIdPosX + c, parent);
        g_rotEdit[c] = MakeChild(L"EDIT", L"-----", ES_AUTOHSCROLL | ES_RIGHT | WS_TABSTOP,
                                 kIdRotX + c, parent);
    }
    g_labelFrame = MakeChild(L"STATIC", L"フレーム", 0, kIdLabelFrame, parent);
    g_frameEdit = MakeChild(L"EDIT", L"0", ES_AUTOHSCROLL | ES_RIGHT | ES_NUMBER | WS_TABSTOP,
                            kIdFrameEdit, parent);
    g_rewindButton = MakeChild(L"BUTTON", L"先頭へ", BS_OWNERDRAW, kIdRewindButton, parent);

    // ビューでの左ドラッグの役割。右ドラッグ=平行移動、中ドラッグ=視点回転は
    // どのモードでも効くので、ここは左ドラッグだけの切り替え。
    g_sendSelButton =
        MakeChild(L"BUTTON", L"選択をBlenderへ", BS_OWNERDRAW, kIdSendSelection, parent);
    g_clearSelButton = MakeChild(L"BUTTON", L"選択解除", BS_OWNERDRAW, kIdClearSelection, parent);

    CreateToolBar(parent);
    vmdlist::CreateControls(parent);
    CreateDockGrips(parent);
    LoadDock();
    // チェックもオーナードローなので、状態は BM_GETCHECK ではなく
    // viewerapp 側の値をそのまま見る。
    g_pmxeBoneCheck =
        MakeChild(L"BUTTON", L"ボーンを間引く", BS_OWNERDRAW, kIdPmxeBoneCheck, parent);
    g_followCheck = MakeChild(L"BUTTON", L"モデルを追う", BS_OWNERDRAW, kIdFollowCheck, parent);

    g_ikList = MakeChild(WC_LISTVIEWW, L"", LVS_REPORT | LVS_SINGLESEL, kIdIkList, parent);
    ListView_SetExtendedListViewStyle(g_ikList, LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT);
    ListView_SetBkColor(g_ikList, theme::kCard);
    ListView_SetTextBkColor(g_ikList, theme::kCard);
    ListView_SetTextColor(g_ikList, theme::kInk);
    // ListView_* / TreeView_* マクロは UNICODE 未定義だと A 版に解決されるので、
    // ワイド文字列を渡すためにメッセージを直接送る。
    LVCOLUMNW col{};
    col.mask = LVCF_TEXT | LVCF_WIDTH;
    col.cx = Sc(220);
    col.pszText = const_cast<wchar_t*>(L"IKボーン");
    SendMessageW(g_ikList, LVM_INSERTCOLUMNW, 0, reinterpret_cast<LPARAM>(&col));
    col.cx = Sc(70);
    col.pszText = const_cast<wchar_t*>(L"Loop");
    SendMessageW(g_ikList, LVM_INSERTCOLUMNW, 1, reinterpret_cast<LPARAM>(&col));
    col.cx = Sc(80);
    col.pszText = const_cast<wchar_t*>(L"角度");
    SendMessageW(g_ikList, LVM_INSERTCOLUMNW, 2, reinterpret_cast<LPARAM>(&col));
    // チェックと見出しを配色に合わせる（ParentSubclass / IkHeaderSubclass の説明を参照）。
    ReplaceIkCheckImages();
    if (HWND header = reinterpret_cast<HWND>(SendMessageW(g_ikList, LVM_GETHEADER, 0, 0)))
        SetWindowSubclass(header, IkHeaderSubclass, 1, 0);

    g_morphList = MakeChild(L"LISTBOX", L"",
                            LBS_NOTIFY | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS |
                                LBS_NOINTEGRALHEIGHT,
                            kIdMorphList, parent);
    AttachScrollStrip(g_morphList);
    g_morphSlider = MakeChild(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS, kIdMorphSlider, parent);
    SendMessageW(g_morphSlider, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
    SetWindowSubclass(parent, ParentSubclass, 1, 0);
    MakeChild(L"BUTTON", L"0", BS_OWNERDRAW, kIdMorph0, parent);
    MakeChild(L"BUTTON", L"0.5", BS_OWNERDRAW, kIdMorphHalf, parent);
    MakeChild(L"BUTTON", L"1", BS_OWNERDRAW, kIdMorph1, parent);
    g_labelInterval = MakeChild(L"STATIC", L"間隔", 0, kIdLabelInterval, parent);
    g_morphInterval =
        MakeChild(L"EDIT", L"1.0", ES_AUTOHSCROLL | ES_RIGHT | WS_TABSTOP, kIdMorphInterval, parent);
    g_labelSeconds = MakeChild(L"STATIC", L"秒", 0, kIdLabelSeconds, parent);
    g_morphPlay = MakeChild(L"BUTTON", L"順に再生", BS_OWNERDRAW, kIdMorphPlay, parent);

    // ホバー・押下・オンオフの動き。ボタンが全部そろってから付ける。
    AttachButtonAnims(parent);

    (void)instance;
    return g_boneList != nullptr && g_ikList != nullptr && g_morphList != nullptr;
}

void Destroy() {
    for (HFONT* f : {&g_smallFont, &g_font, &g_titleFont}) {
        if (*f != nullptr) {
            DeleteObject(*f);
            *f = nullptr;
        }
    }
    for (HBRUSH* b : {&g_pageBrush, &g_cardBrush, &g_wellBrush, &g_barBrush}) {
        if (*b != nullptr) {
            DeleteObject(*b);
            *b = nullptr;
        }
    }
    if (g_gdiplusToken != 0) {
        Gdiplus::GdiplusShutdown(g_gdiplusToken);
        g_gdiplusToken = 0;
    }
}

// --- カードの配置（ドッキング） -------------------------------------------------
// 3Dビューの左右に列を1本ずつ持ち、カード（ボーン／制御／IK／モーフ／VMDリスト）を
// 縦に積む。カードの見出しをつかんで窓の左半分か右半分へ落とすと、その側の列の、
// 落とした高さの位置に入る。列が空になればその側の列は消えて 3Dビューが広がる。
// 列の幅は 3Dビューとのすき間の取っ手で変える。並び・幅・VMDリストの表示は
// %APPDATA%\MikuDanceViewer\dock.txt に覚える。
namespace {

enum class Pane { Bone = 0, Control, Ik, Morph, Vmd };
constexpr int kPaneCount = 5;
constexpr int kLeft = 0;
constexpr int kRight = 1;

struct PaneInfo {
    const wchar_t* title;
    const char* key;  // dock.txt での名前
    int fixedHeight;  // 0 なら伸び縮みする（96dpi 基準）
    int weight;       // 伸び縮みするカードどうしの高さの取り分
    int minHeight;    // 96dpi 基準
    int minWidth;     // 96dpi 基準。中身が重ならない幅
};
// 制御とモーフは幅が kNarrowPane を切ると行を折り返す（その分だけ高くなる）。
constexpr int kNarrowPane = 380;
constexpr int kMinPaneWidth = 240;
constexpr PaneInfo kPanes[kPaneCount] = {
    {L"ボーン", "bone", 0, 34, 120, kMinPaneWidth},
    {L"制御 (Control)", "control", 196, 0, 196, kMinPaneWidth},
    {L"IKシステム", "ik", 0, 26, 110, kMinPaneWidth},
    {L"モーフ", "morph", 0, 40, 170, kMinPaneWidth},
    {L"VMDリスト", "vmd", 0, 60, 340, kMinPaneWidth},
};

bool NarrowPane(int widthPx) {
    return widthPx < Sc(kNarrowPane);
}

// 制御カードの高さ（実ピクセル）。細いときは2行ふえる。
int ControlHeight(int widthPx) {
    return Sc(NarrowPane(widthPx) ? 266 : 196);
}

const PaneInfo& Info(Pane p) {
    return kPanes[static_cast<int>(p)];
}

// 各列のカードを上から順に。
std::vector<Pane> g_stack[2] = {{Pane::Vmd}, {Pane::Bone, Pane::Control, Pane::Ik, Pane::Morph}};
int g_sideWidth[2] = {kPanelWidth, kPanelWidth}; // 96dpi 基準
bool g_vmdShown = false;
// VMDリストの出し入れ。0=隠れている、1=出ている。途中は滑り込み／縮み込み中。
anim::Tween g_vmdSlide;
anim::Tween g_hintFade; // ドラッグの目印のフェードイン
HWND g_dockParent = nullptr;
HWND g_paneGrips[kPaneCount]{}; // Pane の値で引く
HWND g_sideSplitters[2]{};      // kLeft / kRight
HWND g_dockHint = nullptr;      // ドラッグ中の落とし先の目印（半透明の窓）

// 出し入れの途中も「出ている」と数える（縮みながら消えていくため）。
bool PaneShown(Pane p) {
    return p != Pane::Vmd || g_vmdShown || g_vmdSlide.Value() > 0.001f;
}

float VmdSlide() {
    return g_vmdSlide.Value();
}

bool VmdSliding() {
    return g_vmdSlide.pending;
}

bool VmdColumnShown() {
    return g_vmdShown;
}

bool IsDockGrip(HWND hwnd) {
    if (hwnd == nullptr)
        return false;
    for (HWND g : g_paneGrips)
        if (g == hwnd)
            return true;
    return false;
}

bool IsDockSplitter(HWND hwnd) {
    return hwnd != nullptr && (hwnd == g_sideSplitters[kLeft] || hwnd == g_sideSplitters[kRight]);
}

bool AnyShown(const std::vector<Pane>& stack) {
    for (Pane p : stack)
        if (PaneShown(p))
            return true;
    return false;
}

// その列に今いるカードが重ならない最小の幅（96dpi 基準）。
int SideMinWidth(const std::vector<Pane>& stack) {
    int w = kMinPaneWidth;
    for (Pane p : stack)
        if (PaneShown(p) && Info(p).minWidth > w)
            w = Info(p).minWidth;
    return w;
}

struct DockRects {
    RECT pane[kPaneCount]; // 出していないカードは空
    RECT column[2];
    bool hasColumn[2];
    RECT view;
};

// 列の中でカードを縦に積む。固定の高さのカードを先に取り、残りを取り分で分ける。
void StackPanes(const std::vector<Pane>& stack, const RECT& col, RECT* out) {
    const int gap = Sc(8);
    const int colW = col.right - col.left;
    const auto fixedHeight = [colW](Pane p) {
        if (p == Pane::Control)
            return ControlHeight(colW);
        return Sc(Info(p).fixedHeight);
    };
    // 出し入れ中の VMDリストは、取り分も最小の高さも間のすき間も slide 倍にする。
    const auto scale = [](Pane p) { return p == Pane::Vmd ? VmdSlide() : 1.0f; };
    int fixed = 0, count = 0;
    float weights = 0.0f, gaps = 0.0f;
    for (Pane p : stack) {
        if (!PaneShown(p))
            continue;
        if (count > 0)
            gaps += static_cast<float>(gap) * scale(p);
        ++count;
        if (Info(p).fixedHeight > 0)
            fixed += fixedHeight(p);
        else
            weights += static_cast<float>(Info(p).weight) * scale(p);
    }
    if (count == 0)
        return;
    const float rest = static_cast<float>((col.bottom - col.top) - fixed) - gaps;
    float y = static_cast<float>(col.top);
    bool first = true;
    for (Pane p : stack) {
        if (!PaneShown(p))
            continue;
        if (!first)
            y += static_cast<float>(gap) * scale(p);
        first = false;
        float h = 0.0f;
        if (Info(p).fixedHeight > 0)
            h = static_cast<float>(fixedHeight(p));
        else if (weights > 0.0f)
            h = rest * static_cast<float>(Info(p).weight) * scale(p) / weights;
        const float minH = static_cast<float>(Sc(Info(p).minHeight)) * scale(p);
        if (Info(p).fixedHeight == 0 && h < minH)
            h = minH;
        const int top = static_cast<int>(y + 0.5f);
        out[static_cast<int>(p)] = RECT{col.left, top, col.right, static_cast<int>(y + h + 0.5f)};
        y += h;
    }
}

DockRects ComputeDocks(const std::vector<Pane>* stacks, const RECT& rc, int top, int bottom) {
    const int margin = Sc(8);
    const int gap = Sc(8);
    DockRects out{};
    int viewLeft = rc.left + margin;
    int viewRight = rc.right - margin;
    for (int side = kLeft; side <= kRight; ++side) {
        if (!AnyShown(stacks[side]))
            continue;
        const int min = SideMinWidth(stacks[side]);
        const int w = Sc(g_sideWidth[side] > min ? g_sideWidth[side] : min);
        out.hasColumn[side] = true;
        // VMDリストだけの列は、窓の端から滑り込む（3Dビューの端も一緒に動く）。
        bool onlyVmd = true;
        for (Pane p : stacks[side])
            if (p != Pane::Vmd && PaneShown(p))
                onlyVmd = false;
        const int slide = onlyVmd ? static_cast<int>((1.0f - VmdSlide()) *
                                                         static_cast<float>(w + margin + gap) +
                                                     0.5f)
                                  : 0;
        if (side == kLeft) {
            out.column[side] =
                RECT{rc.left + margin - slide, top, rc.left + margin + w - slide, bottom};
            viewLeft = out.column[side].right + gap;
            if (viewLeft < rc.left + margin)
                viewLeft = rc.left + margin;
        } else {
            out.column[side] =
                RECT{rc.right - margin - w + slide, top, rc.right - margin + slide, bottom};
            viewRight = out.column[side].left - gap;
            if (viewRight > rc.right - margin)
                viewRight = rc.right - margin;
        }
        StackPanes(stacks[side], out.column[side], out.pane);
    }
    out.view = RECT{viewLeft, top, viewRight, bottom};
    return out;
}

void RemovePane(std::vector<Pane>& v, Pane p) {
    v.erase(std::remove(v.begin(), v.end(), p), v.end());
}

// カード p をクライアント座標 pt に落としたときの並び。
void ProposeDrop(Pane p, POINT pt, const RECT& rc, int top, int bottom, std::vector<Pane>* out) {
    out[kLeft] = g_stack[kLeft];
    out[kRight] = g_stack[kRight];
    RemovePane(out[kLeft], p);
    RemovePane(out[kRight], p);
    const int side = pt.x < (rc.left + rc.right) / 2 ? kLeft : kRight;
    const DockRects now = ComputeDocks(out, rc, top, bottom);
    // 落とした高さより下に中心があるカードの手前に入れる。
    std::vector<Pane>& stack = out[side];
    size_t at = stack.size();
    for (size_t i = 0; i < stack.size(); ++i) {
        if (!PaneShown(stack[i]))
            continue;
        const RECT& r = now.pane[static_cast<int>(stack[i])];
        if (pt.y < (r.top + r.bottom) / 2) {
            at = i;
            break;
        }
    }
    stack.insert(stack.begin() + static_cast<std::ptrdiff_t>(at), p);
}

void DockFilePath(wchar_t* out, size_t cap) {
    wchar_t appdata[MAX_PATH]{};
    const DWORD n = GetEnvironmentVariableW(L"APPDATA", appdata, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) {
        out[0] = 0;
        return;
    }
    swprintf_s(out, cap, L"%s\\MikuDanceViewer", appdata);
    CreateDirectoryW(out, nullptr);
    swprintf_s(out, cap, L"%s\\MikuDanceViewer\\dock.txt", appdata);
}

void SaveDock() {
    wchar_t path[MAX_PATH]{};
    DockFilePath(path, MAX_PATH);
    if (path[0] == 0)
        return;
    FILE* f = nullptr;
    if (_wfopen_s(&f, path, L"wt") != 0 || f == nullptr)
        return;
    const char* names[2] = {"left", "right"};
    for (int side = kLeft; side <= kRight; ++side) {
        std::fprintf(f, "%s=", names[side]);
        for (size_t i = 0; i < g_stack[side].size(); ++i)
            std::fprintf(f, "%s%s", i > 0 ? "," : "", Info(g_stack[side][i]).key);
        std::fprintf(f, "\n");
    }
    std::fprintf(f, "vmd=%d\n", g_vmdShown ? 1 : 0);
    std::fprintf(f, "leftw=%d\n", g_sideWidth[kLeft]);
    std::fprintf(f, "rightw=%d\n", g_sideWidth[kRight]);
    std::fclose(f);
}

// "bone,control,..." を読む。前の版の "panel" はボーン〜モーフの4枚に読み替える。
void ParseStack(const char* text, std::vector<Pane>* out) {
    const char* p = text;
    while (*p != '\0' && *p != '\n' && *p != '\r') {
        const char* end = p;
        while (*end != '\0' && *end != ',' && *end != '\n' && *end != '\r')
            ++end;
        const size_t len = static_cast<size_t>(end - p);
        if (len == 5 && std::strncmp(p, "panel", 5) == 0) {
            for (Pane q : {Pane::Bone, Pane::Control, Pane::Ik, Pane::Morph})
                out->push_back(q);
        } else {
            for (int i = 0; i < kPaneCount; ++i) {
                if (std::strlen(kPanes[i].key) == len && std::strncmp(p, kPanes[i].key, len) == 0)
                    out->push_back(static_cast<Pane>(i));
            }
        }
        p = *end == ',' ? end + 1 : end;
    }
}

// 壊れた内容なら既定のまま（どのカードもちょうど1回ずつ出てくるときだけ採る）。
void LoadDock() {
    wchar_t path[MAX_PATH]{};
    DockFilePath(path, MAX_PATH);
    if (path[0] == 0)
        return;
    FILE* f = nullptr;
    if (_wfopen_s(&f, path, L"rt") != 0 || f == nullptr)
        return;
    std::vector<Pane> stacks[2];
    bool shown = g_vmdShown;
    int widths[2] = {g_sideWidth[kLeft], g_sideWidth[kRight]};
    char line[256];
    while (std::fgets(line, sizeof(line), f) != nullptr) {
        if (std::strncmp(line, "left=", 5) == 0)
            ParseStack(line + 5, &stacks[kLeft]);
        else if (std::strncmp(line, "right=", 6) == 0)
            ParseStack(line + 6, &stacks[kRight]);
        else if (std::strncmp(line, "vmd=", 4) == 0)
            shown = line[4] == '1';
        else if (std::strncmp(line, "leftw=", 6) == 0)
            widths[kLeft] = std::atoi(line + 6);
        else if (std::strncmp(line, "rightw=", 7) == 0)
            widths[kRight] = std::atoi(line + 7);
    }
    std::fclose(f);
    int seen[kPaneCount]{};
    for (const std::vector<Pane>& s : stacks)
        for (Pane p : s)
            ++seen[static_cast<int>(p)];
    for (int i = 0; i < kPaneCount; ++i)
        if (seen[i] != 1)
            return;
    g_stack[kLeft] = stacks[kLeft];
    g_stack[kRight] = stacks[kRight];
    g_vmdShown = shown;
    g_vmdSlide.Snap(shown ? 1.0f : 0.0f);
    for (int side = kLeft; side <= kRight; ++side)
        if (widths[side] >= kMinPaneWidth && widths[side] <= 4000)
            g_sideWidth[side] = widths[side];
}

// 本体の WM_SIZE がレイアウトとビューポートの更新をまとめて行うので、それを呼ぶ。
void RelayoutDocks() {
    if (g_dockParent == nullptr)
        return;
    RECT rc{};
    GetClientRect(g_dockParent, &rc);
    SendMessageW(g_dockParent, WM_SIZE, SIZE_RESTORED, MAKELPARAM(rc.right, rc.bottom));
    InvalidateRect(g_dockParent, nullptr, TRUE);
}

void ToggleVmdColumn() {
    g_vmdShown = !g_vmdShown;
    // 出すときは減速しながら入り、しまうときは加速しながら出ていく。
    if (g_vmdShown)
        g_vmdSlide.Go(1.0f, 220, anim::Ease::Out);
    else
        g_vmdSlide.Go(0.0f, 180, anim::Ease::In);
    SaveDock();
    RelayoutDocks();
    if (ToolButton* b = FindToolButton(kIdMotionList); b != nullptr && b->hwnd != nullptr)
        InvalidateRect(b->hwnd, nullptr, FALSE);
}

// 列の上下の範囲（Layout と同じ計算）。
void ColumnSpan(const RECT& rc, int* top, int* bottom) {
    const int margin = Sc(8);
    const int gap = Sc(8);
    const int barH = Sc(kToolBarHeight);
    *top = rc.top + margin + barH + gap;
    *bottom = rc.bottom - margin - barH - gap;
}

// --- 見出しのつかみ -------------------------------------------------------------
constexpr wchar_t kGripClass[] = L"MikuDanceDockGrip";
constexpr wchar_t kHintClass[] = L"MikuDanceDockHint";

struct GripState {
    bool hot = false;
    bool pressed = false;
    bool dragging = false;
    POINT down{};
};
GripState g_grip[kPaneCount];

Pane GripPane(HWND hwnd) {
    for (int i = 0; i < kPaneCount; ++i)
        if (g_paneGrips[i] == hwnd)
            return static_cast<Pane>(i);
    return Pane::Bone;
}

void PaintGrip(HWND hwnd, HDC dc) {
    const Pane p = GripPane(hwnd);
    const GripState& st = g_grip[static_cast<int>(p)];
    RECT rc{};
    GetClientRect(hwnd, &rc);
    HBRUSH back = CreateSolidBrush(theme::kCard);
    FillRect(dc, &rc, back);
    DeleteObject(back);

    // 見出しの文字はカードの見出し（PaintBackground）とちょうど重なる位置に描く。
    // つかみの窓はカードの上端から 2px 下に置いてある。
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, theme::kInk);
    HGDIOBJ oldFont = SelectObject(dc, g_titleFont != nullptr ? g_titleFont : g_font);
    RECT title{Sc(6), Sc(6), rc.right - Sc(30), Sc(28)};
    DrawTextW(dc, Info(p).title, -1, &title, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
    SelectObject(dc, oldFont);

    // 右端に 2×3 の点。つかめる場所の印。
    Gdiplus::Graphics g(dc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    const COLORREF ink = (st.hot || st.dragging) ? theme::kAccent : Contrast(theme::kWell, 0.30f);
    Gdiplus::SolidBrush dot(Gdiplus::Color(255, GetRValue(ink), GetGValue(ink), GetBValue(ink)));
    const Gdiplus::REAL r = static_cast<Gdiplus::REAL>(Sc(2));
    const Gdiplus::REAL step = static_cast<Gdiplus::REAL>(Sc(5));
    const Gdiplus::REAL cx = static_cast<Gdiplus::REAL>(rc.right - Sc(14));
    const Gdiplus::REAL cy = static_cast<Gdiplus::REAL>((rc.top + rc.bottom) / 2);
    for (int col = 0; col < 2; ++col) {
        for (int row = -1; row <= 1; ++row) {
            const Gdiplus::REAL x = cx + (col - 0.5f) * step;
            const Gdiplus::REAL y = cy + row * step;
            g.FillEllipse(&dot, x - r, y - r, r * 2.0f, r * 2.0f);
        }
    }
}

void ShowHint(const RECT& client) {
    if (g_dockHint == nullptr)
        return;
    if (!IsWindowVisible(g_dockHint)) {
        g_hintFade.Snap(0.0f);
        SetLayeredWindowAttributes(g_dockHint, 0, 0, LWA_ALPHA);
        g_hintFade.Go(1.0f, 150);
    }
    POINT tl{client.left, client.top};
    ClientToScreen(g_dockParent, &tl);
    SetWindowPos(g_dockHint, nullptr, tl.x, tl.y, client.right - client.left,
                 client.bottom - client.top, SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void UpdateDrag(Pane p, POINT client) {
    RECT rc{};
    GetClientRect(g_dockParent, &rc);
    int top = 0, bottom = 0;
    ColumnSpan(rc, &top, &bottom);
    std::vector<Pane> stacks[2];
    ProposeDrop(p, client, rc, top, bottom, stacks);
    ShowHint(ComputeDocks(stacks, rc, top, bottom).pane[static_cast<int>(p)]);
}

void FinishDrag(Pane p, POINT client) {
    if (g_dockHint != nullptr)
        ShowWindow(g_dockHint, SW_HIDE);
    RECT rc{};
    GetClientRect(g_dockParent, &rc);
    int top = 0, bottom = 0;
    ColumnSpan(rc, &top, &bottom);
    std::vector<Pane> stacks[2];
    ProposeDrop(p, client, rc, top, bottom, stacks);
    if (stacks[kLeft] == g_stack[kLeft] && stacks[kRight] == g_stack[kRight])
        return;
    g_stack[kLeft] = stacks[kLeft];
    g_stack[kRight] = stacks[kRight];
    SaveDock();
    RelayoutDocks();
}

LRESULT CALLBACK GripProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    const Pane p = GripPane(hwnd);
    GripState& st = g_grip[static_cast<int>(p)];
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(hwnd, &ps);
        if (dc != nullptr)
            PaintGrip(hwnd, dc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_SETCURSOR:
        SetCursor(LoadCursorW(nullptr, reinterpret_cast<LPCWSTR>(IDC_SIZEALL)));
        return TRUE;
    case WM_LBUTTONDOWN:
        st.pressed = true;
        st.down = POINT{static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam))};
        SetCapture(hwnd);
        return 0;
    case WM_MOUSEMOVE: {
        if (!st.hot) {
            st.hot = true;
            TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, hwnd, 0};
            TrackMouseEvent(&tme);
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        if (!st.pressed)
            return 0;
        POINT pt{static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam))};
        if (!st.dragging && (std::abs(pt.x - st.down.x) > GetSystemMetrics(SM_CXDRAG) ||
                             std::abs(pt.y - st.down.y) > GetSystemMetrics(SM_CYDRAG))) {
            st.dragging = true;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        if (st.dragging) {
            MapWindowPoints(hwnd, g_dockParent, &pt, 1);
            UpdateDrag(p, pt);
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        st.hot = false;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_LBUTTONUP: {
        const bool wasDragging = st.dragging;
        st.pressed = false;
        st.dragging = false;
        ReleaseCapture();
        InvalidateRect(hwnd, nullptr, FALSE);
        if (wasDragging) {
            POINT pt{static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam))};
            MapWindowPoints(hwnd, g_dockParent, &pt, 1);
            FinishDrag(p, pt);
        }
        return 0;
    }
    case WM_CAPTURECHANGED:
        // Esc や他の窓に取られたらやめる（並びは変えない）。
        if (st.dragging && g_dockHint != nullptr)
            ShowWindow(g_dockHint, SW_HIDE);
        st.pressed = false;
        st.dragging = false;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE && st.dragging)
            ReleaseCapture();
        return 0;
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void CreateDockGrips(HWND parent) {
    g_dockParent = parent;
    HINSTANCE inst = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(parent, GWLP_HINSTANCE));
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = GripProc;
    wc.hInstance = inst;
    wc.lpszClassName = kGripClass;
    RegisterClassExW(&wc);
    WNDCLASSEXW hint{};
    hint.cbSize = sizeof(hint);
    hint.lpfnWndProc = DefWindowProcW;
    hint.hInstance = inst;
    hint.hbrBackground = CreateSolidBrush(theme::kAccent); // 終了時に OS が片づける
    hint.lpszClassName = kHintClass;
    RegisterClassExW(&hint);

    for (int i = 0; i < kPaneCount; ++i) {
        g_paneGrips[i] = CreateWindowExW(0, kGripClass, L"", WS_CHILD | WS_VISIBLE, 0, 0, 1, 1,
                                         parent, nullptr, inst, nullptr);
        AddToolTip(parent, g_paneGrips[i]);
    }
    g_dockHint = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE |
                                     WS_EX_TRANSPARENT,
                                 kHintClass, L"", WS_POPUP, 0, 0, 1, 1, parent, nullptr, inst,
                                 nullptr);
    if (g_dockHint != nullptr)
        SetLayeredWindowAttributes(g_dockHint, 0, 70, LWA_ALPHA);
    CreateDockSplitters(parent);
}

// カードの見出しの上につかみを重ねる。
void PlaceGrip(Pane p, const RECT& card, bool show) {
    HWND grip = g_paneGrips[static_cast<int>(p)];
    if (grip == nullptr)
        return;
    if (!show) {
        ShowWindow(grip, SW_HIDE);
        return;
    }
    // 角丸と下の受け皿（見出しの下端から 4px 上まで来る）にかからない範囲。
    Place(grip, card.left + Sc(10), card.top + Sc(2), (card.right - card.left) - Sc(20),
          Sc(30) - Sc(2) - Sc(4));
    ShowWindow(grip, SW_SHOWNA);
    InvalidateRect(grip, nullptr, FALSE);
}

// --- 幅の取っ手 -----------------------------------------------------------------
// 列と 3Dビューのすき間に置く細い窓。左右にドラッグすると列の幅が変わり、
// ダブルクリックで既定の幅に戻る。
constexpr wchar_t kSplitterClass[] = L"MikuDanceDockSplitter";

struct SplitterState {
    bool hot = false;
    bool dragging = false;
    int startX = 0;     // つかんだときのスクリーン x
    int startWidth = 0; // つかんだときの幅（96dpi 基準）
    int maxWidth = 0;   // 3Dビューを残せる最大の幅（96dpi 基準）
};
SplitterState g_split[2];

int SplitterSide(HWND hwnd) {
    return hwnd == g_sideSplitters[kRight] ? kRight : kLeft;
}

void PaintSplitter(HWND hwnd, HDC dc) {
    const SplitterState& st = g_split[SplitterSide(hwnd)];
    RECT rc{};
    GetClientRect(hwnd, &rc);
    FillRect(dc, &rc, g_pageBrush);
    // まん中に短い縦の棒。ふだんは控えめに、触れると濃く。
    const int barW = Sc(4);
    const int barH = st.hot || st.dragging ? Sc(56) : Sc(36);
    const int cx = (rc.left + rc.right) / 2;
    const int cy = (rc.top + rc.bottom) / 2;
    const RECT bar{cx - barW / 2, cy - barH / 2, cx - barW / 2 + barW, cy + barH / 2};
    COLORREF ink = Contrast(theme::kPage, 0.14f);
    if (st.dragging)
        ink = theme::kAccent;
    else if (st.hot)
        ink = Contrast(theme::kPage, 0.35f);
    FillRound(dc, bar, 4, ink);
}

LRESULT CALLBACK SplitterProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    const int side = SplitterSide(hwnd);
    SplitterState& st = g_split[side];
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(hwnd, &ps);
        if (dc != nullptr)
            PaintSplitter(hwnd, dc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_SETCURSOR:
        SetCursor(LoadCursorW(nullptr, reinterpret_cast<LPCWSTR>(IDC_SIZEWE)));
        return TRUE;
    case WM_LBUTTONDOWN: {
        RECT rc{};
        GetClientRect(g_dockParent, &rc);
        int top = 0, bottom = 0;
        ColumnSpan(rc, &top, &bottom);
        const DockRects now = ComputeDocks(g_stack, rc, top, bottom);
        POINT pt{static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam))};
        ClientToScreen(hwnd, &pt);
        st.dragging = true;
        st.startX = pt.x;
        // 下限で止まっている列は、見えている幅から動かし始める。
        const RECT& col = now.column[side];
        st.startWidth = MulDiv(col.right - col.left, 96, g_dpi);
        // 3Dビューは最低でも 240 残す。
        const int spare = (now.view.right - now.view.left) - Sc(240);
        st.maxWidth = st.startWidth + (spare > 0 ? MulDiv(spare, 96, g_dpi) : 0);
        SetCapture(hwnd);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    case WM_MOUSEMOVE: {
        if (!st.hot) {
            st.hot = true;
            TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, hwnd, 0};
            TrackMouseEvent(&tme);
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        if (!st.dragging)
            return 0;
        POINT pt{static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam))};
        ClientToScreen(hwnd, &pt);
        // 左の列は右へ引くと広がり、右の列は左へ引くと広がる。
        const int delta = MulDiv(pt.x - st.startX, 96, g_dpi);
        int width = st.startWidth + (side == kLeft ? delta : -delta);
        const int min = SideMinWidth(g_stack[side]);
        if (width > st.maxWidth)
            width = st.maxWidth;
        if (width < min)
            width = min;
        if (width != g_sideWidth[side]) {
            g_sideWidth[side] = width;
            RelayoutDocks();
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        st.hot = false;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_LBUTTONUP:
    case WM_CAPTURECHANGED:
        if (st.dragging) {
            st.dragging = false;
            if (msg == WM_LBUTTONUP)
                ReleaseCapture();
            SaveDock();
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_LBUTTONDBLCLK:
        g_sideWidth[side] = kPanelWidth;
        SaveDock();
        RelayoutDocks();
        return 0;
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void CreateDockSplitters(HWND parent) {
    HINSTANCE inst = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(parent, GWLP_HINSTANCE));
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = SplitterProc;
    wc.hInstance = inst;
    wc.lpszClassName = kSplitterClass;
    RegisterClassExW(&wc);
    for (int side = kLeft; side <= kRight; ++side) {
        g_sideSplitters[side] = CreateWindowExW(0, kSplitterClass, L"", WS_CHILD | WS_VISIBLE, 0,
                                                0, 1, 1, parent, nullptr, inst, nullptr);
        AddToolTip(parent, g_sideSplitters[side]);
    }
}

// 列と 3Dビューのすき間に取っ手を置く。
void PlaceSplitter(int side, const DockRects& docks) {
    HWND h = g_sideSplitters[side];
    if (h == nullptr)
        return;
    if (!docks.hasColumn[side]) {
        ShowWindow(h, SW_HIDE);
        return;
    }
    const RECT& c = docks.column[side];
    const int gap = Sc(8);
    const int x = side == kLeft ? c.right : c.left - gap;
    Place(h, x, c.top, gap, c.bottom - c.top);
    ShowWindow(h, SW_SHOWNA);
    InvalidateRect(h, nullptr, FALSE);
}

// --- カードの中身 ---------------------------------------------------------------
// どのカードも、渡された矩形の中に自分の部品を並べる。座標は実ピクセル。
constexpr int kHead = 30; // カード見出しの高さ
constexpr int kFoot = 12; // カード下端の余白

void LayoutBonePane(const RECT& r) {
    const int w = r.right - r.left;
    const int h = r.bottom - r.top;
    AddCard(r.left, r.top, w, h, Info(Pane::Bone).title);
    PlaceListInWell(g_boneList, r.left + Sc(14), r.top + Sc(kHead), w - Sc(28),
                    h - Sc(kHead) - Sc(kFoot));
}

void LayoutControlPane(const RECT& r) {
    const int w = r.right - r.left;
    const int y = r.top;
    AddCard(r.left, y, w, r.bottom - r.top, Info(Pane::Control).title);
    const int cx = r.left + Sc(14);
    const int cw = w - Sc(28);
    Place(g_boneReadout, cx, y + Sc(32), cw, Sc(20));
    // 移動／回転の数値欄。ラベル＋XYZ の3列。
    // 受け皿は外側へ4pxずつ広がるので、間隔は16取らないと1本につながる。
    const int ex = cx + Sc(44);
    const int ew = (cw - Sc(44) - Sc(32)) / 3;
    Place(g_labelMove, cx, y + Sc(56), Sc(40), Sc(24));
    Place(g_labelRot, cx, y + Sc(92), Sc(40), Sc(24));
    for (int c = 0; c < 3; ++c) {
        PlaceInWell(g_posEdit[c], ex + c * (ew + Sc(16)), y + Sc(56), ew, Sc(24));
        PlaceInWell(g_rotEdit[c], ex + c * (ew + Sc(16)), y + Sc(92), ew, Sc(24));
    }
    Place(g_labelFrame, cx, y + Sc(124), Sc(56), Sc(26));
    PlaceInWell(g_frameEdit, cx + Sc(60), y + Sc(125), Sc(72), Sc(24));
    if (NarrowPane(w)) {
        // 細い列：チェックはそれぞれ1行に、ボタンは2つで1行に折り返す。
        const int rewindW = cw - Sc(142) < Sc(76) ? cw - Sc(142) : Sc(76);
        Place(g_rewindButton, cx + Sc(142), y + Sc(124), rewindW, Sc(26));
        Place(g_followCheck, cx, y + Sc(158), cw, Sc(26));
        const int sendW = (cw - Sc(8)) * 58 / 100;
        Place(g_sendSelButton, cx, y + Sc(192), sendW, Sc(28));
        Place(g_clearSelButton, cx + sendW + Sc(8), y + Sc(192), cw - sendW - Sc(8), Sc(28));
        Place(g_pmxeBoneCheck, cx, y + Sc(226), cw, Sc(28));
        return;
    }
    Place(g_rewindButton, cx + Sc(142), y + Sc(124), Sc(76), Sc(26));
    Place(g_followCheck, cx + Sc(230), y + Sc(124), cw - Sc(230), Sc(26));

    // 列の幅に合わせて伸び縮みする。既定の幅（中身 392）でちょうど 152 / 100。
    const int sendW = cw * 152 / 392;
    const int clearW = cw * 100 / 392;
    Place(g_sendSelButton, cx, y + Sc(158), sendW, Sc(28));
    Place(g_clearSelButton, cx + sendW + Sc(8), y + Sc(158), clearW, Sc(28));
    const int checkX = sendW + Sc(8) + clearW + Sc(10);
    Place(g_pmxeBoneCheck, cx + checkX, y + Sc(158), cw - checkX, Sc(28));
}

void LayoutIkPane(const RECT& r) {
    const int w = r.right - r.left;
    const int h = r.bottom - r.top;
    AddCard(r.left, r.top, w, h, Info(Pane::Ik).title);
    PlaceInWell(g_ikList, r.left + Sc(14), r.top + Sc(kHead), w - Sc(28),
                h - Sc(kHead) - Sc(kFoot));
    // 名前の列で残りを埋める（はみ出すと標準の横スクロールバーが出てしまう）。
    // 細い列では Loop と角度の列も詰める。
    const int loopW = NarrowPane(w) ? Sc(48) : Sc(70);
    const int angleW = NarrowPane(w) ? Sc(56) : Sc(80);
    SendMessageW(g_ikList, LVM_SETCOLUMNWIDTH, 1, MAKELPARAM(loopW, 0));
    SendMessageW(g_ikList, LVM_SETCOLUMNWIDTH, 2, MAKELPARAM(angleW, 0));
    const int nameW = w - Sc(28) - loopW - angleW - Sc(4);
    SendMessageW(g_ikList, LVM_SETCOLUMNWIDTH, 0,
                 MAKELPARAM(nameW > Sc(60) ? nameW : Sc(60), 0));
}

void LayoutMorphPane(HWND parent, const RECT& r) {
    const int px = r.left;
    const int y = r.top;
    const int w = r.right - r.left;
    const int h = r.bottom - r.top;
    AddCard(px, y, w, h, Info(Pane::Morph).title);
    if (NarrowPane(w)) {
        // 細い列：0 / 0.5 / 1 の段と、間隔・順に再生の段に分ける。
        const int tail = Sc(96);
        const int cx = px + Sc(14);
        const int cw = w - Sc(28);
        PlaceListInWell(g_morphList, cx, y + Sc(kHead), cw, h - Sc(kHead) - tail);
        Place(g_morphSlider, cx, y + h - Sc(94), cw, Sc(26));
        const int bw = (cw - Sc(12)) / 3;
        Place(GetDlgItem(parent, kIdMorph0), cx, y + h - Sc(66), bw, Sc(26));
        Place(GetDlgItem(parent, kIdMorphHalf), cx + bw + Sc(6), y + h - Sc(66), bw, Sc(26));
        Place(GetDlgItem(parent, kIdMorph1), cx + (bw + Sc(6)) * 2, y + h - Sc(66),
              cw - (bw + Sc(6)) * 2, Sc(26));
        Place(g_labelInterval, cx, y + h - Sc(29), Sc(28), Sc(22));
        PlaceInWell(g_morphInterval, cx + Sc(34), y + h - Sc(31), Sc(40), Sc(22));
        Place(g_labelSeconds, cx + Sc(80), y + h - Sc(29), Sc(16), Sc(22));
        Place(g_morphPlay, cx + Sc(100), y + h - Sc(32), cw - Sc(100), Sc(26));
        return;
    }
    const int tail = Sc(62); // スライダー＋ボタンぶん
    PlaceListInWell(g_morphList, px + Sc(14), y + Sc(kHead), w - Sc(28), h - Sc(kHead) - tail);
    Place(g_morphSlider, px + Sc(14), y + h - Sc(60), w - Sc(28), Sc(26));
    Place(GetDlgItem(parent, kIdMorph0), px + Sc(14), y + h - Sc(32), Sc(58), Sc(26));
    Place(GetDlgItem(parent, kIdMorphHalf), px + Sc(78), y + h - Sc(32), Sc(58), Sc(26));
    Place(GetDlgItem(parent, kIdMorph1), px + Sc(142), y + h - Sc(32), Sc(58), Sc(26));
    Place(g_labelInterval, px + Sc(210), y + h - Sc(29), Sc(28), Sc(22));
    PlaceInWell(g_morphInterval, px + Sc(244), y + h - Sc(31), Sc(40), Sc(22));
    Place(g_labelSeconds, px + Sc(290), y + h - Sc(29), Sc(16), Sc(22));
    Place(g_morphPlay, px + Sc(310), y + h - Sc(32), w - Sc(324), Sc(26));
}

} // namespace

void ApplyPalette(int index, bool save) {
    theme::Use(index);
    CreateThemeBrushes();
    if (g_dockHint != nullptr) {
        // ドラッグの目印の窓の色（クラスのブラシ）も差し色に合わせる。
        HBRUSH hint = CreateSolidBrush(theme::kAccent);
        const LONG_PTR old =
            SetClassLongPtrW(g_dockHint, GCLP_HBRBACKGROUND, reinterpret_cast<LONG_PTR>(hint));
        if (old != 0)
            DeleteObject(reinterpret_cast<HBRUSH>(old));
    }
    if (save)
        SavePaletteChoice();
    if (g_panel == nullptr)
        return;
    ThemeTitleBar(g_panel);
    SyncIkColors(true);
    RedrawWindow(g_panel, nullptr, nullptr,
                 RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
}

// 配色の見本（地・カード・バー・差し色・文字の 5 色を並べた帯）。メニューの項目に付ける。
HBITMAP MakePaletteSwatch(const theme::Palette& p) {
    const int chip = Sc(12);
    const int gap = Sc(2) < 1 ? 1 : Sc(2);
    const COLORREF colors[5] = {p.page, p.card, p.bar, p.accent, p.ink};
    const int w = chip * 5 + gap * 4;
    const int h = chip;
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (bmp == nullptr || bits == nullptr)
        return nullptr;
    auto* px = static_cast<DWORD*>(bits);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const int slot = x / (chip + gap);
            const bool inGap = x % (chip + gap) >= chip;
            DWORD v = 0; // 隙間は透明（メニューの地が見える）
            if (!inGap && slot < 5) {
                const COLORREF c = colors[slot];
                v = 0xFF000000u | (static_cast<DWORD>(GetRValue(c)) << 16) |
                    (static_cast<DWORD>(GetGValue(c)) << 8) | GetBValue(c);
            }
            px[static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)] = v;
        }
    }
    return bmp;
}

void ShowPaletteMenu(HWND button) {
    HMENU menu = CreatePopupMenu();
    if (menu == nullptr)
        return;
    std::vector<HBITMAP> swatches;
    constexpr UINT kFirst = 1;
    for (int i = 0; i < theme::kPaletteCount; ++i) {
        const theme::Palette& p = theme::kPalettes[i];
        // 見本の画像がチェックの場所に出るので、いまの配色は名前の後ろの印と太字で示す。
        wchar_t label[64];
        std::swprintf(label, 64, i == theme::gPalette ? L"%s　✓" : L"%s", p.name);
        AppendMenuW(menu, MF_STRING, kFirst + i, label);
        if (i == theme::gPalette)
            SetMenuDefaultItem(menu, kFirst + i, FALSE);
        if (HBITMAP sw = MakePaletteSwatch(p)) {
            swatches.push_back(sw);
            MENUITEMINFOW mi{};
            mi.cbSize = sizeof(mi);
            mi.fMask = MIIM_BITMAP;
            mi.hbmpItem = sw;
            SetMenuItemInfoW(menu, kFirst + i, FALSE, &mi);
        }
    }
    RECT r{};
    GetWindowRect(button, &r);
    const UINT picked = static_cast<UINT>(TrackPopupMenu(
        menu, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN | TPM_NONOTIFY, r.left, r.bottom + Sc(4),
        0, GetParent(button), nullptr));
    DestroyMenu(menu);
    for (HBITMAP sw : swatches)
        DeleteObject(sw);
    if (picked >= kFirst && picked < kFirst + static_cast<UINT>(theme::kPaletteCount) &&
        static_cast<int>(picked - kFirst) != theme::gPalette)
        ApplyPalette(static_cast<int>(picked - kFirst), true);
}

// アニメーションのタイマーから呼ぶ。動いている間は true。
bool DrawerTick() {
    if (!g_vmdSlide.Tick())
        return false;
    RelayoutDocks();
    return true;
}

bool HintTick() {
    if (!g_hintFade.Tick())
        return false;
    if (g_dockHint != nullptr)
        SetLayeredWindowAttributes(g_dockHint, 0, static_cast<BYTE>(70.0f * g_hintFade.Value()),
                                   LWA_ALPHA);
    return true;
}

RECT Layout(HWND parent) {
    RECT rc{};
    GetClientRect(parent, &rc);
    g_cards.clear();
    g_wells.clear();

    const int margin = Sc(8); // 外周
    const int gap = Sc(8);    // カード同士
    const int barH = Sc(kToolBarHeight);

    g_topBar = RECT{rc.left + margin, rc.top + margin, rc.right - margin,
                    rc.top + margin + barH};
    g_bottomBar = RECT{rc.left + margin, rc.bottom - margin - barH, rc.right - margin,
                       rc.bottom - margin};
    LayoutToolBar(g_topBar);
    LayoutBottomBar(g_bottomBar);

    const int top = g_topBar.bottom + gap;
    const int bottom = g_bottomBar.top - gap;
    // カードの並び（ドッキング）から、各カードと 3Dビューの位置を決める。
    const DockRects docks = ComputeDocks(g_stack, rc, top, bottom);
    PlaceSplitter(kLeft, docks);
    PlaceSplitter(kRight, docks);

    LayoutBonePane(docks.pane[static_cast<int>(Pane::Bone)]);
    LayoutControlPane(docks.pane[static_cast<int>(Pane::Control)]);
    LayoutIkPane(docks.pane[static_cast<int>(Pane::Ik)]);
    LayoutMorphPane(parent, docks.pane[static_cast<int>(Pane::Morph)]);
    // VMDリストは隠せる。隠しているときは部品ごと消す。
    // 出し入れの途中は器（カード）だけを動かし、中身は止まってから出す。
    const bool vmdSettled = g_vmdShown && !VmdSliding();
    vmdlist::ShowControls(vmdSettled);
    {
        const RECT& v = docks.pane[static_cast<int>(Pane::Vmd)];
        if (vmdSettled)
            vmdlist::LayoutColumn(v.left, v.top, v.right - v.left, v.bottom - v.top);
        else if (PaneShown(Pane::Vmd) && v.bottom - v.top > Sc(4))
            AddCard(v.left, v.top, v.right - v.left, v.bottom - v.top, nullptr);
    }
    for (int i = 0; i < kPaneCount; ++i) {
        const Pane p = static_cast<Pane>(i);
        PlaceGrip(p, docks.pane[i], PaneShown(p) && (p != Pane::Vmd || vmdSettled));
    }

    // 3Dビューは上下のバーのあいだ、列を除いた残り全部。
    // D3D は矩形でしか転送できないので、角は PaintViewCorners で隠す。
    g_viewCard = docks.view;
    RECT view = g_viewCard;
    if (view.right <= view.left)
        view.right = view.left + 1;
    if (view.bottom <= view.top)
        view.bottom = view.top + 1;
    return view;
}

// --- モーフの順次再生 -------------------------------------------------------
// 1つのモーフを「間隔」のあいだ 0→1→0 と動かして次へ進む。始めるときに全部の
// 値を控えて 0 にし、終わったら元に戻す。最後まで行ったら止まる。
// 再生中のモーションがあれば他のモーフはモーションのまま動く。
namespace {
struct MorphCycle {
    bool running = false;
    int row = 0;
    DWORD stepStart = 0;
    float interval = 1.0f;
    std::vector<float> saved;
};
MorphCycle g_cycle;

void ReadMorphInterval() {
    wchar_t text[32]{};
    GetWindowTextW(g_morphInterval, text, 32);
    const float v = static_cast<float>(_wtof(text));
    if (v > 0.0f)
        g_cycle.interval = v < 0.05f ? 0.05f : (v > 60.0f ? 60.0f : v);
}

void StopMorphCycle(bool restore) {
    if (!g_cycle.running)
        return;
    g_cycle.running = false;
    if (restore && g_model != nullptr && g_model->morphs != nullptr) {
        const int count = static_cast<int>(g_model->morphCount);
        for (int i = 0; i < count && i < static_cast<int>(g_cycle.saved.size()); ++i)
            g_model->morphs[i].value = g_cycle.saved[static_cast<size_t>(i)];
    }
    g_cycle.saved.clear();
    SetWindowTextW(g_morphPlay, L"順に再生");
}

void StartMorphCycle() {
    if (g_model == nullptr || g_model->morphs == nullptr || g_model->morphCount == 0)
        return;
    ReadMorphInterval();
    const int count = static_cast<int>(g_model->morphCount);
    g_cycle.saved.resize(static_cast<size_t>(count));
    for (int i = 0; i < count; ++i) {
        g_cycle.saved[static_cast<size_t>(i)] = g_model->morphs[i].value;
        g_model->morphs[i].value = 0.0f;
    }
    // 一覧で選んでいる行があればそこから。
    const int row = static_cast<int>(SendMessageW(g_morphList, LB_GETCURSEL, 0, 0));
    g_cycle.row = row >= 0 && row < count ? row : 0;
    g_cycle.stepStart = timeGetTime();
    g_cycle.running = true;
    SendMessageW(g_morphList, LB_SETCURSEL, static_cast<WPARAM>(g_cycle.row), 0);
    SetWindowTextW(g_morphPlay, L"停止");
}
} // namespace

bool MorphCycleRunning() {
    return g_cycle.running;
}

void TickMorphCycle() {
    if (!g_cycle.running)
        return;
    if (g_model == nullptr || g_model->morphs == nullptr) {
        StopMorphCycle(false);
        return;
    }
    const int count = static_cast<int>(g_model->morphCount);
    const DWORD now = timeGetTime();
    float t = static_cast<float>(now - g_cycle.stepStart) * 0.001f;
    if (t >= g_cycle.interval) {
        g_model->morphs[g_cycle.row].value = 0.0f;
        ++g_cycle.row;
        g_cycle.stepStart = now;
        t = 0.0f;
        if (g_cycle.row >= count) {
            StopMorphCycle(true);
            SendMessageW(g_morphList, LB_SETCURSEL, static_cast<WPARAM>(-1), 0);
            SendMessageW(g_morphSlider, TBM_SETPOS, TRUE, 0);
            return;
        }
        SendMessageW(g_morphList, LB_SETCURSEL, static_cast<WPARAM>(g_cycle.row), 0);
    }
    // 頭と尻だけ短くなめらかにする。形を確かめる時間は 1 のまま保つ。
    const float fade = std::min(0.12f, g_cycle.interval * 0.25f);
    const float value = std::min({1.0f, t / fade, (g_cycle.interval - t) / fade});
    g_model->morphs[g_cycle.row].value = value < 0.0f ? 0.0f : value;
    const int pos = static_cast<int>(g_model->morphs[g_cycle.row].value * 100.0f);
    if (SendMessageW(g_morphSlider, TBM_GETPOS, 0, 0) != pos)
        SendMessageW(g_morphSlider, TBM_SETPOS, TRUE, pos);
}

void PopulateModel(mdl::ModelRecord* model) {
    // 古いモデルはもう触らない（値を戻さず止めるだけ）。
    StopMorphCycle(false);
    g_model = model;
    SendMessageW(g_boneList, LB_RESETCONTENT, 0, 0);
    ListView_DeleteAllItems(g_ikList);
    SendMessageW(g_morphList, LB_RESETCONTENT, 0, 0);
    g_ikBoneOfRow.clear();
    g_morphOfRow.clear();
    g_boneOfRow.clear();
    g_rowOfBone.clear();
    if (model == nullptr)
        return;

    // ---- ボーン一覧（通し番号順のフラットな一覧）------------------------
    const int boneCount = static_cast<int>(model->boneCount);
    g_rowOfBone.assign(static_cast<size_t>(boneCount), -1);
    wchar_t wname[64];
    for (int i = 0; i < boneCount; ++i) {
        SjisToWide(model->boneTable[i].name, wname, 64);
        wchar_t label[96];
        std::swprintf(label, 96, L"%4d  %s", i, wname);
        const int row =
            static_cast<int>(SendMessageW(g_boneList, LB_ADDSTRING, 0,
                                          reinterpret_cast<LPARAM>(label)));
        if (row >= 0) {
            g_rowOfBone[static_cast<size_t>(i)] = row;
            g_boneOfRow.push_back(i);
        }
    }

    // ---- IK 一覧 --------------------------------------------------------
    g_suppressIkNotify = true;
    const int ikCount = static_cast<int>(model->ikChainCount);
    for (int i = 0; i < ikCount; ++i) {
        const mdl::IkChain& ik = model->ikChains[i];
        const int boneIndex = ik.boneIndex;
        if (boneIndex < 0 || boneIndex >= boneCount)
            continue;
        SjisToWide(model->boneTable[boneIndex].name, wname, 64);
        wchar_t label[80];
        std::swprintf(label, 80, L"%d: %s", i, wname);
        LVITEMW item{};
        item.mask = LVIF_TEXT | LVIF_PARAM;
        item.iItem = static_cast<int>(g_ikBoneOfRow.size());
        item.pszText = label;
        item.lParam = i;
        const int row = static_cast<int>(
            SendMessageW(g_ikList, LVM_INSERTITEMW, 0, reinterpret_cast<LPARAM>(&item)));
        wchar_t num[32];
        LVITEMW sub{};
        sub.mask = LVIF_TEXT;
        sub.iItem = row;
        sub.pszText = num;
        std::swprintf(num, 32, L"%u", static_cast<unsigned>(ik.iterations));
        sub.iSubItem = 1;
        SendMessageW(g_ikList, LVM_SETITEMTEXTW, row, reinterpret_cast<LPARAM>(&sub));
        std::swprintf(num, 32, L"%.3f", ik.maxAngle);
        sub.iSubItem = 2;
        SendMessageW(g_ikList, LVM_SETITEMTEXTW, row, reinterpret_cast<LPARAM>(&sub));
        ListView_SetCheckState(g_ikList, row, ik.enabled != 0);
        g_ikBoneOfRow.push_back(i);
    }
    g_suppressIkNotify = false;

    // ---- モーフ一覧 -----------------------------------------------------
    const int morphCount = static_cast<int>(model->morphCount);
    for (int i = 0; i < morphCount; ++i) {
        SjisToWide(model->morphs[i].name, wname, 64);
        wchar_t label[80];
        std::swprintf(label, 80, L"%d: %s", i, wname);
        SendMessageW(g_morphList, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
        g_morphOfRow.push_back(i);
    }
}

// --------------------------------------------------------------------------
// 回転の数値は MMD のボーン操作欄と同じ流儀にそろえる。
//   表示  : 回転行列から Z, X, Y の順に取り出し、Y と Z は符号を反転
//           （ui_view_refresh.cpp:224..285）
//   反映  : rotZ * rotX * rotY を合成してクォータニオンへ
//           （ui_edit_commit.cpp:95 ComposeEulerToBone）
// ここを独自の順序にすると PMXE や MMD と数値が食い違う。
// --------------------------------------------------------------------------
constexpr float kPi = 3.141592f;

void QuatToDegrees(const float quat[4], float deg[3]) {
    auto& api = mikudancestudio::d3dx::Get();
    mikudancestudio::d3dx::D3DXMATRIXF m{};
    api.matrixRotationQuaternion(&m, quat);
    float rz = std::atan2(m.m[0][1], m.m[1][1]);
    float rx = std::asin(-m.m[2][1]);
    float ry = std::atan2(m.m[2][0], m.m[2][2]);
    if (std::fabs(std::cos(rx)) < 1e-6f) { // ジンバルロック
        rz += (m.m[0][1] > 0.0f ? kPi : -kPi);
        ry += (m.m[2][0] > 0.0f ? kPi : -kPi);
    }
    deg[0] = rx / kPi * 180.0f;
    deg[1] = -ry / kPi * 180.0f;
    deg[2] = -rz / kPi * 180.0f;
    for (int c = 0; c < 3; ++c) {
        if (std::fabs(deg[c]) < 1e-4f)
            deg[c] = 0.0f;
    }
}

void DegreesToQuat(const float deg[3], float quat[4]) {
    auto& api = mikudancestudio::d3dx::Get();
    mikudancestudio::d3dx::D3DXMATRIXF rot{};
    mikudancestudio::d3dx::D3DXMATRIXF tmp{};
    api.rotZ(&rot, -deg[2] * kPi / 180.0f);
    api.rotX(&tmp, deg[0] * kPi / 180.0f);
    api.multiply(&rot, &rot, &tmp);
    api.rotY(&tmp, -deg[1] * kPi / 180.0f);
    api.multiply(&rot, &rot, &tmp);
    api.quatFromMatrix(quat, &rot);
}

// 同じ文字なら書かない。SetWindowText は値が同じでも再描画とメッセージを出すので、
// 毎フレームの追従で呼ぶとアイドル判定を妨げる。
void SetTextIfChanged(HWND h, const wchar_t* text) {
    if (h == nullptr)
        return;
    wchar_t shown[192]{};
    GetWindowTextW(h, shown, 192);
    if (std::wcscmp(shown, text) != 0)
        SetWindowTextW(h, text);
}

void SetEditFloat(HWND edit, float value, const wchar_t* fmt) {
    if (edit == nullptr || edit == GetFocus()) // 入力中の欄は書き換えない
        return;
    wchar_t text[32];
    std::swprintf(text, 32, fmt, value);
    SetTextIfChanged(edit, text);
}

float GetEditFloat(HWND edit) {
    wchar_t text[64]{};
    GetWindowTextW(edit, text, 64);
    return static_cast<float>(_wtof(text));
}

int GetEditInt(HWND edit) {
    wchar_t text[64]{};
    GetWindowTextW(edit, text, 64);
    return _wtoi(text);
}

void ClearTransformEdits() {
    for (int c = 0; c < 3; ++c) {
        if (g_posEdit[c] != nullptr && g_posEdit[c] != GetFocus())
            SetWindowTextW(g_posEdit[c], L"-----");
        if (g_rotEdit[c] != nullptr && g_rotEdit[c] != GetFocus())
            SetWindowTextW(g_rotEdit[c], L"-----");
    }
}

// ツリーから選んだときも、ビューで拾ったときと同じ選択状態にする。
// boneSelection は移動操作（ApplySelectedRootTranslation）が見る配列で、
// selectedBone だけ書いても移動は効かない。
void SelectOnlyBone(mdl::ModelRecord* model, int index) {
    if (model == nullptr || index < 0 || index >= static_cast<int>(model->boneCount))
        return;
    model->selectedBone = index;
    if (model->boneSelection != nullptr) {
        std::memset(model->boneSelection, 0, model->boneCount);
        model->boneSelection[index] = 1;
    }
}

// フレーム欄を現在の再生位置に合わせる。再生の状態は上部バーの M ボタンが示す。
void SyncPlayButton(MMDApp* app) {
    (void)app;
    RefreshToolBar(); // 再生の On/Off は M ボタンの色に出る
    if (g_frameEdit != nullptr && g_frameEdit != GetFocus()) {
        wchar_t text[32];
        std::swprintf(text, 32, L"%d", viewerapp::CurrentFrame());
        wchar_t shown[32]{};
        GetWindowTextW(g_frameEdit, shown, 32);
        if (std::wcscmp(shown, text) != 0) // 無駄な再描画を避ける
            SetWindowTextW(g_frameEdit, text);
    }
}

void RefreshBoneReadout(mdl::ModelRecord* model) {
    if (g_boneReadout == nullptr)
        return;
    if (model == nullptr) {
        SetWindowTextW(g_boneReadout, L"モデル未読込");
        ClearTransformEdits();
        return;
    }
    const int sel = model->selectedBone;
    if (sel < 0 || sel >= static_cast<int>(model->boneCount)) {
        SetWindowTextW(g_boneReadout, L"ボーン未選択");
        ClearTransformEdits();
        return;
    }
    const mdl::BoneRecord& bone = model->boneTable[sel];
    wchar_t wname[64];
    SjisToWide(bone.name, wname, 64);
    wchar_t text[192];
    std::swprintf(text, 192, L"%d: %s", sel, wname);
    SetTextIfChanged(g_boneReadout, text);

    for (int c = 0; c < 3; ++c)
        SetEditFloat(g_posEdit[c], bone.trans[c], L"%.2f");
    float deg[3];
    QuatToDegrees(bone.rotQuat, deg);
    for (int c = 0; c < 3; ++c)
        SetEditFloat(g_rotEdit[c], deg[c], L"%.1f");
}

// 数値欄の内容を選択ボーンへ反映する。
void CommitTransformEdits() {
    if (g_model == nullptr)
        return;
    const int sel = g_model->selectedBone;
    if (sel < 0 || sel >= static_cast<int>(g_model->boneCount))
        return;
    viewerapp::PushPoseUndo(); // Ctrl+Z で戻せるように
    mdl::BoneRecord& bone = g_model->boneTable[sel];
    for (int c = 0; c < 3; ++c)
        bone.trans[c] = GetEditFloat(g_posEdit[c]);
    float deg[3];
    for (int c = 0; c < 3; ++c)
        deg[c] = GetEditFloat(g_rotEdit[c]);
    DegreesToQuat(deg, bone.rotQuat);
    // 「このボーンは手で編集された」の印。MMD の編集経路と同じ扱いにする。
    if (g_model->bonePhysicsState != nullptr)
        g_model->bonePhysicsState[sel] = 1;
}

bool OnCommand(MMDApp* app, WPARAM wParam, LPARAM lParam) {
    const int id = LOWORD(wParam);
    const int code = HIWORD(wParam);
    (void)lParam;

    if (vmdlist::OnCommand(id, code))
        return true;

    // 選択対象は上下のバーで同じ状態を指す。押すたびに入れ替える（複数可）。
    {
        viewerapp::SelectTarget target{};
        if (TargetOfButton(id, &target)) {
            viewerapp::ToggleTarget(target);
            return true;
        }
    }

    if (id >= kIdRigidGroup0 && id < kIdRigidGroup0 + kRigidGroupCount) {
        const unsigned bit = 1u << (id - kIdRigidGroup0);
        const bool solo = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
        viewerapp::SetRigidGroupMask(solo ? bit : (viewerapp::RigidGroupMask() ^ bit));
        RefreshRigidGroups();
        return true;
    }

    switch (id) {
    case IDOK:
        // 数値欄で Enter。IsDialogMessageW がここへ回してくる。
        if (GetFocus() == g_frameEdit) {
            viewerapp::SeekToFrame(GetEditInt(g_frameEdit));
            SyncPlayButton(app);
        } else if (GetFocus() == g_morphInterval) {
            ReadMorphInterval();
        } else {
            CommitTransformEdits();
            RefreshBoneReadout(g_model);
        }
        return true;

    case kIdFrameEdit:
        if (code == EN_KILLFOCUS) {
            viewerapp::SeekToFrame(GetEditInt(g_frameEdit));
            SyncPlayButton(app);
        }
        return true;

    case kIdRewindButton:
        viewerapp::SeekToFrame(0);
        SyncPlayButton(app);
        return true;

    case kIdFollowCheck:
        // オーナードローのチェックは状態を持たないので、こちらで反転する。
        viewerapp::SetFollowModel(!viewerapp::FollowModel());
        InvalidateRect(g_followCheck, nullptr, FALSE);
        return true;

    case kIdShapeSingle:
        viewerapp::SetShape(viewerapp::SelectShape::Single);
        return true;
    case kIdShapeBox:
        viewerapp::SetShape(viewerapp::SelectShape::Box);
        return true;
    case kIdShapeCircle:
        viewerapp::SetShape(viewerapp::SelectShape::Circle);
        return true;

    case kIdProjToggle:
        viewerapp::SetPerspective(!viewerapp::Perspective());
        RefreshToolBar();
        return true;

    case kIdBackgroundToggle:
        viewerapp::SetBlackBackground(!viewerapp::BlackBackground());
        RefreshToolBar();
        return true;

    case kIdQuadToggle:
        viewerapp::SetQuadView(!viewerapp::QuadView());
        RefreshToolBar();
        return true;

    case kIdFaceFollow:
        viewerapp::SetFaceFollow(!viewerapp::FaceFollowing());
        RefreshToolBar();
        return true;

    case kIdMeshClash:
        viewerapp::SetMeshClashShown(!viewerapp::MeshClashShown());
        RefreshToolBar();
        return true;

    case kIdRigidContact:
        viewerapp::SetRigidContactShown(!viewerapp::RigidContactShown());
        RefreshToolBar();
        return true;

    case kIdRigidGroupAll:
        viewerapp::SetRigidGroupMask(0xFFFFu);
        RefreshRigidGroups();
        return true;

    case kIdRigidGroupInvert:
        viewerapp::SetRigidGroupMask(~viewerapp::RigidGroupMask());
        RefreshRigidGroups();
        return true;

    case kIdMorphPlay:
        if (g_cycle.running) {
            StopMorphCycle(true);
        } else {
            StartMorphCycle();
        }
        return true;

    case kIdMorphInterval:
        if (code == EN_CHANGE)
            ReadMorphInterval();
        return true;

    case kIdFocusSelection:
        // オンにしているあいだは、選択が変わるたび中心が付いていく。
        viewerapp::SetFocusFollowsSelection(!viewerapp::FocusFollowsSelection());
        RefreshToolBar();
        return true;

    case kIdPhysicsToggle:
        viewerapp::SetPhysicsEnabled(!viewerapp::PhysicsEnabled());
        RefreshToolBar();
        return true;

    case kIdPlayToggle:
        if (viewerapp::Playing())
            viewerapp::PausePlayback();
        else
            viewerapp::ResumePlayback();
        SyncPlayButton(app);
        RefreshToolBar();
        return true;

    case kIdResetPose:
        viewerapp::ResetToInitialPose();
        SyncPlayButton(app);
        RefreshToolBar();
        return true;

    case kIdMotionList:
        ToggleVmdColumn();
        return true;

    case kIdMotionSave:
        viewerapp::SaveMotionDialog(GetParent(g_boneList));
        return true;

    case kIdThemeToggle:
        if (ToolButton* button = FindToolButton(kIdThemeToggle))
            ShowPaletteMenu(button->hwnd);
        return true;

    case kIdPmxeBoneCheck:
        viewerapp::SetPmxeBoneDisplay(!viewerapp::PmxeBoneDisplay());
        InvalidateRect(g_pmxeBoneCheck, nullptr, FALSE);
        return true;

    case kIdClearSelection:
        viewerapp::ClearSelection();
        SetWindowTextW(g_sendSelButton, L"選択をBlenderへ");
        return true;

    case kIdSendSelection: {
        const int n = viewerapp::SendSelectionToBlender();
        wchar_t label[64];
        std::swprintf(label, 64, n > 0 ? L"送信%d頂点" : L"選択なし", n);
        SetWindowTextW(g_sendSelButton, label);
        return true;
    }

    case kIdPosX:
    case kIdPosY:
    case kIdPosZ:
    case kIdRotX:
    case kIdRotY:
    case kIdRotZ:
        // 欄から離れた時点で反映する。入力中に毎文字反映するとポーズが暴れる。
        if (code == EN_KILLFOCUS) {
            CommitTransformEdits();
            RefreshBoneReadout(g_model);
        }
        return true;

    case kIdBoneList:
        if (code == LBN_SELCHANGE && g_model != nullptr && !g_suppressBoneNotify) {
            const int row = static_cast<int>(SendMessageW(g_boneList, LB_GETCURSEL, 0, 0));
            if (row >= 0 && row < static_cast<int>(g_boneOfRow.size())) {
                SelectOnlyBone(g_model, g_boneOfRow[row]);
                RefreshBoneReadout(g_model);
            }
        }
        return true;

    case kIdMorphList:
        if (code == LBN_SELCHANGE && g_model != nullptr) {
            const int row = static_cast<int>(SendMessageW(g_morphList, LB_GETCURSEL, 0, 0));
            if (g_cycle.running && row >= 0 && row < static_cast<int>(g_morphOfRow.size())) {
                // 再生中に行を選んだら、そこへ飛んで続ける。
                g_model->morphs[g_cycle.row].value = 0.0f;
                g_cycle.row = row;
                g_cycle.stepStart = timeGetTime();
            } else if (row >= 0 && row < static_cast<int>(g_morphOfRow.size())) {
                const float v = g_model->morphs[g_morphOfRow[row]].value;
                SendMessageW(g_morphSlider, TBM_SETPOS, TRUE, static_cast<LPARAM>(v * 100.0f));
            }
        }
        return true;

    case kIdMorph0:
    case kIdMorphHalf:
    case kIdMorph1: {
        const int pos = (id == kIdMorph0) ? 0 : (id == kIdMorphHalf ? 50 : 100);
        SendMessageW(g_morphSlider, TBM_SETPOS, TRUE, pos);
        OnHScroll(app, MAKEWPARAM(TB_THUMBPOSITION, pos),
                  reinterpret_cast<LPARAM>(g_morphSlider));
        return true;
    }

    default:
        break;
    }
    return false;
}

bool OnNotify(MMDApp* app, LPARAM lParam) {
    auto* hdr = reinterpret_cast<NMHDR*>(lParam);
    if (hdr == nullptr)
        return false;
    (void)app;

    // ツールバーのボタン名。パース／背景は状態で変わるので都度こたえる。
    if (hdr->code == TTN_GETDISPINFOW) {
        auto* tip = reinterpret_cast<NMTTDISPINFOW*>(lParam);
        const wchar_t* text = ToolTipTextFor(reinterpret_cast<HWND>(hdr->idFrom));
        if (text != nullptr) {
            tip->lpszText = const_cast<wchar_t*>(text);
            return true;
        }
    }

    // IK の ON/OFF（チェックボックスの状態変化）
    if (hdr->idFrom == kIdIkList && hdr->code == LVN_ITEMCHANGED && !g_suppressIkNotify) {
        auto* lv = reinterpret_cast<NMLISTVIEW*>(lParam);
        if ((lv->uChanged & LVIF_STATE) != 0 && g_model != nullptr && lv->iItem >= 0 &&
            lv->iItem < static_cast<int>(g_ikBoneOfRow.size())) {
            const bool checked = ListView_GetCheckState(g_ikList, lv->iItem) != 0;
            g_model->ikChains[g_ikBoneOfRow[lv->iItem]].enabled = checked ? 1 : 0;
        }
        return true;
    }
    return false;
}

bool OnHScroll(MMDApp* app, WPARAM wParam, LPARAM lParam) {
    (void)app;
    (void)wParam;
    if (reinterpret_cast<HWND>(lParam) != g_morphSlider || g_model == nullptr)
        return false;
    const int row = static_cast<int>(SendMessageW(g_morphList, LB_GETCURSEL, 0, 0));
    if (row < 0 || row >= static_cast<int>(g_morphOfRow.size()))
        return true;
    const int pos = static_cast<int>(SendMessageW(g_morphSlider, TBM_GETPOS, 0, 0));
    g_model->morphs[g_morphOfRow[row]].value = static_cast<float>(pos) / 100.0f;
    return true;
}

void SelectBoneInTree(int boneIndex) {
    if (boneIndex < 0 || boneIndex >= static_cast<int>(g_rowOfBone.size()))
        return;
    const int row = g_rowOfBone[static_cast<size_t>(boneIndex)];
    if (row < 0)
        return;
    // 自分で選び直した通知で、拾った結果を上書きしないようにする。
    g_suppressBoneNotify = true;
    SendMessageW(g_boneList, LB_SETCURSEL, static_cast<WPARAM>(row), 0);
    g_suppressBoneNotify = false;
    RefreshBoneReadout(g_model);
}

} // namespace viewerui

namespace viewerapp {

SelectShape Shape() {
    return viewerui::g_shape;
}

void SetShape(SelectShape shape) {
    viewerui::g_shape = shape;
    viewerui::RefreshToolBar();
}

unsigned TargetMask() {
    return viewerui::g_targetMask;
}

void SetTargetMask(unsigned mask) {
    if (mask == 0)
        return; // 対象が無いと何も選べなくなる
    viewerui::g_targetMask = mask;
    viewerui::RefreshToolBar();
}

bool TargetEnabled(SelectTarget target) {
    return (viewerui::g_targetMask & (1u << static_cast<unsigned>(target))) != 0;
}

void ToggleTarget(SelectTarget target) {
    const unsigned bit = 1u << static_cast<unsigned>(target);
    unsigned mask = viewerui::g_targetMask ^ bit;
    if (mask == 0)
        mask = bit; // 最後の1つは消さない
    viewerui::g_targetMask = mask;
    viewerui::RefreshToolBar();
}

// 有効なうち、操作の手がかりになる順（ボーン→剛体→ジョイント→頂点→面）。
SelectTarget Target() {
    static const SelectTarget order[] = {SelectTarget::Bone, SelectTarget::Rigid,
                                         SelectTarget::Joint, SelectTarget::Vertex,
                                         SelectTarget::Face};
    for (SelectTarget t : order) {
        if (TargetEnabled(t))
            return t;
    }
    return SelectTarget::Bone;
}

void SetTarget(SelectTarget target) {
    viewerui::g_targetMask = 1u << static_cast<unsigned>(target);
    viewerui::RefreshToolBar();
}

} // namespace viewerapp
