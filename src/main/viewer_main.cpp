// ===========================================================================
// MikuDanceViewer - NOT part of the MikuMikuDance v9.32 port.
// ===========================================================================
// 物理・ボーン・IK の確認専用のフロントエンド。移植済みのコアはそのまま使い、
// 置き換えるのはウィンドウと UI だけにする。
//
// FrameDriver は丸ごと呼ぶ。中の呼び出し順は条件分岐が絡むので、手で組み直すと
// MMD 準拠が崩れる。この front-end が用意するのは FrameDriver が動くための
// 土台だけ:
//
//   1. サブシステム確保   InitMainWindowAndD3D のフェーズ1と同じ5個
//   2. 自前のウィンドウ   （MMD の 246 個のコントロールは作らない）
//   3. InitD3D            既存のデバイス初期化をそのまま使う
//   4. SceneConstruct     Bullet ワールド（本家では WM_CREATE 中に作られる）
//   5. UI 生成中にしか行われない状態初期化の代替（CameraFov など）
//   6. ModelLoadPMD / LoadVmdMotion
//   7. 毎アイドル FrameDriver(app)
//
// コントロールが無いので移植コード中の GetDlgItem は NULL を返すが、
// SendMessage(NULL, ...) は何もしないので実害は出ていない。
// ===========================================================================
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <windowsx.h> // GET_X_LPARAM / GET_Y_LPARAM
#include <commdlg.h>  // GetOpenFileNameW / GetSaveFileNameW
#include <timeapi.h>
#include <omp.h>
#include <d3d9.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <cwchar>
#include <utility>
#include <vector>
#include <new>

#include "mikudancestudio/accessory_layout.hpp"
#include "mikudancestudio/d3dx_dyn.hpp"
#include "mikudancestudio/globals.hpp"
#include "mikudancestudio/mme_bridge.hpp"
#include "mikudancestudio/mmd_app.hpp"
#include "mikudancestudio/model.hpp"
#include "mikudancestudio/image_resources.hpp"
#include "mikudancestudio/screen_vertex.hpp"
#include "mikudancestudio/ported_funcs.hpp"
#include "mikudancestudio/physics_scene.hpp"
#include "../app/bone_selection.hpp"
#include "viewer_clash.hpp"
#include "viewer_ui.hpp"

using namespace mikudancestudio;

namespace {

const char kClassName[] = "MikuDanceViewer";

int g_reloadCount = 0;      // 診断用（ライブリロードの発火回数）
bool WatchEnabled();        // 定義は下の ReloadWatch の後

void UpdateViewport(MMDApp* app, HWND hwnd); // WndProc より前で使う

// ---- カメラのマウス操作 ---------------------------------------------------
// 左ドラッグ=回転 / 右ドラッグ=平行移動 / ホイール=ズーム。
// MMD の操作系（frame_modes.cpp）は UI のモード状態に依存するので使わず、
// カメラのフィールドを直接動かす。
struct DragState {
    bool orbiting = false;      // 右ドラッグ: 視点回転
    bool panning = false;       // 中ドラッグ: 視点平行移動
    bool boneDrag = false;      // 左ドラッグ: 選択ボーンを操作
    int gizmoMode = 0;          // 掴んだギズモの interactionDragMode
    bool regionSelect = false;  // 左ドラッグ: ボックス／サークル選択
    bool regionAdditive = false;
    POINT regionStart{};
    POINT regionNow{};
    POINT last{};
};
DragState g_drag;
RECT g_viewRect{}; // 3Dビューのクライアント矩形（この中だけドラッグを拾う）

// ---- 画面分割 -------------------------------------------------------------
// 4画面のときは同じシーンをビューの数だけ描く（ScenePassHook）。移植側は
// カメラを app のフィールドから読むので、描く直前に各ビューの値を入れる。
// 操作中のビュー（g_activeView）を最後に描くことで、フレームの終わりには
// app のカメラ・ViewportRect・ボーンの投影座標がそのビューの値になる。
// こうしておけば、移植側のボーン操作は分割を知らなくても正しく動く。
// 並びは 0:自由視点 / 1:上 / 2:左 / 3:後（左上から右、下の段へ）。
constexpr int kViewCount = 4;
struct ViewCamera {
    float pitch = 0.0f, yaw = 0.0f, roll = 0.0f;
    float distance = -45.0f;
    float offsetX = 0.0f, offsetY = 0.0f;
    RECT rect{};
    // 最後にこのビューを描いたときの変換。拾い上げはこちらで投影する。
    D3DMATRIX world{}, view{}, proj{};
    bool valid = false;
};
ViewCamera g_views[kViewCount];
bool g_quadView = false;
int g_activeView = 0;
int g_passView = 0;      // いま描いているビュー
bool g_userOrtho = false; // 「パース」ボタンの状態（自由視点のビューに効く）

// 剛体グループごとの表示（ビット i がグループ i+1）。
unsigned g_rigidGroupMask = 0xFFFFu;

bool ViewIsFixedOrtho(int index) {
    return g_quadView && index != 0;
}

int ViewIndexAt(int x, int y) {
    if (!g_quadView)
        return 0;
    const int cx = (g_viewRect.left + g_viewRect.right) / 2;
    const int cy = (g_viewRect.top + g_viewRect.bottom) / 2;
    return (x >= cx ? 1 : 0) + (y >= cy ? 2 : 0);
}

void ActivateView(MMDApp* app, int index); // 定義は下
// 最後に操作があった時刻。しばらく無ければ描画を間引く。
DWORD g_lastActivity = 0;
// 立っていたら、フレームループが次のフレームで時計を取り直す。モデルの
// 読み込みで数秒止まったあと、その時間を 1 フレームの経過として物理に
// 渡さないため。
bool g_clockDirty = false;

// 再生を cursor 秒から始める。
//
// 移植側の再生時刻は「アンカーからの経過 + PlaybackStartSeconds」で決まる
// （playback_catchup.cpp）。カーソルだけ cursor に置いて開始秒を 0 のままに
// すると、最初のフレームで時刻が 0 秒へ巻き戻る。一方 UpdateBoneFrames は
// 各トラックのキー読み出し位置を cursor に合わせているので、時刻がそこへ
// 追いつくまでキーの手前を外挿し続け、首や手足が回ったり、しゃがんだような
// 姿勢で固まったりする。本家（command_frame_edit.cpp の再生開始）と同じく
// 開始秒もカーソルと同じ値にする。ループで先頭へ戻すときは移植側が開始秒を
// 入れ直すので、繰り返しは 0 フレームからになる。
void BeginPlaybackAt(MMDApp* app, float cursor) {
    app->PlaybackStartSeconds() = cursor;
    app->PlaybackCursorSeconds() = cursor;
    app->PlaybackActive() = 1;
    UpdateBoneFrames(app); // cursor の時刻で各トラックの読み出し位置を作る
    // TimeNowLow は「このフレームの頭」の時刻で、モデルを読み込んだ直後は
    // 数秒古い。今の時刻をアンカーにして、読み込みにかかった時間ぶん
    // モーションが飛ばないようにする。
    app->PlaybackClockAnchorLow() = timeGetTime();
    app->PlaybackClockAnchorHigh() = 0;
    g_clockDirty = true;
}

bool IsActivityMessage(UINT m) {
    return (m >= WM_KEYFIRST && m <= WM_KEYLAST) || (m >= WM_MOUSEFIRST && m <= WM_MOUSELAST) ||
           m == WM_COMMAND || m == WM_NOTIFY || m == WM_HSCROLL || m == WM_VSCROLL ||
           m == WM_SIZE || m == WM_ACTIVATE || m == WM_DROPFILES;
}

// 96dpi を 1.0 とした倍率。拾い上げの許容範囲を実ピクセルに合わせる。
float UiScale() {
    static float scale = 0.0f;
    if (scale <= 0.0f) {
        scale = 1.0f;
        if (HDC dc = GetDC(nullptr)) {
            const int dpi = GetDeviceCaps(dc, LOGPIXELSX);
            if (dpi > 0)
                scale = static_cast<float>(dpi) / 96.0f;
            ReleaseDC(nullptr, dc);
        }
        if (scale < 1.0f)
            scale = 1.0f;
    }
    return scale;
}

bool InView(int x, int y) {
    return x >= g_viewRect.left && x < g_viewRect.right && y >= g_viewRect.top &&
           y < g_viewRect.bottom;
}

// 後方で定義（選択）
bool PickInRegion(MMDApp* app, mdl::ModelRecord* model, const viewerapp::PickRequest& req);
int HitTestGizmo(MMDApp* app, mdl::ModelRecord* model, float mx, float my);

LRESULT CALLBACK ViewerWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    MMDApp* app = g_Block;
    // SendMessage で直接届く操作（子コントロールからの WM_COMMAND など）は
    // ポンプを通らないので、ここでも活動として数える。
    if (IsActivityMessage(msg))
        g_lastActivity = timeGetTime();

