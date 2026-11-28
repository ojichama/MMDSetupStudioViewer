# Blender の中で、アドオン（mmd_setup_studio）の起動の関数をそのまま使って
# 新しいビューアを起動し、書き出し直し（PMX の上書き）で読み直されるかを見る。
#   blender -b --python addon_launch_test.py -- <viewer.exe> <モデル 1.pmx> <モデル 2.pmx>
# アドオンの設定は書き換えない。設定の代わりに、同じ名前の欄を持つ入れ物を渡す。
import ctypes
import importlib
import os
import shutil
import sys
import time
import types

exe, first_pmx, second_pmx = sys.argv[sys.argv.index("--") + 1:][:3]
assets = os.path.dirname(first_pmx)
ops = importlib.import_module("bl_ext.user_default.mmd_setup_studio.ops_preview")

live = os.path.join(assets, "addon_live.pmx")
shutil.copyfile(first_pmx, live)
os.utime(live, None)

prefs = types.SimpleNamespace(viewer_exe=exe, launch_file="", live_reload=True, interval_ms=200,
                              restart_viewer=True)
print("TEST env keys:", sorted(ops._live_keys(ops._viewer_env(prefs, live)).items()), flush=True)

reason = ops._launch_viewer(prefs, live)
print("TEST launch result:", reason, flush=True)
proc = ops._viewer_proc
print("TEST alive right after launch:", ops._viewer_alive(), flush=True)

# 窓が出たら、いちばん後ろへ回す（作業の邪魔をしない）。
user32 = ctypes.windll.user32
EnumProc = ctypes.WINFUNCTYPE(ctypes.c_bool, ctypes.c_void_p, ctypes.c_void_p)


def push_back():
    found = []

    def each(hwnd, _):
        pid = ctypes.c_ulong()
        user32.GetWindowThreadProcessId(ctypes.c_void_p(hwnd), ctypes.byref(pid))
        if pid.value == proc.pid and user32.IsWindowVisible(ctypes.c_void_p(hwnd)):
            found.append(hwnd)
        return True

    user32.EnumWindows(EnumProc(each), None)
    for hwnd in found:
        user32.SetWindowPos(ctypes.c_void_p(hwnd), ctypes.c_void_p(1), 0, 0, 0, 0, 0x0013)
    return len(found)


for _ in range(40):
    time.sleep(0.25)
    if push_back():
        break
time.sleep(3.0)
print("TEST exe running (addon's own check):", ops._exe_running(os.path.normpath(exe)), flush=True)

# 書き出し直しの代わり: 別のモデルで上書きする（アドオンの書き出しも同じファイルへ書く）。
shutil.copyfile(second_pmx, live)
os.utime(live, None)
print("TEST overwrote the pmx", flush=True)
time.sleep(6.0)
print("TEST alive before terminate:", ops._viewer_alive(), flush=True)

# 起動し直し: アドオンは前のビューアを止めてから起動する。
reason = ops._launch_viewer(prefs, live)
second = ops._viewer_proc
print("TEST relaunch result:", reason, " first exited:", proc.poll() is not None,
      " new pid differs:", second.pid != proc.pid, flush=True)
proc = second
for _ in range(40):
    time.sleep(0.25)
    if push_back():
        break
time.sleep(2.0)
second.terminate()
second.wait(10)
print("TEST second exited:", second.poll() is not None, flush=True)
try:
    os.remove(live)
except OSError:
    pass
print("TEST done", flush=True)
