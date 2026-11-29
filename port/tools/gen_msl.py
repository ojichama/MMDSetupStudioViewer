# -*- coding: utf-8 -*-
"""Mac（Metal）用のシェーダーを、Windows 用の HLSL から作る（viewer/shaders/msl_gen.hpp を書く）。

HLSL を dxc で SPIR-V にし、SPIRV-Cross で MSL にする。どちらも開発のときだけ使う道具で、配るビューアには入らない。
  dxc:          MikuDanceStudio/tools/dxc-*/bin/x64/dxc.exe（Microsoft の配布物。-spirv が使える版）
  spirv-cross:  MikuDanceStudio/tools/spirv-cross-*/spirv-cross.exe（Khronos のソースを zig で組み立てたもの）

SDL_GPU の Metal の決まりに合わせるための約束:
  - 資源の番号は HLSL の register の番号のまま（--msl-decoration-binding）。SDL の HLSL の決まり
    （サンプラーつきの画像の次に、サンプラーなしの画像）で書いてあれば、そのまま Metal の番号になる。
  - 頂点の入力・段の間の値は TEXCOORDn を n 番にする（[[vk::location(n)]] を足してから変換する）。
    書かないと dxc は宣言の順に番号を振り、頂点側とピクセル側で並びが違うと値が入れ替わる。
  - 入口の名前は main0（SPIRV-Cross が main を変える。main.cpp の MakeShader と同じ）。

使い方:
  python port/tools/gen_msl.py          作り直す
  python port/tools/gen_msl.py --check  HLSL を変えたのに作り直していなければ 1 で終わる（道具が無くても動く）
"""

import glob
import hashlib
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SHADERS = os.path.normpath(os.path.join(HERE, "..", "viewer", "shaders"))
OUT = os.path.join(SHADERS, "msl_gen.hpp")
TOOLS = os.path.normpath(os.path.join(HERE, "..", "..", "..", "tools"))

# 名前.段 と、C++ での名前。並びは CMakeLists.txt の dxc の一覧と同じ。
UNITS = (
    ("model.vert", "ModelVertex"), ("model.frag", "ModelFragment"), ("edge.vert", "EdgeVertex"),
    ("edge.frag", "EdgeFragment"), ("shadow.frag", "ShadowFragment"), ("cast.vert", "CastVertex"),
    ("cast.frag", "CastFragment"), ("fake.vert", "FakeVertex"), ("fake.frag", "FakeFragment"), ("ray.frag", "RayFragment"),
    ("sky.vert", "SkyVertex"), ("sky.frag", "SkyFragment"), ("alt.frag", "AltFragment"),
    ("alt_edge.vert", "AltEdgeVertex"), ("alt_drop.frag", "AltDropFragment"), ("alt_depth.frag", "AltDepthFragment"),
    ("alt_ao.frag", "AltAoFragment"), ("alt_cast.vert", "AltCastVertex"), ("alt_cast.frag", "AltCastFragment"),
    ("wire.frag", "WireFragment"), ("weight.vert", "WeightVertex"), ("weight.frag", "WeightFragment"),
)
CHUNK = 12000  # MSVC の文字列の長さの上限（1 つ 16380 バイト）より短く切って足す


def sources_hash():
    """変換の元（HLSL と、組み込む部品）の中身から作る印。--check で見比べる。"""
    h = hashlib.sha256()
    files = sorted(glob.glob(os.path.join(SHADERS, "*.hlsl")) + glob.glob(os.path.join(SHADERS, "gen", "*.hlsli")))
    for path in files:
        h.update(os.path.relpath(path, SHADERS).replace("\\", "/").encode("utf-8"))
        with open(path, "rb") as f:
            h.update(f.read().replace(b"\r\n", b"\n"))
    h.update(open(os.path.abspath(__file__), "rb").read().replace(b"\r\n", b"\n"))
    return h.hexdigest()[:16]