    switch (msg) {
    case WM_SIZE:
        if (app != nullptr && app->Renderer() != nullptr && app->Renderer()->device != nullptr)
            UpdateViewport(app, hwnd);
        InvalidateRect(hwnd, nullptr, TRUE); // カードの位置が変わるので塗り直す
        return 0;

    case WM_ERASEBKGND:
        // 地色と角丸のカードはすべて自前で描く。
        viewerui::PaintBackground(hwnd, reinterpret_cast<HDC>(wParam));
        return 1;

    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN: {
        HBRUSH brush = viewerui::OnCtlColor(msg, reinterpret_cast<HDC>(wParam),
                                            reinterpret_cast<HWND>(lParam));
        if (brush != nullptr)
            return reinterpret_cast<LRESULT>(brush);
        break;
    }

    case WM_MEASUREITEM:
        if (viewerui::OnMeasureItem(lParam))
            return TRUE;
        break;

    case WM_COMMAND:
        if (viewerui::OnCommand(app, wParam, lParam))
            return 0;
        break;

    case WM_NOTIFY:
        if (viewerui::OnNotify(app, lParam))
            return 0;
        break;

    case WM_DRAWITEM:
        if (viewerui::OnDrawItem(lParam))
            return TRUE;
        break;

    case WM_HSCROLL:
        if (viewerui::OnHScroll(app, wParam, lParam))
            return 0;
        break;

    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN: {
        const int x = GET_X_LPARAM(lParam);
        const int y = GET_Y_LPARAM(lParam);
        if (!InView(x, y))
            break;
        SetFocus(hwnd); // 数値欄にフォーカスが残っていると矢印キーを取られる
        if (app != nullptr)
            ActivateView(app, ViewIndexAt(x, y));
        g_drag.last = POINT{x, y};
        // 右=視点回転、中=視点平行移動、左=選択とボーン操作。
        g_drag.orbiting = (msg == WM_RBUTTONDOWN);
        g_drag.panning = (msg == WM_MBUTTONDOWN);
        g_drag.boneDrag = false;
        if (msg == WM_LBUTTONDOWN && app != nullptr) {
            mdl::ModelRecord* model = app->ModelSlot(0);
            const bool additive = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
            const bool boneTarget = viewerapp::TargetEnabled(viewerapp::SelectTarget::Bone);
            // ギズモの軸／リングを掴んでいればそれを操作。外していれば
            // 選び直しなので、どのモードでも他のものを選べる。
            const int gizmo = boneTarget ? HitTestGizmo(app, model, static_cast<float>(x),
                                                        static_cast<float>(y))
                                         : 0;
            if (gizmo != 0) {
                viewerapp::PushPoseUndo(); // 動かす前の姿勢を控える（Ctrl+Z）
                g_drag.gizmoMode = gizmo;
                g_drag.boneDrag = true;
                app->ViewportToolDragOriginX() = x;
                app->ViewportToolDragOriginY() = y;
                app->MouseX() = x;
                app->MouseY() = y;
                app->PreviousMouseX() = x;
                app->PreviousMouseY() = y;
                app->LeftMouseButtonState() = 3; // 押しっぱなし
            } else if (viewerapp::Shape() == viewerapp::SelectShape::Single) {
                viewerapp::PickRequest req;
                req.shape = viewerapp::SelectShape::Single;
                req.targets = viewerapp::TargetMask();
                req.x = static_cast<float>(x);
                req.y = static_cast<float>(y);
                req.additive = additive;
                if (PickInRegion(app, model, req)) {
                    if (boneTarget && model != nullptr)
                        viewerui::SelectBoneInTree(model->selectedBone);
                    if (viewerapp::FocusFollowsSelection())
                        viewerapp::FocusOnSelection();
                }
            } else {
                // 範囲選択はドラッグし終えてから確定する。
                g_drag.regionSelect = true;
                g_drag.regionStart = POINT{x, y};
                g_drag.regionNow = POINT{x, y};
                g_drag.regionAdditive = additive;
            }
        }
        SetCapture(hwnd);
        return 0;
    }

    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
    case WM_MBUTTONUP:
        if (g_drag.boneDrag && app != nullptr) {
            app->LeftMouseButtonState() = 0;
            app->InteractionDragMode() = ViewportDragMode::None;
        }
        if (g_drag.regionSelect && app != nullptr) {
            viewerapp::PickRequest req;
            req.shape = viewerapp::Shape();
            req.targets = viewerapp::TargetMask();
            req.x = static_cast<float>(g_drag.regionStart.x);
            req.y = static_cast<float>(g_drag.regionStart.y);
            req.x2 = static_cast<float>(g_drag.regionNow.x);
            req.y2 = static_cast<float>(g_drag.regionNow.y);
            const float dx = req.x2 - req.x;
            const float dy = req.y2 - req.y;
            req.radius = std::sqrt(dx * dx + dy * dy);
            req.additive = g_drag.regionAdditive;
            mdl::ModelRecord* model = app->ModelSlot(0);
            const bool got = PickInRegion(app, model, req);
            if (viewerapp::TargetEnabled(viewerapp::SelectTarget::Bone) && model != nullptr)
                viewerui::SelectBoneInTree(model->selectedBone);
            if (got && viewerapp::FocusFollowsSelection())
                viewerapp::FocusOnSelection();
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        g_drag.regionSelect = false;
        g_drag.panning = false;
        g_drag.orbiting = false;
        g_drag.boneDrag = false;
        ReleaseCapture();
        return 0;

    case WM_MOUSEMOVE: {
        if (app == nullptr)
            break;
        if (g_drag.regionSelect) {
            // 分割中は操作中のビューの中だけ。隣のビューの座標系で拾わない。
            const RECT& pane = g_views[g_activeView].rect;
            g_drag.regionNow = POINT{std::clamp<int>(GET_X_LPARAM(lParam), pane.left, pane.right),
                                     std::clamp<int>(GET_Y_LPARAM(lParam), pane.top, pane.bottom)};
            return 0;
        }
        if (g_drag.boneDrag) {
            // 実際の適用は移植側（BoneEditModes）。ここは座標を渡すだけ。
            app->MouseX() = GET_X_LPARAM(lParam);
            app->MouseY() = GET_Y_LPARAM(lParam);
            return 0;
        }
        if (!g_drag.panning && !g_drag.orbiting)
            break;
        const int x = GET_X_LPARAM(lParam);
        const int y = GET_Y_LPARAM(lParam);
        const int dx = x - g_drag.last.x;
        const int dy = y - g_drag.last.y;
        g_drag.last = POINT{x, y};
        // 上・左・後のビューは向きが固定なので、右ドラッグも平行移動にする。
        if (g_drag.orbiting && !ViewIsFixedOrtho(g_activeView)) {
            app->CameraYaw() -= static_cast<float>(dx) * 0.01f;
            app->CameraPitch() -= static_cast<float>(dy) * 0.01f;
        } else {
            // 距離に比例させると見かけの移動量が一定になる
            float scale = -app->CameraDistance() * 0.0015f;
            if (app->state.cameraPerspective != 0) {
                // 正投影は画面の幅がちょうど |距離| なので、カーソルに一致させられる。
                const RECT& pane = g_views[g_activeView].rect;
                const int width = pane.right - pane.left;
                if (width > 0)
                    scale = -app->CameraDistance() / static_cast<float>(width);
            }
            app->ViewOffsetX() -= static_cast<float>(dx) * scale;
            app->ViewOffsetY() += static_cast<float>(dy) * scale;
        }
        return 0;
    }

    case WM_MOUSEWHEEL: {
        if (app == nullptr)
            break;
        // ホイールの座標はスクリーン座標で届く。カーソルの下のビューを動かす。
        POINT wheelAt{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        ScreenToClient(hwnd, &wheelAt);
        if (InView(wheelAt.x, wheelAt.y))
            ActivateView(app, ViewIndexAt(wheelAt.x, wheelAt.y));
        const int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        const float factor = delta > 0 ? 0.9f : 1.0f / 0.9f;
        float d = app->CameraDistance() * factor;
        if (d > -1.0f)
            d = -1.0f;
        if (d < -5000.0f)
            d = -5000.0f;
        app->CameraDistance() = d;
        return 0;
    }

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        viewerui::Destroy();
        PostQuitMessage(0);
        return 0;

    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// 3Dビューの矩形を各ビューへ分ける。分割の隙間は描画時に塗る。
void LayoutViewRects() {
    if (!g_quadView) {
        g_views[0].rect = g_viewRect;
        return;
    }
    const int gap = static_cast<int>(UiScale() * 2.0f);
    const int cx = (g_viewRect.left + g_viewRect.right) / 2;
    const int cy = (g_viewRect.top + g_viewRect.bottom) / 2;
    g_views[0].rect = RECT{g_viewRect.left, g_viewRect.top, cx - gap / 2, cy - gap / 2};
    g_views[1].rect = RECT{cx + gap / 2, g_viewRect.top, g_viewRect.right, cy - gap / 2};
    g_views[2].rect = RECT{g_viewRect.left, cy + gap / 2, cx - gap / 2, g_viewRect.bottom};
    g_views[3].rect = RECT{cx + gap / 2, cy + gap / 2, g_viewRect.right, g_viewRect.bottom};
}

// パネルを配置し、残りを 3D ビューとして D3D に伝える。
// RefreshMainWindowViewport は renderW/H が 0 だと何もせず返るので、
// 先にクライアントサイズを入れておく必要がある。
void UpdateViewport(MMDApp* app, HWND hwnd) {
    RECT rc{};
    GetClientRect(hwnd, &rc);
    const int w = rc.right - rc.left;
    const int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0)
        return;
    app->SidebarWidth() = 0;
    app->RenderWidth() = w;
    app->RenderHeight() = h;

    g_viewRect = viewerui::Layout(hwnd);
    LayoutViewRects();
    SetCustomViewport(&g_views[g_activeView].rect);
    SetCustomPresentRect(g_quadView ? &g_viewRect : nullptr);
    RefreshMainWindowViewport(app);
}

// ui_init.cpp の NewZeroedTrack と同じ。10000 キー分を 0 で確保する。
template <typename Key> Key* NewZeroedTrack() {
    constexpr std::size_t bytes = mdl::kTimelineKeyCapacity * sizeof(Key);
    auto* p = static_cast<Key*>(::operator new(bytes));
    std::memset(p, 0, bytes);
    return p;
}

// InitDefaults では設定されず、MMD の UI 生成中（ui_init.cpp）に初期化される
// 状態。UI を作らないビューアでは自分で入れる必要がある。
// 特に CameraFov は 0 のままだと透視投影が退化して何も映らない。
void InitStateNormallyDoneByUi(MMDApp* app) {
    app->CameraFov() = 30.0f; // ui_init.cpp:474

    app->SetProjectedShadowAmbient(1.0f); // ui_init.cpp:354..356
    app->ProjectedShadowDiffuseAlpha() = 0.5f;
    app->ProjectedShadowSpecularAlpha() = 1.0f;

    // 4本のグローバルトラック（ui_init.cpp:426..433）。
    // 重力トラックは物理に効くので確保しないわけにいかない。
    app->CameraKeys() = NewZeroedTrack<mdl::CameraKey>();
    app->LightKeys() = NewZeroedTrack<mdl::LightKey>();
    app->ShadowKeys() = NewZeroedTrack<mdl::SelfShadowKey>();
    app->GravityKeys() = NewZeroedTrack<mdl::GravityKey>();

    // 色つきのワールド軸と5単位の地面グリッド（ui_init.cpp:358）。
    // GroundGridEnabled は InitDefaults で既に 1 なので、頂点バッファさえ
    // 作れば DrawGroundGeometry が描いてくれる。デバイス作成後に呼ぶこと。
    MakeLineGeometry(app);

    // 共有トゥーン11枚（ui_init.cpp:581）。スロット0は「トゥーン無し」の材質が
    // 使う白トゥーンで、これが無いと該当材質のテクスチャが正しく出ない
    // （model_renderers.cpp の ToonTexture が null を返すため）。
    // data	oonNN.bmp が無くても埋め込みPNGに落ちるので、ファイルは要らない。
    InitToonTextures(app);
    // 再生中に左上へ出る「フレーム数(時:分:秒)」の文字アトラス（ui_init.cpp:582）。
    // これが無いと文字がテクスチャなしの四角（白い帯）で描かれる。
    InitSceneFontTexture(app);

    // ボーンマーカー用のオーバーレイ（ui_init.cpp:362..390）。
    // PrepareFrameSpriteOverlay はスプライト用の頂点バッファが無いと即 return
    // するので、これを作らないとボーンの投影座標（screenX/screenY）も
    // selectedClipW も更新されない。つまりビュー上のボーン選択とボーン移動が
    // 動かなくなる。HUD のスプライト画像（本家の splite.tga）は読み込まない
    // ので、ボーンの位置はマーカーではなく V 字の線で見ることになる。
    if (D3DRenderer* wrap = app->Renderer()) {
        if (IDirect3DDevice9* device = wrap->device) {
            device->CreateVertexBuffer(kTextOverlayVertexCapacity * sizeof(TexturedScreenVertex),
                                       D3DUSAGE_WRITEONLY, kTexturedScreenVertexFvf,
                                       D3DPOOL_MANAGED, &app->OverlayVertices(), nullptr);
            device->CreateVertexBuffer(kSpriteOverlayVertexCapacity * sizeof(TexturedScreenVertex),
                                       D3DUSAGE_WRITEONLY, kTexturedScreenVertexFvf,
                                       D3DPOOL_MANAGED, &app->SpriteOverlayVertices(), nullptr);
            device->CreateVertexBuffer(kLineOverlayVertexCapacity * sizeof(ColoredScreenVertex),
                                       D3DUSAGE_WRITEONLY, kColoredScreenVertexFvf,
                                       D3DPOOL_MANAGED, &wrap->lineVertexBuffer, nullptr);
            // 埋め込みのHUDスプライト（本家の splite.tga）。これが無いと
            // ボーンマーカーと文字が白い四角で描かれる。
            LoadPngTexture(app, device, image::kHudSprites, &app->OverlayTexture());
        }
    }

    if (app->FpsLimit() <= 0.0f)
        app->FpsLimit() = 60.0f;
}

// MMD の「表示→視点→正面」（ResetViewPreset の Front）に相当する初期視点。
//
// 肝は ResetCameraAttachmentBasis。SetupFrameWorldTransform は自由視点の
// フレームで毎回 rotation = CameraAttachmentBasis * rotation を計算する
// （debug_geometry.cpp）。この基底は MMD の視点リセットでしか単位行列に
// ならないので、UI を作らないビューアでは零行列のままになり、ビュー行列が
// つぶれて何も映らなくなる。再生中だけ映っていたのは、追従カメラ経路が
// 別の枝を通って基底を書き直していたため。
void ResetViewFront(MMDApp* app) {
    app->ViewOffsetX() = 0.0f;
    app->ViewOffsetY() = 10.0f; // 全身が収まる高さ（command_frame_edit.cpp:297）
    app->CameraDistance() = -45.0f;
    app->CameraRotation()[0] = 0.0f;
    app->CameraRotation()[1] = 0.0f;
    app->CameraRotation()[2] = 0.0f;
    ResetCameraAttachmentBasis(app);
}

// --------------------------------------------------------------------------
// モデルを画面に収める
//
// MMD の自由視点は原点を中心に回る。モーションがモデルを原点から離れた場所に
// 置いていると（フレーム0でセンターが -9.2, 0, -34.6 にあるモデルなど）、
// 既定の視点では画面の外になる。確認用ビューアとしては常にモデルが見えて
// いてほしいので、SetCustomViewFocus でモデルの位置に焦点を移す。
// --------------------------------------------------------------------------
bool g_followModel = true; // 再生中もモデルを追いかける
int g_followBone = -1;     // 追従の基準にするボーン
float g_followDelta[3]{};  // 焦点 - 基準ボーン位置
float g_viewFocus[3]{};

// bone.matInit は原点ではなくボーンのワールド変換。debug_geometry.cpp の
// BoneWorldPosition と同じ式（あちらは無名名前空間なので呼べない）。
void BoneWorld(const mdl::BoneRecord& b, float out[3]) {
    for (int r = 0; r < 3; ++r)
        out[r] = b.matInit[r] * b.position[0] + b.matInit[4 + r] * b.position[1] +
                 b.matInit[8 + r] * b.position[2] + b.matInit[12 + r];
}

// 追従の基準は「センター」。無ければ MMD が選んだ中心ボーン（操作中心）。
// ボーン名は SJIS で保持されている。
int FindFollowBone(const mdl::ModelRecord* model) {
    static const char kCenterSjis[] = "\x83\x5A\x83\x93\x83\x5E\x81\x5B"; // センター
    for (unsigned i = 0; i < model->boneCount; ++i) {
        if (std::strcmp(model->boneTable[i].name, kCenterSjis) == 0)
            return static_cast<int>(i);
    }
    if (model->centerBone >= 0 && model->centerBone < static_cast<int>(model->boneCount))
        return model->centerBone;
    return model->boneCount > 0 ? 0 : -1;
}

// いまの姿勢のボーン範囲。物理で動くボーンは含めない。戻り値はボーン数。
int ModelBounds(const mdl::ModelRecord* model, float lo[3], float hi[3]) {
    for (int c = 0; c < 3; ++c) {
        lo[c] = 1e30f;
        hi[c] = -1e30f;
    }
    int counted = 0;
    if (model == nullptr || model->boneTable == nullptr)
        return 0;
    for (unsigned i = 0; i < model->boneCount; ++i) {
        // 剛体に駆動されるボーンは除く。ルートを急に動かすと物理が暴れて
        // 髪や衣装のボーンが遠くへ飛ぶことがあり、それを含めると枠が
        // 無意味に広がる（本家 MMD でも起きる挙動）。
        if (model->boneTable[i].hasRigidBody != 0)
            continue;
        float p[3];
        BoneWorld(model->boneTable[i], p);
        bool sane = true;
        for (int c = 0; c < 3; ++c) {
            if (!(p[c] > -1.0e4f && p[c] < 1.0e4f)) // NaN もここで落ちる
                sane = false;
        }
        if (!sane)
            continue;
        for (int c = 0; c < 3; ++c) {
            if (p[c] < lo[c])
                lo[c] = p[c];
            if (p[c] > hi[c])
                hi[c] = p[c];
        }
        ++counted;
    }
    return counted;
}

void FitViewToModel(MMDApp* app, mdl::ModelRecord* model) {
    if (app == nullptr || model == nullptr || model->boneTable == nullptr ||
        model->boneCount == 0) {
        g_viewFocus[0] = g_viewFocus[1] = g_viewFocus[2] = 0.0f;
        SetCustomViewFocus(nullptr);
        g_followBone = -1;
        return;
    }
    float lo[3];
    float hi[3];
    if (ModelBounds(model, lo, hi) == 0) {
        g_viewFocus[0] = g_viewFocus[1] = g_viewFocus[2] = 0.0f;
        SetCustomViewFocus(nullptr);
        ResetViewFront(app);
        g_followBone = -1;
        return;
    }
    // ボーンは髪やスカートの先まで覆わないので少し余裕を取る。
    float height = (hi[1] - lo[1]) * 1.25f;
    if (!(height > 1.0f))
        height = 1.0f;
    if (height > 400.0f)
        height = 400.0f;

    g_viewFocus[0] = (lo[0] + hi[0]) * 0.5f;
    g_viewFocus[1] = lo[1]; // 足元。ここから ViewOffsetY で見上げる
    g_viewFocus[2] = (lo[2] + hi[2]) * 0.5f;
    SetCustomViewFocus(g_viewFocus);

    app->ViewOffsetX() = 0.0f;
    app->ViewOffsetY() = height * 0.5f;
    const float halfFov = app->CameraFov() * 0.5f * 3.14159265f / 180.0f;
    const float t = std::tan(halfFov);
    app->CameraDistance() = -(height * 0.55f) / (t > 0.01f ? t : 0.26794919f);
    app->CameraRotation()[0] = 0.0f;
    app->CameraRotation()[1] = 0.0f;
    app->CameraRotation()[2] = 0.0f;
    ResetCameraAttachmentBasis(app);

    g_followBone = FindFollowBone(model);
    if (g_followBone >= 0) {
        float p[3];
        BoneWorld(model->boneTable[g_followBone], p);
        for (int c = 0; c < 3; ++c)
            g_followDelta[c] = g_viewFocus[c] - p[c];
    }
}

// ===========================================================================
// 選択（頂点 / 面 / ボーン / 剛体 / ジョイント）とギズモ
// ===========================================================================
// 画面で拾うのは「いま描かれている姿勢」なので、スキニング後の頂点バッファ
// （model->vertexBuffer, 32バイト/頂点の先頭が座標）を読む。Blender へ渡すのは
// pmxVertices の素の座標のほう。こちらは書き出し時の座標と一致するので、
// Blender 側は座標で頂点を引き当てられる（fast_pmx のウェイト再構成と同じ）。
// 剛体とジョイントは名前で渡す。Blender では mmd_tools が同名のオブジェクトを
// 作っているので、そのまま選べる。
// ===========================================================================
extern std::vector<unsigned char> g_boneMask; // 下で定義（表示するボーン）
std::vector<unsigned char> g_vertSelected;  // 頂点ごとの選択フラグ
std::vector<unsigned char> g_boneSelected;  // ボーンごと
std::vector<unsigned char> g_rigidSelected; // 剛体ごと
std::vector<unsigned char> g_jointSelected; // ジョイントごと
IDirect3DVertexBuffer9* g_overlayVb = nullptr;

struct OverlayVertex {
    float x, y, z;
    D3DCOLOR color;
};
constexpr int kOverlayVertexCapacity = 8192;

void EnsureOverlayVb(IDirect3DDevice9* device) {
    if (g_overlayVb != nullptr || device == nullptr)
        return;
    device->CreateVertexBuffer(kOverlayVertexCapacity * sizeof(OverlayVertex),
                               D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY,
                               D3DFVF_XYZ | D3DFVF_DIFFUSE, D3DPOOL_DEFAULT, &g_overlayVb,
                               nullptr);
}

struct Projected {
    float x, y, w;
};

// 行ベクトル規約（D3D）の 点 * 行列。
void TransformPoint4(const D3DMATRIX& m, const float p[3], float out[4]) {
    for (int c = 0; c < 4; ++c)
        out[c] = m.m[0][c] * p[0] + m.m[1][c] * p[1] + m.m[2][c] * p[2] + m.m[3][c];
}

// 現在のワールド/ビュー/射影で点を画面座標へ。
struct Projector {
    D3DMATRIX world{};
    D3DMATRIX view{};
    D3DMATRIX proj{};
    float halfW = 1.0f, halfH = 1.0f, cx = 0.0f, cy = 0.0f;

    void Setup(MMDApp* app, IDirect3DDevice9* device) {
        SetupView(app, device, g_activeView);
    }

    // そのビューを最後に描いたときの変換で投影する。デバイスの WORLD は
    // 移植側の操作軸の描画などで書き換わっていることがあるので頼らない。
    void SetupView(MMDApp* app, IDirect3DDevice9* device, int index) {
        const ViewCamera& cam = g_views[index];
        RECT vp = cam.rect;
        if (cam.valid) {
            world = cam.world;
            view = cam.view;
            proj = cam.proj;
        } else {
            device->GetTransform(D3DTS_WORLD, &world);
            device->GetTransform(D3DTS_VIEW, &view);
            device->GetTransform(D3DTS_PROJECTION, &proj);
            vp = app->ViewportRect();
        }
        halfW = static_cast<float>(vp.right - vp.left) * 0.5f;
        halfH = static_cast<float>(vp.bottom - vp.top) * 0.5f;
        cx = static_cast<float>(vp.left + vp.right) * 0.5f;
        cy = static_cast<float>(vp.top + vp.bottom) * 0.5f;
    }

    Projected operator()(const float p[3]) const {
        float a[4];
        TransformPoint4(world, p, a);
        const float a3[3] = {a[0], a[1], a[2]};
        float b[4];
        TransformPoint4(view, a3, b);
        const float b3[3] = {b[0], b[1], b[2]};
        float c[4];
        TransformPoint4(proj, b3, c);
        const float w =
            proj.m[0][3] * b3[0] + proj.m[1][3] * b3[1] + proj.m[2][3] * b3[2] + proj.m[3][3];
        if (w <= 0.001f)
            return Projected{-1.0e9f, -1.0e9f, -1.0f};
        return Projected{cx + c[0] / w * halfW, cy - c[1] / w * halfH, w};
    }
};

// bone.matInit はバインド姿勢から現在のワールドへの行列。剛体やジョイントの
// 座標もバインド空間なので、同じ行列で現在位置に送れる。
void ApplyBoneMatrix(const mdl::BoneRecord& bone, const float in[3], float out[3]) {
    for (int r = 0; r < 3; ++r)
        out[r] = bone.matInit[r] * in[0] + bone.matInit[4 + r] * in[1] +
                 bone.matInit[8 + r] * in[2] + bone.matInit[12 + r];
}

bool RigidWorld(mdl::ModelRecord* model, int index, float out[3]) {
    if (model == nullptr || model->rigidTable == nullptr ||
        index >= static_cast<int>(model->rigidCount))
        return false;
    const mdl::RigidRecord& rb = model->rigidTable[index];
    const int bi = rb.boneIndex;
    if (model->boneTable != nullptr && bi >= 0 && bi < static_cast<int>(model->boneCount)) {
        // 読み込み時にボーン相対へ直されている（pmx_load.cpp の
        // rb.position -= bonePosition）ので、素の位置に戻してから変換する。
        const mdl::BoneRecord& bone = model->boneTable[bi];
        const float local[3] = {bone.position[0] + rb.position[0],
                                bone.position[1] + rb.position[1],
                                bone.position[2] + rb.position[2]};
        ApplyBoneMatrix(bone, local, out);
        return true;
    }
    out[0] = rb.position[0];
    out[1] = rb.position[1];
    out[2] = rb.position[2];
    return true;
}

bool JointWorld(mdl::ModelRecord* model, int index, float out[3]) {
    if (model == nullptr || model->jointTable == nullptr ||
        index >= static_cast<int>(model->jointCount))
        return false;
    const mdl::JointRecord& jt = model->jointTable[index];
    // ジョイントはボーンに直接つかないので、片側の剛体のボーンを借りる。
    const int ra = jt.rigidA;
    if (model->rigidTable != nullptr && ra >= 0 && ra < static_cast<int>(model->rigidCount)) {
        const int bi = model->rigidTable[ra].boneIndex;
        if (model->boneTable != nullptr && bi >= 0 && bi < static_cast<int>(model->boneCount)) {
            ApplyBoneMatrix(model->boneTable[bi], jt.position, out);
            return true;
        }
    }
    out[0] = jt.position[0];
    out[1] = jt.position[1];
    out[2] = jt.position[2];
    return true;
}

// スキニング後の頂点バッファの 1 頂点の大きさ。PMX は追加 UV 1 つにつき
// 16 バイト伸びる（model_skinning.cpp の stride = 32 + 16 * additionalUv）。
// バッファ自身の大きさから割り出す。
UINT SkinnedStride(const mdl::ModelRecord* model) {
    auto* vb = static_cast<IDirect3DVertexBuffer9*>(model->vertexBuffer);
    D3DVERTEXBUFFER_DESC desc{};
    if (vb != nullptr && model->vertexCount != 0 && SUCCEEDED(vb->GetDesc(&desc)) &&
        desc.Size / model->vertexCount >= 32)
        return desc.Size / model->vertexCount;
    return 32u + 16u * model->pmxAdditionalUvCount;
}

// スキニング後の頂点を画面座標へ落とす。戻り値 false で取得失敗。
bool ProjectSkinnedVertices(MMDApp* app, mdl::ModelRecord* model, std::vector<Projected>& out) {
    if (model == nullptr || model->vertexCount == 0)
        return false;
    D3DRenderer* sub = app->Renderer();
    IDirect3DDevice9* device = sub != nullptr ? sub->device : nullptr;
    auto* vb = static_cast<IDirect3DVertexBuffer9*>(model->vertexBuffer);
    if (device == nullptr || vb == nullptr)
        return false;
    Projector project;
    project.Setup(app, device);

    const UINT count = model->vertexCount;
    const UINT stride = SkinnedStride(model);
    unsigned char* raw = nullptr;
    if (FAILED(vb->Lock(0, stride * count, reinterpret_cast<void**>(&raw), D3DLOCK_READONLY)) ||
        raw == nullptr)
        return false;
    out.resize(count);
    for (UINT i = 0; i < count; ++i)
        out[i] = project(reinterpret_cast<const float*>(raw + stride * i));
    vb->Unlock();
    return true;
}

void ResizeSelectionArrays(mdl::ModelRecord* model) {
    if (model == nullptr)
        return;
    g_vertSelected.assign(model->vertexCount, 0);
    g_boneSelected.assign(model->boneCount, 0);
    g_rigidSelected.assign(model->rigidCount, 0);
    g_jointSelected.assign(model->jointCount, 0);
}

void ClearMeshSelection() {
    std::fill(g_vertSelected.begin(), g_vertSelected.end(), static_cast<unsigned char>(0));
    std::fill(g_boneSelected.begin(), g_boneSelected.end(), static_cast<unsigned char>(0));
    std::fill(g_rigidSelected.begin(), g_rigidSelected.end(), static_cast<unsigned char>(0));
    std::fill(g_jointSelected.begin(), g_jointSelected.end(), static_cast<unsigned char>(0));
}

// 選択形状の判定。shape: 0 単独 / 1 ボックス / 2 サークル
bool InSelectRegion(const viewerapp::PickRequest& req, float px, float py) {
    switch (req.shape) {
    case viewerapp::SelectShape::Box: {
        const float x0 = req.x < req.x2 ? req.x : req.x2;
        const float x1 = req.x < req.x2 ? req.x2 : req.x;
        const float y0 = req.y < req.y2 ? req.y : req.y2;
        const float y1 = req.y < req.y2 ? req.y2 : req.y;
        return px >= x0 && px <= x1 && py >= y0 && py <= y1;
    }
    case viewerapp::SelectShape::Circle: {
        const float dx = px - req.x;
        const float dy = py - req.y;
        return dx * dx + dy * dy <= req.radius * req.radius;
    }
    default:
        break;
    }
    const float dx = px - req.x;
    const float dy = py - req.y;
    const float tol = 9.0f * UiScale(); // 9px 相当
    return dx * dx + dy * dy <= tol * tol;
}

// 単独選択の候補。画面上の近さ → 奥行き の順で良し悪しを決める。
struct PickCandidate {
    int target = -1; // viewerapp::SelectTarget を int にしたもの
    int index = -1;
    float d2 = 0.0f;
    float w = 0.0f;
};

bool PreferCandidate(const PickCandidate& have, const PickCandidate& cand) {
    if (cand.target < 0)
        return false;
    if (have.target < 0)
        return true;
    if (cand.d2 < have.d2 - 1.0f)
        return true;
    if (cand.d2 > have.d2 + 1.0f)
        return false;
    return cand.w < have.w; // ほぼ同じ近さなら手前を採る
}

// 点で表されるもの（ボーン／剛体／ジョイント）をまとめて拾う。
// 単独選択なら best を更新するだけ、範囲選択なら flags を立てて件数を返す。
template <typename GetPos>
int PickPoints(const viewerapp::PickRequest& req, const Projector& project, bool single,
               int count, int kind, std::vector<unsigned char>& flags, PickCandidate* best,
               GetPos getPos) {
    int hits = 0;
    for (int i = 0; i < count; ++i) {
        float wpos[3];
        if (!getPos(i, wpos))
            continue;
        const Projected p = project(wpos);
        if (p.w <= 0.0f || !InSelectRegion(req, p.x, p.y))
            continue;
        if (!single) {
            if (static_cast<size_t>(i) < flags.size()) {
                flags[static_cast<size_t>(i)] = 1;
                ++hits;
            }
            continue;
        }
        const float dx = p.x - req.x;
        const float dy = p.y - req.y;
        PickCandidate cand;
        cand.target = kind;
        cand.index = i;
        cand.d2 = dx * dx + dy * dy;
        cand.w = p.w;
        if (PreferCandidate(*best, cand))
            *best = cand;
    }
    return hits;
}

// まとめて拾う。対象は複数同時に有効にできる（req.targets のビット和）。
// 単独選択では有効な対象すべてを見て、カーソルにいちばん近いものを1つだけ選ぶ。
// 面は広い範囲に当たるので、点のものが1つも当たらなかったときだけ採る。
// 戻り値 true で「何か拾えた」。
bool PickInRegion(MMDApp* app, mdl::ModelRecord* model, const viewerapp::PickRequest& req) {
    if (app == nullptr || model == nullptr)
        return false;
    D3DRenderer* sub = app->Renderer();
    IDirect3DDevice9* device = sub != nullptr ? sub->device : nullptr;
    if (device == nullptr)
        return false;
    ResizeSelectionArrays(model);
    if (!req.additive)
        ClearMeshSelection();

    const bool single = req.shape == viewerapp::SelectShape::Single;
    const auto want = [&](viewerapp::SelectTarget target) {
        return (req.targets & (1u << static_cast<unsigned>(target))) != 0;
    };
    Projector project;
    project.Setup(app, device);

    int hits = 0;
    PickCandidate best;

    if (want(viewerapp::SelectTarget::Bone) && model->boneTable != nullptr) {
        hits += PickPoints(req, project, single, static_cast<int>(model->boneCount),
                           static_cast<int>(viewerapp::SelectTarget::Bone), g_boneSelected, &best,
                           [&](int i, float out[3]) {
                               // 画面に出ていないボーンは拾わない。見えている
                               // ものだけが選べるほうが迷わない（間引きを切れば全部拾える）。
                               if (!g_boneMask.empty() &&
                                   static_cast<size_t>(i) < g_boneMask.size() &&
                                   !g_boneMask[static_cast<size_t>(i)])
                                   return false;
                               BoneWorld(model->boneTable[i], out);
                               return true;
                           });
    }
    if (want(viewerapp::SelectTarget::Rigid)) {
        hits += PickPoints(req, project, single, static_cast<int>(model->rigidCount),
                           static_cast<int>(viewerapp::SelectTarget::Rigid), g_rigidSelected,
                           &best, [&](int i, float out[3]) {
                               // 隠しているグループの剛体は拾わない。
                               if (model->rigidTable != nullptr &&
                                   ((g_rigidGroupMask >> (model->rigidTable[i].group & 15)) & 1u) ==
                                       0)
                                   return false;
                               return RigidWorld(model, i, out);
                           });
    }
    if (want(viewerapp::SelectTarget::Joint)) {
        hits += PickPoints(req, project, single, static_cast<int>(model->jointCount),
                           static_cast<int>(viewerapp::SelectTarget::Joint), g_jointSelected,
                           &best, [&](int i, float out[3]) { return JointWorld(model, i, out); });
    }

    // 頂点と面はスキニング後の全頂点を投影するので、要るときだけ計算する。
    const bool wantVertex = want(viewerapp::SelectTarget::Vertex);
    const bool wantFace = want(viewerapp::SelectTarget::Face);
    int bestTri = -1;
    std::vector<Projected> pts;
    if ((wantVertex || wantFace) && ProjectSkinnedVertices(app, model, pts)) {
        if (wantVertex) {
            for (size_t i = 0; i < pts.size(); ++i) {
                if (pts[i].w <= 0.0f || !InSelectRegion(req, pts[i].x, pts[i].y))
                    continue;
                if (!single) {
                    if (i < g_vertSelected.size()) {
                        g_vertSelected[i] = 1;
                        ++hits;
                    }
                    continue;
                }
                const float dx = pts[i].x - req.x;
                const float dy = pts[i].y - req.y;
                PickCandidate cand;
                cand.target = static_cast<int>(viewerapp::SelectTarget::Vertex);
                cand.index = static_cast<int>(i);
                cand.d2 = dx * dx + dy * dy;
                cand.w = pts[i].w;
                if (PreferCandidate(best, cand))
                    best = cand;
            }
        }
        const std::int32_t* idx = model->indices;
        const UINT triangles = model->indexCount / 3;
        if (wantFace && idx != nullptr && triangles != 0) {
            float bestW = 0.0f;
            for (UINT tri = 0; tri < triangles; ++tri) {
                const std::int32_t i0 = idx[tri * 3 + 0];
                const std::int32_t i1 = idx[tri * 3 + 1];
                const std::int32_t i2 = idx[tri * 3 + 2];
                if (i0 < 0 || i1 < 0 || i2 < 0 || static_cast<size_t>(i0) >= pts.size() ||
                    static_cast<size_t>(i1) >= pts.size() || static_cast<size_t>(i2) >= pts.size())
                    continue;
                const Projected& a = pts[i0];
                const Projected& b = pts[i1];
                const Projected& c = pts[i2];
                if (a.w <= 0.0f || b.w <= 0.0f || c.w <= 0.0f)
                    continue;
                if (!single) {
                    // 範囲選択は3頂点とも入っている面だけ
                    if (InSelectRegion(req, a.x, a.y) && InSelectRegion(req, b.x, b.y) &&
                        InSelectRegion(req, c.x, c.y)) {
                        g_vertSelected[i0] = 1;
                        g_vertSelected[i1] = 1;
                        g_vertSelected[i2] = 1;
                        ++hits;
                    }
                    continue;
                }
                const float d1 = (req.x - b.x) * (a.y - b.y) - (a.x - b.x) * (req.y - b.y);
                const float d2 = (req.x - c.x) * (b.y - c.y) - (b.x - c.x) * (req.y - c.y);
                const float d3 = (req.x - a.x) * (c.y - a.y) - (c.x - a.x) * (req.y - a.y);
                if (((d1 < 0.0f) || (d2 < 0.0f) || (d3 < 0.0f)) &&
                    ((d1 > 0.0f) || (d2 > 0.0f) || (d3 > 0.0f)))
                    continue; // 三角形の外
                const float w = (a.w + b.w + c.w) / 3.0f;
                if (bestTri < 0 || w < bestW) {
                    bestTri = static_cast<int>(tri);
                    bestW = w;
                }
            }
        }
    }

    if (!single)
        return hits > 0;

    if (best.target >= 0) {
        switch (static_cast<viewerapp::SelectTarget>(best.target)) {
        case viewerapp::SelectTarget::Bone:
            g_boneSelected[static_cast<size_t>(best.index)] = 1;
            model->selectedBone = best.index;
            // IsSelectedRoot は boneSelection[] を見る。これを立てないと
            // 移植側のボーン操作がそのボーンを動かしてくれない。
            if (model->boneSelection != nullptr) {
                std::memset(model->boneSelection, 0, model->boneCount);
                model->boneSelection[best.index] = 1;
            }
            break;
        case viewerapp::SelectTarget::Rigid:
            g_rigidSelected[static_cast<size_t>(best.index)] = 1;
            break;
        case viewerapp::SelectTarget::Joint:
            g_jointSelected[static_cast<size_t>(best.index)] = 1;
            break;
        default:
            g_vertSelected[static_cast<size_t>(best.index)] = 1;
            break;
        }
        return true;
    }
    if (bestTri >= 0 && model->indices != nullptr) {
        for (int k = 0; k < 3; ++k) {
            const std::int32_t vi = model->indices[bestTri * 3 + k];
            if (vi >= 0 && static_cast<size_t>(vi) < g_vertSelected.size())
                g_vertSelected[vi] = 1;
        }
        return true;
    }
    return false;
}

void WriteJsonName(FILE* f, const char* sjis) {
    // SJIS -> UTF-8。JSON なのでそのまま入れられる形にする。
    wchar_t wide[128]{};
    char utf8[384]{};
    MultiByteToWideChar(932, 0, sjis, -1, wide, 128);
    WideCharToMultiByte(CP_UTF8, 0, wide, -1, utf8, sizeof(utf8), nullptr, nullptr);
    std::fputc('"', f);
    for (const char* p = utf8; *p != '\0'; ++p) {
        if (*p == '"' || *p == '\\')
            std::fputc('\\', f);
        std::fputc(*p, f);
    }
    std::fputc('"', f);
}

// 選択をファイルに書き出す。Blender 側はこの座標・名前で引き当てる。
int WriteSelection(MMDApp* app, const wchar_t* path, const char* mode) {
    mdl::ModelRecord* model = app != nullptr ? app->ModelSlot(0) : nullptr;
    if (model == nullptr)
        return 0;
    FILE* f = nullptr;
    if (_wfopen_s(&f, path, L"wt") != 0 || f == nullptr)
        return 0;
    std::fprintf(f, "{\n");
    std::fprintf(f, "  \"format\": \"mmd_pbe_selection/2\",\n");
    std::fprintf(f, "  \"mode\": \"%s\",\n", mode);

    int written = 0;
    std::fprintf(f, "  \"vertices\": [\n");
    if (model->pmxVertices != nullptr) {
        const UINT count = model->vertexCount;
        for (UINT i = 0; i < count && i < g_vertSelected.size(); ++i) {
            if (!g_vertSelected[i])
                continue;
            const float* co = model->pmxVertices[i].position;
            std::fprintf(f, "%s    [%d, %.6f, %.6f, %.6f]", written ? ",\n" : "",
                         static_cast<int>(i), co[0], co[1], co[2]);
            ++written;
        }
    }
    std::fprintf(f, "\n  ],\n  \"names\": [\n");
    int names = 0;
    const auto emitName = [&](const char* name) {
        if (names)
            std::fprintf(f, ",\n");
        std::fprintf(f, "    ");
        WriteJsonName(f, name);
        ++names;
    };
    for (size_t i = 0; i < g_boneSelected.size(); ++i)
        if (g_boneSelected[i] && model->boneTable != nullptr)
            emitName(model->boneTable[i].name);
    for (size_t i = 0; i < g_rigidSelected.size(); ++i)
        if (g_rigidSelected[i] && model->rigidTable != nullptr)
            emitName(model->rigidTable[i].name);
    for (size_t i = 0; i < g_jointSelected.size(); ++i)
        if (g_jointSelected[i] && model->jointTable != nullptr)
            emitName(model->jointTable[i].name);
    std::fprintf(f, "\n  ],\n  \"count\": %d\n}\n", written + names);
    std::fclose(f);
    return written + names;
}

// --- ギズモ -----------------------------------------------------------------
// 出す内容はボーンのフラグで決まる。移動可(0x0004)なら3軸、回転可(0x0002)なら
// 3リング、両方なら両方。掴んだ軸／リングに応じて移植側の操作モードへ渡す。
//   移動: interactionDragMode 10..12（ローカル軸移動）
//   回転: interactionDragMode  4..6（ローカル軸回転）
// どちらも縦ドラッグ量で動く（MMD の仕様）。
constexpr std::uint16_t kBoneRotatable = 0x0002;
constexpr std::uint16_t kBoneMovable = 0x0004;

//
// 掴みやすさのために次のようにしている。
//   ・大きさは画面上で一定（分割してもビューが変わっても同じ px）
//   ・移動軸はリングの外まで伸ばして先に矢印を付ける。リングと重ならない
//     矢印の周りをいちばん広く掴める
//   ・線を太く、縁取りつきで描く
//   ・リングの奥側は薄く描き、手前側を優先して掴む
//   ・真横から見えて線になったリングや、こちらを向いて点になった軸は掴めない
//   ・カーソルの下で掴めるものを黄色く光らせる（押す前に分かる）
struct GizmoAxes {
    float origin[3];
    float axis[3][3];
    float length; // リングの半径（ワールド単位）
    bool movable;
    bool rotatable;
};

constexpr float kGizmoRadiusPx = 70.0f;  // リングの半径（96dpi 基準）
constexpr float kAxisReach = 1.4f;       // 移動軸の長さ（リング半径に対して）
constexpr float kArrowLengthPx = 16.0f;
constexpr float kArrowHalfWidthPx = 6.5f;
constexpr int kGizmoRingSegments = 64;

int g_gizmoHover = 0; // カーソルの下にあるギズモの部分（interactionDragMode）

bool BuildGizmo(MMDApp* app, mdl::ModelRecord* model, GizmoAxes* out, int viewIndex) {
    if (model == nullptr || model->boneTable == nullptr || model->selectedBone < 0 ||
        model->selectedBone >= static_cast<int>(model->boneCount))
        return false;
    const mdl::BoneRecord& bone = model->boneTable[model->selectedBone];
    out->movable = (bone.flags & kBoneMovable) != 0;
    out->rotatable = (bone.flags & kBoneRotatable) != 0;
    if (!out->movable && !out->rotatable)
        return false;
    BoneWorld(bone, out->origin);
    // 操作側（ApplyLocalAxisBoneMove）と同じ軸を使う。
    float basis[16]{};
    BoneLocalAxes(model, basis);
    for (int a = 0; a < 3; ++a) {
        const float mx = basis[a * 4 + 0], my = basis[a * 4 + 1], mz = basis[a * 4 + 2];
        float v[3] = {bone.matInit[0] * mx + bone.matInit[4] * my + bone.matInit[8] * mz,
                      bone.matInit[1] * mx + bone.matInit[5] * my + bone.matInit[9] * mz,
                      bone.matInit[2] * mx + bone.matInit[6] * my + bone.matInit[10] * mz};
        const float len = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        const float inv = len > 1.0e-6f ? 1.0f / len : 0.0f;
        for (int c = 0; c < 3; ++c)
            out->axis[a][c] = v[c] * inv;
        if (inv == 0.0f) {
            out->axis[a][0] = out->axis[a][1] = out->axis[a][2] = 0.0f;
            out->axis[a][a] = 1.0f;
        }
    }
    // ボーンの奥行きでの 1px あたりのワールド長から、画面上で一定の大きさにする。
    D3DRenderer* sub = app->Renderer();
    IDirect3DDevice9* device = sub != nullptr ? sub->device : nullptr;
    if (device == nullptr)
        return false;
    Projector project;
    project.SetupView(app, device, viewIndex);
    const Projected o = project(out->origin);
    const float m11 = std::fabs(project.proj.m[1][1]);
    if (o.w <= 0.0f || m11 < 1.0e-6f)
        return false;
    float radiusPx = kGizmoRadiusPx * UiScale();
    const float paneLimit = (project.halfW < project.halfH ? project.halfW : project.halfH) * 0.55f;
    if (radiusPx > paneLimit)
        radiusPx = paneLimit;
    out->length = radiusPx * o.w / (m11 * project.halfH);
    return true;
}

// 点と線分の距離（画面座標）。
float DistanceToSegment(float px, float py, float ax, float ay, float bx, float by) {
    const float dx = bx - ax, dy = by - ay;
    const float len2 = dx * dx + dy * dy;
    float t = len2 > 1.0e-6f ? ((px - ax) * dx + (py - ay) * dy) / len2 : 0.0f;
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    const float qx = ax + dx * t, qy = ay + dy * t;
    return std::sqrt((px - qx) * (px - qx) + (py - qy) * (py - qy));
}

// ベクトルの視線方向成分。負なら手前。WORLD は回転と平行移動だけ。
float DepthOf(const D3DMATRIX& world, const float v[3]) {
    return v[0] * world.m[0][2] + v[1] * world.m[1][2] + v[2] * world.m[2][2];
}

// ギズモのどの部分を掴んだか。戻り値は interactionDragMode（0 なら外れ）。
// 距離に部位ごとの不利を足した値が最小のものを採る。
int HitTestGizmoInView(MMDApp* app, mdl::ModelRecord* model, float mx, float my, int viewIndex) {
    GizmoAxes g{};
    if (!BuildGizmo(app, model, &g, viewIndex))
        return 0;
    D3DRenderer* sub = app->Renderer();
    IDirect3DDevice9* device = sub != nullptr ? sub->device : nullptr;
    if (device == nullptr)
        return 0;
    Projector project;
    project.SetupView(app, device, viewIndex);
    const Projected o = project(g.origin);
    if (o.w <= 0.0f)
        return 0;

    const float px = UiScale();
    int best = 0;
    float bestScore = 1.0e30f;
    const auto offer = [&](float distance, float reach, float penalty, int mode) {
        if (distance <= reach && distance + penalty < bestScore) {
            bestScore = distance + penalty;
            best = mode;
        }
    };

    if (g.movable) {
        for (int a = 0; a < 3; ++a) {
            const float ringEnd[3] = {g.origin[0] + g.axis[a][0] * g.length,
                                      g.origin[1] + g.axis[a][1] * g.length,
                                      g.origin[2] + g.axis[a][2] * g.length};
            const float tip[3] = {g.origin[0] + g.axis[a][0] * g.length * kAxisReach,
                                  g.origin[1] + g.axis[a][1] * g.length * kAxisReach,
                                  g.origin[2] + g.axis[a][2] * g.length * kAxisReach};
            const Projected r = project(ringEnd);
            const Projected p = project(tip);
            if (p.w <= 0.0f || r.w <= 0.0f)
                continue;
            const float sx = p.x - o.x, sy = p.y - o.y;
            if (sx * sx + sy * sy < 14.0f * 14.0f * px * px)
                continue; // こちらを向いて点になっている
            offer(DistanceToSegment(mx, my, r.x, r.y, p.x, p.y), 14.0f * px, 0.0f, 10 + a);
            offer(DistanceToSegment(mx, my, o.x, o.y, r.x, r.y), 9.0f * px, 4.0f * px, 10 + a);
        }
    }
    if (g.rotatable) {
        for (int a = 0; a < 3; ++a) {
            const float facing = std::fabs(DepthOf(project.world, g.axis[a]));
            if (facing < 0.1f)
                continue; // 真横から見えて線になっている
            const float* u = g.axis[(a + 1) % 3];
            const float* v = g.axis[(a + 2) % 3];
            const float slant = (1.0f - facing) * 4.0f * px;
            Projected prev{};
            for (int seg = 0; seg <= kGizmoRingSegments; ++seg) {
                const float t = 6.2831853f * static_cast<float>(seg) / kGizmoRingSegments;
                const float cs = std::cos(t) * g.length, sn = std::sin(t) * g.length;
                const float off[3] = {u[0] * cs + v[0] * sn, u[1] * cs + v[1] * sn,
                                      u[2] * cs + v[2] * sn};
                const float p3[3] = {g.origin[0] + off[0], g.origin[1] + off[1],
                                     g.origin[2] + off[2]};
                const Projected p = project(p3);
                if (seg > 0 && p.w > 0.0f && prev.w > 0.0f) {
                    const float d = DistanceToSegment(mx, my, prev.x, prev.y, p.x, p.y);
                    const bool front = DepthOf(project.world, off) <= 0.0f;
                    offer(d, (front ? 10.0f : 6.0f) * px, slant + (front ? 0.0f : 6.0f * px),
                          4 + a);
                }
                prev = p;
            }
        }
    }
    return best;
}

int HitTestGizmo(MMDApp* app, mdl::ModelRecord* model, float mx, float my) {
    return HitTestGizmoInView(app, model, mx, my, g_activeView);
}

// カーソルの下の部分を毎フレーム調べて、押す前に光らせる。
void UpdateGizmoHover(MMDApp* app, HWND hwnd) {
    if (g_drag.boneDrag) {
        g_gizmoHover = g_drag.gizmoMode;
        return;
    }
    g_gizmoHover = 0;
    if (g_drag.orbiting || g_drag.panning || g_drag.regionSelect || GetForegroundWindow() != hwnd ||
        !viewerapp::TargetEnabled(viewerapp::SelectTarget::Bone))
        return;
    POINT p{};
    if (!GetCursorPos(&p) || WindowFromPoint(p) != hwnd)
        return;
    ScreenToClient(hwnd, &p);
    if (!InView(p.x, p.y))
        return;
    g_gizmoHover = HitTestGizmoInView(app, app->ModelSlot(0), static_cast<float>(p.x),
                                      static_cast<float>(p.y), ViewIndexAt(p.x, p.y));
}

// --- 剛体・ジョイントの形状表示（PMXE風）-----------------------------------
// 形は単位球・単位立方体・単位円柱の3つだけ静的に作っておき、剛体ごとに
// ワールド行列を差し替えて描く。毎フレーム頂点を作り直すより軽い。
// 色は剛体グループごと。半透明で、Zは読むが書かないので体に溶け込む。
struct Mat4 {
    float m[16];
};

Mat4 MatIdentity() {
    Mat4 r{};
    r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
    return r;
}

Mat4 MatMul(const Mat4& a, const Mat4& b) {
    Mat4 r{};
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) {
            float s = 0.0f;
            for (int k = 0; k < 4; ++k)
                s += a.m[i * 4 + k] * b.m[k * 4 + j];
            r.m[i * 4 + j] = s;
        }
    return r;
}

Mat4 MatTranslate(float x, float y, float z) {
    Mat4 r = MatIdentity();
    r.m[12] = x;
    r.m[13] = y;
    r.m[14] = z;
    return r;
}

Mat4 MatScale(float x, float y, float z) {
    Mat4 r = MatIdentity();
    r.m[0] = x;
    r.m[5] = y;
    r.m[10] = z;
    return r;
}

Mat4 MatRotX(float a) {
    Mat4 r = MatIdentity();
    const float c = std::cos(a), s = std::sin(a);
    r.m[5] = c;
    r.m[6] = s;
    r.m[9] = -s;
    r.m[10] = c;
    return r;
}

Mat4 MatRotY(float a) {
    Mat4 r = MatIdentity();
    const float c = std::cos(a), s = std::sin(a);
    r.m[0] = c;
    r.m[2] = -s;
    r.m[8] = s;
    r.m[10] = c;
    return r;
}

Mat4 MatRotZ(float a) {
    Mat4 r = MatIdentity();
    const float c = std::cos(a), s = std::sin(a);
    r.m[0] = c;
    r.m[1] = s;
    r.m[4] = -s;
    r.m[5] = c;
    return r;
}

Mat4 BoneMat4(const mdl::BoneRecord& bone) {
    Mat4 r{};
    for (int i = 0; i < 16; ++i)
        r.m[i] = bone.matInit[i];
    return r;
}

struct ShapeMesh {
    IDirect3DVertexBuffer9* vb = nullptr;
    int triangles = 0;
};
ShapeMesh g_sphereMesh;
ShapeMesh g_boxMesh;
ShapeMesh g_cylinderMesh;

struct PlainVertex {
    float x, y, z;
};

ShapeMesh MakeMesh(IDirect3DDevice9* device, const std::vector<PlainVertex>& verts) {
    ShapeMesh mesh;
    if (verts.empty())
        return mesh;
    const UINT bytes = static_cast<UINT>(verts.size() * sizeof(PlainVertex));
    if (FAILED(device->CreateVertexBuffer(bytes, D3DUSAGE_WRITEONLY, D3DFVF_XYZ,
                                          D3DPOOL_MANAGED, &mesh.vb, nullptr)))
        return mesh;
    void* dst = nullptr;
    if (SUCCEEDED(mesh.vb->Lock(0, bytes, &dst, 0)) && dst != nullptr) {
        std::memcpy(dst, verts.data(), bytes);
        mesh.vb->Unlock();
    }
    mesh.triangles = static_cast<int>(verts.size() / 3);
    return mesh;
}

void BuildShapeMeshes(IDirect3DDevice9* device) {
    if (g_sphereMesh.vb != nullptr || device == nullptr)
        return;
    // 単位球（経度12・緯度8）
    {
        std::vector<PlainVertex> v;
        constexpr int kLon = 12, kLat = 8;
        const auto at = [](int i, int j) {
            const float theta = 3.14159265f * static_cast<float>(j) / kLat;
            const float phi = 6.2831853f * static_cast<float>(i) / kLon;
            return PlainVertex{std::sin(theta) * std::cos(phi), std::cos(theta),
                               std::sin(theta) * std::sin(phi)};
        };
        for (int j = 0; j < kLat; ++j)
            for (int i = 0; i < kLon; ++i) {
                const PlainVertex a = at(i, j), b = at(i + 1, j);
                const PlainVertex c = at(i, j + 1), d = at(i + 1, j + 1);
                v.push_back(a); v.push_back(b); v.push_back(c);
                v.push_back(b); v.push_back(d); v.push_back(c);
            }
        g_sphereMesh = MakeMesh(device, v);
    }
    // 単位立方体（±1）
    {
        std::vector<PlainVertex> v;
        const float s = 1.0f;
        const PlainVertex p[8] = {{-s, -s, -s}, {s, -s, -s}, {s, s, -s}, {-s, s, -s},
                                  {-s, -s, s},  {s, -s, s},  {s, s, s},  {-s, s, s}};
        const int faces[6][4] = {{0, 1, 2, 3}, {5, 4, 7, 6}, {4, 0, 3, 7},
                                 {1, 5, 6, 2}, {3, 2, 6, 7}, {4, 5, 1, 0}};
        for (const auto& f : faces) {
            v.push_back(p[f[0]]); v.push_back(p[f[1]]); v.push_back(p[f[2]]);
            v.push_back(p[f[0]]); v.push_back(p[f[2]]); v.push_back(p[f[3]]);
        }
        g_boxMesh = MakeMesh(device, v);
    }
    // 単位円柱（半径1・高さ1、Y方向）
    {
        std::vector<PlainVertex> v;
        constexpr int kSeg = 12;
        for (int i = 0; i < kSeg; ++i) {
            const float a0 = 6.2831853f * static_cast<float>(i) / kSeg;
            const float a1 = 6.2831853f * static_cast<float>(i + 1) / kSeg;
            const PlainVertex b0{std::cos(a0), -0.5f, std::sin(a0)};
            const PlainVertex b1{std::cos(a1), -0.5f, std::sin(a1)};
            const PlainVertex t0{std::cos(a0), 0.5f, std::sin(a0)};
            const PlainVertex t1{std::cos(a1), 0.5f, std::sin(a1)};
            v.push_back(b0); v.push_back(b1); v.push_back(t0);
            v.push_back(b1); v.push_back(t1); v.push_back(t0);
        }
        g_cylinderMesh = MakeMesh(device, v);
    }
}

// PMXE のグループ色（_data/リスト表示用/剛体グループ.txt の既定値）。
// 不透明度も PMXE に合わせて通常 0.6（DrawBody::SolidAlphaRate）、選択中 0.9。
D3DCOLOR RigidGroupColor(int group, bool selected) {
    static const D3DCOLOR kPalette[16] = {
        0x99FFD47Fu, 0x99D4FF7Fu, 0x997FFF7Fu, 0x997FFFD4u, 0x997FD4FFu, 0x997F7FFFu,
        0x99D47FFFu, 0x99FF5400u, 0x99FFFF00u, 0x9900FF55u, 0x9900FFFFu, 0x990055FFu,
        0x995400FFu, 0x99FF00FFu, 0x99FF0054u, 0x997F7F00u};
    if (selected)
        return 0xE6FFC000u;
    return kPalette[group & 15];
}

// 剛体のワールド行列（pmx_load.cpp:1546 と同じ合成）。
bool RigidMatrix(mdl::ModelRecord* model, int index, const Mat4& frameWorld, Mat4* out,
                 float scaleOut[3], int* shape) {
    if (model == nullptr || model->rigidTable == nullptr ||
        index >= static_cast<int>(model->rigidCount) || model->boneTable == nullptr)
        return false;
    const mdl::RigidRecord& rb = model->rigidTable[index];
    const int bi = rb.boneIndex >= 0 ? rb.boneIndex : 0;
    if (bi >= static_cast<int>(model->boneCount))
        return false;
    const mdl::BoneRecord& bone = model->boneTable[bi];
    Mat4 local = MatRotZ(rb.rotation[2]);
    local = MatMul(local, MatRotX(rb.rotation[0]));
    local = MatMul(local, MatRotY(rb.rotation[1]));
    local = MatMul(local, MatTranslate(rb.position[0], rb.position[1], rb.position[2]));
    local = MatMul(local, MatTranslate(bone.position[0], bone.position[1], bone.position[2]));
    *out = MatMul(MatMul(local, BoneMat4(bone)), frameWorld);
    scaleOut[0] = rb.size[0];
    scaleOut[1] = rb.size[1];
    scaleOut[2] = rb.size[2];
    *shape = rb.shape;
    return true;
}

void DrawShape(IDirect3DDevice9* device, const ShapeMesh& mesh, const Mat4& world) {
    if (mesh.vb == nullptr)
        return;
    device->SetTransform(D3DTS_WORLD, reinterpret_cast<const D3DMATRIX*>(world.m));
    device->SetStreamSource(0, mesh.vb, 0, sizeof(PlainVertex));
    device->DrawPrimitive(D3DPT_TRIANGLELIST, 0, mesh.triangles);
}

// 干渉表示（剛体の接触）で、いま接している剛体に 1。下の干渉表示で毎フレーム作る。
std::vector<unsigned char> g_contactRigid;
constexpr D3DCOLOR kContactRigidColor = 0xC0FF8C00u; // 接している剛体（橙）

void DrawRigidsAndJoints(MMDApp* app, IDirect3DDevice9* device, mdl::ModelRecord* model,
                         bool rigids, bool joints) {
    // 接している剛体は、剛体の表示が切れていても出す。
    const bool contacts = !g_contactRigid.empty() && model != nullptr &&
                          g_contactRigid.size() == model->rigidCount;
    if (model == nullptr || (!rigids && !joints && !contacts))
        return;
    BuildShapeMeshes(device);
    if (g_sphereMesh.vb == nullptr)
        return;

    D3DMATRIX saved{};
    device->GetTransform(D3DTS_WORLD, &saved);
    Mat4 frameWorld{};
    std::memcpy(frameWorld.m, &saved, sizeof(frameWorld.m));

    DWORD oldLighting = 0, oldZWrite = 0, oldCull = 0, oldBlend = 0, oldSrc = 0, oldDst = 0;
    DWORD oldColorOp = 0, oldColorArg = 0, oldAlphaOp = 0, oldAlphaArg = 0, oldFactor = 0;
    device->GetRenderState(D3DRS_LIGHTING, &oldLighting);
    device->GetRenderState(D3DRS_ZWRITEENABLE, &oldZWrite);
    device->GetRenderState(D3DRS_CULLMODE, &oldCull);
    device->GetRenderState(D3DRS_ALPHABLENDENABLE, &oldBlend);
    device->GetRenderState(D3DRS_SRCBLEND, &oldSrc);
    device->GetRenderState(D3DRS_DESTBLEND, &oldDst);
    device->GetRenderState(D3DRS_TEXTUREFACTOR, &oldFactor);
    device->GetTextureStageState(0, D3DTSS_COLOROP, &oldColorOp);
    device->GetTextureStageState(0, D3DTSS_COLORARG1, &oldColorArg);
    device->GetTextureStageState(0, D3DTSS_ALPHAOP, &oldAlphaOp);
    device->GetTextureStageState(0, D3DTSS_ALPHAARG1, &oldAlphaArg);

    device->SetRenderState(D3DRS_LIGHTING, FALSE);
    device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE); // 重なっても奥が消えない
    device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    device->SetTexture(0, nullptr);
    device->SetFVF(D3DFVF_XYZ);
    // 色は頂点に持たせず、描くたびに TEXTUREFACTOR で差し替える。
    device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TFACTOR);
    device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR);

    if (rigids || contacts) {
        const int count = static_cast<int>(model->rigidCount);
        for (int i = 0; i < count; ++i) {
            if (((g_rigidGroupMask >> (model->rigidTable[i].group & 15)) & 1u) == 0)
                continue;
            const bool touching = contacts && g_contactRigid[i] != 0;
            if (!rigids && !touching)
                continue;
            Mat4 world{};
            float size[3]{};
            int shape = 0;
            if (!RigidMatrix(model, i, frameWorld, &world, size, &shape))
                continue;
            const bool on = static_cast<size_t>(i) < g_rigidSelected.size() && g_rigidSelected[i];
            device->SetRenderState(D3DRS_TEXTUREFACTOR,
                                   touching ? kContactRigidColor
                                            : RigidGroupColor(model->rigidTable[i].group, on));
            if (shape == 1) {
                DrawShape(device, g_boxMesh, MatMul(MatScale(size[0], size[1], size[2]), world));
            } else if (shape == 2) {
                const float r = size[0];
                const float hh = size[1] * 0.5f;
                DrawShape(device, g_cylinderMesh,
                          MatMul(MatScale(r, size[1], r), world));
                DrawShape(device, g_sphereMesh,
                          MatMul(MatMul(MatScale(r, r, r), MatTranslate(0.0f, hh, 0.0f)), world));
                DrawShape(device, g_sphereMesh,
                          MatMul(MatMul(MatScale(r, r, r), MatTranslate(0.0f, -hh, 0.0f)), world));
            } else {
                const float r = size[0];
                DrawShape(device, g_sphereMesh, MatMul(MatScale(r, r, r), world));
            }
        }
    }

    if (joints) {
        // PMXE と同じく、小さな黄色い立方体。画面上の大きさを揃えたいので
        // カメラ距離に比例させる。正投影は同じ距離でも広く写るので大きめに。
        const float s = -app->CameraDistance() * 0.0028f *
                        (app->state.cameraPerspective != 0 ? 2.5f : 1.0f);
        const int count = static_cast<int>(model->jointCount);
        for (int i = 0; i < count; ++i) {
            float p[3];
            if (!JointWorld(model, i, p))
                continue;
            const bool on = static_cast<size_t>(i) < g_jointSelected.size() && g_jointSelected[i];
            device->SetRenderState(D3DRS_TEXTUREFACTOR, on ? 0xFFFF6000u : 0xE0FFE000u);
            DrawShape(device, g_boxMesh,
                      MatMul(MatMul(MatScale(s, s, s), MatTranslate(p[0], p[1], p[2])),
                             frameWorld));
        }
    }

    device->SetTextureStageState(0, D3DTSS_COLOROP, oldColorOp);
    device->SetTextureStageState(0, D3DTSS_COLORARG1, oldColorArg);
    device->SetTextureStageState(0, D3DTSS_ALPHAOP, oldAlphaOp);
    device->SetTextureStageState(0, D3DTSS_ALPHAARG1, oldAlphaArg);
    device->SetRenderState(D3DRS_TEXTUREFACTOR, oldFactor);
    device->SetRenderState(D3DRS_DESTBLEND, oldDst);
    device->SetRenderState(D3DRS_SRCBLEND, oldSrc);
    device->SetRenderState(D3DRS_ALPHABLENDENABLE, oldBlend);
    device->SetRenderState(D3DRS_CULLMODE, oldCull);
    device->SetRenderState(D3DRS_ZWRITEENABLE, oldZWrite);
    device->SetRenderState(D3DRS_LIGHTING, oldLighting);
    device->SetTransform(D3DTS_WORLD, &saved);
}

