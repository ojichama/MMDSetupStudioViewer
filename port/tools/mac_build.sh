#!/bin/bash
# ===========================================================================
# Mac（や Linux）で mds_viewer_min を作る。CMake も Conan も使わない。
# ===========================================================================
# 用意するもの（Mac）:
#   xcode-select --install          # clang++
#   brew install sdl3 pkg-config    # SDL3（3.4 以降）
#   Dear ImGui 1.93 のソースと stb_image.h。既定では Windows と同じ場所を見る:
#     <repo の 1 つ上>/tools/imgui/imgui-1.93.0-docking
#     <repo の 1 つ上>/tools/stb/stb_image.h
#
# 使い方:  bash port/tools/mac_build.sh
# 出力:    out/port/mac/MMDSetupStudioViewer.app（配る用）と、その zip
#          out/port/mac/mds_viewer_min（確かめる用。隣に toon フォルダ）と sim_session_test など
#
# 環境変数:
#   CXX          コンパイラ（既定 clang++）。引数付きでもよい
#   IMGUI_DIR    Dear ImGui のフォルダ
#   STB_DIR      stb_image.h のあるフォルダ
#   SDL_CFLAGS / SDL_LIBS   SDL3 の指定（既定は pkg-config sdl3 から）
#   OUT          出力先（既定 out/port/mac）
#   JOBS         並列数（既定 8）
#   COMPILE_ONLY=1  コンパイルだけしてリンクしない（Windows の開発機から zig で
#                   「通るかどうか」だけ確かめるときに使う）
#
# 2026-11-18 の時点で、このスクリプトは本物の Mac では 1 度も実行していない。
# Windows から zig（-target aarch64-macos）でコンパイルが通ることだけ確かめてある。
# ===========================================================================
set -u
R=$(cd "$(dirname "$0")/../.." && pwd)
cd "$R"
CXX=${CXX:-clang++}
JOBS=${JOBS:-8}
O=${OUT:-out/port/mac}
IMGUI=${IMGUI_DIR:-$R/../tools/imgui/imgui-1.93.0-docking}
STB=${STB_DIR:-$R/../tools/stb}
UFBX=${UFBX_DIR:-$R/../tools/ufbx-0.23.1}
BULLET=recipes/bullet275/bullet-src/src
SDL_CFLAGS=${SDL_CFLAGS:-$(pkg-config --cflags sdl3 2>/dev/null)}
SDL_LIBS=${SDL_LIBS:-$(pkg-config --libs sdl3 2>/dev/null)}

for need in "$IMGUI/imgui.cpp" "$STB/stb_image.h" "$BULLET/btBulletDynamicsCommon.h"; do
    if [ ! -f "$need" ]; then
        echo "見つからない: $need" >&2
        exit 1
    fi
done
if [ -z "$SDL_CFLAGS$SDL_LIBS" ]; then
    echo "SDL3 が見つからない（brew install sdl3 pkg-config、または SDL_CFLAGS / SDL_LIBS を指定）" >&2
    exit 1
fi
mkdir -p "$O/bullet" "$O/core" "$O/session" "$O/motion" "$O/imgui" "$O/viewer" "$O/tests"

# 生成ヘッダ（version.hpp）。本来は CMake が VERSION から作る。
GEN=$O/generated/mikudancestudio
mkdir -p "$GEN"
sed "s/@MDS_VERSION@/$(tr -d ' \r\n' <VERSION)/" cmake/version.hpp.in >"$GEN/version.hpp"

# 浮動小数点は MSVC の /fp:precise に合わせる（積和の融合をしない）。
COMMON="-std=c++17 -O2 -g0 -w -ffp-contract=off"
# コアは Windows の型を差し替えヘッダで読む。wchar_t は 2 バイトにそろえる。
# （-fshort-wchar のとき clang が wcslen の呼び出しに書き換えるのを止める）
CORE_FLAGS="$COMMON -include port/sim/compat/mds_prelude.hpp -DMDS_COMPAT=1 -DMDS_SIM_BUILD=1
 -DWIN32_LEAN_AND_MEAN -DNOMINMAX -fshort-wchar -fno-builtin-wcslen
 -Iport/sim -Iport/sim/compat -Iport/sim/compat_posix -Iport/sim/include -Iinclude -Iport/motion
 -I$O/generated -I$BULLET"
