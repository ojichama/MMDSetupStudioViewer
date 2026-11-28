# -*- coding: utf-8 -*-
"""ビューア（C++）の書き出しが、アドオン（Python）と 1 文字も違わないことを確かめる。

    python fx_export_parity.py <fx_export_tool.exe> [回数] [アドオンのフォルダ]

ランダムな設定をたくさん作り、両方で書き出して、ファイルの数・名前・中身を比べる。
あわせて、書き出した .fx の一部を MME と同じコンパイラに通す。
"""
import os
import random
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
TOOL = os.path.abspath(sys.argv[1])
COUNT = int(sys.argv[2]) if len(sys.argv) > 2 else 60
ADDON = sys.argv[3] if len(sys.argv) > 3 else os.path.join(
    os.environ["APPDATA"], "Blender Foundation", "Blender", "5.3", "extensions",
    "user_default", "mmd_setup_studio")
sys.path.insert(0, HERE)
sys.path.insert(0, ADDON)
sys.stdout.reconfigure(encoding="utf-8", errors="replace")
import fx_compile  # noqa: E402
import fx_shader  # noqa: E402

NAMES = ("既定", "肌", "眉と目", "前髪", "表", "ソース", "鸣潮", "a/b:c", "through_mask", "fake_mask", "ALL", "all", "  .x. ",
         "\U0001F600", "Ａ", "ａ", "@rim_width@", "～波", "a\u301c", "b\u2212", "髙", "仼", "グループ 1")
rng = random.Random(20261124)


def random_look():
    look = {"enabled": True, "groups": [], "materials": {}}
    for i in range(rng.randint(1, 6)):
        group = fx_shader.default_group(rng.choice(NAMES) if rng.random() < 0.9 else "グループ %d" % i)
        for key, kind, _default, lo, hi in fx_shader.FIELDS:
            if rng.random() < 0.5:
                continue
            if kind == "f":
                group[key] = round(rng.uniform(lo, hi), 3) if rng.random() < 0.6 else rng.choice((lo, hi, min(max(0.0, lo), hi), min(max(1.0, lo), hi)))
            elif kind == "c":
                # 色は、ちょうど 0・1 の成分がよく使われる。MME のコンパイラは、0 の成分で失敗することがある。
                group[key] = tuple(rng.choice((lo, hi)) if rng.random() < 0.35 else round(rng.uniform(lo, hi), 3) for _ in range(3))
            elif kind == "i":
                group[key] = rng.randint(lo, hi)
            elif kind == "b":
                group[key] = rng.random() < 0.5
            else:
                group[key] = rng.choice(("", "", "a.png", "..\\tex\\肌.png", 'q"uote.png', "表/ソ.png"))
        look["groups"].append(group)
    for _ in range(rng.randint(0, 12)):
        look["materials"][rng.randint(0, 40)] = rng.randint(1, 6)
    return fx_shader.parse_look(fx_shader.format_look(look))


bad = compiled = 0
work = tempfile.mkdtemp()
for n in range(COUNT):
    look = random_look()
    stem = rng.choice(("model", "モデル", "鳴潮_穗穗"))
    expected = {}
    for name, text in fx_shader.build_files(look, stem).items():
        expected[name] = text.replace("\n", "\r\n").encode("cp932", "replace")
        # 一部の漢字は Shift_JIS に 2 通りの番号があり、Python と Windows で選ぶ側が違う（読めば同じ字）。
        # 番号をそろえてから比べる。
        expected[name] = expected[name].decode("cp932").encode("cp932")
    out = os.path.join(work, str(n))
    os.makedirs(out)
    look_path = os.path.join(work, "%d.look.txt" % n)
    with open(look_path, "w", encoding="utf-8", newline="") as f:
        f.write(fx_shader.format_look(look))
    r = subprocess.run([TOOL, look_path, out, stem], capture_output=True)
    actual = {}
    for folder, _dirs, files in os.walk(out):
        for name in files:
            full = os.path.join(folder, name)
            with open(full, "rb") as f:
                actual[os.path.relpath(full, out).replace(os.sep, "/")] = f.read().decode("cp932").encode("cp932")
    if actual != expected or r.returncode != 0:
        bad += 1
        print("FAIL", n, "rc", r.returncode, "expected", sorted(expected), "actual", sorted(actual))
        for name in expected:
            if name in actual and actual[name] != expected[name]:
                for i, (x, y) in enumerate(zip(actual[name].split(b"\r\n"), expected[name].split(b"\r\n"))):
                    if x != y:
                        print("  ", name, i + 1, x.decode("cp932", "replace"), "|", y.decode("cp932", "replace"))
                        break
        if bad > 3:
            break
    if n % 10 == 0:
        for name, data in expected.items():
            if name.endswith(".fx"):
                ok, message, _ = fx_compile.compile_fx(data)
                compiled += 1
                if not ok:
                    bad += 1
                    print("COMPILE", n, name, message[:300])
shutil.rmtree(work)
print("%d 通りを比べて %d 件違う。%d 本をコンパイル" % (COUNT, bad, compiled))
sys.exit(1 if bad else 0)
