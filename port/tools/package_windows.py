# 配る用のフォルダと zip を作る（Windows）。
#   python port/tools/package_windows.py [build フォルダ] [出力フォルダ]
#   既定: out/port/build → out/port/dist
# 先に `cmake --build out/port/build --config Release --target mds_viewer_app` で本体を作っておく。
#
# できるもの:
#   out/port/dist/MMDSetupStudioViewer-<版>-win64/
#     MMDSetupStudioViewer.exe, SDL3.dll, toon/*.png, licenses/*, 使い方.txt
#   out/port/dist/MMDSetupStudioViewer-<版>-win64.zip
import os
import shutil
import sys
import zipfile

here = os.path.dirname(os.path.abspath(__file__))
port = os.path.dirname(here)
repo = os.path.dirname(port)
tools = os.path.join(os.path.dirname(repo), "tools")
build = sys.argv[1] if len(sys.argv) > 1 else os.path.join(repo, "out", "port", "build")
dist = sys.argv[2] if len(sys.argv) > 2 else os.path.join(repo, "out", "port", "dist")

version = open(os.path.join(repo, "VERSION"), encoding="utf-8").read().strip()
name = "MMDSetupStudioViewer-%s-win64" % version
app_dir = os.path.join(build, "app", "Release")
exe = os.path.join(app_dir, "MMDSetupStudioViewer.exe")
if not os.path.isfile(exe):
    sys.exit("見つからない: %s（先に mds_viewer_app を作る）" % exe)

out = os.path.join(dist, name)
running = os.path.join(out, "MMDSetupStudioViewer.exe")
if os.path.isfile(running):
    # 配るフォルダの exe が動いている（Blender から開いているなど）と、消している途中で止まって
    # フォルダが半分消える。消す前に確かめて、何も消さずにやめる。
    try:
        open(running, "r+b").close()
    except PermissionError:
        sys.exit("配るフォルダのビューアが動いています。閉じてからもう一度: %s" % running)
if os.path.isdir(out):
    shutil.rmtree(out)
os.makedirs(os.path.join(out, "toon"))
os.makedirs(os.path.join(out, "licenses"))

shutil.copy2(exe, out)
shutil.copy2(os.path.join(app_dir, "SDL3.dll"), out)
# トゥーンは自作の port/app/toon（make_toon.py で作る）。本家から取り出した res/assets の画像は配れない。
toon_dir = os.path.join(port, "app", "toon")
toons = sorted(f for f in os.listdir(toon_dir) if f.startswith("toon") and f.endswith(".png"))
if len(toons) != 11:
    sys.exit("port/app/toon に toon00〜toon10 がそろっていません。python port/tools/make_toon.py で作ってください")
for f in toons:
    shutil.copy2(os.path.join(toon_dir, f), os.path.join(out, "toon"))
shutil.copy2(os.path.join(port, "app", "使い方.txt"), out)


def license_file(target, source=None, text=None):
    path = os.path.join(out, "licenses", target)
    if source is not None:
        shutil.copy2(source, path)
    else:
        open(path, "w", encoding="utf-8", newline="\n").write(text)


license_file("MikuDanceStudio-MIT.txt", os.path.join(repo, "LICENSE"))
license_file("SDL3-zlib.txt", os.path.join(tools, "sdl3", "SDL3-3.4.20", "LICENSE.txt"))
license_file("DearImGui-MIT.txt", os.path.join(tools, "imgui", "imgui-1.93.0-docking", "LICENSE.txt"))
# ray モードの光の計算は ray-mmd から移した（viewer/shaders/ray.frag.hlsl・sky.frag.hlsl）。
license_file("ray-mmd-MIT.txt", os.path.join(port, "app", "licenses", "ray-mmd-MIT.txt"))
license_file("Bullet-2.75-zlib.txt", os.path.join(repo, "recipes", "bullet275", "LICENSE.txt"))
# バーのアイコンの形（port/third_party/lucide-1.72.0。tools/make_lucide_icons.py で表にしている）
license_file("Lucide-ISC.txt", os.path.join(port, "third_party", "lucide-1.72.0", "LICENSE"))
# FBX のモーションの読み込み（port/motion/fbx_reader.cpp）
license_file("ufbx-MIT-or-PublicDomain.txt", os.path.join(tools, "ufbx-0.23.1", "LICENSE"))
stb = open(os.path.join(tools, "stb", "stb_image.h"), encoding="utf-8", errors="replace").read()
license_file("stb_image-MIT-or-PublicDomain.txt", text=stb[stb.rfind("This software is available under 2 licenses"):].strip("/* \n") + "\n")

archive = os.path.join(dist, name + ".zip")
if os.path.exists(archive):
    os.remove(archive)
with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
    for folder, _dirs, files in os.walk(out):
        for f in files:
            full = os.path.join(folder, f)
            z.write(full, os.path.join(name, os.path.relpath(full, out)))

total = sum(os.path.getsize(os.path.join(d, f)) for d, _s, fs in os.walk(out) for f in fs)
print("folder: %s (%d files, %.1f MB)" % (out, sum(len(fs) for _d, _s, fs in os.walk(out)), total / 1048576))
print("zip:    %s (%.1f MB)" % (archive, os.path.getsize(archive) / 1048576))