# 画面の側は、コアのヘッダを見ない（sim_session.hpp だけ）。
VIEW_FLAGS="$COMMON $SDL_CFLAGS -Iport/sim -Iport/viewer -I$IMGUI -I$IMGUI/backends -I$STB"

compile() { # compile <出力先のフォルダ> <フラグ> <ソース…>
    local dir=$1 flags=$2
    shift 2
    local s
    for s in "$@"; do
        local obj="$dir/$(basename "$s" .cpp).o"
        (
            if [ ! -f "$obj" ] || [ "$s" -nt "$obj" ]; then
                $CXX $flags -c "$s" -o "$obj" >"$obj.log" 2>&1 || echo "FAILED $s"
            fi
        ) &
        while [ "$(jobs -r | wc -l)" -ge "$JOBS" ]; do sleep 0.1; done
    done
    wait
}

echo "== Bullet 2.75"
compile "$O/bullet" "$COMMON -I$BULLET" \
    $(find $BULLET/LinearMath $BULLET/BulletCollision $BULLET/BulletDynamics -name '*.cpp' | sort)

echo "== コア"
CORE_SRCS=$(sed -n '/^set(MDS_SIM_CORE_SOURCES/,/^)/p' port/CMakeLists.txt | grep -oE 'src/[a-z_/0-9]+\.cpp')
# PMX・PMD・VMD の読み込みは、_read をまとめて読む版（sim/core_read.cpp）に差し替える。
# SimSession は、その中身を渡す前に直す（表示枠が 2 つに満たない PMX の補い）。
LOADERS="src/model/pmd_load.cpp src/model/pmx_load.cpp src/model/vmd_load.cpp"
compile "$O/core" "$CORE_FLAGS" $(echo "$CORE_SRCS" | grep -v -e pmd_load -e pmx_load -e vmd_load) \
    port/sim/stubs_ui.cpp port/sim/d3dx_math.cpp port/sim/compat_impl.cpp port/sim/compat_crt.cpp
compile "$O/core" "$CORE_FLAGS -include port/sim/core_read_redirect.hpp" $LOADERS
compile "$O/core" "$COMMON -Iport/sim/compat_posix" port/sim/core_read.cpp

echo "== 人型のモーション（BVH・VRMA・FBX・.anim）"
compile "$O/motion" "$COMMON -Iport/motion -I$UFBX" port/motion/bvh_reader.cpp port/motion/humanoid_names.cpp \
    port/motion/retarget.cpp port/motion/vmd_writer.cpp port/motion/vrma_reader.cpp port/motion/json_lite.cpp \
    port/motion/fbx_reader.cpp port/motion/anim_reader.cpp
compile "$O/motion" "$COMMON -x c++ -I$UFBX" "$UFBX/ufbx.c" # FBX の読み込み（MIT）

echo "== SimSession"
compile "$O/session" "$CORE_FLAGS" port/sim/sim_session.cpp port/sim/pmx_check.cpp port/sim/vmd_check.cpp src/main/viewer_clash.cpp

echo "== Dear ImGui"
compile "$O/imgui" "$VIEW_FLAGS" "$IMGUI/imgui.cpp" "$IMGUI/imgui_draw.cpp" "$IMGUI/imgui_tables.cpp" \
    "$IMGUI/imgui_widgets.cpp" "$IMGUI/backends/imgui_impl_sdl3.cpp" "$IMGUI/backends/imgui_impl_sdlgpu3.cpp"

echo "== 画面"
VIEW_SRCS=$(sed -n '/set(MDS_VIEWER_SOURCES/,/)/p' port/CMakeLists.txt | grep -oE 'viewer/[a-z_]+\.cpp' | sed 's|^|port/|')
compile "$O/viewer" "$VIEW_FLAGS" $VIEW_SRCS

echo "== テスト"
compile "$O/tests" "$VIEW_FLAGS" port/tests/sim_session_test.cpp port/tests/selection_test.cpp \
    port/tests/dock_layout_test.cpp port/tests/vmd_list_test.cpp port/tests/file_watch_test.cpp \
    port/tests/bone_filter_test.cpp port/tests/ortho_grid_test.cpp port/tests/palette_test.cpp \
    port/tests/theme_store_test.cpp port/tests/ui_settings_test.cpp port/tests/imgui_border_test.cpp \
    port/tests/pmx_frames_test.cpp

