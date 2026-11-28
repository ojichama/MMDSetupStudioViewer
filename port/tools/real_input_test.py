# 実際の窓へ、OS のマウス・キーボードのメッセージを送って操作を確かめる（Windows 用）。
#   python real_input_test.py <mds_viewer_min.exe> <model.pmx> <motion.vmd> <作業フォルダ>
#
# --mouse-script は ImGui へ直接マウスを入れるので、SDL が OS の入力を受け取って ImGui へ渡す
# 経路は通らない。こちらは、実際のカーソルを動かし、OS へマウスとキーの入力を入れる
# （SetCursorPos・mouse_event・keybd_event）。人が触ったときと同じ経路を通る。
# 注意: 走らせている 20 秒ほどの間、実際のマウスカーソルが動く。テスト用の窓が前に無いときは
# 何も送らずにやめる。終わったらカーソルを元の場所へ戻す。
# （窓へメッセージを直接送る方法は使えなかった: 実際のカーソルが窓の上に無いと、Windows が
#   すぐ「マウスが出た」と知らせるので、送った位置が消える。）
#
# 座標は窓の中の画素（既定の大きさ 2100×1290 のときの値）。結果は、終了時の絵
# （<作業フォルダ>/real_input.bmp）と、配置の保存（real_dock.txt）で見る。
import ctypes
import ctypes.wintypes as wt
import os
import subprocess
import sys
import time

exe, model, motion, work = sys.argv[1:5]
user32 = ctypes.windll.user32
user32.SetProcessDPIAware()
user32.ClientToScreen.argtypes = [wt.HWND, ctypes.POINTER(wt.POINT)]

VK_CONTROL, VK_RETURN = 0x11, 0x0D

dock = os.path.join(work, "real_dock.txt")
shot = os.path.join(work, "real_input.bmp")
for path in (dock, shot):
    if os.path.exists(path):
        os.remove(path)
out = open(os.path.join(work, "real_out.txt"), "w")
previous = user32.GetForegroundWindow()
proc = subprocess.Popen([exe, model, motion, "--dock-file", dock, "--vmd-list-file",
                         os.path.join(work, "real_vmds.txt"), "--quit-after", "900",
                         "--screenshot", shot], stdout=out, stderr=subprocess.STDOUT)

# 窓を探す。
EnumProc = ctypes.WINFUNCTYPE(ctypes.c_bool, wt.HWND, wt.LPARAM)
found = []


def each(hwnd, _):
    pid = wt.DWORD()
    user32.GetWindowThreadProcessId(hwnd, ctypes.byref(pid))
    if pid.value == proc.pid and user32.IsWindowVisible(hwnd):
        found.append(hwnd)
    return True


for _ in range(100):
    user32.EnumWindows(EnumProc(each), 0)
    if found:
        break
    time.sleep(0.1)
if not found:
    proc.kill()
    sys.exit("window not found")
hwnd = found[0]
time.sleep(1.0)
# 窓を前に出す（始めたばかりのプロセスなので、ふつうは自分で前に出ている）。
user32.SetWindowPos(hwnd, -1, 0, 0, 0, 0, 0x0001 | 0x0002)  # HWND_TOPMOST, NOSIZE|NOMOVE
# Windows は、前にいないプロセスからの「前へ出す」を断ることがある。相手の窓の入力の列に
# いったんつないでから頼むと通る。それでも前に出なければ、何も送らずにやめる。
kernel32 = ctypes.windll.kernel32
for _ in range(10):
    if user32.GetForegroundWindow() == hwnd:
        break
    front = user32.GetForegroundWindow()
    mine = kernel32.GetCurrentThreadId()
    other = user32.GetWindowThreadProcessId(front, None) if front else 0
    if other:
        user32.AttachThreadInput(mine, other, True)
    user32.BringWindowToTop(hwnd)
    user32.SetForegroundWindow(hwnd)
    if other:
        user32.AttachThreadInput(mine, other, False)
    time.sleep(0.3)
time.sleep(0.5)
rect = wt.RECT()
user32.GetClientRect(hwnd, ctypes.byref(rect))
print("client", rect.right, rect.bottom, "focused:", user32.GetForegroundWindow() == hwnd, flush=True)
saved_cursor = wt.POINT()
user32.GetCursorPos(ctypes.byref(saved_cursor))

MOUSEEVENTF_LEFTDOWN, MOUSEEVENTF_LEFTUP = 0x0002, 0x0004
MOUSEEVENTF_MIDDLEDOWN, MOUSEEVENTF_MIDDLEUP, MOUSEEVENTF_WHEEL = 0x0020, 0x0040, 0x0800
KEYEVENTF_KEYUP = 0x0002


