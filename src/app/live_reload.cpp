// ===========================================================================
// Live reload - NOT part of the MikuMikuDance v9.32 port.
// ===========================================================================
// Watches one PMX on disk and reloads it into the viewer whenever the file
// changes, so an external authoring tool (Blender + mmd_tools) can push a
// model into a running MikuDanceStudio without the operator touching the UI.
//
// Opt-in through the environment, like the MIKUDANCESTUDIO_PUMP_STATS diag
// hook.  With the variable unset the first branch of LiveReloadPoll returns
// and the port behaves exactly as before:
//
//   set MIKUDANCESTUDIO_LIVE_PMX=D:\work\preview\model.pmx
//   set MIKUDANCESTUDIO_LIVE_VMD=D:\work\preview\physics_test.vmd  (optional)
//   set MIKUDANCESTUDIO_LIVE_INTERVAL_MS=200                       (optional)
//
// Reload path: the model this watcher loaded is removed through the panel's
// own delete-model handler (minus its confirmation box) and re-added with
// LoadModelFile - exactly the sequence an operator performs by hand, so no
// model-slot bookkeeping is duplicated here.  Keyframes live in the model
// record and therefore do NOT survive the swap, which is why the optional
// MIKUDANCESTUDIO_LIVE_VMD motion is re-applied after every load.  The frame
// position and the camera live in the application and are left alone.
//
// Three guards matter in practice:
//   * A multi-megabyte PMX is not written atomically, and the exporter needs
//     seconds to produce one.  A candidate is only loaded once two
//     consecutive polls report the same write time AND size, so a file still
//     being written is never parsed half-finished.
//   * The slot this watcher owns is identified by the slot that LoadModelFile
//     filled, not by comparing paths, so a path the loader normalises
//     differently cannot make the watcher pile up duplicate models.
//   * The poll runs from the idle branch of the message loop, the same
//     between-frames context a menu command runs in.  While a modal dialog
//     is up that branch does not execute (the dialog pumps its own loop), so
//     a reload can never land in the middle of one.
// ===========================================================================
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <timeapi.h> // timeGetTime (excluded by WIN32_LEAN_AND_MEAN)

#include <cstdint>
#include <cstdlib>
#include <cwchar>

#include "mikudancestudio/live_reload.hpp"
#include "mikudancestudio/mmd_app.hpp"
#include "mikudancestudio/model.hpp"
#include "mikudancestudio/panel_controls.hpp"
#include "mikudancestudio/ported_funcs.hpp"

namespace mikudancestudio {

// command_frame_edit.cpp - the delete-model panel handler with its
// confirmation dialog suppressed.
void DeleteSelectedModelNoConfirm(MMDApp* app, HWND hwnd);

namespace {

// ModelRecord::path is wchar_t[256]; keep the watched path comparable to it.
constexpr int kPathMax = 256;

struct WatchState {
    bool initialised;
    bool enabled;
    wchar_t path[kPathMax];
    wchar_t motionPath[kPathMax];
    bool haveMotion;
    DWORD intervalMs;
    DWORD nextPollTick;

    // Stamp of the revision currently loaded.  All-zero means "nothing
    // loaded yet", which makes the first successful poll load the model.
    FILETIME loadedWrite;
    std::uint64_t loadedSize;

    // Stamp seen on the previous poll, for the two-poll stability check.
    FILETIME pendingWrite;
    std::uint64_t pendingSize;
    bool havePending;