// --- 画面座標で描く太線（ギズモ・分割の枠）----------------------------------
// D3D9 の固定機能の線は 1px にしかならないので、四角形にして描く。
struct ScreenVertex {
    float x, y, z, rhw;
    D3DCOLOR color;
};
constexpr DWORD kScreenVertexFvf = D3DFVF_XYZRHW | D3DFVF_DIFFUSE;

struct LabelVertex {
    float x, y, z, rhw;
    D3DCOLOR color;
    float u, v;
};

void AddTriangle(std::vector<ScreenVertex>& out, float x0, float y0, float x1, float y1, float x2,
                 float y2, D3DCOLOR color) {
    out.push_back(ScreenVertex{x0, y0, 0.0f, 1.0f, color});
    out.push_back(ScreenVertex{x1, y1, 0.0f, 1.0f, color});
    out.push_back(ScreenVertex{x2, y2, 0.0f, 1.0f, color});
}

void AddThickLine(std::vector<ScreenVertex>& out, float x0, float y0, float x1, float y1,
                  float width, D3DCOLOR color) {
    const float dx = x1 - x0, dy = y1 - y0;
    const float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.0e-3f)
        return;
    const float nx = -dy / len * width * 0.5f, ny = dx / len * width * 0.5f;
    AddTriangle(out, x0 + nx, y0 + ny, x1 + nx, y1 + ny, x0 - nx, y0 - ny, color);
    AddTriangle(out, x0 - nx, y0 - ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, color);
}

