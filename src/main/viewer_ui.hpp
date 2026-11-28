// ===========================================================================
// MikuDanceViewer - PMXE トランスフォームビュー風のパネル群
// ===========================================================================
// 移植された MMD の UI（246個のコントロール）は一切使わない。ビューア用に
// 独立した Win32 コントロールを置き、読み込み済みの ModelRecord を直接読む。
//
// プロジェクトは /utf-8 でコンパイルされるため、ナロー文字列リテラルは
// UTF-8 になる。Win32 の A 系 API は ACP(932) を期待するので、UI は一貫して
// W 系 API を使う。モデル内の名前は SJIS なので CP932 からワイドへ変換する。
// ===========================================================================
#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

namespace mikudancestudio {
class MMDApp;
namespace mdl {
struct ModelRecord;
}
} // namespace mikudancestudio

namespace viewerui {

// 右パネルの幅。3Dビューはこれを除いた残り全部を使う。
inline constexpr int kPanelWidth = 420;

bool Create(HWND parent, HINSTANCE instance);
void Destroy();

// 親のクライアント領域から各コントロールを配置し、3Dビューの矩形を返す。
RECT Layout(HWND parent);

// 読み込み済みモデルからボーンツリー・IK一覧・モーフ一覧を作り直す。
void PopulateModel(mikudancestudio::mdl::ModelRecord* model);

// 選択中ボーンの数値表示を現在値で更新する（毎フレーム呼んで良い軽さ）。
void RefreshBoneReadout(mikudancestudio::mdl::ModelRecord* model);

// 再生ボタンの文言とフレーム欄を現在の再生状態に合わせる。
void SyncPlayButton(mikudancestudio::MMDApp* app);

// ビュー上でボーンを拾ったときに、ツリーの選択も合わせる。
void SelectBoneInTree(int boneIndex);

// 戻り値 true でメッセージを処理済みとする。
bool OnCommand(mikudancestudio::MMDApp* app, WPARAM wParam, LPARAM lParam);
bool OnNotify(mikudancestudio::MMDApp* app, LPARAM lParam);
bool OnHScroll(mikudancestudio::MMDApp* app, WPARAM wParam, LPARAM lParam);
// 読み込んだモーションをVMDリストに覚えさせる。
void RememberMotion(const wchar_t* path);

// ボタンと一覧はすべてオーナードロー。WM_DRAWITEM / WM_MEASUREITEM をここへ回す。
bool OnDrawItem(LPARAM lParam);
bool OnMeasureItem(LPARAM lParam);
void RefreshToolBar();
// 剛体グループのボタンを描き直す（モデルが変わると「剛体が無い」表示が変わる）。
void RefreshRigidGroups();

// モーフを順に再生する。毎フレーム Tick を呼ぶ。
void TickMorphCycle();
bool MorphCycleRunning();

// --- 見た目（角丸・MP072 配色）---------------------------------------------
// 親の地色とカードを塗る。WM_ERASEBKGND から呼ぶ。
void PaintBackground(HWND parent, HDC dc);
// Present は矩形でしか転送できないので、3Dビューの四隅を地色で隠して
// 角丸に見せる。1フレーム描いたあと（Present の直後）に呼ぶ。
void PaintViewCorners(HWND parent, const RECT& view);
// 3Dビューの角の丸みの半径（実ピクセル）。D3D 側で Present 直前に四隅を塗るのに使う。
int ViewCornerRadius();
// ウィンドウのその位置（クライアント座標）に見えている地の色。ガラスのテーマでは
// グラデーションなので位置で変わる。3Dビューの四隅や4画面の隙間を塗るのに使う。
COLORREF BackdropColorAt(int x, int y);
// 操作中のビューの二重線の色（外側・内側）。
void ViewFrameColors(COLORREF* outer, COLORREF* inner);
// WM_CTLCOLOR* の受け口。塗るブラシを返す（処理しないなら nullptr）。
HBRUSH OnCtlColor(UINT msg, HDC dc, HWND child);

} // namespace viewerui

