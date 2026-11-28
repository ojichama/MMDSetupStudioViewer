# 「モデルを開く...」を実際の窓で確かめる（Windows）。
#   python open_model_check.py <mds_viewer_min.exe> <最初のモデル> <開くモデル> <作業フォルダ> <ボタンの x,y>
# 窓の中のスクリプト（--mouse-script）でボタンを押し、出てきた OS のファイルを選ぶ窓に
# 開くモデルのパスを入れて「開く」を押す。題名が変わること、記録に open model ok が出ることを見る。
import ctypes
import ctypes.wintypes as wt
import os
import subprocess
import sys
import time

exe, first, second, work, button = sys.argv[1:6]
bx, by = (int(v) for v in button.split(","))
os.makedirs(work, exist_ok=True)
user32 = ctypes.windll.user32
user32.SendMessageW.argtypes = [wt.HWND, wt.UINT, ctypes.c_size_t, ctypes.c_ssize_t]
user32.PostMessageW.argtypes = [wt.HWND, wt.UINT, ctypes.c_size_t, ctypes.c_ssize_t]
EnumProc = ctypes.WINFUNCTYPE(ctypes.c_bool, wt.HWND, wt.LPARAM)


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


def title(hwnd):
    b = ctypes.create_unicode_buffer(256)
    user32.GetWindowTextW(hwnd, b, 256)
    return b.value


log = os.path.join(work, "open_model_log.txt")
idle = ";".join(["900,300,0"] * 120)
script = "%s;%d,%d,0;%d,%d,1;%d,%d,0;900,300,0" % (idle, bx, by, bx, by, bx, by)
env = dict(os.environ)
env["MDS_VIEWER_LOG"] = log
proc = subprocess.Popen([exe, first, "--dock-file", os.path.join(work, "open_dock.txt"), "--vmd-list-file",
                         os.path.join(work, "open_vmds.txt"), "--quit-after", "900", "--mouse-script", script],
                        cwd=os.path.dirname(exe), env=env, stdout=subprocess.DEVNULL)
results = []
main = None
for _ in range(100):
    main = next((h for h in windows_of(proc.pid) if title(h)), None)
    if main:
        break
    time.sleep(0.1)
before = title(main) if main else ""
dialog = None
for _ in range(150):
    dialog = (windows_of(proc.pid, "#32770") or [None])[0]
    if dialog:
        break
    time.sleep(0.1)
results.append(("the button opens the file dialog", dialog is not None))
if dialog:
    time.sleep(0.8)
    combo_ex = user32.GetDlgItem(dialog, 0x47C)
    combo = user32.FindWindowExW(combo_ex, None, "ComboBox", None)
    edit = user32.FindWindowExW(combo, None, "Edit", None)
    text = ctypes.create_unicode_buffer(second)
    user32.SendMessageW(edit, 0x000C, 0, ctypes.addressof(text))
    time.sleep(0.3)
    user32.PostMessageW(dialog, 0x0111, 1, 0)
    time.sleep(6.0)
after = title(main) if main else ""
try:
    proc.wait(60)
except subprocess.TimeoutExpired:
    proc.kill()
lines = open(log, encoding="utf-8", errors="replace").read()
expected = os.path.basename(second) +  - MMD Setup Studio Viewer"
results.append(("title before: %s" % before, before == os.path.basename(first) +  - MMD Setup Studio Viewer"))
results.append(("title after: %s" % after, after == expected))
results.append(("log says open model ok", "open model ok" in lines))
for what, ok in results:
    print("%s: %s" % ("ok  " if ok else "FAIL", what))
print("open_model_check: %s" % ("ALL OK" if all(ok for _w, ok in results) else "FAILED"))