// シーンの途中で自前の図形を描くための描画状態。抜けるときに元へ戻す。
class ScopedOverlayState {
public:
    explicit ScopedOverlayState(IDirect3DDevice9* device) : d_(device) {
        d_->GetRenderState(D3DRS_LIGHTING, &lighting_);
        d_->GetRenderState(D3DRS_ZENABLE, &z_);
        d_->GetRenderState(D3DRS_ZWRITEENABLE, &zWrite_);
        d_->GetRenderState(D3DRS_CULLMODE, &cull_);
        d_->GetRenderState(D3DRS_ALPHABLENDENABLE, &blend_);
        d_->GetRenderState(D3DRS_SRCBLEND, &src_);
        d_->GetRenderState(D3DRS_DESTBLEND, &dst_);
        d_->GetTextureStageState(0, D3DTSS_COLOROP, &colorOp_);
        d_->GetTextureStageState(0, D3DTSS_COLORARG1, &colorArg_);
        d_->GetTextureStageState(0, D3DTSS_ALPHAOP, &alphaOp_);
        d_->GetTextureStageState(0, D3DTSS_ALPHAARG1, &alphaArg_);
        d_->GetTextureStageState(1, D3DTSS_COLOROP, &stage1Color_);
        d_->GetTextureStageState(1, D3DTSS_ALPHAOP, &stage1Alpha_);
        d_->SetRenderState(D3DRS_LIGHTING, FALSE);
        d_->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
        d_->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        d_->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        d_->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        d_->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        d_->SetTexture(0, nullptr);
        d_->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        d_->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
        d_->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        d_->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
        d_->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
        d_->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    }
    ~ScopedOverlayState() {
        d_->SetTexture(0, nullptr);
        d_->SetTextureStageState(1, D3DTSS_ALPHAOP, stage1Alpha_);
        d_->SetTextureStageState(1, D3DTSS_COLOROP, stage1Color_);
        d_->SetTextureStageState(0, D3DTSS_ALPHAARG1, alphaArg_);
        d_->SetTextureStageState(0, D3DTSS_ALPHAOP, alphaOp_);
        d_->SetTextureStageState(0, D3DTSS_COLORARG1, colorArg_);
        d_->SetTextureStageState(0, D3DTSS_COLOROP, colorOp_);
        d_->SetRenderState(D3DRS_DESTBLEND, dst_);
        d_->SetRenderState(D3DRS_SRCBLEND, src_);
        d_->SetRenderState(D3DRS_ALPHABLENDENABLE, blend_);
        d_->SetRenderState(D3DRS_CULLMODE, cull_);
        d_->SetRenderState(D3DRS_ZWRITEENABLE, zWrite_);
        d_->SetRenderState(D3DRS_ZENABLE, z_);
        d_->SetRenderState(D3DRS_LIGHTING, lighting_);
    }
    ScopedOverlayState(const ScopedOverlayState&) = delete;
    ScopedOverlayState& operator=(const ScopedOverlayState&) = delete;

private:
    IDirect3DDevice9* d_;
    DWORD lighting_ = 0, z_ = 0, zWrite_ = 0, cull_ = 0, blend_ = 0, src_ = 0, dst_ = 0;
    DWORD colorOp_ = 0, colorArg_ = 0, alphaOp_ = 0, alphaArg_ = 0;
    DWORD stage1Color_ = 0, stage1Alpha_ = 0;
};

void DrawScreenTriangles(IDirect3DDevice9* device, const std::vector<ScreenVertex>& verts) {
    if (verts.size() < 3)
        return;
    device->SetFVF(kScreenVertexFvf);
    device->DrawPrimitiveUP(D3DPT_TRIANGLELIST, static_cast<UINT>(verts.size() / 3), verts.data(),
                            sizeof(ScreenVertex));
}

D3DCOLOR WithAlpha(D3DCOLOR color, unsigned alpha) {
    return (color & 0x00FFFFFFu) | (static_cast<D3DCOLOR>(alpha) << 24);
}

// 線を縁取りつきで足す。モデルの色に埋もれないようにする。
void AddOutlinedLine(std::vector<ScreenVertex>& out, float x0, float y0, float x1, float y1,
                     float width, float outline, D3DCOLOR color) {
    if (outline > 0.0f)
        AddThickLine(out, x0, y0, x1, y1, width + outline * 2.0f,
                     WithAlpha(0x00000000u, ((color >> 24) * 3u) / 5u));
    AddThickLine(out, x0, y0, x1, y1, width, color);
}

void DrawGizmo(MMDApp* app, IDirect3DDevice9* device, mdl::ModelRecord* model, int viewIndex) {
    GizmoAxes g{};
    if (!BuildGizmo(app, model, &g, viewIndex))
        return;
    Projector project;
    project.SetupView(app, device, viewIndex);
    const Projected o = project(g.origin);
    if (o.w <= 0.0f)
        return;

    constexpr D3DCOLOR kHot = 0xFFFFE040u;
    static const D3DCOLOR kAxisColor[3] = {0xFFFF4848u, 0xFF48E848u, 0xFF4890FFu};
    const float px = UiScale();
    const bool dragging = g_drag.boneDrag;
    const float baseWidth = 2.5f * px;
    const float hotWidth = 4.5f * px;
    const float outline = 1.0f * px;

    // 奥から手前の順に重ねる。掴める部分は最後に、いちばん上へ。
    std::vector<ScreenVertex> back, middle, front, hot;
    back.reserve(4096);
    front.reserve(4096);

    if (g.rotatable) {
        for (int a = 0; a < 3; ++a) {
            const int mode = 4 + a;
            const bool isHot = g_gizmoHover == mode;
            const float* u = g.axis[(a + 1) % 3];
            const float* v = g.axis[(a + 2) % 3];
            const float facing = std::fabs(DepthOf(project.world, g.axis[a]));
            // 線になったリングと、ドラッグ中の他の部分は控えめにする。
            unsigned alpha = facing < 0.1f ? 0x50u : 0xFFu;
            if (dragging && !isHot)
                alpha = 0x40u;
            Projected prev{};
            for (int seg = 0; seg <= kGizmoRingSegments; ++seg) {
                const float t = 6.2831853f * static_cast<float>(seg) / kGizmoRingSegments;
                const float cs = std::cos(t) * g.length, sn = std::sin(t) * g.length;
                const float off[3] = {u[0] * cs + v[0] * sn, u[1] * cs + v[1] * sn,
                                      u[2] * cs + v[2] * sn};
                const float p3[3] = {g.origin[0] + off[0], g.origin[1] + off[1],
                                     g.origin[2] + off[2]};
                const Projected p = project(p3);
                if (seg > 0 && p.w > 0.0f && prev.w > 0.0f) {
                    const bool isFront = DepthOf(project.world, off) <= 0.0f;
                    if (isHot) {
                        AddOutlinedLine(hot, prev.x, prev.y, p.x, p.y, hotWidth, outline,
                                        isFront ? kHot : WithAlpha(kHot, 0xA0u));
                    } else if (isFront) {
                        AddOutlinedLine(front, prev.x, prev.y, p.x, p.y, baseWidth, outline,
                                        WithAlpha(kAxisColor[a], alpha));
                    } else {
                        AddThickLine(back, prev.x, prev.y, p.x, p.y, baseWidth * 0.7f,
                                     WithAlpha(kAxisColor[a], alpha * 2u / 5u));
                    }
                }
                prev = p;
            }
        }
    }

    if (g.movable) {
        for (int a = 0; a < 3; ++a) {
            const int mode = 10 + a;
            const bool isHot = g_gizmoHover == mode;
            const float reach = g.length * kAxisReach;
            const float tip3[3] = {g.origin[0] + g.axis[a][0] * reach,
                                   g.origin[1] + g.axis[a][1] * reach,
                                   g.origin[2] + g.axis[a][2] * reach};
            const Projected tip = project(tip3);
            if (tip.w <= 0.0f)
                continue;
            const float dx = tip.x - o.x, dy = tip.y - o.y;
            const float len = std::sqrt(dx * dx + dy * dy);
            if (len < 3.0f)
                continue;
            const float ux = dx / len, uy = dy / len;
            const float arrowLen = std::min(kArrowLengthPx * px, len * 0.5f);
            const float halfW = kArrowHalfWidthPx * px * (isHot ? 1.25f : 1.0f);
            const float bx = tip.x - ux * arrowLen, by = tip.y - uy * arrowLen;
            unsigned alpha = 0xFFu;
            if (len < 14.0f * px || (dragging && !isHot))
                alpha = 0x50u;
            const D3DCOLOR color = isHot ? kHot : WithAlpha(kAxisColor[a], alpha);
            std::vector<ScreenVertex>& out = isHot ? hot : middle;
            AddOutlinedLine(out, o.x, o.y, bx, by, isHot ? hotWidth : baseWidth, outline, color);
            const float edge = outline * 1.6f;
            AddTriangle(out, tip.x + ux * edge, tip.y + uy * edge, bx - uy * (halfW + edge),
                        by + ux * (halfW + edge), bx + uy * (halfW + edge),
                        by - ux * (halfW + edge), WithAlpha(0x00000000u, (alpha * 3u) / 5u));
            AddTriangle(out, tip.x, tip.y, bx - uy * halfW, by + ux * halfW, bx + uy * halfW,
                        by - ux * halfW, color);
        }
    }

    ScopedOverlayState state(device);
    device->SetRenderState(D3DRS_ZENABLE, FALSE); // 体に隠れないよう手前に出す
    DrawScreenTriangles(device, back);
    DrawScreenTriangles(device, middle);
    DrawScreenTriangles(device, front);
    DrawScreenTriangles(device, hot);
}

// --- 分割ビューの飾り --------------------------------------------------------
// 上・左・後のビューには、その面に平行な方眼を出す（画像の PMXE と同じ）。
// 地面グリッドは真横から見ると1本の線になるだけなので、こちらでは消している。
// 方眼はモデルより奥に置き、Z テストでモデルの後ろへ回す。
void DrawOrthoGrid(MMDApp* app, IDirect3DDevice9* device, int viewIndex) {
    // 画面の右・上・手前をワールド軸で表したもの。添字はビュー番号 - 1。
    static const float kRight[3][3] = {{1, 0, 0}, {0, 0, 1}, {-1, 0, 0}};
    static const float kUp[3][3] = {{0, 0, 1}, {0, 1, 0}, {0, 1, 0}};
    static const float kToward[3][3] = {{0, 1, 0}, {1, 0, 0}, {0, 0, 1}};
    const float* right = kRight[viewIndex - 1];
    const float* up = kUp[viewIndex - 1];
    const float* toward = kToward[viewIndex - 1];
    const auto dot = [](const float* a, const float* b) {
        return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
    };

    const RECT& pane = g_views[viewIndex].rect;
    const float aspect = static_cast<float>(pane.right - pane.left) /
                         static_cast<float>(std::max<LONG>(pane.bottom - pane.top, 1));
    const float halfW = -app->CameraDistance() * 0.5f;
    const float halfH = halfW / aspect;
    const float centerU = dot(g_viewFocus, right) + app->ViewOffsetX();
    const float centerV = dot(g_viewFocus, up) + app->ViewOffsetY();
    const float depth = dot(g_viewFocus, toward) - 300.0f;

    float spacing = 5.0f; // MMD の地面グリッドと同じ間隔
    while (halfW * 2.0f / spacing > 60.0f)
        spacing *= 5.0f;

    const bool black = app->state.blackBackgroundEnabled != 0;
    const D3DCOLOR lineColor = black ? 0xFF505050u : 0xFF8C8C8Cu;
    const auto axisColor = [&](const float* dir) -> D3DCOLOR {
        if (dir[0] != 0.0f)
            return black ? 0xFFC04848u : 0xFFD03030u; // X
        if (dir[1] != 0.0f)
            return black ? 0xFF48A048u : 0xFF209020u; // Y
        return black ? 0xFF4868C8u : 0xFF3050D0u;     // Z
    };

    std::vector<OverlayVertex> verts;
    const auto point = [&](float a, float b, D3DCOLOR color) {
        verts.push_back(OverlayVertex{a * right[0] + b * up[0] + depth * toward[0],
                                      a * right[1] + b * up[1] + depth * toward[1],
                                      a * right[2] + b * up[2] + depth * toward[2], color});
    };
    const float u0 = centerU - halfW, u1 = centerU + halfW;
    const float v0 = centerV - halfH, v1 = centerV + halfH;
    for (int k = static_cast<int>(std::ceil(u0 / spacing)); k * spacing <= u1; ++k) {
        const float a = static_cast<float>(k) * spacing;
        const D3DCOLOR color = k == 0 ? axisColor(up) : lineColor;
        point(a, v0, color);
        point(a, v1, color);
    }
    for (int k = static_cast<int>(std::ceil(v0 / spacing)); k * spacing <= v1; ++k) {
        const float b = static_cast<float>(k) * spacing;
        const D3DCOLOR color = k == 0 ? axisColor(right) : lineColor;
        point(u0, b, color);
        point(u1, b, color);
    }
    if (verts.size() < 2)
        return;

    ScopedOverlayState state(device);
    device->SetRenderState(D3DRS_ZENABLE, TRUE);
    device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    device->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE);
    device->DrawPrimitiveUP(D3DPT_LINELIST, static_cast<UINT>(verts.size() / 2), verts.data(),
                            sizeof(OverlayVertex));
}

// 「上」「左」「後」の札。文字は GDI で一度だけテクスチャに描いておく。
IDirect3DTexture9* MakeLabelTexture(IDirect3DDevice9* device, const wchar_t* text, COLORREF ink) {
    constexpr int kSize = 64;
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = kSize;
    bi.bmiHeader.biHeight = -kSize; // 上から下へ
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (dc == nullptr || bmp == nullptr || bits == nullptr) {
        if (bmp != nullptr)
            DeleteObject(bmp);
        if (dc != nullptr)
            DeleteDC(dc);
        return nullptr;
    }
    HGDIOBJ oldBmp = SelectObject(dc, bmp);
    RECT all{0, 0, kSize, kSize};
    HBRUSH backBrush = CreateSolidBrush(RGB(0xE8, 0xE8, 0xE8));
    FillRect(dc, &all, backBrush);
    DeleteObject(backBrush);
    HFONT font = CreateFontW(-46, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                             VARIABLE_PITCH | FF_DONTCARE, L"Meiryo UI");
    HGDIOBJ oldFont = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, ink);
    DrawTextW(dc, text, -1, &all, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, oldFont);
    DeleteObject(font);
    GdiFlush();

    IDirect3DTexture9* texture = nullptr;
    D3DLOCKED_RECT locked{};
    if (SUCCEEDED(device->CreateTexture(kSize, kSize, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED,
                                        &texture, nullptr)) &&
        texture != nullptr && SUCCEEDED(texture->LockRect(0, &locked, nullptr, 0))) {
        for (int y = 0; y < kSize; ++y) {
            const auto* src = static_cast<const std::uint32_t*>(bits) + y * kSize;
            auto* dst = reinterpret_cast<std::uint32_t*>(static_cast<unsigned char*>(locked.pBits) +
                                                         y * locked.Pitch);
            for (int x = 0; x < kSize; ++x)
                dst[x] = src[x] | 0xFF000000u; // GDI は透明度を書かない
        }
        texture->UnlockRect(0);
    }
    SelectObject(dc, oldBmp);
    DeleteObject(bmp);
    DeleteDC(dc);
    return texture;
}

void DrawViewDecorations(MMDApp* app, IDirect3DDevice9* device, int viewIndex) {
    (void)app;
    const RECT& pane = g_views[viewIndex].rect;
    const float px = UiScale();
    ScopedOverlayState state(device);
    device->SetRenderState(D3DRS_ZENABLE, FALSE);

    if (viewIndex != 0) {
        static IDirect3DTexture9* textures[3] = {nullptr, nullptr, nullptr};
        static const wchar_t* const kNames[3] = {L"上", L"左", L"後"};
        static const COLORREF kInks[3] = {RGB(0x10, 0x90, 0x10), RGB(0xD0, 0x20, 0x20),
                                          RGB(0x20, 0x30, 0xD0)};
        IDirect3DTexture9*& texture = textures[viewIndex - 1];
        if (texture == nullptr)
            texture = MakeLabelTexture(device, kNames[viewIndex - 1], kInks[viewIndex - 1]);
        if (texture != nullptr) {
            const float size = 22.0f * px;
            const float x1 = static_cast<float>(pane.right) - 8.0f * px;
            const float y0 = static_cast<float>(pane.top) + 8.0f * px;
            const float x0 = x1 - size, y1 = y0 + size;
            const LabelVertex quad[4] = {
                {x0 - 0.5f, y0 - 0.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 0.0f},
                {x1 - 0.5f, y0 - 0.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 1.0f, 0.0f},
                {x0 - 0.5f, y1 - 0.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 1.0f},
                {x1 - 0.5f, y1 - 0.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 1.0f, 1.0f},
            };
            DWORD oldMag = 0, oldMin = 0;
            device->GetSamplerState(0, D3DSAMP_MAGFILTER, &oldMag);
            device->GetSamplerState(0, D3DSAMP_MINFILTER, &oldMin);
            device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
            device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
            device->SetTexture(0, texture);
            device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
            device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
            device->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
            device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(LabelVertex));
            device->SetTexture(0, nullptr);
            device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
            device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
            device->SetSamplerState(0, D3DSAMP_MAGFILTER, oldMag);
            device->SetSamplerState(0, D3DSAMP_MINFILTER, oldMin);
        }
    }

    // 操作中のビューは枠で示す。
    if (viewIndex == g_activeView) {
        // 外側を明るく、内側を差し色の二重線にする（色は viewer_ui のテーマから）。
        // 背景が黒でも白でも、どちらかの線が見える。
        COLORREF outerRgb = 0, innerRgb = 0;
        viewerui::ViewFrameColors(&outerRgb, &innerRgb);
        const D3DCOLOR kFrameOuter =
            D3DCOLOR_XRGB(GetRValue(outerRgb), GetGValue(outerRgb), GetBValue(outerRgb));
        const D3DCOLOR kFrameInner =
            D3DCOLOR_XRGB(GetRValue(innerRgb), GetGValue(innerRgb), GetBValue(innerRgb));
        const float w = 2.0f * px;
        const float l = static_cast<float>(pane.left), r = static_cast<float>(pane.right);
        const float t = static_cast<float>(pane.top), b = static_cast<float>(pane.bottom);
        std::vector<ScreenVertex> frame;
        const auto ring = [&](float inset, D3DCOLOR color) {
            const float h = inset + w * 0.5f;
            AddThickLine(frame, l + inset, t + h, r - inset, t + h, w, color);
            AddThickLine(frame, l + inset, b - h, r - inset, b - h, w, color);
            AddThickLine(frame, l + h, t + inset, l + h, b - inset, w, color);
            AddThickLine(frame, r - h, t + inset, r - h, b - inset, w, color);
        };
        ring(0.0f, kFrameOuter);
        ring(w, kFrameInner);
        DrawScreenTriangles(device, frame);
    }
}

// シーンの中に自前の3Dを描く（RenderFrameScene から毎パス呼ばれる）。
// --- 干渉表示 ---------------------------------------------------------------
// 2 つのボタンで切り替える。判定そのものは viewer_clash.cpp（テストあり）。
//   メッシュの交差: 物理で動く面（布・髪）とそれ以外の面（体）が交差している面を
//                   赤で、体や布に隠れていても見えるよう手前に描く。
//   剛体の接触:     Bullet がいま当てている剛体を橙で描き、そのうち物理で動く
//                   剛体のボーンについたメッシュを薄い橙で塗る（隠れた所は描かない）。
// 計算は 1 フレームに 1 回（4 画面でもビューごとにはやり直さない）。
struct ClashView {
    bool meshOn = false;
    bool contactOn = false;

    // モデルごとに作り直す物
    const void* model = nullptr;
    int reload = -1;
    std::vector<std::uint32_t> indices;
    std::vector<viewerclash::Influence> influence;
    std::vector<unsigned char> physicsBone; // ボーンごと: 物理で動く剛体がある
    std::vector<unsigned char> physicsVertex;

    // 毎フレーム
    unsigned frame = 0;
    std::vector<unsigned char> hitFaces;     // メッシュの交差
    std::vector<unsigned char> contactFaces; // 接している剛体のメッシュ
    int hitCount = 0;
    int contactPairs = 0;
    float lastMs = 0.0f;
};
ClashView g_clash;
unsigned g_frameSerial = 0; // メインループで 1 フレームごとに進める

void ClashPrepareModel(mdl::ModelRecord* model) {
    if (g_clash.model == model && g_clash.reload == g_reloadCount)
        return;
    g_clash.model = model;
    g_clash.reload = g_reloadCount;
    g_clash.indices.clear();
    g_clash.influence.clear();
    g_clash.physicsBone.clear();
    g_clash.physicsVertex.clear();
    if (model == nullptr)
        return;

    // 面（インデックスバッファは MANAGED なので読める）
    if (auto* ib = static_cast<IDirect3DIndexBuffer9*>(model->indexBuffer)) {
        D3DINDEXBUFFER_DESC desc{};
        void* raw = nullptr;
        const UINT count = model->indexCount;
        if (SUCCEEDED(ib->GetDesc(&desc)) && SUCCEEDED(ib->Lock(0, 0, &raw, D3DLOCK_READONLY)) &&
            raw != nullptr) {
            const bool wide = desc.Format == D3DFMT_INDEX32;
            const UINT avail = desc.Size / (wide ? 4u : 2u);
            const UINT n = std::min(count, avail) / 3 * 3;
            g_clash.indices.resize(n);
            for (UINT i = 0; i < n; ++i)
                g_clash.indices[i] = wide ? static_cast<const std::uint32_t*>(raw)[i]
                                          : static_cast<const std::uint16_t*>(raw)[i];
            ib->Unlock();
        }
    }

    // ウェイト
    const UINT vc = model->vertexCount;
    g_clash.influence.assign(vc, viewerclash::Influence{{-1, -1, -1, -1}, {0, 0, 0, 0}});
    if (model->pmxVertices != nullptr) {
        for (UINT i = 0; i < vc; ++i) {
            const mdl::PmxVertex& v = model->pmxVertices[i];
            viewerclash::Influence& w = g_clash.influence[i];
            switch (v.weightType) {
            case mdl::PmxWeightType::bdef1:
                w = {{v.bone[0], -1, -1, -1}, {1.0f, 0, 0, 0}};
                break;
            case mdl::PmxWeightType::bdef2:
            case mdl::PmxWeightType::sdef:
                w = {{v.bone[0], v.bone[1], -1, -1}, {v.weight[0], 1.0f - v.weight[0], 0, 0}};
                break;
            default:
                for (int k = 0; k < 4; ++k) {
                    w.bone[k] = v.bone[k];
                    w.weight[k] = v.weight[k];
                }
                break;
            }
        }
    } else if (model->rawVertices != nullptr) {
        for (UINT i = 0; i < vc; ++i) {
            const mdl::PmdVertex& v = model->rawVertices[i];
            const float w0 = static_cast<float>(v.weightPercent) / 100.0f;
            g_clash.influence[i] = {{v.bone[0], v.bone[1], -1, -1}, {w0, 1.0f - w0, 0, 0}};
        }
    }

    // 物理で動く剛体（モード 1・2）がついたボーン
    g_clash.physicsBone.assign(model->boneCount, 0);
    for (unsigned r = 0; r < model->rigidCount && model->rigidTable != nullptr; ++r) {
        const mdl::RigidRecord& rb = model->rigidTable[r];
        if (rb.mode != 0 && rb.boneIndex >= 0 &&
            static_cast<unsigned>(rb.boneIndex) < model->boneCount)
            g_clash.physicsBone[rb.boneIndex] = 1;
    }
    g_clash.physicsVertex = viewerclash::PhysicsVertices(g_clash.influence, g_clash.physicsBone);
}