    // Slot this watcher loaded, with the record pointer as an identity check
    // so a slot the operator reused is never mistaken for ours.
    int ownedSlot;
    const mdl::ModelRecord* ownedModel;
};

WatchState g_watch{};

bool SameStamp(const FILETIME& a, const FILETIME& b) {
    return a.dwLowDateTime == b.dwLowDateTime && a.dwHighDateTime == b.dwHighDateTime;
}

void InitOnce() {
    if (g_watch.initialised)
        return;
    g_watch.initialised = true;
    g_watch.intervalMs = 200;
    g_watch.ownedSlot = -1;

    const DWORD len = GetEnvironmentVariableW(L"MIKUDANCESTUDIO_LIVE_PMX", g_watch.path, kPathMax);
    if (len == 0 || len >= kPathMax)
        return; // unset, empty, or too long -> stay inert

    const DWORD mlen =
        GetEnvironmentVariableW(L"MIKUDANCESTUDIO_LIVE_VMD", g_watch.motionPath, kPathMax);
    g_watch.haveMotion = mlen > 0 && mlen < kPathMax;

    wchar_t interval[32]{};
    if (GetEnvironmentVariableW(L"MIKUDANCESTUDIO_LIVE_INTERVAL_MS", interval, 32) > 0) {
        const long ms = std::wcstol(interval, nullptr, 10);
        if (ms >= 50 && ms <= 10000)
            g_watch.intervalMs = static_cast<DWORD>(ms);
    }
    g_watch.enabled = true;
}

// Write time and size of the watched file, or false when it cannot be read
// (missing, or locked by the writer mid-export).
bool StatFile(const wchar_t* path, FILETIME& write, std::uint64_t& size) {
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if (!GetFileAttributesExW(path, GetFileExInfoStandard, &data))
        return false;
    if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
        return false;
    write = data.ftLastWriteTime;
    size = (static_cast<std::uint64_t>(data.nFileSizeHigh) << 32) | data.nFileSizeLow;
    return size != 0;
}

// The slot this watcher owns, or -1.  Falls back to the path the loader
// recorded, which covers the first poll after the operator loaded the same
// file by hand.
int FindOwnedSlot(MMDApp* app) {
    if (g_watch.ownedSlot >= 0 && g_watch.ownedSlot < kModelSlotCount) {
        const mdl::ModelRecord* model = app->ModelSlot(g_watch.ownedSlot);
        if (model != nullptr && model == g_watch.ownedModel)
            return g_watch.ownedSlot;
    }
    for (int slot = 0; slot < kModelSlotCount; ++slot) {
        const mdl::ModelRecord* model = app->ModelSlot(slot);
        if (model != nullptr && _wcsicmp(model->path, g_watch.path) == 0)
            return slot;
    }
    return -1;
}

} // namespace

void LiveReloadPoll(MMDApp* app) {
    InitOnce();
    if (!g_watch.enabled || app == nullptr)
        return;

    HWND hwnd = static_cast<HWND>(app->Hwnd());
    if (hwnd == nullptr)
        return;
    // Never swap a model out from under a recording or the English-name
    // dialog (the delete handler refuses the latter anyway).
    if (app->RecordingWindow() != nullptr || app->EnglishNameDialog() != nullptr)
        return;

    const DWORD now = timeGetTime();
    if (g_watch.nextPollTick != 0 && static_cast<std::int32_t>(now - g_watch.nextPollTick) < 0)
        return;
    g_watch.nextPollTick = now + g_watch.intervalMs;

    FILETIME write{};
    std::uint64_t size = 0;
    if (!StatFile(g_watch.path, write, size)) {
        g_watch.havePending = false; // writer is still busy; wait it out
        return;
    }

    // Already the revision we loaded?
    if (g_watch.loadedSize == size && SameStamp(g_watch.loadedWrite, write)) {
        g_watch.havePending = false;
        return;
    }

    // Stability: require two consecutive polls to agree before parsing.
    if (!g_watch.havePending || g_watch.pendingSize != size ||
        !SameStamp(g_watch.pendingWrite, write)) {
        g_watch.havePending = true;
        g_watch.pendingWrite = write;
        g_watch.pendingSize = size;
        return;
    }
    g_watch.havePending = false;

    // Mark the revision as handled before loading: a PMX the loader rejects
    // must not be retried every interval.
    g_watch.loadedWrite = write;
    g_watch.loadedSize = size;

    const int owned = FindOwnedSlot(app);
    if (owned >= 0) {
        mdl::ModelRecord* model = app->ModelSlot(owned);
        // The delete handler works off the model combo, as the button does.
        SendMessageA(GetDlgItem(hwnd, panel::kMainComboModel), CB_SETCURSEL,
                     static_cast<WPARAM>(model->comboSelIndex), 0);
        DeleteSelectedModelNoConfirm(app, hwnd);
        if (app->ModelSlot(owned) != nullptr)
            return; // delete refused - leave the scene untouched
        g_watch.ownedSlot = -1;
        g_watch.ownedModel = nullptr;
    }

    bool occupied[kModelSlotCount];
    for (int slot = 0; slot < kModelSlotCount; ++slot)
        occupied[slot] = app->ModelSlot(slot) != nullptr;

    // showInfo = 0: an automatic reload must not stop on the
    // model-information dialog.
    LoadModelFile(app, g_watch.path, 0);

    for (int slot = 0; slot < kModelSlotCount; ++slot) {
        if (!occupied[slot] && app->ModelSlot(slot) != nullptr) {
            g_watch.ownedSlot = slot;
            g_watch.ownedModel = app->ModelSlot(slot);
            break;
        }
    }
    if (g_watch.ownedSlot < 0)
        return; // the loader rejected the file; nothing was added

    // LoadModelFile selects the model it added, so the motion lands on it.
    if (g_watch.haveMotion)
        // silent = true: 自動リロードでモデル名不一致の確認で止まらない
        LoadVmdFile(g_watch.motionPath, true);

    InvalidateRect(hwnd, nullptr, FALSE);
}

} // namespace mikudancestudio
