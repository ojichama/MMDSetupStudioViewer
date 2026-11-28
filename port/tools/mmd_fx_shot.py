# -*- coding: utf-8 -*-
# MMD＋MME を起動し、モデルを落として読ませ、窓を撮って閉じる（保存はしない）。
#   python mmd_shot.py <model.pmx> <out.png> [待つ秒]
# モデルの隣に同じ名前の .fx があれば、MME が自動で当てる。
import ctypes
import os
import subprocess
import sys
import time
from ctypes import wintypes

from PIL import ImageGrab

MMD = os.environ.get("MMD_EXE", "MikuMikuDance.exe")  # MMD の場所は、環境変数 MMD_EXE で渡す
sys.stdout.reconfigure(encoding="utf-8", errors="replace")
pmx, out = sys.argv[1], sys.argv[2]
wait = float(sys.argv[3]) if len(sys.argv) > 3 else 8.0

user32 = ctypes.windll.user32
kernel32 = ctypes.windll.kernel32
user32.SetProcessDPIAware()
kernel32.GlobalAlloc.restype = ctypes.c_void_p
kernel32.GlobalLock.restype = ctypes.c_void_p
kernel32.GlobalLock.argtypes = [ctypes.c_void_p]
kernel32.GlobalUnlock.argtypes = [ctypes.c_void_p]
user32.PostMessageW.argtypes = [wintypes.HWND, ctypes.c_uint, ctypes.c_void_p, ctypes.c_void_p]


def windows_of(pid):
    found = []

    def each(hwnd, _):
        p = wintypes.DWORD()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(p))
        if p.value == pid and user32.IsWindowVisible(hwnd):
            title = ctypes.create_unicode_buffer(300)
            user32.InternalGetWindowText(hwnd, title, 300)
            cls = ctypes.create_unicode_buffer(100)
            user32.GetClassNameW(hwnd, cls, 100)
            r = wintypes.RECT()
            user32.GetWindowRect(hwnd, ctypes.byref(r))
            found.append((hwnd, cls.value, title.value, (r.left, r.top, r.right, r.bottom)))
        return True

    user32.EnumWindows(ctypes.WINFUNCTYPE(ctypes.c_bool, wintypes.HWND, wintypes.LPARAM)(each), 0)
    return found


def dialog_text(hwnd):
    texts = []

    def each(child, _):
        b = ctypes.create_unicode_buffer(2000)
        user32.GetWindowTextW(child, b, 2000)
        if b.value.strip():
            texts.append(b.value.strip())
        return True

    user32.EnumChildWindows(hwnd, ctypes.WINFUNCTYPE(ctypes.c_bool, wintypes.HWND, wintypes.LPARAM)(each), 0)
    return texts


def close_dialogs(pid, label):
    """開いているダイアログ（#32770）の文を出して、OK で閉じる。"""
    seen = False
    for hwnd, cls, title, _ in windows_of(pid):
        if cls == "#32770":
            seen = True
            print("dialog[%s] %s: %s" % (label, title, " | ".join(dialog_text(hwnd))[:1500]))
            user32.PostMessageW(hwnd, 0x0111, 1, 0)  # WM_COMMAND IDOK
    return seen


proc = subprocess.Popen([MMD], cwd=MMD.rsplit("\\", 1)[0])
import atexit
atexit.register(proc.kill)  # 途中で止まっても、起動した MMD は必ず閉じる
main = None
for _ in range(60):
    time.sleep(0.5)
    big = [w for w in windows_of(proc.pid) if w[1] == "Polygon Movie Maker"]
    if big:
        main = big[0]
        break
if main is None:
    print("no MMD window")
    proc.kill()
    sys.exit(1)
print("main", main[1], main[2], main[3])
time.sleep(4.0)
close_dialogs(proc.pid, "start")

# WM_DROPFILES でモデルを落とす。
data = (pmx + "\0\0").encode("utf-16-le")
size = 20 + len(data)
handle = kernel32.GlobalAlloc(0x42, size)
ptr = kernel32.GlobalLock(handle)
header = (ctypes.c_uint32 * 5)(20, 100, 100, 0, 1)  # pFiles, pt.x, pt.y, fNC, fWide
ctypes.memmove(ptr, header, 20)
ctypes.memmove(ptr + 20, data, len(data))
kernel32.GlobalUnlock(handle)
user32.PostMessageW(main[0], 0x0233, handle, 0)

deadline = time.time() + wait
while time.time() < deadline:
    time.sleep(1.0)
    close_dialogs(proc.pid, "load")
time.sleep(2.0)
close_dialogs(proc.pid, "after")
time.sleep(1.0)
for w in windows_of(proc.pid):
    print("window", w[1], w[2][:60], w[3])
