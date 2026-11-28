#!/bin/bash
# ===========================================================================
# Zig 同梱の clang で、描画なしのコア（mds_sim_compat 相当）と sim_probe を
# Windows 以外の OS 向けにコンパイル・リンクする。
# ===========================================================================
# 使い方:  bash port/tools/zig_build.sh <target> [追加のコンパイラ引数…]
#   target 例: x86_64-linux-gnu / aarch64-linux-gnu / aarch64-macos / x86_64-macos
#              x86_64-windows-gnu（MinGW。Windows 上で実行して確かめる用）
# 出力:    out/port/zig/<target>/sim_probe（Windows 向けは sim_probe.exe）
# 環境変数: ZIG=zig の場所  JOBS=並列数（既定 8）
#
# 本物の Mac / Linux では CMake から普通の clang を使えばよい。これは Windows の
# 開発機から「通るかどうか」を確かめるための近道。
# ===========================================================================
set -u
T=${1:?target を指定（例: x86_64-linux-gnu）}
shift
EXTRA="$*"
R=$(cd "$(dirname "$0")/../.." && pwd)
ZIG=${ZIG:-$R/../tools/zig-x86_64-windows-0.17.1/zig.exe}
JOBS=${JOBS:-8}
O=$R/out/port/zig/$T
BULLET=recipes/bullet275/bullet-src/src
mkdir -p "$O/bullet" "$O/core"
cd "$R"

# 生成ヘッダ（version.hpp）。CMake を通していない環境でも作れるようにする。
GEN=$O/generated/mikudancestudio
if [ ! -f "$GEN/version.hpp" ]; then
    mkdir -p "$GEN"
    if [ -f out/port/build/mds/generated/mikudancestudio/version.hpp ]; then
        cp out/port/build/mds/generated/mikudancestudio/version.hpp "$GEN/"
    else
        echo "version.hpp が無い。先に CMake の構成（README）を 1 回行うこと" >&2
        exit 1
    fi
fi

# 浮動小数点は MSVC の /fp:precise に合わせる（積和の融合をしない）。
COMMON="-target $T -std=c++17 -O2 -g0 -w -ffp-contract=off $EXTRA"
CORE_FLAGS="$COMMON -include port/sim/compat/mds_prelude.hpp -DMDS_COMPAT=1 -DMDS_SIM_BUILD=1
 -DWIN32_LEAN_AND_MEAN -DNOMINMAX -Iport/sim -Iport/sim/compat -Iport/sim/compat_posix
 -Iport/sim/include -Iinclude -I$O/generated -I$BULLET"
# -fshort-wchar のとき、clang は「0 を探すループ」を OS の wcslen の呼び出しに
# 書き換えることがある。OS の wcslen は 4 バイト前提なので、それを止める。
SHORT_WCHAR="-fshort-wchar -fno-builtin-wcslen"
case $T in
*windows*)
    # Bullet 2.75 はポインタを unsigned long に入れる古い書き方があり、MS 互換の扱いが要る
    CORE_FLAGS="$CORE_FLAGS -DMDS_OWN_WIDE_CRT=1"; COMMON="$COMMON -fms-extensions"
    EXE=sim_probe.exe; LIBS="" ;;
*macos*)
    # Zig には macOS の libiconv が入っていない。実機には必ずあるので、ここでは
    # 「実行時に探す」印を付けてリンクだけ通す（本物の Mac では -liconv）。
    CORE_FLAGS="$CORE_FLAGS $SHORT_WCHAR"; EXE=sim_probe
    LIBS="-Wl,-undefined,dynamic_lookup" ;;
*) CORE_FLAGS="$CORE_FLAGS $SHORT_WCHAR"; EXE=sim_probe; LIBS="-lpthread" ;;
esac

compile() { # compile <出力先のフォルダ> <フラグ> <ソース…>
    local dir=$1 flags=$2
    shift 2
    local s
    for s in "$@"; do
        local obj="$dir/$(echo "$s" | tr '/' '_' | sed 's/\.cpp$//').o"
        (
            if [ ! -f "$obj" ] || [ "$s" -nt "$obj" ]; then
                "$ZIG" c++ $flags -c "$s" -o "$obj" >"$obj.log" 2>&1 || echo "FAILED $s"
            fi
        ) &
        while [ "$(jobs -r | wc -l)" -ge "$JOBS" ]; do sleep 0.1; done
    done
    wait
}

echo "== Bullet 2.75 ($T)"
BULLET_SRCS=$(find $BULLET/LinearMath $BULLET/BulletCollision $BULLET/BulletDynamics -name '*.cpp' | sort)
compile "$O/bullet" "$COMMON -I$BULLET" $BULLET_SRCS

echo "== コア"
CORE_SRCS=$(sed -n '/^set(MDS_SIM_CORE_SOURCES/,/^)/p' port/CMakeLists.txt | grep -oE 'src/[a-z_/0-9]+\.cpp')
compile "$O/core" "$CORE_FLAGS" $CORE_SRCS port/sim/stubs_ui.cpp port/sim/d3dx_math.cpp \
    port/sim/compat_impl.cpp port/sim/compat_crt.cpp port/probe/sim_probe.cpp

FAILED=$(grep -l ' error: ' "$O"/bullet/*.log "$O"/core/*.log 2>/dev/null | wc -l)
if [ "$FAILED" -ne 0 ]; then
    echo "コンパイル失敗: $FAILED ファイル（$O/*/*.log）"
    exit 1
fi

echo "== リンク"
"$ZIG" c++ -target $T -o "$O/$EXE" "$O"/core/*.o "$O"/bullet/*.o $LIBS >"$O/link.log" 2>&1
if [ $? -ne 0 ]; then
    echo "リンク失敗（$O/link.log）"
    head -40 "$O/link.log"
    exit 1
fi
ls -la "$O/$EXE"