// 3 頂点のうち 2 つ以上に印がある面に 1。
std::vector<unsigned char> FacesFromVertices(const std::vector<unsigned char>& vertex) {
    std::vector<unsigned char> faces(g_clash.indices.size() / 3, 0);
    for (size_t f = 0; f < faces.size(); ++f) {
        int n = 0;
        for (int k = 0; k < 3; ++k) {
            const std::uint32_t v = g_clash.indices[f * 3 + k];
            n += v < vertex.size() && vertex[v] != 0 ? 1 : 0;
        }
        faces[f] = n >= 2 ? 1 : 0;
    }
    return faces;
}

void ClashUpdate(MMDApp* app, mdl::ModelRecord* model) {
    if (g_clash.frame == g_frameSerial)
        return;
    g_clash.frame = g_frameSerial;
    g_clash.hitFaces.clear();
    g_clash.contactFaces.clear();
    g_contactRigid.clear();
    g_clash.hitCount = 0;
    g_clash.contactPairs = 0;
    if ((!g_clash.meshOn && !g_clash.contactOn) || model == nullptr)
        return;
    ClashPrepareModel(model);
    const DWORD t0 = timeGetTime();

    if (g_clash.meshOn && !g_clash.indices.empty()) {
        auto* vb = static_cast<IDirect3DVertexBuffer9*>(model->vertexBuffer);
        const UINT stride = SkinnedStride(model);
        unsigned char* raw = nullptr;
        if (vb != nullptr && SUCCEEDED(vb->Lock(0, stride * model->vertexCount,
                                                reinterpret_cast<void**>(&raw),
                                                D3DLOCK_READONLY)) &&
            raw != nullptr) {
            g_clash.hitCount = viewerclash::FindMeshClashes(
                reinterpret_cast<const float*>(raw), stride, model->vertexCount,
                g_clash.indices.data(), g_clash.indices.size(), g_clash.physicsVertex,
                g_clash.hitFaces);
            vb->Unlock();
        }
    }

    PhysicsScene* scene = app->Physics();
    if (g_clash.contactOn && scene != nullptr && scene->dispatcher != nullptr &&
        app->PlaybackPhysicsMode() != 0 && model->rigidTable != nullptr) {
        std::vector<const btCollisionObject*> bodies(model->rigidCount, nullptr);
        for (unsigned r = 0; r < model->rigidCount; ++r)
            bodies[r] = reinterpret_cast<const btCollisionObject*>(model->rigidTable[r].body);
        const auto pairs = viewerclash::TouchingRigidPairs(scene->dispatcher, bodies);
        g_clash.contactPairs = static_cast<int>(pairs.size());
        g_contactRigid.assign(model->rigidCount, 0);
        std::vector<unsigned char> touchedBone(model->boneCount, 0);
        for (const viewerclash::RigidPair& p : pairs) {
            for (int r : {p.a, p.b}) {
                g_contactRigid[r] = 1;
                const mdl::RigidRecord& rb = model->rigidTable[r];
                if (rb.mode != 0 && rb.boneIndex >= 0 &&
                    static_cast<unsigned>(rb.boneIndex) < model->boneCount)
                    touchedBone[rb.boneIndex] = 1;
            }
        }
        if (!pairs.empty())
            g_clash.contactFaces =
                FacesFromVertices(viewerclash::PhysicsVertices(g_clash.influence, touchedBone));
    }
    g_clash.lastMs = static_cast<float>(timeGetTime() - t0);
}

// 印の付いた面を、スキニング後の頂点で三角形にして並べる。
void AppendMarkedFaces(mdl::ModelRecord* model, const std::vector<unsigned char>& faces,
                       D3DCOLOR color, std::vector<OverlayVertex>& out) {
    if (faces.empty())
        return;
    auto* vb = static_cast<IDirect3DVertexBuffer9*>(model->vertexBuffer);
    const UINT stride = SkinnedStride(model);
    unsigned char* raw = nullptr;
    if (vb == nullptr ||
        FAILED(vb->Lock(0, stride * model->vertexCount, reinterpret_cast<void**>(&raw),
                        D3DLOCK_READONLY)) ||
        raw == nullptr)
        return;
    for (size_t f = 0; f < faces.size(); ++f) {
        if (!faces[f])
            continue;
        const std::uint32_t* idx = &g_clash.indices[f * 3];
        if (idx[0] >= model->vertexCount || idx[1] >= model->vertexCount ||
            idx[2] >= model->vertexCount)
            continue;
        for (int k = 0; k < 3; ++k) {
            const float* p = reinterpret_cast<const float*>(raw + stride * idx[k]);
            out.push_back(OverlayVertex{p[0], p[1], p[2], color});
        }
    }
    vb->Unlock();
}

// 頂点の列を、オーバーレイ用の頂点バッファに詰め替えながら描く。
void DrawOverlayVertices(IDirect3DDevice9* device, const std::vector<OverlayVertex>& data,
                         D3DPRIMITIVETYPE type, size_t perPrimitive) {
    size_t done = 0;
    while (done + perPrimitive <= data.size()) {
        size_t chunk = data.size() - done;
        if (chunk > static_cast<size_t>(kOverlayVertexCapacity))
            chunk = static_cast<size_t>(kOverlayVertexCapacity);
        chunk -= chunk % perPrimitive;
        if (chunk == 0)
            break;
        void* dst = nullptr;
        if (FAILED(g_overlayVb->Lock(0, static_cast<UINT>(chunk * sizeof(OverlayVertex)), &dst,
                                     D3DLOCK_DISCARD)) ||
            dst == nullptr)
            return;
        std::memcpy(dst, data.data() + done, chunk * sizeof(OverlayVertex));
        g_overlayVb->Unlock();
        device->DrawPrimitive(type, 0, static_cast<UINT>(chunk / perPrimitive));
        done += chunk;
    }
}

constexpr D3DCOLOR kClashFaceColor = 0xC8FF1E3Cu;   // 交差した面（赤）
constexpr D3DCOLOR kContactFaceColor = 0x70FF8C00u; // 接している剛体のメッシュ（薄い橙）

void DrawClashOverlay(MMDApp* app, IDirect3DDevice9* device, mdl::ModelRecord* model) {
    ClashUpdate(app, model);
    if (model == nullptr || (g_clash.hitFaces.empty() && g_clash.contactFaces.empty()))
        return;
    std::vector<OverlayVertex> contact, clash;
    AppendMarkedFaces(model, g_clash.contactFaces, kContactFaceColor, contact);
    AppendMarkedFaces(model, g_clash.hitFaces, kClashFaceColor, clash);
    if (contact.empty() && clash.empty())
        return;

    DWORD lighting = 0, z = 0, zWrite = 0, zFunc = 0, cull = 0, blend = 0, src = 0, dst = 0;
    DWORD colorOp = 0, colorArg = 0, alphaOp = 0, alphaArg = 0, bias = 0;
    device->GetRenderState(D3DRS_LIGHTING, &lighting);
    device->GetRenderState(D3DRS_ZENABLE, &z);
    device->GetRenderState(D3DRS_ZWRITEENABLE, &zWrite);
    device->GetRenderState(D3DRS_ZFUNC, &zFunc);
    device->GetRenderState(D3DRS_CULLMODE, &cull);
    device->GetRenderState(D3DRS_ALPHABLENDENABLE, &blend);
    device->GetRenderState(D3DRS_SRCBLEND, &src);
    device->GetRenderState(D3DRS_DESTBLEND, &dst);
    device->GetRenderState(D3DRS_DEPTHBIAS, &bias);
    device->GetTextureStageState(0, D3DTSS_COLOROP, &colorOp);
    device->GetTextureStageState(0, D3DTSS_COLORARG1, &colorArg);
    device->GetTextureStageState(0, D3DTSS_ALPHAOP, &alphaOp);
    device->GetTextureStageState(0, D3DTSS_ALPHAARG1, &alphaArg);

    device->SetRenderState(D3DRS_LIGHTING, FALSE);
    device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    device->SetTexture(0, nullptr);
    device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    device->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE);
    device->SetStreamSource(0, g_overlayVb, 0, sizeof(OverlayVertex));

    // 接している剛体のメッシュは見えている面だけ（同じ面の上に重ねる）。
    if (!contact.empty()) {
        const float depthBias = -0.00002f;
        DWORD bits = 0;
        std::memcpy(&bits, &depthBias, sizeof(bits));
        device->SetRenderState(D3DRS_ZENABLE, TRUE);
        device->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
        device->SetRenderState(D3DRS_DEPTHBIAS, bits);
        DrawOverlayVertices(device, contact, D3DPT_TRIANGLELIST, 3);
        device->SetRenderState(D3DRS_DEPTHBIAS, bias);
    }
    // 交差した面は隠れていても見えるように手前に出す。
    if (!clash.empty()) {
        device->SetRenderState(D3DRS_ZENABLE, FALSE);
        DrawOverlayVertices(device, clash, D3DPT_TRIANGLELIST, 3);
    }

    device->SetTextureStageState(0, D3DTSS_COLOROP, colorOp);
    device->SetTextureStageState(0, D3DTSS_COLORARG1, colorArg);
    device->SetTextureStageState(0, D3DTSS_ALPHAOP, alphaOp);
    device->SetTextureStageState(0, D3DTSS_ALPHAARG1, alphaArg);
    device->SetRenderState(D3DRS_DESTBLEND, dst);
    device->SetRenderState(D3DRS_SRCBLEND, src);
    device->SetRenderState(D3DRS_ALPHABLENDENABLE, blend);
    device->SetRenderState(D3DRS_CULLMODE, cull);
    device->SetRenderState(D3DRS_ZFUNC, zFunc);
    device->SetRenderState(D3DRS_ZWRITEENABLE, zWrite);
    device->SetRenderState(D3DRS_ZENABLE, z);
    device->SetRenderState(D3DRS_LIGHTING, lighting);
}

void SceneOverlay(MMDApp* app, IDirect3DDevice9* device) {
    if (app == nullptr || device == nullptr)
        return;
    EnsureOverlayVb(device);
    if (g_overlayVb == nullptr)
        return;

    // このビューの変換を控える。ここはまだ WORLD がフレームの変換のまま。
    ViewCamera& cam = g_views[g_passView];
    device->GetTransform(D3DTS_WORLD, &cam.world);
    device->GetTransform(D3DTS_VIEW, &cam.view);
    device->GetTransform(D3DTS_PROJECTION, &cam.proj);
    cam.valid = true;

    if (ViewIsFixedOrtho(g_passView))
        DrawOrthoGrid(app, device, g_passView);

    mdl::ModelRecord* model = app->ModelSlot(0);
    const bool rigidTarget = viewerapp::TargetEnabled(viewerapp::SelectTarget::Rigid);
    const bool jointTarget = viewerapp::TargetEnabled(viewerapp::SelectTarget::Joint);

    // 干渉表示（交差した面・接している剛体のメッシュ）。剛体の判定もここで作る。
    DrawClashOverlay(app, device, model);

    // 剛体とジョイントは形のまま描く（PMXE風）。
    DrawRigidsAndJoints(app, device, model, rigidTarget, jointTarget);

    if (viewerapp::TargetEnabled(viewerapp::SelectTarget::Bone))
        DrawGizmo(app, device, model, g_passView);

    if (g_quadView)
        DrawViewDecorations(app, device, g_passView);

    // 選択頂点は点で描く
    std::vector<OverlayVertex> points;
    if (model != nullptr && !g_vertSelected.empty()) {
        auto* vb = static_cast<IDirect3DVertexBuffer9*>(model->vertexBuffer);
        const UINT stride = SkinnedStride(model);
        unsigned char* raw = nullptr;
        if (vb != nullptr && SUCCEEDED(vb->Lock(0, stride * model->vertexCount,
                                                reinterpret_cast<void**>(&raw),
                                                D3DLOCK_READONLY)) &&
            raw != nullptr) {
            const UINT count = model->vertexCount;
            for (UINT i = 0; i < count && i < g_vertSelected.size(); ++i) {
                if (!g_vertSelected[i])
                    continue;
                const float* p = reinterpret_cast<const float*>(raw + stride * i);
                points.push_back(OverlayVertex{p[0], p[1], p[2], 0xFFFFC000u});
                if (points.size() >= static_cast<size_t>(kOverlayVertexCapacity))
                    break;
            }
            vb->Unlock();
        }
    }

    if (points.empty())
        return;

    DWORD oldLighting = 0;
    DWORD oldZ = 0;
    DWORD oldPointSize = 0;
    device->GetRenderState(D3DRS_LIGHTING, &oldLighting);
    device->GetRenderState(D3DRS_ZENABLE, &oldZ);
    device->GetRenderState(D3DRS_POINTSIZE, &oldPointSize);
    device->SetRenderState(D3DRS_LIGHTING, FALSE);
    device->SetRenderState(D3DRS_ZENABLE, FALSE); // 体に隠れないよう手前に出す
    device->SetTexture(0, nullptr);
    device->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE);
    device->SetStreamSource(0, g_overlayVb, 0, sizeof(OverlayVertex));

    const float size = 5.0f;
    DWORD bits = 0;
    std::memcpy(&bits, &size, sizeof(bits));
    device->SetRenderState(D3DRS_POINTSIZE, bits);
    DrawOverlayVertices(device, points, D3DPT_POINTLIST, 1);

    device->SetRenderState(D3DRS_POINTSIZE, oldPointSize);
    device->SetRenderState(D3DRS_ZENABLE, oldZ);
    device->SetRenderState(D3DRS_LIGHTING, oldLighting);
}

// --- ボーン表示の間引き（PMXE風）-------------------------------------------
// MMD は全ボーンにマーカーとV字線を描き、IK関係の線まで足すので、640本ある
// モデルでは読めない。表示枠に載っていて、かつ物理で動かないボーンだけを出す。
std::vector<unsigned char> g_boneMask;
bool g_pmxeBoneDisplay = true;

void UpdateBoneOverlayFilter(mdl::ModelRecord* model) {
    if (model == nullptr || !g_pmxeBoneDisplay) {
        SetBoneOverlayFilter(nullptr, 0, false);
        return;
    }
    const int count = static_cast<int>(model->boneCount);
    g_boneMask.assign(static_cast<size_t>(count), 0);
    const mdl::FrameGroup* rows = model->displayBones;
    const int rowCount = static_cast<int>(model->displayBoneCount);
    bool any = false;
    for (int i = 0; rows != nullptr && i < rowCount; ++i) {
        const int target = rows[i].targetIndex;
        if (target < 0 || target >= count)
            continue;
        // 物理で動くボーン（髪・裾・アクセサリ）は数が多いうえ骨格の確認には
        // 要らない。hasRigidBody は剛体モードが「物理演算」のときだけ立つので
        // （pmx_load.cpp の rb.mode > 0）、骨追従の剛体を持つ体のボーンは残る。
        if (model->boneTable != nullptr && model->boneTable[target].hasRigidBody)
            continue;
        g_boneMask[static_cast<size_t>(target)] = 1;
        any = true;
    }
    // 表示枠が無いモデルで何も出ないと困るので、その場合は全部出す。
    if (!any) {
        SetBoneOverlayFilter(nullptr, 0, true);
        return;
    }
    // 選んでいるボーンは隠れていても出す。
    const int selected = model->selectedBone;
    if (selected >= 0 && selected < count)
        g_boneMask[static_cast<size_t>(selected)] = 1;
    SetBoneOverlayFilter(g_boneMask.data(), count, true);
}

// 毎フレーム。上下は固定にして、足の上下動でカメラが揺れないようにする。
void UpdateFollowFocus(MMDApp* app, mdl::ModelRecord* model) {
    if (!g_followModel || g_followBone < 0 || model == nullptr ||
        model->boneTable == nullptr || g_followBone >= static_cast<int>(model->boneCount))
        return;
    float p[3];
    BoneWorld(model->boneTable[g_followBone], p);
    g_viewFocus[0] = p[0] + g_followDelta[0];
    g_viewFocus[2] = p[2] + g_followDelta[2];
    SetCustomViewFocus(g_viewFocus);
    (void)app;
}

// --- 顔追従カメラ -----------------------------------------------------------
// 焦点を顔の中心に置き続け、カメラの基底を頭の向きに合わせる。カメラは顔と
// 一緒に動くので、踊っていても顔が正面のまま画面の中央に留まる。回転・
// ズーム・平行移動は「顔から見た相対」で効く。
// 基底は SetupFrameWorldTransform が自由視点で掛ける CameraAttachmentBasis
// を使う（本家の親ボーン追従と同じ、ボーンの回転の転置）。頭の細かい揺れで
// 景色が震えないよう、回転だけ少しならす。位置はならさない（顔がぶれる）。
struct FaceFollow {
    bool on = false;
    int headBone = -1;
    float local[3]{};        // 顔の中心（バインド座標）
    float focus[3]{};
    D3DMATRIX basis{};
    float smooth[9]{};       // ならした頭の回転（行ベクトル規約の行が基底）
    bool haveSmooth = false;
    DWORD lastTick = 0;
    ViewCamera saved;        // オフにしたとき戻す視点

    // オンのあいだモーションはモーフだけ適用し、体は初期ポーズにする。
    // オフで戻す姿勢。止まったまま同じフレームなら、手で動かした分も残せる。
    struct BonePose {
        float trans[3];
        float rot[4];
        unsigned char edited;
        unsigned char physicsOff;
    };
    std::vector<BonePose> pose;
    bool poseValid = false;
    int poseFrame = 0;
};
FaceFollow g_face;

// 全ボーンを無変形に戻す。「手で編集した」印も落とす。
void ZeroBonePose(mdl::ModelRecord* model) {
    for (unsigned i = 0; i < model->boneCount && model->boneTable != nullptr; ++i) {
        mdl::BoneRecord& b = model->boneTable[i];
        b.trans[0] = b.trans[1] = b.trans[2] = 0.0f;
        b.rotQuat[0] = b.rotQuat[1] = b.rotQuat[2] = 0.0f;
        b.rotQuat[3] = 1.0f;
        if (model->bonePhysicsState != nullptr)
            model->bonePhysicsState[i] = 0;
    }
}

void EnterFaceMorphOnly(MMDApp* app, mdl::ModelRecord* model) {
    g_face.poseValid = app->PlaybackActive() == 0;
    g_face.poseFrame = app->state.currentFrame;
    g_face.pose.resize(model->boneCount);
    const bool physicsKeys = app->PlaybackPhysicsMode() >= 2;
    for (unsigned i = 0; i < model->boneCount; ++i) {
        mdl::BoneRecord& b = model->boneTable[i];
        FaceFollow::BonePose& p = g_face.pose[i];
        std::memcpy(p.trans, b.trans, sizeof(p.trans));
        std::memcpy(p.rot, b.rotQuat, sizeof(p.rot));
        p.edited = model->bonePhysicsState != nullptr ? model->bonePhysicsState[i] : 0;
        p.physicsOff = b.physicsDisabled;
        // モーションの「物理オフ」キーも適用しないので、揺れものを動かす。
        if (physicsKeys && b.hasRigidBody != 0 && b.physicsDisabled != 0) {
            NotifyBonePhysicsMode(model, static_cast<int>(i), 0);
            b.physicsDisabled = 0;
        }
    }
    g_motionMorphOnly = true;
    ZeroBonePose(model);
    app->PhysicsResetPending() = 1;
}

void LeaveFaceMorphOnly(MMDApp* app, mdl::ModelRecord* model) {
    g_motionMorphOnly = false;
    if (model == nullptr)
        return;
    const bool playing = app->PlaybackActive() != 0;
    if (!playing && g_face.poseValid && g_face.pose.size() == model->boneCount &&
        g_face.poseFrame == app->state.currentFrame) {
        const bool physicsKeys = app->PlaybackPhysicsMode() >= 2;
        for (unsigned i = 0; i < model->boneCount; ++i) {
            mdl::BoneRecord& b = model->boneTable[i];
            const FaceFollow::BonePose& p = g_face.pose[i];
            std::memcpy(b.trans, p.trans, sizeof(p.trans));
            std::memcpy(b.rotQuat, p.rot, sizeof(p.rot));
            if (model->bonePhysicsState != nullptr)
                model->bonePhysicsState[i] = p.edited;
            if (physicsKeys && b.hasRigidBody != 0 && b.physicsDisabled != p.physicsOff)
                NotifyBonePhysicsMode(model, static_cast<int>(i), p.physicsOff);
            b.physicsDisabled = p.physicsOff;
        }
    } else {
        // 再生が進んだ。途中で読み終えたトラックは再生処理が書き直さないので、
        // ここで今のフレームの姿勢を全ボーンへ入れておく。
        const int frame = playing ? static_cast<int>(app->PlaybackCursorSeconds() * 30.0f)
                                  : app->state.currentFrame;
        SeekModelFrame(*model, frame, app->PlaybackPhysicsMode());
    }
    g_face.pose.clear();
    g_face.poseValid = false;
    app->PhysicsResetPending() = 1;
}

// ボーン名は SJIS で持っているので、探す名前の方を変換する。
int FindBoneByName(const mdl::ModelRecord* model, const wchar_t* name) {
    char sjis[64]{};
    if (WideCharToMultiByte(932, 0, name, -1, sjis, sizeof(sjis), nullptr, nullptr) <= 0)
        return -1;
    for (unsigned i = 0; i < model->boneCount; ++i) {
        if (std::strcmp(model->boneTable[i].name, sjis) == 0)
            return static_cast<int>(i);
    }
    return -1;
}

bool ResolveFaceBones(const mdl::ModelRecord* model) {
    g_face.headBone = -1;
    if (model == nullptr || model->boneTable == nullptr)
        return false;
    for (const wchar_t* name : {L"頭", L"head", L"Head"}) {
        g_face.headBone = FindBoneByName(model, name);
        if (g_face.headBone >= 0)
            break;
    }
    if (g_face.headBone < 0)
        return false;
    const mdl::BoneRecord& head = model->boneTable[g_face.headBone];
    // 顔の中心は両目のあいだ。目のボーンが無ければ頭ボーンの少し上。
    const int left = FindBoneByName(model, L"左目");
    const int right = FindBoneByName(model, L"右目");
    if (left >= 0 && right >= 0) {
        for (int c = 0; c < 3; ++c)
            g_face.local[c] =
                (model->boneTable[left].position[c] + model->boneTable[right].position[c]) * 0.5f;
    } else {
        float lo[3], hi[3];
        const float height = ModelBounds(model, lo, hi) > 0 ? hi[1] - lo[1] : 20.0f;
        g_face.local[0] = head.position[0];
        g_face.local[1] = head.position[1] + height * 0.05f;
        g_face.local[2] = head.position[2];
    }
    return true;
}

void UpdateFaceFollow(MMDApp* app, mdl::ModelRecord* model);

// 3行を正規直交に戻す（ならした行列は線形補間なので少しつぶれる）。
void OrthonormalizeRows(float m[9]) {
    const auto normalize = [](float* v) {
        const float len = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        if (len > 1.0e-6f) {
            v[0] /= len;
            v[1] /= len;
            v[2] /= len;
        }
    };
    float* x = m;
    float* y = m + 3;
    float* z = m + 6;
    normalize(z);
    const float d = y[0] * z[0] + y[1] * z[1] + y[2] * z[2];
    for (int c = 0; c < 3; ++c)
        y[c] -= z[c] * d;
    normalize(y);
    // 左手系のまま x = y × z
    x[0] = y[1] * z[2] - y[2] * z[1];
    x[1] = y[2] * z[0] - y[0] * z[2];
    x[2] = y[0] * z[1] - y[1] * z[0];
}

void UpdateFaceFollow(MMDApp* app, mdl::ModelRecord* model) {
    (void)app;
    if (!g_face.on || model == nullptr || model->boneTable == nullptr)
        return;
    if (g_face.headBone < 0 || g_face.headBone >= static_cast<int>(model->boneCount))
        return;
    const mdl::BoneRecord& head = model->boneTable[g_face.headBone];

    float p[3];
    ApplyBoneMatrix(head, g_face.local, p);
    if (!(std::isfinite(p[0]) && std::isfinite(p[1]) && std::isfinite(p[2])))
        return;
    std::memcpy(g_face.focus, p, sizeof(p));

    float target[9];
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            target[r * 3 + c] = head.matInit[r * 4 + c];
    const DWORD now = timeGetTime();
    float blend = 1.0f;
    if (g_face.haveSmooth) {
        // 時定数 70ms。フレームレートが変わっても同じ速さでならす。
        const float dt = static_cast<float>(now - g_face.lastTick) * 0.001f;
        blend = 1.0f - std::exp(-dt / 0.07f);
    }
    g_face.lastTick = now;
    g_face.haveSmooth = true;
    for (int i = 0; i < 9; ++i)
        g_face.smooth[i] += (target[i] - g_face.smooth[i]) * blend;
    OrthonormalizeRows(g_face.smooth);

    D3DMATRIX basis{};
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            basis.m[r][c] = g_face.smooth[c * 3 + r]; // 転置
    basis.m[3][3] = 1.0f;
    g_face.basis = basis;
}

// --- 分割ビューのカメラ -----------------------------------------------------
void SaveActiveCamera(MMDApp* app) {
    ViewCamera& cam = g_views[g_activeView];
    cam.pitch = app->CameraPitch();
    cam.yaw = app->CameraYaw();
    cam.roll = app->CameraRoll();
    cam.distance = app->CameraDistance();
    cam.offsetX = app->ViewOffsetX();
    cam.offsetY = app->ViewOffsetY();
}