# 主画面の決まった場所へ移してから撮る（別の画面にあると、倍率の違いで撮る範囲がずれる）。
user32.ShowWindow(main[0], 9)  # SW_RESTORE
user32.SetWindowPos(main[0], 0, 40, 40, 1700, 1150, 0x0040)
time.sleep(2.0)
user32.SetForegroundWindow(main[0])
time.sleep(1.5)
# ボーンの印を消す: 「モデル操作」の選択を先頭（カメラ・照明）にする。
def to_camera_mode():
    combos = []

    def each(child, _):
        cls = ctypes.create_unicode_buffer(64)
        user32.GetClassNameW(child, cls, 64)
        if cls.value == "ComboBox":
            combos.append(child)
        return True

    user32.EnumChildWindows(main[0], ctypes.WINFUNCTYPE(ctypes.c_bool, wintypes.HWND, wintypes.LPARAM)(each), 0)
    user32.SendMessageW.argtypes = [wintypes.HWND, ctypes.c_uint, ctypes.c_void_p, ctypes.c_void_p]
    for combo in combos:
        count = user32.SendMessageW(combo, 0x0146, 0, 0)   # CB_GETCOUNT
        current = user32.SendMessageW(combo, 0x0147, 0, 0)  # CB_GETCURSEL
        text = ctypes.create_unicode_buffer(300)
        user32.GetWindowTextW(combo, text, 300)
        first = ctypes.create_unicode_buffer(300)
        if count > 0:
            user32.SendMessageW(combo, 0x0148, 0, ctypes.cast(first, ctypes.c_void_p))  # CB_GETLBTEXT
        print("combo", count, current, text.value[:20], "|", first.value[:20])
        if count >= 2 and current >= 1 and ("カメラ" in first.value or "ｶﾒﾗ" in first.value):  # 先頭が「カメラ…」
            user32.SendMessageW(combo, 0x014E, 0, 0)        # CB_SETCURSEL 0
            ident = user32.GetDlgCtrlID(combo)
            user32.SendMessageW(user32.GetParent(combo), 0x0111, (1 << 16) | ident, combo)  # CBN_SELCHANGE
            print("camera mode set")


want_morph = [v[8:] for v in sys.argv if v.startswith("--morph=")]
if want_morph:
    combos2, bars2 = [], []

    def each2(child, _):
        cls = ctypes.create_unicode_buffer(64)
        user32.GetClassNameW(child, cls, 64)
        q = wintypes.RECT()
        user32.GetWindowRect(child, ctypes.byref(q))
        if user32.IsWindowVisible(child):
            if cls.value == "ComboBox":
                first = ctypes.create_unicode_buffer(300)
                user32.SendMessageTimeoutW(child, 0x0148, 0, first, 2, 1000, None)
                combos2.append((first.value, q.top, q.left))
            elif cls.value == "msctls_trackbar32":
                bars2.append((q.top, q.left, child))
        return True

    user32.EnumChildWindows(main[0], ctypes.WINFUNCTYPE(ctypes.c_bool, wintypes.HWND, wintypes.LPARAM)(each2), 0)
    user32.SendMessageW.argtypes = [wintypes.HWND, ctypes.c_uint, ctypes.c_void_p, ctypes.c_void_p]
    other = [c for c in combos2 if c[0] == "C_ZR_Face"][0]
    bar = sorted(bars2, key=lambda b: abs(b[0] - other[1] - 25) + abs(b[1] - other[2]))[0][2]
    hi = user32.SendMessageW(bar, 0x0402, 0, 0)
    new = int(float(want_morph[0]) * hi)
    user32.SendMessageW(bar, 0x0405, 1, new)
    user32.SendMessageW(user32.GetParent(bar), 0x0114, (new << 16) | 5, bar)
    user32.SendMessageW(user32.GetParent(bar), 0x0114, 8, bar)
    print("light morph bar", hi, new)
    time.sleep(1.0)
if "--camera-mode" in sys.argv:
    to_camera_mode()
    time.sleep(1.0)
def child_edits():
    """見えている数値の欄を (左, 上, 窓, 文字) で、上から・左からの順に返す。"""
    found = []

    def each(child, _):
        cls = ctypes.create_unicode_buffer(64)
        user32.GetClassNameW(child, cls, 64)
        if cls.value == "Edit" and user32.IsWindowVisible(child):
            t = ctypes.create_unicode_buffer(64)
            user32.SendMessageTimeoutW(child, 0x000D, 64, t, 2, 1000, None)  # WM_GETTEXT
            q = wintypes.RECT()
            user32.GetWindowRect(child, ctypes.byref(q))
            found.append((q.top, q.left, child, t.value, q.right, q.bottom))
        return True

    user32.EnumChildWindows(main[0], ctypes.WINFUNCTYPE(ctypes.c_bool, wintypes.HWND, wintypes.LPARAM)(each), 0)
    return sorted(found)


