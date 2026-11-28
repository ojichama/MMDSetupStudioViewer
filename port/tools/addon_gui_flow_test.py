# Blender を画面つきで起動して、アドオン（mmd_setup_studio）とビューアの連携を通しで確かめる。
#   blender --python addon_gui_flow_test.py -- <model.pmx> <作業フォルダ> <mds_viewer_min.exe>
# （-b は付けない。選択の自動取り込みはタイマーで動くので、画面のある Blender が要る。）
#
# 流れ:
#   1. モデルを読み込む（倍率 1.0）
#   2. アドオンの「プレビュー」（mmd_pbe.preview_export）を実行 → mmd_tools で PMX を書き出し、
#      ビューアを起動する
#   3. ビューアが、自分のスクリプトで頂点を選んで「選択を Blender へ」を 2 回押す
#      （アドオンは、最初に見つけたファイルでは選択を変えない決まりなので、2 回目で取り込まれる）
#   4. Blender 側で、何もしなくてもメッシュの頂点が選ばれることを確かめる
#   5. 「書き出しのみ」をもう一度 → ビューアが読み直す（MDS_VIEWER_TRACE を付けて起動すると、
#      ビューアの窓の題名に [reload 1 ok] が付く。それを見て RELOAD OK と書く）
#   6. ビューアを止めて、Blender を終える
# アドオンの設定は書き換えない。設定の代わりに、いまの設定の値を写した入れ物を渡す。
# 結果は <作業フォルダ>/gui_result.txt に 1 行ずつ書く。
import importlib
import os
import sys
import time
import types

import bpy

pmx, work, viewer = sys.argv[sys.argv.index("--") + 1:][:3]
package = "bl_ext.user_default.mmd_setup_studio"
ops = importlib.import_module(package + ".ops_preview")
utils = importlib.import_module(package + ".utils")
out_dir = os.path.join(work, "export")
os.makedirs(out_dir, exist_ok=True)
result_path = os.path.join(work, "gui_result.txt")
open(result_path, "w", encoding="utf-8").close()
state = {"phase": "start", "since": time.time(), "history": [], "root": None}


def report(text):
    with open(result_path, "a", encoding="utf-8") as f:
        f.write(text + "\n")
    print("TEST " + text, flush=True)


def make_prefs():
    # いまの設定の値をそのまま写し、確かめるのに要る所だけ替える（設定そのものには触れない）。
    real = utils._preview_prefs()
    values = {}
    if real is not None:
        for prop in real.bl_rna.properties:
            if prop.identifier != "rna_type":
                values[prop.identifier] = getattr(real, prop.identifier)
    values.update(viewer_exe=viewer, out_dir=out_dir, launch_file="", scale=1.0, live_reload=True,
                  restart_viewer=True, auto_import_selection=True, interval_ms=200,
                  fast_export=False, save_log=False)
    return types.SimpleNamespace(**values)


def override():
    window = bpy.context.window_manager.windows[0]
    area = next((a for a in window.screen.areas if a.type == "VIEW_3D"), window.screen.areas[0])
    region = next((r for r in area.regions if r.type == "WINDOW"), area.regions[0])
    return bpy.context.temp_override(window=window, area=area, region=region)


def selected_vertices():
    model_mod, _rigid, _morph = ops._import_mmd_tools_api()
    total = 0
    for obj in model_mod.FnModel.iterate_mesh_objects(state["root"]):
        if obj.mode == "EDIT":
            obj.update_from_editmode()
        total += sum(1 for v in obj.data.vertices if v.select)
    return total


def export(launch):
    with override():
        bpy.context.view_layer.objects.active = state["root"]
        try:
            return str(bpy.ops.mmd_pbe.preview_export(launch=launch))
        except RuntimeError as error:
            return "ERROR %s" % error


def tick():
    try:
        return step()
    except Exception as error:  # 何が起きても、Blender を開いたままにしない
        report("EXCEPTION %s: %s" % (type(error).__name__, error))
        finish()
        return None


def viewer_titles(pid):
    # ビューアの窓の題名（MDS_VIEWER_TRACE のとき、読み直しの回数と結果が付く）。
    import ctypes
    import ctypes.wintypes as wt
    user32 = ctypes.windll.user32
    titles = []
    EnumProc = ctypes.WINFUNCTYPE(ctypes.c_bool, wt.HWND, wt.LPARAM)

    def each(hwnd, _):
        owner = wt.DWORD()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(owner))
        if owner.value == pid and user32.IsWindowVisible(hwnd):
            buffer = ctypes.create_unicode_buffer(256)
            user32.GetWindowTextW(hwnd, buffer, 256)
            if buffer.value:
                titles.append(buffer.value)
        return True

    user32.EnumWindows(EnumProc(each), 0)
    return titles