FAILED=$(grep -l ' error: ' "$O"/*/*.log 2>/dev/null)
if [ -n "$FAILED" ]; then
    echo "コンパイル失敗:"
    echo "$FAILED"
    exit 1
fi
if [ "${COMPILE_ONLY:-0}" = "1" ]; then
    echo "コンパイルは通った（リンクはしていない）: $(ls "$O"/*/*.o | wc -l) 個"
    exit 0
fi

echo "== リンク"
case $(uname -s) in
Darwin) SYS="-liconv" ;; # 文字コードの変換（CP932）
*) SYS="-lpthread" ;;
esac
SIM="$O/session/*.o $O/motion/*.o $O/core/*.o $O/bullet/*.o"
link() { # link <名前> <オブジェクト…>
    local name=$1
    shift
    if ! $CXX -o "$O/$name" "$@" $SYS >"$O/$name.link.log" 2>&1; then
        echo "リンク失敗: $name（$O/$name.link.log）"
        head -30 "$O/$name.link.log"
        exit 1
    fi
}
link mds_viewer_min $O/viewer/*.o $O/imgui/*.o $SIM $SDL_LIBS
link sim_session_test $O/tests/sim_session_test.o $SIM
link selection_test $O/tests/selection_test.o $SIM
link pmx_frames_test $O/tests/pmx_frames_test.o $SIM
link dock_layout_test $O/tests/dock_layout_test.o $O/viewer/dock_layout.o
link bone_filter_test $O/tests/bone_filter_test.o $O/viewer/bone_filter.o
link ortho_grid_test $O/tests/ortho_grid_test.o $O/viewer/ortho_grid.o
link vmd_list_test $O/tests/vmd_list_test.o $O/viewer/vmd_list.o $SDL_LIBS
link file_watch_test $O/tests/file_watch_test.o $O/viewer/file_watch.o $SDL_LIBS
link palette_test $O/tests/palette_test.o $O/viewer/palette.o $SDL_LIBS
link theme_store_test $O/tests/theme_store_test.o $O/viewer/theme_store.o $O/viewer/palette.o $SDL_LIBS
link ui_settings_test $O/tests/ui_settings_test.o $O/viewer/ui_settings.o $SDL_LIBS
link imgui_border_test $O/tests/imgui_border_test.o $O/imgui/*.o $SDL_LIBS

# 共有のトゥーン（toon00〜toon10）を実行ファイルの隣へ
mkdir -p "$O/toon"
cp port/app/toon/toon*.png "$O/toon/"   # 自作のトゥーン（本家の画像は配れない）
ls -la "$O/mds_viewer_min"
echo "確かめる用:  $O/mds_viewer_min <model.pmx> [motion.vmd]"

# ---------------------------------------------------------------------------
# 配る用のアプリ（MMDSetupStudioViewer.app）。Mac でだけ作る（iconutil・install_name_tool・codesign が要る）。
# ---------------------------------------------------------------------------
if [ "$(uname -s)" != Darwin ]; then
    exit 0
fi
VERSION=$(tr -d ' 
' <VERSION)
APP="$O/MMDSetupStudioViewer.app"
rm -rf "$APP"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources/toon" "$APP/Contents/Resources/licenses"          "$APP/Contents/Frameworks"
cp "$O/mds_viewer_min" "$APP/Contents/MacOS/MMDSetupStudioViewer"
cp port/app/toon/toon*.png "$APP/Contents/Resources/toon/"   # SDL_GetBasePath は Resources を返す
cp port/app/使い方.txt "$APP/Contents/Resources/"
cp LICENSE "$APP/Contents/Resources/licenses/MikuDanceStudio-MIT.txt"
cp "$IMGUI/LICENSE.txt" "$APP/Contents/Resources/licenses/DearImGui-MIT.txt"
cp recipes/bullet275/LICENSE.txt "$APP/Contents/Resources/licenses/Bullet-2.75-zlib.txt"
cp port/third_party/lucide-1.72.0/LICENSE "$APP/Contents/Resources/licenses/Lucide-ISC.txt" # バーのアイコンの形
cp "$UFBX/LICENSE" "$APP/Contents/Resources/licenses/ufbx-MIT-or-PublicDomain.txt"
sed -n '/This software is available under 2 licenses/,$p' "$STB/stb_image.h"     >"$APP/Contents/Resources/licenses/stb_image-MIT-or-PublicDomain.txt"

cat >"$APP/Contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleName</key><string>MMD Setup Studio Viewer</string>
    <key>CFBundleDisplayName</key><string>MMD Setup Studio Viewer</string>
    <key>CFBundleExecutable</key><string>MMDSetupStudioViewer</string>
    <key>CFBundleIdentifier</key><string>local.mmdsetupstudio.viewer</string>
    <key>CFBundlePackageType</key><string>APPL</string>
    <key>CFBundleShortVersionString</key><string>$VERSION</string>
    <key>CFBundleVersion</key><string>$VERSION</string>
    <key>CFBundleIconFile</key><string>AppIcon</string>
    <key>LSMinimumSystemVersion</key><string>11.0</string>
    <key>NSHighResolutionCapable</key><true/>
</dict>
</plist>
PLIST

# アイコン: Windows 用の viewer.ico に入っている PNG（16〜256）から作る。
ICONSET="$O/AppIcon.iconset"
rm -rf "$ICONSET"
mkdir -p "$ICONSET"
python3 - "$R/res/viewer/viewer.ico" "$ICONSET" <<'PY'
import struct, sys
data = open(sys.argv[1], "rb").read()
count = struct.unpack("<HHH", data[:6])[2]
images = {}
for i in range(count):
    w, h, _c, _r, _p, _b, size, offset = struct.unpack("<BBBBHHII", data[6 + 16 * i:22 + 16 * i])
    images[w or 256] = data[offset:offset + size]
names = {16: ["icon_16x16.png"], 32: ["icon_16x16@2x.png", "icon_32x32.png"], 64: ["icon_32x32@2x.png"],
         128: ["icon_128x128.png"], 256: ["icon_128x128@2x.png", "icon_256x256.png"]}
for size, files in names.items():
    if size in images and images[size][:4] == b"\x89PNG":
        for name in files:
            open("%s/%s" % (sys.argv[2], name), "wb").write(images[size])
PY
iconutil -c icns "$ICONSET" -o "$APP/Contents/Resources/AppIcon.icns" || echo "アイコンを作れなかった（無くても動く）"

# SDL3: Homebrew のものをアプリの中へ写し、そこから読むようにする（Homebrew の無い Mac でも動くように）。
BIN="$APP/Contents/MacOS/MMDSetupStudioViewer"
SDL_REF=$(otool -L "$BIN" | awk '/libSDL3/ {print $1; exit}')
if [ -n "$SDL_REF" ]; then
    SDL_FILE="$SDL_REF"
    case "$SDL_FILE" in
    @rpath/*)
        for dir in $(echo "$SDL_LIBS" | tr ' ' '
' | sed -n 's/^-L//p'); do
            [ -f "$dir/${SDL_REF#@rpath/}" ] && SDL_FILE="$dir/${SDL_REF#@rpath/}"
        done ;;
    esac
    SDL_NAME=$(basename "$SDL_FILE")
    cp -L "$SDL_FILE" "$APP/Contents/Frameworks/$SDL_NAME"
    chmod u+w "$APP/Contents/Frameworks/$SDL_NAME"
    install_name_tool -id "@rpath/$SDL_NAME" "$APP/Contents/Frameworks/$SDL_NAME"
    install_name_tool -change "$SDL_REF" "@rpath/$SDL_NAME" "$BIN"
    install_name_tool -add_rpath "@executable_path/../Frameworks" "$BIN" 2>/dev/null || true
    for license in "$R/../tools/sdl3/SDL3-3.4.20/LICENSE.txt" "$(dirname "$SDL_FILE")/../share/doc/sdl3/LICENSE.txt" \
                   "$(dirname "$SDL_FILE")/../LICENSE.txt"; do
        if [ -f "$license" ]; then
            cp "$license" "$APP/Contents/Resources/licenses/SDL3-zlib.txt"
            break
        fi
    done
    [ -f "$APP/Contents/Resources/licenses/SDL3-zlib.txt" ] ||
        echo "SDL3 の使用許諾（zlib）を licenses に入れられなかった"
else
    echo "SDL3 の参照が見つからない（静的につないだ？）"
fi
# 書き換えたので、署名し直す（Apple Silicon は署名の無い実行ファイルを動かさない）。
codesign --force --deep --sign - "$APP"
codesign --verify --deep --strict "$APP" && echo "署名: ok"

ZIP="$O/MMDSetupStudioViewer-$VERSION-mac.zip"
rm -f "$ZIP"
ditto -c -k --keepParent "$APP" "$ZIP"
echo "アプリ:  $APP"
echo "配る用:  $ZIP"