void LoadCamera(MMDApp* app, int index) {
    const ViewCamera& cam = g_views[index];
    app->CameraPitch() = cam.pitch;
    app->CameraYaw() = cam.yaw;
    app->CameraRoll() = cam.roll;
    app->CameraDistance() = cam.distance;
    app->ViewOffsetX() = cam.offsetX;
    app->ViewOffsetY() = cam.offsetY;
}

// 焦点と基底。顔追従は自由視点のビューだけに効かせる。
void InstallFocusAndBasis(MMDApp* app, int index) {
    if (index == 0 && g_face.on) {
        SetCustomViewFocus(g_face.focus);
        app->CameraAttachmentBasis() = g_face.basis;
    } else {
        SetCustomViewFocus(g_viewFocus);
        ResetCameraAttachmentBasis(app);
    }
}

void InstallView(MMDApp* app, int index) {
    LoadCamera(app, index);
    app->state.cameraPerspective = (ViewIsFixedOrtho(index) || g_userOrtho) ? 1 : 0;
    SetCustomViewport(&g_views[index].rect);
    RefreshMainWindowViewport(app); // ViewportRect、ビューポート、透視投影を入れ直す
    InstallFocusAndBasis(app, index);
}

// 操作の対象をそのビューへ移す。次のフレームを待たずに、拾い上げと移植側の
// 操作がそのビューの座標で動くようにする。
void ActivateView(MMDApp* app, int index) {
    if (!g_quadView || index == g_activeView)
        return;
    SaveActiveCamera(app);
    g_activeView = index;
    InstallView(app, index);
    SetupFrameWorldTransform(app);
    // ボーンの投影座標を取り直す。線はフレームの頭で捨てるので増やさない。
    const auto lines = app->LineOverlayPrimitiveCount();
    PrepareFrameSpriteOverlay(app);
    app->LineOverlayPrimitiveCount() = lines;
}

// 上・左・後のビューをモデルが収まる位置にする。
void InitFixedViews(MMDApp* app) {
    float lo[3], hi[3];
    mdl::ModelRecord* model = app->ModelSlot(0);
    float height = 25.0f;
    float centerY = 10.0f;
    if (ModelBounds(model, lo, hi) > 0) {
        height = std::max(hi[1] - lo[1], 1.0f) * 1.25f;
        centerY = (lo[1] + hi[1]) * 0.5f;
    }
    constexpr float kHalfPi = 1.5707963f;
    static const float kPitch[kViewCount] = {0.0f, -kHalfPi, 0.0f, 0.0f};
    static const float kYaw[kViewCount] = {0.0f, 0.0f, kHalfPi, 2.0f * kHalfPi};
    for (int i = 1; i < kViewCount; ++i) {
        ViewCamera& cam = g_views[i];
        const float w = static_cast<float>(cam.rect.right - cam.rect.left);
        const float h = static_cast<float>(std::max<LONG>(cam.rect.bottom - cam.rect.top, 1));
        cam.pitch = kPitch[i];
        cam.yaw = kYaw[i];
        cam.roll = 0.0f;
        // 正投影の画面の幅は |距離|。高さに合わせるので縦横比を掛ける。
        cam.distance = -height * (w / h);
        cam.offsetX = 0.0f;
        cam.offsetY = i == 1 ? 0.0f : centerY - g_viewFocus[1];
        cam.valid = false;
    }
}

// フレームのパスごとに呼ばれる。true を返すとシーンをもう1回描く。
bool ScenePassHook(MMDApp* app, int pass) {
    if (!g_quadView) {
        if (pass != 0)
            return false;
        g_passView = 0;
        InstallFocusAndBasis(app, 0);
        return true;
    }

    static std::uint8_t savedGround = 1;
    static std::uint32_t savedText = 0;
    static std::uint32_t savedLines = 0;
    D3DRenderer* sub = app->Renderer();
    IDirect3DDevice9* device = sub != nullptr ? sub->device : nullptr;
    if (device == nullptr)
        return false;

    if (pass >= kViewCount) {
        device->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
        app->GroundGridEnabled() = savedGround;
        return false;
    }
    if (pass == 0) {
        SaveActiveCamera(app);
        savedGround = app->GroundGridEnabled();
        savedText = static_cast<std::uint32_t>(app->TextOverlayPrimitiveCount());
        savedLines = static_cast<std::uint32_t>(app->LineOverlayPrimitiveCount());
        // ビューの隙間を塗る。各パスのクリアはビューの中しか消さない。
        D3DVIEWPORT9 whole{};
        whole.X = static_cast<DWORD>(g_viewRect.left);
        whole.Y = static_cast<DWORD>(g_viewRect.top);
        whole.Width = static_cast<DWORD>(g_viewRect.right - g_viewRect.left);
        whole.Height = static_cast<DWORD>(g_viewRect.bottom - g_viewRect.top);
        whole.MaxZ = 1.0f;
        device->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
        device->SetViewport(&whole);
        // 4画面の隙間はウィンドウの地の色（テーマで変わる。ガラスはまん中の色）。
        const COLORREF page = viewerui::BackdropColorAt((g_viewRect.left + g_viewRect.right) / 2,
                                                        (g_viewRect.top + g_viewRect.bottom) / 2);
        device->Clear(0, nullptr, D3DCLEAR_TARGET,
                      D3DCOLOR_XRGB(GetRValue(page), GetGValue(page), GetBValue(page)), 1.0f, 0);
    }

    // 操作中のビューを最後に描く（g_views の説明を参照）。
    int view = pass;
    if (pass == kViewCount - 1)
        view = g_activeView;
    else if (pass >= g_activeView)
        view = pass + 1;

    g_passView = view;
    InstallView(app, view);
    device->SetScissorRect(&g_views[view].rect); // 画面座標で描く線をビューの外へ出さない
    device->SetRenderState(D3DRS_SCISSORTESTENABLE, TRUE);
    app->GroundGridEnabled() = ViewIsFixedOrtho(view) ? 0 : savedGround;
    // 移植側の線は前フレームの分に足していくので、ビューごとに巻き戻す。
    // 文字は操作中のビューの座標で作られているので、そのビューにだけ出す。
    app->LineOverlayPrimitiveCount() = savedLines;
    app->TextOverlayPrimitiveCount() = view == g_activeView ? savedText : 0;
    return true;
}


// カメラ・再生・モデルの状態を書き出す調査用の出力。環境変数
// MIKUDANCESTUDIO_VIEWER_STATE に出力先のファイルパスを指定したときだけ
// 動く。120フレームごとに上書きする。
void DumpPlayState(MMDApp* app) {
    char path[MAX_PATH]{};
    const DWORD n = GetEnvironmentVariableA("MIKUDANCESTUDIO_VIEWER_STATE", path, MAX_PATH);
    if (n == 0 || n >= MAX_PATH)
        return;
    FILE* f = nullptr;
    if (fopen_s(&f, path, "wt") != 0 || f == nullptr)
        return;
    std::fprintf(f, "playbackActive   = %d\n", (int)app->PlaybackActive());
    std::fprintf(f, "currentFrame     = %d\n", app->state.currentFrame);
    std::fprintf(f, "lastRegistered   = %u\n", app->LastRegisteredFrame());
    std::fprintf(f, "cursorSec        = %f\n", app->PlaybackCursorSeconds());
    std::fprintf(f, "startSec/endSec  = %f / %f\n", app->PlaybackStartSeconds(),
                 app->PlaybackEndSeconds());
    std::fprintf(f, "cameraDistance   = %f\n", app->CameraDistance());
    std::fprintf(f, "blackBackground  = %d\n", (int)app->state.blackBackgroundEnabled);
    std::fprintf(f, "cameraMode/edit   = %d / %d\n", (int)app->CameraMode(), (int)app->EditMode());
    std::fprintf(f, "messageSeen      = %u\n", app->state.messageSeen);
    std::fprintf(f, "reloadCount      = %d\n", g_reloadCount);
    std::fprintf(f, "watchEnabled     = %d\n", (int)WatchEnabled());
    std::fprintf(f, "clash mesh/rigid = %d / %d  faces=%d pairs=%d  ms=%.1f  physVerts=%d tris=%d\n",
                 (int)g_clash.meshOn, (int)g_clash.contactOn, g_clash.hitCount,
                 g_clash.contactPairs, g_clash.lastMs,
                 static_cast<int>(std::count(g_clash.physicsVertex.begin(),
                                             g_clash.physicsVertex.end(), 1)),
                 static_cast<int>(g_clash.indices.size() / 3));
    {
        D3DRenderer* r = app->Renderer();
        IDirect3DDevice9* dev = r != nullptr ? r->device : nullptr;
        const RECT& vp = app->ViewportRect();
        std::fprintf(f, "device           = %p\n", (void*)dev);
        std::fprintf(f, "coopLevel        = 0x%08lX\n",
                     dev != nullptr ? (unsigned long)dev->TestCooperativeLevel() : 0xFFFFFFFFUL);
        std::fprintf(f, "viewportRect     = %ld,%ld - %ld,%ld\n", vp.left, vp.top, vp.right,
                     vp.bottom);
        // 拾い上げ（Projector）が使う矩形。マウスの座標と同じ単位。
        const RECT& pick = g_views[g_activeView].rect;
        std::fprintf(f, "pickRect         = %ld,%ld - %ld,%ld  valid=%d\n", pick.left, pick.top,
                     pick.right, pick.bottom, (int)g_views[g_activeView].valid);
        std::fprintf(f, "fullscreen/aviSt = %d / %d\n", (int)app->FullscreenMode(),
                     (int)app->AviStereoOutput());
        std::fprintf(f, "recordingWindow  = %p\n", (void*)app->RecordingWindow());
        std::fprintf(f, "frameVolumeCtl   = %d\n", (int)app->FrameVolumeControlEnabled());
        std::fprintf(f, "app->Hwnd()      = %p\n", app->Hwnd());
        if (dev != nullptr) {
            IDirect3DSwapChain9* sc = nullptr;
            if (SUCCEEDED(dev->GetSwapChain(0, &sc)) && sc != nullptr) {
                D3DPRESENT_PARAMETERS pp{};
                sc->GetPresentParameters(&pp);
                std::fprintf(f, "swap hDeviceWnd  = %p\n", (void*)pp.hDeviceWindow);
                std::fprintf(f, "swap backbuffer  = %u x %u  windowed=%d swapEffect=%d\n",
                             pp.BackBufferWidth, pp.BackBufferHeight, (int)pp.Windowed,
                             (int)pp.SwapEffect);
                sc->Release();
            }
        }
    }
    std::fprintf(f, "viewOffset       = %f %f\n", app->ViewOffsetX(), app->ViewOffsetY());
    std::fprintf(f, "fov/persp        = %f / %d\n", app->CameraFov(),
                 (int)app->CameraPerspective());
    std::fprintf(f, "followCam/refMode= %d / %d\n", (int)app->state.followCameraEnabled,
                 (int)app->CameraReferenceMode());
    std::fprintf(f, "camParentModel   = %d\n", (int)app->CameraParentModel());
    {
        const D3DMATRIX& vr = app->ViewRotationTransform();
        for (int r = 0; r < 4; ++r)
            std::fprintf(f, "  viewRot[%d]     = %9.4f %9.4f %9.4f %9.4f\n", r, vr.m[r][0],
                         vr.m[r][1], vr.m[r][2], vr.m[r][3]);
        D3DRenderer* rr = app->Renderer();
        IDirect3DDevice9* dev = rr != nullptr ? rr->device : nullptr;
        if (dev != nullptr) {
            const D3DTRANSFORMSTATETYPE which[3] = {D3DTS_WORLD, D3DTS_VIEW, D3DTS_PROJECTION};
            const char* label[3] = {"world", "view ", "proj "};
            for (int t = 0; t < 3; ++t) {
                D3DMATRIX mt{};
                dev->GetTransform(which[t], &mt);
                for (int r = 0; r < 4; ++r)
                    std::fprintf(f, "  %s[%d]      = %9.4f %9.4f %9.4f %9.4f\n", label[t], r,
                                 mt.m[r][0], mt.m[r][1], mt.m[r][2], mt.m[r][3]);
            }
        }
    }
    mdl::ModelRecord* m = app->ModelSlot(0);
    if (m != nullptr && m->materials != nullptr) {
        // 読み込みに失敗したテクスチャは pmx_load が空パスに戻す。
        int noTex = 0;
        for (unsigned i = 0; i < m->materialCount; ++i) {
            const wchar_t* t = m->materials[i].texturePath;
            if (t == nullptr || wcslen(t) < 3) {
                ++noTex;
                std::fprintf(f, "  material %u: no texture\n", i);
            }
        }
        std::fprintf(f, "materials=%u  textureless=%d\n", m->materialCount, noTex);
        int toonLoaded = 0;
        for (int i = 0; i < 11; ++i)
            toonLoaded += app->ToonTexture(i) != nullptr ? 1 : 0;
        std::fprintf(f, "toonTextures=%d/11\n", toonLoaded);
    }
    if (m != nullptr) {
        std::fprintf(f, "bones=%u  center=%d  combo=%d/%d  display=%d  maxLayer=%d\n", m->boneCount,
                     m->centerBone, (int)m->comboSelIndex, (int)m->comboSelIndex2,
                     (int)m->displayState, (int)m->maxBoneLayer);
        std::fprintf(f, "loadComplete=%d  verts=%u  physMode=%d  vb=%p/%p  mats=%u\n",
                     (int)m->loadComplete, (unsigned)m->vertexCount, (int)m->physicsMode,
                     (void*)m->vertexBuffer, (void*)m->vertexBuffer2, (unsigned)m->materialCount);
        const int probe[] = {0, 1, 2, m->centerBone};
        for (int k = 0; k < 4; ++k) {
            const int i = probe[k];
            if (i < 0 || i >= (int)m->boneCount)
                continue;
            const mdl::BoneRecord& b = m->boneTable[i];
            std::fprintf(f,
                         "  bone%-4d rest(%8.3f %8.3f %8.3f) init(%9.3f %9.3f %9.3f) "
                         "world(%9.3f %9.3f %9.3f)\n",
                         i, b.position[0], b.position[1], b.position[2], b.matInit[12],
                         b.matInit[13], b.matInit[14], b.matWorld[12], b.matWorld[13],
                         b.matWorld[14]);
        }
    }
    std::fclose(f);
}

void Fail(const char* what) {
    MessageBoxA(nullptr, what, "MikuDanceViewer", MB_OK | MB_ICONERROR);
}

// 環境変数から広い文字列を取る。未設定なら false。
bool EnvW(const wchar_t* name, wchar_t* out, DWORD cap) {
    const DWORD n = GetEnvironmentVariableW(name, out, cap);
    return n > 0 && n < cap;
}

// モデルをスロットへ直接読み込む（LoadModelFile はコンボやメニューを触る）。
mdl::ModelRecord* LoadModelIntoSlot(MMDApp* app, HWND hwnd, const wchar_t* path, int slot) {
    void* block = operator new(mdl::kSize);
    auto* model = static_cast<mdl::ModelRecord*>(block);
    std::memset(model, 0, mdl::kSize);
    ModelInitDefaults(model);
    app->ModelSlot(slot) = model;
    if (ModelLoadPMD(model, hwnd, path, app->Renderer(), 1, 0 /*showInfo*/, app->EnglishUI(),
                     app->Physics(), app->PathWorkspace())) {
        app->SetSelectedModelSlot(static_cast<std::uint8_t>(slot));
        return model;
    }
    ModelDispose(model);
    ::operator delete(model);
    app->ModelSlot(slot) = nullptr;
    return nullptr;
}


// ---------------------------------------------------------------------------
// ライブリロード（ビューア版）
// ---------------------------------------------------------------------------
// core の LiveReloadPoll は LoadModelFile とパネルの削除ハンドラ経由で動くが、
// こちらにはコンボボックスが無いので、スロット0を自分で入れ替える。
// 書き込み途中のPMXを読まないよう、更新時刻とサイズが2回連続で一致してから
// 読み込むのは同じ。
struct ReloadWatch {
    wchar_t pmx[MAX_PATH]{};
    wchar_t vmd[MAX_PATH]{};
    DWORD intervalMs = 200;
    DWORD nextTick = 0;
    FILETIME loadedWrite{};
    unsigned long long loadedSize = 0;
    FILETIME pendWrite{};
    unsigned long long pendSize = 0;
    bool havePend = false;
    bool enabled = false;
};
ReloadWatch g_watch;

bool WatchEnabled() {
    return g_watch.enabled;
}

bool SameStamp(const FILETIME& a, const FILETIME& b) {
    return a.dwLowDateTime == b.dwLowDateTime && a.dwHighDateTime == b.dwHighDateTime;
}