def tool(pattern):
    found = sorted(glob.glob(os.path.join(TOOLS, pattern)))
    if not found:
        sys.exit("見つからない: %s" % os.path.join(TOOLS, pattern))
    return found[-1]


def with_locations(text):
    """TEXCOORDn の付いた宣言に [[vk::location(n)]] を足す（構造体の中と、関数の引数）。"""
    return re.sub(r"(?m)(^|[(,])(\s*)((?:in\s+|out\s+)?\w+\s+\w+\s*:\s*TEXCOORD(\d+))",
                  lambda m: "%s%s[[vk::location(%s)]] %s" % (m.group(1), m.group(2), m.group(4), m.group(3)), text)


def convert(dxc, cross, unit, work):
    name, stage = unit.split(".")
    with open(os.path.join(SHADERS, unit + ".hlsl"), encoding="utf-8") as f:
        text = with_locations(f.read())
    # 部品の #include は元のフォルダから読む（-I）。写しはそのフォルダに置かない。
    src = os.path.join(work, unit + ".hlsl")
    with open(src, "w", encoding="utf-8") as f:
        f.write(text)
    spv = os.path.join(work, unit + ".spv")
    msl = os.path.join(work, unit + ".metal")
    profile = "vs_6_0" if stage == "vert" else "ps_6_0"
    run([dxc, "-nologo", "-spirv", "-T", profile, "-E", "main", "-I", SHADERS, "-fvk-use-dx-layout",
         "-fspv-target-env=vulkan1.1", "-O3", "-Fo", spv, src])
    run([cross, spv, "--msl", "--msl-version", "20100", "--msl-decoration-binding", "--output", msl])
    with open(msl, encoding="utf-8") as f:
        return f.read()


def run(args):
    r = subprocess.run(args, capture_output=True, text=True, encoding="utf-8", errors="replace")
    if r.returncode != 0:
        sys.exit("失敗: %s\n%s%s" % (" ".join(args), r.stdout, r.stderr))


def literal(text):
    parts = []
    while text:
        cut = text[:CHUNK]
        if len(text) > CHUNK:
            cut = cut[:cut.rfind("\n") + 1] or cut
        parts.append('std::string(R"msl(%s)msl")' % cut)
        text = text[len(cut):]
    return "\n        + ".join(parts)


def main():
    stamp = sources_hash()
    if "--check" in sys.argv:
        have = open(OUT, encoding="utf-8").read() if os.path.isfile(OUT) else ""
        if "// source " + stamp not in have:
            print("msl_gen.hpp が古い。python port/tools/gen_msl.py で作り直す")
            return 1
        print("msl_gen.hpp は新しい")
        return 0
    dxc = tool("dxc-*/bin/x64/dxc.exe")
    cross = tool("spirv-cross-*/spirv-cross.exe")
    lines = ["// 自動で作ったファイル。手で直さない（port/tools/gen_msl.py が、viewer/shaders の HLSL から作る）。",
             "// Mac（Metal）用のシェーダー。Mac ではまだ一度も動かしていない。",
             "// source " + stamp,
             "#pragma once",
             "#include <string>",
             "",
             "namespace mdsviewer {",
             ""]
    with tempfile.TemporaryDirectory() as work:
        for unit, name in UNITS:
            msl = convert(dxc, cross, unit, work)
            if "main0" not in msl:
                sys.exit("%s: 入口 main0 が無い" % unit)
            lines.append("// %s.hlsl" % unit)
            lines.append("inline const char* %sMsl() {" % name)
            lines.append("    static const std::string text =\n        %s;" % literal(msl))
            lines.append("    return text.c_str();")
            lines.append("}")
            lines.append("")
            print("%-16s %6d" % (unit, len(msl)))
    lines.append("} // namespace mdsviewer")
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print("wrote", OUT)
    return 0


if __name__ == "__main__":
    sys.exit(main())