def type_into(edit, text):
    """欄を実際にクリックして、全部選んで打ち、Enter で確定する。"""
    top, left, _h, _t, right, bottom = edit
    user32.SetCursorPos((left + right) // 2, (top + bottom) // 2)
    time.sleep(0.2)
    for flag in (2, 4, 2, 4):  # ダブルクリックで選ぶ
        user32.mouse_event(flag, 0, 0, 0, 0)
        time.sleep(0.04)
    time.sleep(0.2)
    for vk in [0x24] + [0x2E] * 10:  # Home、Delete × 10
        user32.keybd_event(vk, 0, 0, 0)
        user32.keybd_event(vk, 0, 2, 0)
        time.sleep(0.02)
    for ch in text:
        vk = {".": 0xBE, "-": 0xBD}.get(ch, ord(ch))
        user32.keybd_event(vk, 0, 0, 0)
        user32.keybd_event(vk, 0, 2, 0)
        time.sleep(0.03)
    user32.keybd_event(0x0D, 0, 0, 0)
    user32.keybd_event(0x0D, 0, 2, 0)
    time.sleep(0.4)


cam = [v[6:].split(",") for v in sys.argv if v.startswith("--cam=")]
if cam:  # --cam=中心Y,距離
    user32.SetForegroundWindow(main[0])
    time.sleep(0.5)
    edits = child_edits()
    rows = [e for e in edits if e[3].strip() == "45.00"]
    print("edits", [(e[3], e[1], e[0]) for e in edits if "." in e[3]])
    if rows:
        dist = rows[0]
        row = [e for e in edits if abs(e[0] - dist[0]) < 6]
        type_into(row[1], cam[0][0])
        type_into(dist, cam[0][1])
        if len(cam[0]) > 2:
            type_into(row[4], cam[0][2])
        print("camera typed", [e[3] for e in row], "->", [e[3] for e in child_edits() if abs(e[0] - dist[0]) < 6])
        want = [v[8:].split(",") for v in sys.argv if v.startswith("--light=")]
        if want:
            column = [e for e in child_edits() if e[3].strip() in ("-0.5", "-1.0", "+0.5")]
            bars = []

            def each_bar(child, _):
                cls = ctypes.create_unicode_buffer(64)
                user32.GetClassNameW(child, cls, 64)
                if cls.value == "msctls_trackbar32" and user32.IsWindowVisible(child):
                    q = wintypes.RECT()
                    user32.GetWindowRect(child, ctypes.byref(q))
                    bars.append((q.top, q.left, child))
                return True

            user32.EnumChildWindows(main[0], ctypes.WINFUNCTYPE(ctypes.c_bool, wintypes.HWND, wintypes.LPARAM)(each_bar), 0)
            for edit, value in zip(column, want[0]):
                near = sorted(bars, key=lambda b: abs(b[0] - edit[0]) + (0 if b[1] < edit[1] else 9999) + abs(edit[1] - b[1]) * 0.1)[0]
                bar = near[2]
                lo = user32.SendMessageW(bar, 0x0401, 0, 0)
                hi = user32.SendMessageW(bar, 0x0402, 0, 0)
                pos = user32.SendMessageW(bar, 0x0400, 0, 0)
                new = int(round(lo + (float(value) + 1.0) / 2.0 * (hi - lo)))
                user32.SendMessageW(bar, 0x0405, 1, new)  # TBM_SETPOS
                user32.SendMessageW(user32.GetParent(bar), 0x0114, (new << 16) | 5, bar)  # WM_HSCROLL SB_THUMBTRACK
                user32.SendMessageW(user32.GetParent(bar), 0x0114, 8, bar)  # SB_ENDSCROLL
                print("light bar", lo, hi, pos, "->", new)
            print("light typed", [e[3] for e in child_edits() if abs(e[1] - column[0][1]) < 6][-3:])
        user32.SetCursorPos(41 + 300, 41 + 12)
        time.sleep(1.0)
zoom = int(sys.argv[4]) if len(sys.argv) > 4 else 0
if zoom:  # 3D の画面の上でホイールを回して寄る
    user32.SetCursorPos(41 + 1200, 41 + 430)
    time.sleep(0.3)
    for _ in range(zoom):
        user32.mouse_event(0x0800, 0, 0, 120, 0)
        time.sleep(0.08)
    time.sleep(1.0)
drag = int(sys.argv[5]) if len(sys.argv) > 5 else 0
if drag:  # 中ボタンで下へ引いて、見ている所を上（頭のほう）へ移す
    # 3D の画面の右上にある、視点を動かすアイコン（緑の十字）を左ボタンで引く。
    user32.SetCursorPos(41 + 1657, 41 + 190)
    time.sleep(0.3)
    user32.mouse_event(0x0002, 0, 0, 0, 0)
    for step in range(1, 41):
        user32.SetCursorPos(41 + 1657, 41 + 190 + drag * step // 40)
        time.sleep(0.03)
    user32.mouse_event(0x0004, 0, 0, 0, 0)
    time.sleep(1.0)
zoom2 = [int(v[8:]) for v in sys.argv if v.startswith("--zoom2=")]
if zoom2:  # 頭を中央へ移したあとで、もう少し寄る
    user32.SetCursorPos(41 + 1200, 41 + 430)
    time.sleep(0.3)
    for _ in range(zoom2[0]):
        user32.mouse_event(0x0800, 0, 0, 120, 0)
        time.sleep(0.08)
    time.sleep(1.0)
r = wintypes.RECT()
user32.GetWindowRect(main[0], ctypes.byref(r))
print("rect", r.left, r.top, r.right, r.bottom)
ImageGrab.grab((r.left, r.top, r.right, r.bottom), all_screens=True).save(out)
print("saved", out)
proc.kill()