class Lost(Exception):
    pass


def guard():
    # テスト用の窓が前に無ければ、何も送らない（ほかの窓へ入力を流さないため）。
    if user32.GetForegroundWindow() != hwnd:
        raise Lost()


def move(x, y):
    guard()
    point = wt.POINT(int(x), int(y))
    user32.ClientToScreen(hwnd, ctypes.byref(point))
    user32.SetCursorPos(point.x, point.y)
    time.sleep(0.03)


def button(flag):
    guard()
    user32.mouse_event(flag, 0, 0, 0, 0)
    time.sleep(0.05)


def click(x, y):
    move(x, y)
    time.sleep(0.05)
    button(MOUSEEVENTF_LEFTDOWN)
    button(MOUSEEVENTF_LEFTUP)
    time.sleep(0.12)


def drag(x0, y0, x1, y1, steps=8, middle=False):
    down, up = (MOUSEEVENTF_MIDDLEDOWN, MOUSEEVENTF_MIDDLEUP) if middle else (
        MOUSEEVENTF_LEFTDOWN, MOUSEEVENTF_LEFTUP)
    move(x0, y0)
    time.sleep(0.08)
    button(down)
    for i in range(1, steps + 1):
        move(x0 + (x1 - x0) * i / steps, y0 + (y1 - y0) * i / steps)
    time.sleep(0.05)
    button(up)
    time.sleep(0.15)


def wheel(x, y, notches):
    move(x, y)
    for _ in range(abs(notches)):
        guard()
        user32.mouse_event(MOUSEEVENTF_WHEEL, 0, 0, 120 if notches > 0 else -120, 0)
        time.sleep(0.05)


def key(vk, char=None):
    guard()
    user32.keybd_event(vk, 0, 0, 0)
    time.sleep(0.03)
    user32.keybd_event(vk, 0, KEYEVENTF_KEYUP, 0)
    time.sleep(0.05)


def ctrl(vk):
    guard()
    user32.keybd_event(VK_CONTROL, 0, 0, 0)
    time.sleep(0.03)
    user32.keybd_event(vk, 0, 0, 0)
    time.sleep(0.03)
    user32.keybd_event(vk, 0, KEYEVENTF_KEYUP, 0)
    user32.keybd_event(VK_CONTROL, 0, KEYEVENTF_KEYUP, 0)
    time.sleep(0.15)


steps = sys.argv[5].split(",") if len(sys.argv) > 5 else ["all"]


def want(name):
    return "all" in steps or name in steps


try:
    click(586, 39)      # 再生を止める
    click(1686, 553)    # 先頭へ（0 フレーム目）
    time.sleep(0.6)
    click(1565, 182)    # ボーンの一覧で「センター」
    time.sleep(0.2)
    if want("gizmo"):
        drag(729, 592, 729, 552)  # 上向きの矢印を 40 画素引く → 移動 Y が 2.00
    if want("undo"):
        ctrl(ord("Z"))  # 元に戻す → 0
    if want("redo"):
        ctrl(ord("Y"))  # やり直す → 2.00
    if want("type"):
        click(1622, 497)  # 回転 X の欄
        for c in "30":
            key(ord(c), c)
        key(VK_RETURN)
        time.sleep(0.2)
    if want("view"):
        wheel(1100, 900, 3)                      # 拡大
        drag(1100, 900, 1160, 870, middle=True)  # 中ドラッグで平行移動
        drag(1250, 300, 1150, 330)               # 左ドラッグでカメラを回す
    if want("clash"):
        click(433, 1252)   # メッシュの干渉を表示
    if want("dock"):
        drag(1502, 107, 150, 400, steps=14)  # ボーンのカードを左の列へ
    time.sleep(0.5)
    move(900, 250)
    print("sent", flush=True)
except Lost:
    print("ABORTED: the test window lost focus; nothing more was sent", flush=True)
finally:
    for up in (MOUSEEVENTF_LEFTUP, MOUSEEVENTF_MIDDLEUP):
        user32.mouse_event(up, 0, 0, 0, 0)  # 押したままにしない
    user32.keybd_event(VK_CONTROL, 0, KEYEVENTF_KEYUP, 0)
    user32.SetCursorPos(saved_cursor.x, saved_cursor.y)  # カーソルを元の場所へ

try:
    proc.wait(timeout=60)
except subprocess.TimeoutExpired:
    proc.kill()
    print("viewer did not quit; killed")
out.close()
print(open(os.path.join(work, "real_out.txt"), errors="replace").read().strip().splitlines()[-1])
print("dock:", open(dock).read().replace("\n", " | ") if os.path.exists(dock) else "(not saved)")
