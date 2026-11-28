# 配る用のアプリ（MMDSetupStudioViewer.exe）を、人が使うのと同じ形で確かめる（Windows）。
#   python app_check.py <MMDSetupStudioViewer.exe> <model.pmx> <作業フォルダ>
#
# 確かめること:
#   1. コンソールの窓を出さない作りか（PE の Subsystem が GUI）
#   2. 引数なしで起動すると、モデルを選ぶ窓が出る。選ぶと本体の窓が開き、題名がモデルの名前になる。
#      窓にアイコンが付いている。窓を閉じると、ふつうに終わる（記録に closing (exit code 0)）。
#   3. モデルを選ぶ窓で取り消すと、何も残さずに終わる。
# 設定と記録のファイルは作業フォルダへ向ける（%APPDATA% には何も書かない）。
import ctypes
import ctypes.wintypes as wt
import os
import struct
import subprocess
import sys
import time

exe, model, work = sys.argv[1:4]
os.makedirs(work, exist_ok=True)
user32 = ctypes.windll.user32
user32.SendMessageW.restype = ctypes.c_ssize_t
user32.SendMessageW.argtypes = [wt.HWND, wt.UINT, ctypes.c_size_t, ctypes.c_ssize_t]
user32.GetClassLongPtrW.restype = ctypes.c_size_t
user32.GetClassLongPtrW.argtypes = [wt.HWND, ctypes.c_int]
user32.PostMessageW.argtypes = [wt.HWND, wt.UINT, ctypes.c_size_t, ctypes.c_ssize_t]
EnumProc = ctypes.WINFUNCTYPE(ctypes.c_bool, wt.HWND, wt.LPARAM)
results = []


def check(ok, what):
    results.append(ok)
    print("%s: %s" % ("ok  " if ok else "FAIL", what), flush=True)


def windows_of(pid, class_name=None):
    found = []

    def each(hwnd, _):
        owner = wt.DWORD()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(owner))
        if owner.value == pid and user32.IsWindowVisible(hwnd):
            name = ctypes.create_unicode_buffer(64)
            user32.GetClassNameW(hwnd, name, 64)
            if class_name is None or name.value == class_name:
                found.append(hwnd)
        return True

    user32.EnumWindows(EnumProc(each), 0)
    return found


def wait_for(get, seconds):
    end = time.time() + seconds
    while time.time() < end:
        value = get()
        if value:
            return value
        time.sleep(0.2)
    return None


def start(log_name):
    env = dict(os.environ)
    for key in ("MIKUDANCESTUDIO_LIVE_PMX", "MIKUDANCESTUDIO_LIVE_VMD"):
        env.pop(key, None)
    env["MDS_VIEWER_LOG"] = os.path.join(work, log_name)
    env["MDS_VIEWER_TEST_ARGS"] = "|".join(["--dock-file", os.path.join(work, "app_dock.txt"),
                                            "--vmd-list-file", os.path.join(work, "app_vmds.txt")])
    return subprocess.Popen([exe], cwd=os.path.dirname(exe), env=env)


# ---- 1. コンソールなし
data = open(exe, "rb").read(4096)
pe = struct.unpack_from("<I", data, 0x3C)[0]
subsystem = struct.unpack_from("<H", data, pe + 24 + 68)[0]
check(subsystem == 2, "コンソールの窓を出さない作り（Subsystem %d、2 = GUI）" % subsystem)

# ---- 2. 引数なしで起動 → モデルを選ぶ → 窓 → 閉じる
proc = start("app_log.txt")
dialog = wait_for(lambda: (windows_of(proc.pid, "#32770") or [None])[0], 20)
check(dialog is not None, "引数なしで起動すると、モデルを選ぶ窓が出る")
if dialog:
    time.sleep(0.8)
    combo_ex = user32.GetDlgItem(dialog, 0x47C)
    combo = user32.FindWindowExW(combo_ex, None, "ComboBox", None)
    edit = user32.FindWindowExW(combo, None, "Edit", None)
    path_text = ctypes.create_unicode_buffer(model)  # 送り終わるまで、この文字列を生かしておく
    user32.SendMessageW(edit, 0x000C, 0, ctypes.addressof(path_text))  # WM_SETTEXT
    time.sleep(0.3)
    # 押すのは PostMessage で（思わぬ知らせの窓が出ても、こちらが止まらないように）。
    user32.PostMessageW(dialog, 0x0111, 1, 0)  # IDOK
    main = wait_for(lambda: [h for h in windows_of(proc.pid) if h != dialog and
                             user32.GetWindowTextLengthW(h) > 0], 30)
    check(bool(main), "モデルを選ぶと、本体の窓が開く")
    if main:
        hwnd = main[0]
        time.sleep(3.0)
        title = ctypes.create_unicode_buffer(256)
        user32.GetWindowTextW(hwnd, title, 256)
        expected = os.path.basename(model) +  - MMD Setup Studio Viewer"
        check(title.value == expected, "題名がモデルの名前（%s）" % title.value)
        icon = user32.SendMessageW(hwnd, 0x007F, 1, 0) or user32.GetClassLongPtrW(hwnd, -14)
        check(bool(icon), "窓にアイコンが付いている")
        user32.PostMessageW(hwnd, 0x0010, 0, 0)  # WM_CLOSE
    try:
        code = proc.wait(20)
    except subprocess.TimeoutExpired:
        proc.kill()
        code = None
    log = open(os.path.join(work, "app_log.txt"), encoding="utf-8", errors="replace").read()
    check(code == 0 and "closing (exit code 0)" in log, "窓を閉じると、ふつうに終わる（終了コード %s）" % code)
    check("reload" not in log and "FAILED" not in log, "記録に失敗が無い")
else:
    proc.kill()

# ---- 3. 取り消すと終わる
proc = start("app_cancel_log.txt")
dialog = wait_for(lambda: (windows_of(proc.pid, "#32770") or [None])[0], 20)
if dialog:
    time.sleep(0.8)
    user32.PostMessageW(dialog, 0x0111, 2, 0)  # IDCANCEL
try:
    code = proc.wait(15)
except subprocess.TimeoutExpired:
    proc.kill()
    code = None
check(dialog is not None and code == 0, "モデルを選ぶ窓で取り消すと、そのまま終わる（終了コード %s）" % code)

print("app_check: %s" % ("ALL OK" if all(results) else "%d FAILED" % results.count(False)))
sys.exit(0 if all(results) else 1)