def finish():
    try:
        proc = ops._viewer_proc
        if proc is not None and proc.poll() is None:
            titles = viewer_titles(proc.pid)
            report("viewer window title: %s" % titles)
            # MDS_VIEWER_TRACE のとき、ビューアは読み直しのたびに題名へ [reload N ok] を足す。
            if os.environ.get("MDS_VIEWER_TRACE"):
                ok = any("[reload 1 ok]" in t for t in titles)
                report("RELOAD %s" % ("OK: the viewer reloaded the re-exported PMX" if ok
                                      else "NOT SEEN in the viewer's title"))
        report("at the end: viewer pid %s, poll %s" % (getattr(proc, "pid", None), proc.poll() if proc else None))
        if ops._viewer_alive():
            ops._viewer_proc.terminate()
            report("viewer terminated")
    except Exception as error:
        report("terminate failed: %s" % error)
    report("done")
    bpy.ops.wm.quit_blender()


def step():
    phase, waited = state["phase"], time.time() - state["since"]

    def go(name):
        state["phase"] = name
        state["since"] = time.time()

    if phase == "start":
        for obj in list(bpy.data.objects):
            bpy.data.objects.remove(obj)
        with override():
            report("import: %s" % bpy.ops.mmd_tools.import_model(filepath=pmx, scale=1.0))
        prefs = make_prefs()
        ops._preview_prefs = lambda context=None: prefs
        utils._preview_prefs = lambda context=None: prefs
        state["root"] = ops._any_mmd_root()
        ops._ensure_selection_timer()
        # ビューアに渡す、確認用の操作: 待つ → 頂点・ボックスにして範囲を選ぶ → 送る → 待つ →
        # 別の範囲を選ぶ → 送る。
        idle = lambda n: ";".join(["900,250,0"] * n)
        click = lambda x, y: "%d,%d,0;%d,%d,1;%d,%d,0;900,250,0" % (x, y, x, y, x, y)
        box = lambda x0, y0, x1, y1: "%d,%d,0;%d,%d,1;%d,%d,1;%d,%d,1;%d,%d,0" % (
            x0, y0, x0, y0, (x0 + x1) // 2, (y0 + y1) // 2, x1, y1, x1, y1)
        script = ";".join([idle(240), click(214, 39), click(93, 39), box(600, 300, 800, 650),
                           click(1588, 585), idle(240), box(500, 250, 950, 800), click(1588, 585),
                           idle(30)])
        os.environ["MDS_VIEWER_TEST_ARGS"] = "|".join(
            ["--dock-file", os.path.join(work, "gui_dock.txt"), "--vmd-list-file",
             os.path.join(work, "gui_vmds.txt"), "--mouse-script", script])
        started = time.time()
        report("preview_export(launch): %s (%.1f s)" % (export(True), time.time() - started))
        path = os.path.join(out_dir, ops._preview_filename(state["root"]))
        report("exported pmx: %s, %d bytes" % (os.path.isfile(path), os.path.getsize(path)
                                                if os.path.isfile(path) else 0))
        report("viewer alive after launch: %s" % ops._viewer_alive())
        proc = ops._viewer_proc
        report("viewer process: pid %s, poll %s" % (getattr(proc, "pid", None), proc.poll() if proc else None))
        state["selection_file"] = os.path.splitext(path)[0] + ".sel.json"
        state["before"] = selected_vertices()
        report("selected vertices before: %d, mode %s" % (state["before"], bpy.context.mode))
        go("wait_selection")
        return 0.5

    if phase == "wait_selection":
        count = selected_vertices()
        exists = os.path.isfile(state["selection_file"])
        stamp = (exists, count, bpy.context.mode)
        if not state["history"] or state["history"][-1][1:] != stamp:
            state["history"].append((round(waited, 1),) + stamp)
            report("t=%.1f selection file=%s selected=%d mode=%s" % ((waited,) + stamp))
        if count > 0 and count != state["before"] and bpy.context.mode == "EDIT_MESH":
            report("AUTO IMPORT OK: %d vertices selected without any action in Blender" % count)
            go("reexport")
            return 1.0
        if waited > 90.0:
            report("AUTO IMPORT FAILED: nothing was selected within 90 s")
            go("reexport")
        return 0.5

    if phase == "reexport":
        started = time.time()
        report("preview_export(export only): %s (%.1f s)" % (export(False), time.time() - started))
        report("viewer alive after re-export: %s" % ops._viewer_alive())
        proc = ops._viewer_proc
        report("viewer process: pid %s, poll %s" % (getattr(proc, "pid", None), proc.poll() if proc else None))
        go("wait_reload")
        return 1.0  # 待ちは wait_reload の中で、書き出しが終わった時刻から数える

    if phase == "wait_reload":
        # 待ちは、書き出しが終わったとき（go した時刻）から数える。Blender のタイマーは、次に呼ぶ
        # 時刻を「呼び出しを始めた時刻」から数えるので、書き出し（60 秒以上）の中で 60 を返しても、
        # 書き出しが終わったとたんに呼ばれてしまう（以前はそのせいで、ビューアの読み直しの途中で
        # 終わらせていた）。
        wanted = float(os.environ.get("MDS_GUI_WAIT", "20"))
        if waited < wanted:
            return 1.0
        report("viewer alive %.0f s after re-export: %s" % (waited, ops._viewer_alive()))
        finish()
        return None
    return None


bpy.app.timers.register(tick, first_interval=3.0)