bool StatFile(const wchar_t* path, FILETIME& write, unsigned long long& size) {
    WIN32_FILE_ATTRIBUTE_DATA d{};
    if (!GetFileAttributesExW(path, GetFileExInfoStandard, &d))
        return false;
    if ((d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
        return false;
    write = d.ftLastWriteTime;
    size = (static_cast<unsigned long long>(d.nFileSizeHigh) << 32) | d.nFileSizeLow;
    return size != 0;
}

void ReloadModelNow(MMDApp* app, HWND hwnd) {
    ++g_reloadCount;
    g_lastActivity = timeGetTime(); // 読み込み直後の整定は本来のレートで回す
    // 差し替えても見ていた時点のままにする。再生中なら同じ時刻から続け、
    // 一時停止中なら止めていたフレームの姿勢で出し直す（先頭に戻さない）。
    const bool wasPlaying = app->PlaybackActive() != 0;
    const int keepFrame = wasPlaying
                              ? static_cast<int>(app->PlaybackCursorSeconds() * 30.0f)
                              : app->state.currentFrame;
    app->PlaybackActive() = 0;

    viewerui::PopulateModel(nullptr);
    if (mdl::ModelRecord* old = app->ModelSlot(0)) {
        ModelDispose(old);
        ::operator delete(old);
        app->ModelSlot(0) = nullptr;
    }

    mdl::ModelRecord* m = LoadModelIntoSlot(app, hwnd, g_watch.pmx, 0);
    if (m == nullptr)
        return;
    app->CameraMode() = 0;
    app->EditMode() = ViewportEditMode::Bone;
    if (g_watch.vmd[0] != 0) {
        // LoadVmdMotion は「現在フレームから」モーションを差し込む
        // （vmd_load.cpp の RegisterBoneKey に currentFrame をオフセットとして
        // 渡している）。一時停止中にリロードすると、止めていたフレームぶん
        // モーション全体がずれてしまうので、読み込みの間だけ 0 に戻す。
        app->state.currentFrame = 0;
        LoadVmdMotion(app, g_watch.vmd, true);
    }
    viewerui::PopulateModel(m);
    viewerui::RefreshBoneReadout(m);
    // ボーンが増減していることもあるので追従基準を取り直す。視点そのものは
    // 触らない（リロードのたびにカメラが戻ると編集の確認にならない）。
    g_followBone = FindFollowBone(m);
    g_face.poseValid = false; // 戻す姿勢は前のモデルのもの
    if (g_face.on) {
        if (ResolveFaceBones(m))
            ZeroBonePose(m);
        else
            viewerapp::SetFaceFollow(false); // 頭ボーンが無くなった
    }
    UpdateBoneOverlayFilter(m);
    ResizeSelectionArrays(m); // 番号が変わりうるので選択は捨てる
    viewerui::RefreshRigidGroups();
    app->state.blackBackgroundEnabled = 1;    // 確認用に黒を維持

    app->state.currentFrame = keepFrame;
    app->PlaybackCursorSeconds() = static_cast<float>(keepFrame) / 30.0f;
    if (wasPlaying) {
        BeginPlaybackAt(app, static_cast<float>(keepFrame) / 30.0f);
    } else {
        // 読み込み直後の姿勢はフレーム0なので、止めていたフレームへ送る。
        SeekModelFrame(*m, keepFrame, app->PlaybackPhysicsMode());
        g_clockDirty = true;
    }
}

// ボーンのドラッグ操作は移植側の BoneEditModes に任せる。FrameDriver の
// セクション2が interactionDragMode を見て呼び分けるので、こちらは毎フレーム
// どのモードかを入れるだけでよい（本家のラジオボタンに相当）。
//   7..9  : 画面平面での移動（9 は縦横まとめて）
//   1 / 2 : 画面の縦軸／横軸まわりの回転
// 回転は1フレームぶんの移動量が大きい方の軸を選ぶ。60fpsで切り替わるので
// 操作感としては自由回転になる。
void UpdateBoneDragMode(MMDApp* app) {
    if (!g_drag.boneDrag) {
        if (app->InteractionDragMode() != ViewportDragMode::None)
            app->InteractionDragMode() = ViewportDragMode::None;
        return;
    }
    // 掴んだときに決めたモード（ローカル軸の移動4..6 / 回転10..12）を保つ。
    app->InteractionDragMode() = static_cast<ViewportDragMode>(g_drag.gizmoMode);
}

// --- ボーン操作のやり直し ---------------------------------------------------
// 全ボーンの trans/rotQuat と「手で編集した」印をまるごと控える。ボーンは
// 多くても数百本なので、差分を取るより丸ごと持つほうが単純で間違いがない。
struct PoseSnapshot {
    std::vector<float> trans;        // boneCount * 3
    std::vector<float> quat;         // boneCount * 4
    std::vector<unsigned char> edited;
};

std::vector<PoseSnapshot> g_undoStack;
std::vector<PoseSnapshot> g_redoStack;
constexpr size_t kUndoDepth = 64;

bool CapturePose(mdl::ModelRecord* model, PoseSnapshot* out) {
    if (model == nullptr || model->boneTable == nullptr || model->boneCount == 0)
        return false;
    const size_t n = model->boneCount;
    out->trans.resize(n * 3);
    out->quat.resize(n * 4);
    out->edited.assign(n, 0);
    for (size_t i = 0; i < n; ++i) {
        const mdl::BoneRecord& b = model->boneTable[i];
        for (int c = 0; c < 3; ++c)
            out->trans[i * 3 + c] = b.trans[c];
        for (int c = 0; c < 4; ++c)
            out->quat[i * 4 + c] = b.rotQuat[c];
        if (model->bonePhysicsState != nullptr)
            out->edited[i] = model->bonePhysicsState[i];
    }
    return true;
}

bool ApplyPose(mdl::ModelRecord* model, const PoseSnapshot& snap) {
    if (model == nullptr || model->boneTable == nullptr)
        return false;
    const size_t n = model->boneCount;
    // モデルを読み直すとボーン数が変わりうる。合わない控えは使わない。
    if (snap.trans.size() != n * 3 || snap.quat.size() != n * 4)
        return false;
    for (size_t i = 0; i < n; ++i) {
        mdl::BoneRecord& b = model->boneTable[i];
        for (int c = 0; c < 3; ++c)
            b.trans[c] = snap.trans[i * 3 + c];
        for (int c = 0; c < 4; ++c)
            b.rotQuat[c] = snap.quat[i * 4 + c];
        if (model->bonePhysicsState != nullptr)
            model->bonePhysicsState[i] = snap.edited[i];
    }
    return true;
}

void PollReload(MMDApp* app, HWND hwnd) {
    if (!g_watch.enabled)
        return;
    const DWORD now = timeGetTime();
    if (g_watch.nextTick != 0 && static_cast<int>(now - g_watch.nextTick) < 0)
        return;
    g_watch.nextTick = now + g_watch.intervalMs;

    FILETIME w{};
    unsigned long long sz = 0;
    if (!StatFile(g_watch.pmx, w, sz)) {
        g_watch.havePend = false;
        return;
    }
    if (g_watch.loadedSize == sz && SameStamp(g_watch.loadedWrite, w)) {
        g_watch.havePend = false;
        return;
    }
    if (!g_watch.havePend || g_watch.pendSize != sz || !SameStamp(g_watch.pendWrite, w)) {
        g_watch.havePend = true;
        g_watch.pendWrite = w;
        g_watch.pendSize = sz;
        return;
    }
    g_watch.havePend = false;
    g_watch.loadedWrite = w;
    g_watch.loadedSize = sz;
    ReloadModelNow(app, hwnd);
}

} // namespace

// ---- パネルから呼ばれる視点操作 -------------------------------------------
namespace viewerapp {

void FitView() {
    MMDApp* app = g_Block;
    if (app == nullptr)
        return;
    SetFaceFollow(false);
    ActivateView(app, 0);
    FitViewToModel(app, app->ModelSlot(0));
    if (g_quadView)
        InitFixedViews(app);
}

// --- 4画面 ------------------------------------------------------------------
bool QuadView() {
    return g_quadView;
}

void SetQuadView(bool on) {
    MMDApp* app = g_Block;
    if (app == nullptr || on == g_quadView)
        return;
    SaveActiveCamera(app);
    if (on) {
        g_quadView = true;
        g_activeView = 0;
        LayoutViewRects();
        InitFixedViews(app);
        SetCustomPresentRect(&g_viewRect);
    } else {
        g_quadView = false;
        g_activeView = 0;
        g_passView = 0;
        LayoutViewRects();
        SetCustomPresentRect(nullptr);
        InstallView(app, 0);
        g_views[0].valid = false; // 次に描くまではデバイスの変換で投影する
        if (D3DRenderer* sub = app->Renderer()) {
            if (sub->device != nullptr)
                sub->device->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
        }
    }
}

// --- 干渉表示 ---------------------------------------------------------------
bool MeshClashShown() {
    return g_clash.meshOn;
}

void SetMeshClashShown(bool on) {
    g_clash.meshOn = on;
    g_clash.frame = g_frameSerial - 1; // 次の描画で計算し直す
}

bool RigidContactShown() {
    return g_clash.contactOn;
}

void SetRigidContactShown(bool on) {
    g_clash.contactOn = on;
    g_clash.frame = g_frameSerial - 1;
}

int MeshClashFaceCount() {
    return g_clash.hitCount;
}

int RigidContactPairCount() {
    return g_clash.contactPairs;
}

// --- 顔追従 -----------------------------------------------------------------
bool FaceFollowing() {
    return g_face.on;
}

void SetFaceFollow(bool on) {
    MMDApp* app = g_Block;
    if (app == nullptr || on == g_face.on)
        return;
    ActivateView(app, 0); // 顔追従は自由視点のビューに効く
    if (on) {
        mdl::ModelRecord* model = app->ModelSlot(0);
        if (!ResolveFaceBones(model))
            return; // 頭ボーンが無いモデル。ボタンは点かないまま
        SaveActiveCamera(app);
        g_face.saved = g_views[0];
        g_face.on = true;
        g_face.haveSmooth = false;
        std::memset(g_face.smooth, 0, sizeof(g_face.smooth));
        UpdateFaceFollow(app, model);
        EnterFaceMorphOnly(app, model);

        // 頭が画面の 6 割ほどに写る距離。モデルの身長から決める。
        float lo[3], hi[3];
        const float height = ModelBounds(model, lo, hi) > 0 ? hi[1] - lo[1] : 20.0f;
        const float viewHeight = height * 0.3f;
        float distance;
        if (g_userOrtho) {
            const RECT& pane = g_views[0].rect;
            distance = viewHeight * static_cast<float>(pane.right - pane.left) /
                       static_cast<float>(std::max<LONG>(pane.bottom - pane.top, 1));
        } else {
            const float t = std::tan(app->CameraFov() * 0.5f * 3.14159265f / 180.0f);
            distance = viewHeight * 0.5f / (t > 0.01f ? t : 0.26794919f);
        }
        app->CameraPitch() = 0.0f;
        app->CameraYaw() = 0.0f;
        app->CameraRoll() = 0.0f;
        app->CameraDistance() = -distance;
        app->ViewOffsetX() = 0.0f;
        app->ViewOffsetY() = 0.0f;
    } else {
        g_face.on = false;
        RECT keepRect = g_views[0].rect;
        g_views[0] = g_face.saved;
        g_views[0].rect = keepRect;
        g_views[0].valid = false;
        LoadCamera(app, 0);
        LeaveFaceMorphOnly(app, app->ModelSlot(0));
    }
    InstallFocusAndBasis(app, 0);
    viewerui::RefreshToolBar();
}

// --- 剛体グループの表示 -----------------------------------------------------
unsigned RigidGroupMask() {
    return g_rigidGroupMask;
}

void SetRigidGroupMask(unsigned mask) {
    g_rigidGroupMask = mask & 0xFFFFu;
    // 隠した剛体が選択されたままだと、見えないものを Blender へ送ってしまう。
    MMDApp* app = g_Block;
    mdl::ModelRecord* model = app != nullptr ? app->ModelSlot(0) : nullptr;
    if (model == nullptr || model->rigidTable == nullptr)
        return;
    for (size_t i = 0; i < g_rigidSelected.size() && i < model->rigidCount; ++i) {
        if (((g_rigidGroupMask >> (model->rigidTable[i].group & 15)) & 1u) == 0)
            g_rigidSelected[i] = 0;
    }
}

COLORREF RigidGroupRgb(int group) {
    const D3DCOLOR c = RigidGroupColor(group, false);
    return RGB((c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF);
}

int RigidGroupCount(int group) {
    MMDApp* app = g_Block;
    mdl::ModelRecord* model = app != nullptr ? app->ModelSlot(0) : nullptr;
    if (model == nullptr || model->rigidTable == nullptr)
        return 0;
    int n = 0;
    for (unsigned i = 0; i < model->rigidCount; ++i)
        n += (model->rigidTable[i].group & 15) == group ? 1 : 0;
    return n;
}

void SetFollowModel(bool on) {
    g_followModel = on;
}

void ClearSelection() {
    ClearMeshSelection();
}

int SelectionCount() {
    int n = 0;
    for (unsigned char v : g_vertSelected)
        n += v ? 1 : 0;
    return n;
}

// 監視中のPMXの隣に <名前>.sel.json を書く。Blender 側から取り込む。
int SendSelectionToBlender() {
    if (g_Block == nullptr || g_watch.pmx[0] == 0)
        return 0;
    wchar_t path[MAX_PATH]{};
    wcscpy_s(path, MAX_PATH, g_watch.pmx);
    wchar_t* dot = wcsrchr(path, L'.');
    if (dot != nullptr)
        *dot = 0;
    wcscat_s(path, MAX_PATH, L".sel.json");
    // Blender 側は mode を見て「ボーンを選ぶ」「剛体を選ぶ」を切り替える。
    // 対象を複数有効にしていても、実際に選ばれているものから1つに決める。
    const auto anySet = [](const std::vector<unsigned char>& v) {
        for (unsigned char c : v)
            if (c)
                return true;
        return false;
    };
    const char* mode = "vertex";
    if (anySet(g_boneSelected))
        mode = "bone";
    else if (anySet(g_rigidSelected))
        mode = "rigid";
    else if (anySet(g_jointSelected))
        mode = "joint";
    else if (TargetEnabled(SelectTarget::Face) && !TargetEnabled(SelectTarget::Vertex))
        mode = "face";
    return WriteSelection(g_Block, path, mode);
}

// 選択しているものを視点の中心にする。
// 自由視点は原点まわりを回るので、焦点を選択位置へ移してやる
// （SetCustomViewFocus。FitView と同じ仕組み）。
// 「注視」がオンなら、選択が変わるたびにそこを中心にする。
bool g_focusFollowsSelection = false;

bool FocusFollowsSelection() {
    return g_focusFollowsSelection;
}

bool FocusOnSelection() {
    MMDApp* app = g_Block;
    mdl::ModelRecord* model = app != nullptr ? app->ModelSlot(0) : nullptr;
    if (model == nullptr)
        return false;
    double sum[3] = {0.0, 0.0, 0.0};
    int n = 0;
    const auto add = [&](const float p[3]) {
        sum[0] += p[0];
        sum[1] += p[1];
        sum[2] += p[2];
        ++n;
    };

    for (size_t i = 0; i < g_boneSelected.size(); ++i) {
        if (g_boneSelected[i] && model->boneTable != nullptr) {
            float p[3];
            BoneWorld(model->boneTable[i], p);
            add(p);
        }
    }
    for (size_t i = 0; i < g_rigidSelected.size(); ++i) {
        if (g_rigidSelected[i]) {
            float p[3];
            if (RigidWorld(model, static_cast<int>(i), p))
                add(p);
        }
    }
    for (size_t i = 0; i < g_jointSelected.size(); ++i) {
        if (g_jointSelected[i]) {
            float p[3];
            if (JointWorld(model, static_cast<int>(i), p))
                add(p);
        }
    }
    // 頂点はスキニング後の座標を使う
    if (n == 0 && !g_vertSelected.empty()) {
        auto* vb = static_cast<IDirect3DVertexBuffer9*>(model->vertexBuffer);
        const UINT stride = SkinnedStride(model);
        unsigned char* raw = nullptr;
        if (vb != nullptr && SUCCEEDED(vb->Lock(0, stride * model->vertexCount,
                                                reinterpret_cast<void**>(&raw),
                                                D3DLOCK_READONLY)) &&
            raw != nullptr) {
            for (UINT i = 0; i < model->vertexCount && i < g_vertSelected.size(); ++i) {
                if (g_vertSelected[i])
                    add(reinterpret_cast<const float*>(raw + stride * i));
            }
            vb->Unlock();
        }
    }
    // 何も選んでいなければ選択ボーンへ
    if (n == 0 && model->boneTable != nullptr && model->selectedBone >= 0 &&
        model->selectedBone < static_cast<int>(model->boneCount)) {
        float p[3];
        BoneWorld(model->boneTable[model->selectedBone], p);
        add(p);
    }
    if (n == 0)
        return false;

    g_viewFocus[0] = static_cast<float>(sum[0] / n);
    g_viewFocus[1] = static_cast<float>(sum[1] / n);
    g_viewFocus[2] = static_cast<float>(sum[2] / n);
    SetCustomViewFocus(g_viewFocus);
    // 分割中は全部のビューの中心をそこへ。顔追従中のビューだけは顔のまま。
    SaveActiveCamera(app);
    for (int i = 0; i < kViewCount; ++i) {
        if (i == 0 && g_face.on)
            continue;
        g_views[i].offsetX = 0.0f;
        g_views[i].offsetY = 0.0f;
    }
    LoadCamera(app, g_activeView);
    // 追従の基準をこの位置に取り直す（再生中もこの点を中心に保つ）
    if (g_followBone >= 0 && model->boneTable != nullptr &&
        g_followBone < static_cast<int>(model->boneCount)) {
        float p[3];
        BoneWorld(model->boneTable[g_followBone], p);
        for (int c = 0; c < 3; ++c)
            g_followDelta[c] = g_viewFocus[c] - p[c];
    }
    return true;
}

void SetFocusFollowsSelection(bool on) {
    g_focusFollowsSelection = on;
    if (on)
        FocusOnSelection();
}

// 物理のオン・オフ。MMD の「物理演算」メニューと同じ値を使う。
//   0 = 演算しない / 2 = 常に演算
bool PhysicsEnabled() {
    return g_Block != nullptr && g_Block->PlaybackPhysicsMode() != 0;
}

void SetPhysicsEnabled(bool on) {
    if (g_Block == nullptr)
        return;
    g_Block->PlaybackPhysicsMode() = on ? 2 : 0;
    g_Block->SavedPlaybackPhysicsMode() = g_Block->PlaybackPhysicsMode();
}

// モーションの読み込み・保存。中身は移植側の VMD 入出力をそのまま使う。
// パス指定でモーションを読む（VMDリストから呼ぶ）。
//
// LoadVmdMotion は既存のキー列に「差し込む」実装（vmd_load.cpp の
// RegisterBoneKey）で、置き換えではない。別のモーションを続けて読むと
// 前のキーが残ったまま混ざり、動きが壊れる。LastRegisteredFrame も
// 伸びる一方なので再生範囲も狂う。
// そこで切り替えのときはモデルを読み直してキーを捨ててから読む。
bool LoadMotionFile(const wchar_t* path) {
    if (g_Block == nullptr || path == nullptr || path[0] == 0)
        return false;
    MMDApp* app = g_Block;
    const bool hadMotion = g_watch.vmd[0] != 0;
    g_face.poseValid = false; // 顔追従を切ったら新しいモーションの姿勢にする
    wcscpy_s(g_watch.vmd, MAX_PATH, path);
    viewerui::RememberMotion(path);

    app->CameraMode() = 0;
    app->PlaybackActive() = 0;
    app->state.currentFrame = 0;
    app->PlaybackCursorSeconds() = 0.0f;
    app->LastRegisteredFrame() = 0;

    HWND hwnd = static_cast<HWND>(app->Hwnd());
    if (hadMotion && g_watch.pmx[0] != 0 && hwnd != nullptr) {
        ReloadModelNow(app, hwnd); // 中で g_watch.vmd を読み直す
    } else {
        LoadVmdMotion(app, path, true);
    }
    return true;
}

bool LoadMotionDialog(HWND owner) {
    if (g_Block == nullptr)
        return false;
    wchar_t path[MAX_PATH]{};
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = L"VMD motion (*.vmd)\0*.vmd\0All files (*.*)\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&ofn))
        return false;
    return LoadMotionFile(path);
}

bool SaveMotionDialog(HWND owner) {
    if (g_Block == nullptr)
        return false;
    wchar_t path[MAX_PATH]{};
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = L"VMD motion (*.vmd)\0*.vmd\0";
    ofn.lpstrDefExt = L"vmd";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetSaveFileNameW(&ofn))
        return false;
    SaveVmdFile(path);
    return true;
}

// 再生を止めて初期ポーズ（無変形）に戻す。モーションは読み込んだまま。
void ResetToInitialPose() {
    MMDApp* app = g_Block;
    if (app == nullptr)
        return;
    PushPoseUndo(); // Ctrl+Z で戻せるように
    if (app->PlaybackActive() != 0) {
        app->PlaybackActive() = 0;
        StopPlayback(app);
    }
    app->state.currentFrame = 0;
    app->PlaybackCursorSeconds() = 0.0f;
    mdl::ModelRecord* model = app->ModelSlot(0);
    if (model == nullptr)
        return;
    ZeroBonePose(model);
    for (unsigned i = 0; i < model->morphCount && model->morphs != nullptr; ++i)
        model->morphs[i].value = 0.0f;
    app->PhysicsResetPending() = 1; // 揺れものも落ち着かせる
}

// MMD の「パース」。state.cameraPerspective が立っていると
// debug_geometry.cpp が正投影の射影へ差し替える（名前は移植元のまま）。
bool Perspective() {
    return !g_userOrtho;
}

void SetPerspective(bool on) {
    if (g_Block == nullptr)
        return;
    g_userOrtho = !on;
    // 分割中は各パスで入れ直すのでこれだけでよい。
    if (g_quadView)
        return;
    g_Block->state.cameraPerspective = on ? 0 : 1;
    // 正投影のときだけ SetupFrameWorldTransform が射影を毎フレーム差し替える。
    // 戻すときは誰も書き直さないので、ここで透視投影を入れ直す
    // （RefreshMainWindowViewport はリサイズ時にしか呼ばれない）。
    RefreshMainWindowViewport(g_Block);
}

bool BlackBackground() {
    return g_Block != nullptr && g_Block->state.blackBackgroundEnabled != 0;
}

void SetBlackBackground(bool on) {
    if (g_Block != nullptr)
        g_Block->state.blackBackgroundEnabled = on ? 1 : 0;
}

// --- やり直し --------------------------------------------------------------
void PushPoseUndo() {
    MMDApp* app = g_Block;
    PoseSnapshot snap;
    if (app == nullptr || !CapturePose(app->ModelSlot(0), &snap))
        return;
    g_undoStack.push_back(std::move(snap));
    if (g_undoStack.size() > kUndoDepth)
        g_undoStack.erase(g_undoStack.begin());
    g_redoStack.clear(); // 新しい操作をしたらやり直しの先は捨てる
}

bool UndoPose() {
    MMDApp* app = g_Block;
    mdl::ModelRecord* model = app != nullptr ? app->ModelSlot(0) : nullptr;
    if (model == nullptr || g_undoStack.empty())
        return false;
    PoseSnapshot now;
    if (CapturePose(model, &now))
        g_redoStack.push_back(std::move(now));
    const bool ok = ApplyPose(model, g_undoStack.back());
    g_undoStack.pop_back();
    if (ok)
        app->PhysicsResetPending() = 1; // 揺れものを新しい姿勢で落ち着かせる
    return ok;
}

bool RedoPose() {
    MMDApp* app = g_Block;
    mdl::ModelRecord* model = app != nullptr ? app->ModelSlot(0) : nullptr;
    if (model == nullptr || g_redoStack.empty())
        return false;
    PoseSnapshot now;
    if (CapturePose(model, &now))
        g_undoStack.push_back(std::move(now));
    const bool ok = ApplyPose(model, g_redoStack.back());
    g_redoStack.pop_back();
    if (ok)
        app->PhysicsResetPending() = 1;
    return ok;
}

void SetPmxeBoneDisplay(bool on) {
    g_pmxeBoneDisplay = on;
    if (g_Block != nullptr)
        UpdateBoneOverlayFilter(g_Block->ModelSlot(0));
}

bool PmxeBoneDisplay() {
    return g_pmxeBoneDisplay;
}

bool FollowModel() {
    return g_followModel;
}

// ---- 再生位置 ------------------------------------------------------------
// MMD の StopPlayback は app->state.currentFrame へ全モデルをシークし直す。
// 止める前に現在の再生位置をそこへ書いておけば「その場で一時停止」になる。
// 書かないと currentFrame は 0 のままなので、止めた瞬間に先頭の姿勢へ
// 戻ってしまう（再生中に currentFrame を進める処理は移植側に無い）。
void PausePlayback() {
    MMDApp* app = g_Block;
    if (app == nullptr || app->PlaybackActive() == 0)
        return;
    app->state.currentFrame = static_cast<int>(app->PlaybackCursorSeconds() * 30.0f);
    app->PlaybackActive() = 0;
    StopPlayback(app);
}

// 一時停止した位置から続きを再生する。
// command_frame_edit.cpp の ApplyPlaybackRangeEdits と同じ手順。PlaybackActive
// を立てるだけでは終了秒が 0 のままでフレームが範囲外になり、姿勢が壊れる。
void ResumePlayback() {
    MMDApp* app = g_Block;
    if (app == nullptr || app->PlaybackActive() != 0)
        return;
    int end = static_cast<int>(app->LastRegisteredFrame());
    if (end <= 0)
        end = 1200; // モーション長が分からないときの保険（40秒）
    app->PlaybackEndSeconds() = static_cast<float>(end) / 30.0f;

    float cursor = static_cast<float>(app->state.currentFrame) / 30.0f;
    if (!(cursor > 0.0f) || cursor >= app->PlaybackEndSeconds())
        cursor = 0.0f; // 末尾や不正値なら先頭から

    app->PlaybackLoopEnabled() = 1; // 確認用途なので繰り返す
    BeginPlaybackAt(app, cursor);
}

// 指定フレームへ移動して止める。
void SeekToFrame(int frame) {
    MMDApp* app = g_Block;
    if (app == nullptr)
        return;
    if (app->PlaybackActive() != 0) {
        app->PlaybackActive() = 0;
        StopPlayback(app);
    }
    if (frame < 0)
        frame = 0;
    app->state.currentFrame = frame;
    app->PlaybackCursorSeconds() = static_cast<float>(frame) / 30.0f;
    for (int i = 0; i < kModelSlotCount; ++i) {
        if (mdl::ModelRecord* m = app->ModelSlot(i))
            SeekModelFrame(*m, frame, app->PlaybackPhysicsMode());
    }
}

// 再生中は再生カーソルから、停止中は currentFrame から。
int CurrentFrame() {
    MMDApp* app = g_Block;
    if (app == nullptr)
        return 0;
    if (app->PlaybackActive() != 0)
        return static_cast<int>(app->PlaybackCursorSeconds() * 30.0f);
    return app->state.currentFrame;
}

bool Playing() {
    return g_Block != nullptr && g_Block->PlaybackActive() != 0;
}

} // namespace viewerapp

// ---- 連続撮影（ウィンドウが他の窓の後ろにあっても撮れる） ------------------
// MIKUDANCESTUDIO_VIEWER_SEQ に出力先フォルダを指定したときだけ動く。
// 画面のコピーではなく、Present の直前にバックバッファを読み出すので、
// ウィンドウが隠れていても、最前面にしなくても撮れる。
//   MIKUDANCESTUDIO_VIEWER_SEQ        出力先フォルダ（fNNN.bmp と times.csv を書く）
//   MIKUDANCESTUDIO_VIEWER_SEQ_COUNT  撮る枚数（既定 240）
//   MIKUDANCESTUDIO_VIEWER_SEQ_EVERY  何フレームに 1 枚撮るか（既定 6 = 60fps で 10 枚/秒）
//   MIKUDANCESTUDIO_VIEWER_SEQ_SKIP   再生を始めてからこの秒数（実時間）は撮らない（既定 0）。
//                                     モーションが短いと再生位置は頭へ戻るので、再生位置ではなく経過時間で数える
//   MIKUDANCESTUDIO_VIEWER_SEQ_EXIT   1 なら撮り終えたらウィンドウを閉じる
// times.csv は「番号,撮影開始からのミリ秒,再生位置(秒),再生位置(秒)」。
namespace {
struct SeqCapture {
    bool on = false;
    wchar_t dir[MAX_PATH]{};
    int count = 240;
    int every = 6;
    float skip = 0.0f;
    bool exitWhenDone = false;
    int done = 0;
    int tick = 0;
    DWORD t0 = 0;
    DWORD playStart = 0;               // 再生が始まった時刻（0 = まだ）
    FILE* times = nullptr;
    HWND hwnd = nullptr;
    IDirect3DSurface9* rt = nullptr;   // 読み出し用の描画先（マルチサンプルを解くため）
    IDirect3DSurface9* sys = nullptr;  // システムメモリの写し
    UINT w = 0, h = 0;
};
SeqCapture g_seq;

int SeqEnvInt(const wchar_t* name, int def) {
    wchar_t buf[32]{};
    if (GetEnvironmentVariableW(name, buf, 32) == 0)
        return def;
    return _wtoi(buf);
}

void SeqRelease() {
    if (g_seq.rt != nullptr) { g_seq.rt->Release(); g_seq.rt = nullptr; }
    if (g_seq.sys != nullptr) { g_seq.sys->Release(); g_seq.sys = nullptr; }
    g_seq.w = g_seq.h = 0;
}

bool SeqWriteBmp(const wchar_t* path, const D3DLOCKED_RECT& lr, UINT w, UINT h) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, path, L"wb") != 0 || f == nullptr)
        return false;
    const DWORD row = w * 4;
    BITMAPFILEHEADER fh{};
    BITMAPINFOHEADER ih{};
    fh.bfType = 0x4D42;
    fh.bfOffBits = sizeof(fh) + sizeof(ih);
    fh.bfSize = fh.bfOffBits + row * h;
    ih.biSize = sizeof(ih);
    ih.biWidth = static_cast<LONG>(w);
    ih.biHeight = -static_cast<LONG>(h);  // 上から下へ
    ih.biPlanes = 1;
    ih.biBitCount = 32;
    ih.biCompression = BI_RGB;
    std::fwrite(&fh, sizeof(fh), 1, f);
    std::fwrite(&ih, sizeof(ih), 1, f);
    const auto* src = static_cast<const unsigned char*>(lr.pBits);
    for (UINT y = 0; y < h; ++y)
        std::fwrite(src + static_cast<size_t>(y) * lr.Pitch, 1, row, f);
    std::fclose(f);
    return true;
}

// 3Dビューの四隅を地色で塗って角丸に見せる。Present の直前にバックバッファへ
// 描くので、角の欠けた絵が画面に出ることはない（前は Present の後に GDI で
// 塗っていて、その間に DWM が四角い角のまま合成し、角が丸と尖りを行き来した）。
// 縁は 1.5px の幅で透明度を付けて、階段にならないようにする。
void DrawViewCornerMasks(IDirect3DDevice9* dev, const RECT& view) {
    const float radius = static_cast<float>(viewerui::ViewCornerRadius());
    if (radius < 1.0f || view.right - view.left < radius * 2.0f ||
        view.bottom - view.top < radius * 2.0f)
        return;
    constexpr int kSegments = 16;
    constexpr float kFeather = 0.75f;
    constexpr float kPi = 3.14159265f;
    // D3D9 の画素の中心は整数座標から半画素ずれている。
    const float l = static_cast<float>(view.left) - 0.5f;
    const float t = static_cast<float>(view.top) - 0.5f;
    const float r = static_cast<float>(view.right) - 0.5f;
    const float b = static_cast<float>(view.bottom) - 0.5f;
    struct Corner {
        float px, py; // 角
        float cx, cy; // 丸みの中心
        float start;  // 弧の始まりの角度（度）
    };
    const Corner corners[4] = {
        {l, t, l + radius, t + radius, 180.0f},
        {r, t, r - radius, t + radius, 270.0f},
        {r, b, r - radius, b - radius, 0.0f},
        {l, b, l + radius, b - radius, 90.0f},
    };
    std::vector<ScreenVertex> tri;
    tri.reserve(4 * kSegments * 9);
    const auto put = [&tri](float x, float y, D3DCOLOR c) {
        tri.push_back(ScreenVertex{x, y, 0.0f, 1.0f, c});
    };
    for (const Corner& c : corners) {
        // 地の色はテーマで変わり、ガラスではグラデーションなので角ごとに引く。
        const COLORREF rgb = viewerui::BackdropColorAt(static_cast<int>(c.px + 0.5f),
                                                       static_cast<int>(c.py + 0.5f));
        const D3DCOLOR kPage = D3DCOLOR_XRGB(GetRValue(rgb), GetGValue(rgb), GetBValue(rgb));
        const D3DCOLOR clear = kPage & 0x00FFFFFFu;
        for (int i = 0; i < kSegments; ++i) {
            const float a0 = (c.start + 90.0f * i / kSegments) * kPi / 180.0f;
            const float a1 = (c.start + 90.0f * (i + 1) / kSegments) * kPi / 180.0f;
            const float c0 = std::cos(a0), s0 = std::sin(a0);
            const float c1 = std::cos(a1), s1 = std::sin(a1);
            const float ro = radius + kFeather, ri = radius - kFeather;
            // 弧の外側から角までは地色で埋める。
            put(c.px, c.py, kPage);
            put(c.cx + c0 * ro, c.cy + s0 * ro, kPage);
            put(c.cx + c1 * ro, c.cy + s1 * ro, kPage);
            // 弧の上は内側の透明から外側の地色へ。
            put(c.cx + c0 * ri, c.cy + s0 * ri, clear);
            put(c.cx + c1 * ri, c.cy + s1 * ri, clear);
            put(c.cx + c0 * ro, c.cy + s0 * ro, kPage);
            put(c.cx + c0 * ro, c.cy + s0 * ro, kPage);
            put(c.cx + c1 * ri, c.cy + s1 * ri, clear);
            put(c.cx + c1 * ro, c.cy + s1 * ro, kPage);
        }
    }
    D3DVIEWPORT9 saved{};
    dev->GetViewport(&saved);
    D3DVIEWPORT9 whole{};
    whole.X = static_cast<DWORD>(view.left);
    whole.Y = static_cast<DWORD>(view.top);
    whole.Width = static_cast<DWORD>(view.right - view.left);
    whole.Height = static_cast<DWORD>(view.bottom - view.top);
    whole.MaxZ = 1.0f;
    const bool began = SUCCEEDED(dev->BeginScene());
    {
        ScopedOverlayState state(dev);
        DWORD z = 0, scissor = 0;
        dev->GetRenderState(D3DRS_ZENABLE, &z);
        dev->GetRenderState(D3DRS_SCISSORTESTENABLE, &scissor);
        dev->SetRenderState(D3DRS_ZENABLE, FALSE);
        dev->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
        dev->SetViewport(&whole);
        DrawScreenTriangles(dev, tri);
        dev->SetRenderState(D3DRS_SCISSORTESTENABLE, scissor);
        dev->SetRenderState(D3DRS_ZENABLE, z);
    }
    if (began)
        dev->EndScene();
    dev->SetViewport(&saved);
}

