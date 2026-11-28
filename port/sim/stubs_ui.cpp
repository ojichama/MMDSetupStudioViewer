// ===========================================================================
// mds_sim の受け皿: コアが呼ぶ UI・描画・音声側の関数を、何もしない形で受ける
// ===========================================================================
// 物理・ボーン・モーション再生のコア（mds_sim）は、本家の UI 部品・音声・
// 録画・アクセサリにまだ手を伸ばしている。ここに並ぶ関数が、その「つながりの
// 残り」の全部（2026-11-18 時点で 18 個）。どれも MMD の画面部品の更新か、
// ビューアが使わない機能で、物理とボーンの計算結果には触らない。
// sim_probe で本物のコアと突き合わせて、結果が変わらないことを確かめている。
//
// 本物は括弧内のファイルにある。
// ===========================================================================
#include "mikudancestudio/mme_bridge.hpp"
#include "mikudancestudio/ported_funcs.hpp"

namespace mikudancestudio {

// ---- 音声（src/media/wave_audio.cpp, src/window/ui_refresh.cpp）-----------
// 再生に合わせて WAV を鳴らす。ビューアは音を出さない。
bool WaveStartPlayback(WaveAudioContext*) { return false; }
bool WaveStreamFeed(WaveAudioContext*, void*, int, void*, int) { return false; }
void CloseDataFile(WaveAudioContext*) {}

// ---- 録画・背景動画（src/app/late_ports.cpp, src/render/bg_overlay.cpp）--
void FinishAviRecord(MMDApp*) {}
void AviBgOverlayRefresh(MMDApp*) {}

// ---- アクセサリ（src/window/accessory_paste.cpp, ui_frame_refresh.cpp）----
// ビューアはアクセサリを読まない。
void ApplyAccessoryTrack(MMDApp*, int) {}
void SyncAccessoryEditPanel(MMDApp*) {}

// ---- MMD 本家のパネル・タイムラインの再描画（src/window/*）--------------
void PanelPaint(MMDApp*) {}
void PostViewRefresh(MMDApp*) {}
void InvalidateSelectionReadouts(MMDApp*) {}
void RefillBoneRegisterCombo(MMDApp*, int) {}
void RefreshLightPanel(MMDApp*) {}
void RefreshSelfShadowPanel(MMDApp*) {}
void SelectionReeval(MMDApp*) {} // 本物は補間曲線パネルの再描画だけ
void SetFrameNormalized(int) {}
void TimelineDrawTicks(int, int) {}
void RebuildTimelineTrackPanel(MMDApp*) {} // 呼ぶのは選択の切り替えだけ（sim では通らない）

// ---- カメラのモデル追従（src/window/ui_model_reload.cpp）-----------------
// モデル再読み込みのあと、カメラをボーンに付け直す。ビューアは自前のカメラを
// 使うので不要。描画側を作るときに、追従が要るならそちらで持つ。
void PostModelReload(MMDApp*) {}

namespace mme {
// MME 用のテクスチャ台帳（src/render/mme/mme_bridge.cpp）。ビューアは MME を切っている。
void RecordTexture(const wchar_t*, IDirect3DBaseTexture9*) {}
} // namespace mme

} // namespace mikudancestudio