// viewer_main.cpp が提供する視点操作。パネルのボタンから呼ぶ。
namespace viewerapp {

// 読み込み済みモデルのボーン範囲から視点を決め直す。
void FitView();
// 再生中にモデルを追いかけるか。
void SetFollowModel(bool on);
bool FollowModel();

// 上部ツールバーの状態。選択の「形」と「対象」を分けて持つ。
enum class SelectShape {
    Single = 0, // 単独選択
    Box,        // ボックス選択
    Circle,     // サークル選択
};
enum class SelectTarget {
    Vertex = 0,
    Face,
    Bone,
    Rigid,
    Joint,
};

SelectShape Shape();
void SetShape(SelectShape shape);

// 選択対象は複数同時に有効にできる（PMXE の下部バーと同じ）。
// マスクのビット位置は SelectTarget の値そのもの。
unsigned TargetMask();
void SetTargetMask(unsigned mask);
bool TargetEnabled(SelectTarget target);
// 押すたびに入れ替える。最後の1つは消さない（対象ゼロでは何も選べない）。
void ToggleTarget(SelectTarget target);
// 有効なうち優先度のいちばん高いもの。ボーン操作など「1つに決めたい」場面用。
SelectTarget Target();
// その1つだけを有効にする。
void SetTarget(SelectTarget target);

// 1回の拾い上げ要求。座標はクライアント座標。
struct PickRequest {
    SelectShape shape = SelectShape::Single;
    unsigned targets = 0;       // 1u << SelectTarget のビット和
    float x = 0.0f, y = 0.0f;   // 単独/サークルの中心、ボックスの始点
    float x2 = 0.0f, y2 = 0.0f; // ボックスの終点
    float radius = 0.0f;        // サークルの半径
    bool additive = false;
};

void ClearSelection();
int SendSelectionToBlender();
// 選択しているものを視点の中心にする。
bool FocusOnSelection();
// オンのあいだ、選択が変わるたびにそこを中心にする。
bool FocusFollowsSelection();
void SetFocusFollowsSelection(bool on);

// 物理演算のオン・オフ。
bool PhysicsEnabled();
void SetPhysicsEnabled(bool on);

// 再生を止めて初期ポーズへ戻す。
void ResetToInitialPose();

// 投影方法。false で正投影（MMD の「パース」を外した状態）。
bool Perspective();
void SetPerspective(bool on);

// 背景色。true で黒、false で白。
bool BlackBackground();
void SetBlackBackground(bool on);

// 4画面（自由視点・上・左・後）。
bool QuadView();
void SetQuadView(bool on);

// 顔追従カメラ。頭ボーンが無いモデルではオンにならない。
bool FaceFollowing();
void SetFaceFollow(bool on);

// 干渉表示。メッシュの交差（物理で動く面と体の面）と、剛体の接触。
// 数は直近のフレームの値（表示がオフなら 0）。
bool MeshClashShown();
void SetMeshClashShown(bool on);
bool RigidContactShown();
void SetRigidContactShown(bool on);
int MeshClashFaceCount();
int RigidContactPairCount();

// 剛体グループごとの表示。ビット i がグループ i+1。隠したグループは拾えない。
unsigned RigidGroupMask();
void SetRigidGroupMask(unsigned mask);
COLORREF RigidGroupRgb(int group);
int RigidGroupCount(int group);

// ボーンの移動・回転のやり直し（Ctrl+Z / Ctrl+Y）。
// 変更を加える直前に PushPoseUndo() を呼んでおく。
void PushPoseUndo();
bool UndoPose();
bool RedoPose();

// モーションの読み込み・保存（ファイルダイアログ）。
bool LoadMotionFile(const wchar_t* path);
bool LoadMotionDialog(HWND owner);
bool SaveMotionDialog(HWND owner);

// ボーン表示をPMXE風（表示枠のボーンだけ）にするか。
void SetPmxeBoneDisplay(bool on);
bool PmxeBoneDisplay();

// 再生位置。一時停止はその場のフレームで止まる。
void PausePlayback();
void ResumePlayback();
void SeekToFrame(int frame);
int CurrentFrame();
bool Playing();

} // namespace viewerapp