void SeqPrePresent(MMDApp* app, IDirect3DDevice9* dev, const RECT* r);

// Present 直前の差し込み口。角を塗ってから、連続撮影（指定があるとき）に渡す。
void ViewerPrePresent(MMDApp* app, IDirect3DDevice9* dev, const RECT* r) {
    if (dev != nullptr)
        DrawViewCornerMasks(dev, g_viewRect);
    SeqPrePresent(app, dev, r);
}

void SeqPrePresent(MMDApp* app, IDirect3DDevice9* dev, const RECT* r) {
    if (!g_seq.on || g_seq.done >= g_seq.count || dev == nullptr || r == nullptr)
        return;
    if (app->PlaybackActive() == 0)
        return;
    if (g_seq.playStart == 0)
        g_seq.playStart = (std::max)(1UL, static_cast<unsigned long>(timeGetTime()));
    if (static_cast<float>(timeGetTime() - g_seq.playStart) < g_seq.skip * 1000.0f)
        return;
    if ((g_seq.tick++ % g_seq.every) != 0)
        return;
    IDirect3DSurface9* bb = nullptr;
    if (FAILED(dev->GetRenderTarget(0, &bb)) || bb == nullptr)
        return;
    D3DSURFACE_DESC d{};
    bb->GetDesc(&d);
    RECT src = *r;
    src.left = (std::max)(0L, src.left);
    src.top = (std::max)(0L, src.top);
    src.right = (std::min)(static_cast<LONG>(d.Width), src.right);
    src.bottom = (std::min)(static_cast<LONG>(d.Height), src.bottom);
    const UINT w = static_cast<UINT>((std::max)(0L, src.right - src.left));
    const UINT h = static_cast<UINT>((std::max)(0L, src.bottom - src.top));
    if (w == 0 || h == 0) {
        bb->Release();
        return;
    }
    if (g_seq.w != w || g_seq.h != h) {
        SeqRelease();
        if (FAILED(dev->CreateRenderTarget(w, h, D3DFMT_X8R8G8B8, D3DMULTISAMPLE_NONE, 0, FALSE,
                                           &g_seq.rt, nullptr)) ||
            FAILED(dev->CreateOffscreenPlainSurface(w, h, D3DFMT_X8R8G8B8, D3DPOOL_SYSTEMMEM,
                                                    &g_seq.sys, nullptr))) {
            SeqRelease();
            bb->Release();
            return;
        }
        g_seq.w = w;
        g_seq.h = h;
    }
    const HRESULT hs = dev->StretchRect(bb, &src, g_seq.rt, nullptr, D3DTEXF_NONE);
    bb->Release();
    if (FAILED(hs) || FAILED(dev->GetRenderTargetData(g_seq.rt, g_seq.sys)))
        return;
    D3DLOCKED_RECT lr{};
    if (FAILED(g_seq.sys->LockRect(&lr, nullptr, D3DLOCK_READONLY)))
        return;
    wchar_t path[MAX_PATH]{};
    std::swprintf(path, MAX_PATH, L"%sf%03d.bmp", g_seq.dir, g_seq.done);
    const bool ok = SeqWriteBmp(path, lr, w, h);
    g_seq.sys->UnlockRect();
    if (!ok)
        return;
    if (g_seq.times != nullptr) {
        if (g_seq.done == 0)
            g_seq.t0 = timeGetTime();
        const float c = app->PlaybackCursorSeconds();
        std::fprintf(g_seq.times, "%d,%lu,%f,%f\n", g_seq.done,
                     static_cast<unsigned long>(timeGetTime() - g_seq.t0), c, c);
        std::fflush(g_seq.times);
    }
    if (++g_seq.done >= g_seq.count) {
        if (g_seq.times != nullptr) {
            std::fclose(g_seq.times);
            g_seq.times = nullptr;
        }
        SeqRelease();
        if (g_seq.exitWhenDone && g_seq.hwnd != nullptr)
            PostMessageW(g_seq.hwnd, WM_CLOSE, 0, 0);
    }
}

void SeqInit(HWND hwnd) {
    const DWORD n = GetEnvironmentVariableW(L"MIKUDANCESTUDIO_VIEWER_SEQ", g_seq.dir, MAX_PATH - 2);
    if (n == 0 || n >= MAX_PATH - 2)
        return;
    const size_t len = std::wcslen(g_seq.dir);
    if (len > 0 && g_seq.dir[len - 1] != L'\\' &&g_seq.dir[len - 1] != L'/')
        wcscat_s(g_seq.dir, L"\\");
    CreateDirectoryW(g_seq.dir, nullptr);
    g_seq.count = (std::max)(1, SeqEnvInt(L"MIKUDANCESTUDIO_VIEWER_SEQ_COUNT", 240));
    g_seq.every = (std::max)(1, SeqEnvInt(L"MIKUDANCESTUDIO_VIEWER_SEQ_EVERY", 6));
    wchar_t buf[32]{};
    if (GetEnvironmentVariableW(L"MIKUDANCESTUDIO_VIEWER_SEQ_SKIP", buf, 32) > 0)
        g_seq.skip = static_cast<float>(_wtof(buf));
    g_seq.exitWhenDone = SeqEnvInt(L"MIKUDANCESTUDIO_VIEWER_SEQ_EXIT", 0) != 0;
    g_seq.hwnd = hwnd;
    wchar_t tpath[MAX_PATH]{};
    std::swprintf(tpath, MAX_PATH, L"%stimes.csv", g_seq.dir);
    _wfopen_s(&g_seq.times, tpath, L"wt");
    g_seq.on = true; // 撮影は ViewerPrePresent から呼ばれる
}
} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR lpCmdLine, int nShowCmd) {
    // ---- 0. MME は使わない ----------------------------------------------
    // ホストを切っておくと mme::OnDeviceCreated がデバイスを登録せず、
    // ブリッジの各ラッパが素のデバイスを直接呼ぶ。登録したまま初期化に
    // 失敗すると MmeHostBeginScene が本物の BeginScene を呼ばずに S_OK を
    // 返すため、何も描画されなくなる。
    mme::SetHostEnabled(false);

    // ---- 0.5 OpenMP の空回りを止める -------------------------------------
    // スキニング（model_skinning.cpp）は本家どおり OpenMP で並列化されている。
    // 既定ではコア数ぶん（この機では24本）のワーカーが立ち、MSVC の vcomp は
    // 並列区間が終わっても次の区間に備えてしばらく空回りする。毎フレーム
    // 区間が来るので永久に空回りし、停止中でも PC 全体の 80% を食っていた。
    // 実測では1本でも 73k 頂点のモデルを 30fps で回して 3% にしかならない。
    // 1本ならワーカーが存在しないので空回りの相手がいない。
    // 大きいモデルで足りなければ MIKUDANCESTUDIO_VIEWER_THREADS で増やせる。
    {
        int threads = 1;
        wchar_t env[16]{};
        if (GetEnvironmentVariableW(L"MIKUDANCESTUDIO_VIEWER_THREADS", env, 16) > 0) {
            const int n = _wtoi(env);
            if (n >= 1 && n <= 64)
                threads = n;
        }
        omp_set_num_threads(threads);
        omp_set_dynamic(0);
    }

    // ---- 1. アプリ状態とサブシステム ------------------------------------
    MMDApp* app = new MMDApp();
    g_Block = app;
    app->state = MMDAppState{};
    app->InitDefaults();

    // InitMainWindowAndD3D のフェーズ1と同じ順序・同じ確保。
    // ここを飛ばすと各 Init に NULL が渡ってアクセス違反になる。
    auto* renderer = static_cast<D3DRenderer*>(operator new(sizeof(D3DRenderer), std::nothrow));
    app->Renderer() = renderer;
    std::memset(renderer, 0, sizeof(D3DRenderer));
    RendererInit(renderer);

    auto* audio =
        static_cast<WaveAudioContext*>(operator new(sizeof(WaveAudioContext), std::nothrow));
    app->Audio() = audio;
    std::memset(audio, 0, sizeof(WaveAudioContext));
    InitAudioContext(audio);

    auto* recorder =
        static_cast<DShowRecorder*>(operator new(sizeof(DShowRecorder), std::nothrow));
    app->Recorder() = recorder;
    recorder->compressor = nullptr;
    InitDShowRecorder(recorder);

    void* axisMesh = operator new(sizeof(mdl::AccessoryRecord), std::nothrow);
    app->AxisMeshObject() = axisMesh;
    *static_cast<std::uint32_t*>(axisMesh) = 0;
    InitAccessoryRecord(axisMesh);

    auto* physics = static_cast<PhysicsScene*>(operator new(sizeof(PhysicsScene), std::nothrow));
    app->Physics() = physics;
    std::memset(physics, 0, sizeof(PhysicsScene));
    PhysicsSceneInit(physics);

    // フェーズ2: exe ディレクトリ・ロケール・UserFile 既定パス
    wchar_t exePath[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    wchar_t drive[4], dir[256], fname[256], ext[256];
    _wsplitpath_s(exePath, drive, 3, dir, 256, fname, 256, ext, 256);
    swprintf_s(app->ExeDir(), 0x100, L"%s%s", drive, dir);
    SetCurrentDirectoryW(app->ExeDir());
    FontSubInit(app, app->ExeDir());
    _wsetlocale(0, L"japanese");

    wcscpy_s(app->DirModel(), 0x3E8, L"UserFile\\Model");
    wcscpy_s(app->DirAccs(), 0x3E8, L"UserFile\\Accessory");
    wcscpy_s(app->DirBg(), 0x3E8, L"UserFile\\BackGround");
    wcscpy_s(app->DirWave(), 0x3E8, L"UserFile\\Wave");
    wcscpy_s(app->DirPose(), 0x3E8, L"UserFile\\Pose");
    wcscpy_s(app->DirMotion(), 0x3E8, L"UserFile\\Motion");
    wcscpy_s(app->DirUser(), 0x3E8, L"UserFile");

    // ---- 2. ウィンドウ ---------------------------------------------------
    // DPI 150% の環境では、非対応のままだと Windows がウィンドウを丸ごと
    // 1.5倍に引き伸ばす。文字も図形もその拡大でにじんでギザギザに見えるので、
    // 自分で実ピクセルに描くことにする（寸法は viewerui 側が DPI 倍する）。
    // システムDPI対応にとどめるので WM_DPICHANGED の面倒は見なくてよい。
    SetProcessDPIAware();
    int screenDpi = 96;
    if (HDC screenDc = GetDC(nullptr)) {
        screenDpi = GetDeviceCaps(screenDc, LOGPIXELSX);
        ReleaseDC(nullptr, screenDc);
    }
    if (screenDpi <= 0)
        screenDpi = 96;

    WNDCLASSW wc{};
    wc.lpfnWndProc = ViewerWndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512)); // IDC_ARROW
    wc.hbrBackground = nullptr; // WM_ERASEBKGND で自前に塗る
    wc.lpszClassName = L"MikuDanceViewer";
    if (!RegisterClassW(&wc)) {
        Fail("RegisterClass failed");
        return 0;
    }
    HWND hwnd = CreateWindowExW(0, L"MikuDanceViewer", L"MikuDanceViewer", WS_OVERLAPPEDWINDOW,
                                CW_USEDEFAULT, CW_USEDEFAULT, MulDiv(1600, screenDpi, 96),
                                MulDiv(900, screenDpi, 96), nullptr, nullptr, hInstance, nullptr);
    if (hwnd == nullptr) {
        Fail("CreateWindow failed");
        return 0;
    }
    app->Hwnd() = hwnd;
    ShowWindow(hwnd, nShowCmd);

    // ---- 3. D3D ----------------------------------------------------------
    if (!InitD3D(app, hwnd, app->EnglishUI() != 0, GetModuleHandleW(nullptr))) {
        Fail("InitD3D failed");
        return 0;
    }

    // ---- 4. 物理ワールド（本家では WM_CREATE 内の ui_init が作る）--------
    if (!SceneConstruct(app->Physics(), app->Renderer())) {
        Fail("SceneConstruct failed");
        return 0;
    }

    InitStateNormallyDoneByUi(app);

    // MMD の「新規作成」相当。カメラ/照明/影/重力のキー0に既定値を入れ、
    // Bullet のワールド重力も設定する。これを呼ばないと再生時にカメラトラック
    // （全ゼロ）が読まれて距離0・FOV0になり、何も映らなくなる。
    // メニューやコントロールへの操作は GetDlgItem が NULL を返すので無害。
    ResetAppState(app);

    // ResetAppState はカメラ基底に触らないので、ここで視点を正面に戻す。
    ResetViewFront(app);

    app->state.blackBackgroundEnabled = 1; // 確認用ビューアなので黒背景

    // 低負荷モードを切って常時描画にする。
    // AdvanceFrameRenderGate は messageSeen を 1→2→3→0 と回し、0 では
    // RenderFrameScene も Present も実行されない。再生中は毎フレーム 1 に
    // 戻るので動くが、停止中は3フレームで描画が止まってしまう。
    // frameVolumeControlEnabled == 0 なら常に 1 に戻るので、ビューアとしては
    // こちらが正しい。
    app->FrameVolumeControlEnabled() = 0;
    SetWindowTextW(hwnd, L"MikuDanceViewer");

    // ---- 5. パネルと初回レイアウト --------------------------------------
    // ギズモと選択頂点をシーンの中に描くためのフック
    SetSceneOverlayCallback(&SceneOverlay);
    SetSceneViewPassCallback(&ScenePassHook);
    SetCenteredOrthoDepth(true); // 正投影でズームしても手前が切れないように

    if (!viewerui::Create(hwnd, hInstance))
        Fail("panel creation failed");
    // 3Dビューの角丸は Present の直前にバックバッファへ描く（DrawViewCornerMasks）。
    SetPrePresentCallback(&ViewerPrePresent);
    UpdateViewport(app, hwnd);

    // ---- 6. モデルとモーション ------------------------------------------
    wchar_t pmx[MAX_PATH]{};
    wchar_t vmd[MAX_PATH]{};
    if (*lpCmdLine != '\0')
        MultiByteToWideChar(CP_ACP, 0, lpCmdLine, -1, pmx, MAX_PATH);
    else
        EnvW(L"MIKUDANCESTUDIO_LIVE_PMX", pmx, MAX_PATH);
    EnvW(L"MIKUDANCESTUDIO_LIVE_VMD", vmd, MAX_PATH);

    if (pmx[0] != L'\0') {
        mdl::ModelRecord* model = LoadModelIntoSlot(app, hwnd, pmx, 0);
        if (model != nullptr) {
            // LoadVmdMotion は CameraMode != 0 のときモーションをカメラ用と
            // みなし、カメラデータが無ければ読み捨てる（vmd_load.cpp:180）。
            // 既定は 1 なので、モデルモーションを読む前にモデルモードへ移す。
            app->CameraMode() = 0;
            app->EditMode() = ViewportEditMode::Bone;
            if (vmd[0] != L'\0')
                LoadVmdMotion(app, vmd, true /*silent*/);
            viewerui::PopulateModel(model);
            viewerui::RefreshBoneReadout(model);
            UpdateBoneOverlayFilter(model);
            ResizeSelectionArrays(model);
            // モーションのフレーム0がモデルを原点から動かしていることがある
            // ので、読み込み後の実際の位置に合わせて視点を決める。
            FitViewToModel(app, model);

            if (vmd[0] != 0)
                viewerui::RememberMotion(vmd);

            // 以後このPMXを監視して、更新されたら差し替える
            wcscpy_s(g_watch.pmx, MAX_PATH, pmx);
            if (vmd[0] != 0)
                wcscpy_s(g_watch.vmd, MAX_PATH, vmd);
            StatFile(g_watch.pmx, g_watch.loadedWrite, g_watch.loadedSize);
            g_watch.enabled = true;
            wchar_t iv[32]{};
            if (EnvW(L"MIKUDANCESTUDIO_LIVE_INTERVAL_MS", iv, 32)) {
                const long ms = std::wcstol(iv, nullptr, 10);
                if (ms >= 50 && ms <= 10000)
                    g_watch.intervalMs = static_cast<DWORD>(ms);
            }
        } else {
            Fail("model load failed");
        }
    }

    // ---- 7. フレームループ（WinMain と同じ骨格 + FPS 上限）--------------
    MSG msg{};
    int diagFrames = 0;
    std::uint32_t timeHigh = 0;
    DWORD timeLow = timeGetTime();
    app->MilliToSec() = 0.001f;
    // 何も起きていないあいだは描画を間引く。再生中・ドラッグ中・直前に
    // メッセージが来た（操作した）ときは本来のレートに戻す。
    g_lastActivity = timeGetTime();
    constexpr DWORD kIdleAfterMs = 500;
    constexpr float kIdleFps = 10.0f;
    // 計測用: 実際に描いたフレーム数を1秒ごとにタイトルへ出す。
    const bool showPerf = GetEnvironmentVariableW(L"MIKUDANCESTUDIO_VIEWER_PERF", nullptr, 0) > 0;
    int perfFrames = 0;
    DWORD perfTick = timeGetTime();
    SeqInit(hwnd);
    PeekMessageW(&msg, nullptr, 0, 0, 0);
    while (msg.message != WM_QUIT) {
        if (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            // 活動とみなすのは入力と操作だけ。数値欄の書き換えやタイトル更新が
            // 出す描画系のメッセージまで数えると、永遠にアイドルにならない。
            if (IsActivityMessage(msg.message))
                g_lastActivity = timeGetTime();
            // Ctrl+Z / Ctrl+Y でボーンの移動・回転をやり直す。数値欄に
            // 入力しているあいだは本来の文字編集のほうを優先する。
            if (msg.message == WM_KEYDOWN && (GetKeyState(VK_CONTROL) & 0x8000) != 0 &&
                (msg.wParam == 'Z' || msg.wParam == 'Y')) {
                wchar_t focusClass[16]{};
                GetClassNameW(GetFocus(), focusClass, 16);
                if (lstrcmpiW(focusClass, L"Edit") != 0) {
                    if (msg.wParam == 'Z')
                        viewerapp::UndoPose();
                    else
                        viewerapp::RedoPose();
                    viewerui::RefreshBoneReadout(app->ModelSlot(0));
                    continue;
                }
            }
            // パネルの数値欄を Tab で移動し、Enter で確定できるようにする
            // （Enter は WM_COMMAND/IDOK として親に届く）。
            if (!IsDialogMessageW(hwnd, &msg)) {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
        } else {
            std::uint32_t nowLow = timeGetTime();
            if (g_clockDirty) {
                // モデルの読み込みなどで止まっていた時間を経過に数えない。
                g_clockDirty = false;
                timeLow = nowLow;
                timeHigh = 0;
            }
            const std::int64_t lastTick = (static_cast<std::int64_t>(timeHigh) << 32) | timeLow;
            float delta =
                static_cast<float>(static_cast<std::int64_t>(nowLow) - lastTick) * 0.001f;
            app->DeltaTime() = delta;

            const bool busy = app->PlaybackActive() != 0 || g_drag.boneDrag ||
                              g_drag.orbiting || g_drag.panning || g_drag.regionSelect ||
                              viewerui::MorphCycleRunning();
            if (busy)
                g_lastActivity = nowLow;
            const bool idle =
                !busy && static_cast<int>(nowLow - g_lastActivity) > static_cast<int>(kIdleAfterMs);
            const float targetFps = idle ? kIdleFps : app->FpsLimit();
            const float sleepSec = 1.0f / targetFps - delta;
            if (sleepSec > 0.0f) {
                Sleep(static_cast<DWORD>(sleepSec * 1000.0f));
                const auto addMs =
                    static_cast<std::uint64_t>(static_cast<std::int64_t>(sleepSec / 0.001f));
                nowLow += static_cast<std::uint32_t>(addMs);
                app->DeltaTime() = sleepSec + app->DeltaTime();
            }
            // 間引き中でも物理に見せる時間は 1/60 のまま（物理だけ 1/6 倍速）。
            // DeltaTime がそのまま stepSimulation の timeStep になり、0.1 秒だと
            // 6 サブステップ回る。Bullet はキネマティック剛体（ボーン追従）を
            // 「今フレームの移動量 / (1/60)」の速度でサブステップごとに進める
            // ので、1 フレームの移動が 6 倍に伸び、次のフレームでその誤差を
            // 戻そうとしてまた 6 倍伸びる。停止直後に揺れものが動いていると
            // その下のボーン追従剛体がこれで発散し、首や手足がぐるぐる回る。
            if (idle)
                app->DeltaTime() = 1.0f / 60.0f;
            app->TimeNowLow() = nowLow;
            app->TimeNowHigh() = 0;
            timeLow = nowLow;
            timeHigh = 0;

            PollReload(app, hwnd);
            UpdateFollowFocus(app, app->ModelSlot(0));
            UpdateFaceFollow(app, app->ModelSlot(0));
            UpdateGizmoHover(app, hwnd);
            viewerui::TickMorphCycle();
            UpdateBoneDragMode(app);
            ++g_frameSerial; // 干渉表示の計算は 1 フレームに 1 回
            FrameDriver(g_Block); // 角丸は Present の直前に ViewerPrePresent が描く

            if (showPerf) {
                ++perfFrames;
                const DWORD t = timeGetTime();
                if (t - perfTick >= 1000) {
                    wchar_t title[96];
                    std::swprintf(title, 96, L"MikuDanceViewer  %d fps  omp=%d%s", perfFrames,
                                  omp_get_max_threads(), idle ? L"  (idle)" : L"");
                    SetWindowTextW(hwnd, title);
                    perfFrames = 0;
                    perfTick = t;
                }
            }

            // 制御欄の数値を追従させる（入力中の欄は RefreshBoneReadout 側で
            // 書き換えを避ける）。毎フレームは要らないので間引く。
            if (diagFrames % 10 == 0) {
                viewerui::RefreshBoneReadout(app->ModelSlot(0));
                viewerui::SyncPlayButton(app);
                // 選択が変わるとマスクも変わる（選択ボーンは常に出す）
                UpdateBoneOverlayFilter(app->ModelSlot(0));
            }

            // 切り分け用: バックバッファを PNG で保存する。
            // D3D9 の内容は GDI の画面キャプチャに写らないことがあるため、
            // 実際に何が描かれているかはこれで確認する。
            if (++diagFrames == 180 && app->Renderer() != nullptr &&
                app->Renderer()->device != nullptr) {
                wchar_t shot[MAX_PATH]{};
                if (GetEnvironmentVariableW(L"MIKUDANCESTUDIO_VIEWER_SHOT", shot, MAX_PATH) > 0) {
                    // バックバッファは Present 後に内容が破棄される（DISCARD）ので、
                    // 実際に表示されているフロントバッファを取る。
                    IDirect3DDevice9* d = app->Renderer()->device;
                    IDirect3DSurface9* front = nullptr;
                    const int sw = GetSystemMetrics(SM_CXSCREEN);
                    const int sh = GetSystemMetrics(SM_CYSCREEN);
                    if (SUCCEEDED(d->CreateOffscreenPlainSurface(
                            sw, sh, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &front, nullptr)) &&
                        front != nullptr) {
                        if (SUCCEEDED(d->GetFrontBufferData(0, front)))
                            d3dx::Get().saveSurfaceToFileW(shot, 3 /*D3DXIFF_PNG*/, front,
                                                           nullptr, nullptr);
                        front->Release();
                    }
                }
            }

            if (diagFrames % 120 == 0)
                DumpPlayState(app);
        }
    }

    if (g_Block != nullptr) {
        MMDApp* victim = g_Block;
        ShutdownCleanup(g_Block);
        delete victim;
        g_Block = nullptr;
    }
    return static_cast<int>(msg.wParam);
}
