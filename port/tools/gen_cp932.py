# -*- coding: utf-8 -*-
"""Unicode → Shift-JIS（CP932）の表を作る（viewer/cp932_table.inc を書く）。

PMM（MMD の場面のファイル）は、モデル・ボーン・モーフの名前と場所を Shift-JIS で持つ。Windows の
WideCharToMultiByte が無い Mac でも同じに書けるよう、Python の cp932 の表をそのまま写して使う。
並びは Unicode の小さい順（二分探索で引く）。ASCII（0x00〜0x7F）は表に入れない（そのまま 1 バイト）。

    python port/tools/gen_cp932.py
"""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.normpath(os.path.join(HERE, "..", "viewer", "cp932_table.inc"))

pairs = []
for code in range(0x80, 0x10000):
    if 0xD800 <= code < 0xE000:
        continue
    try:
        b = chr(code).encode("cp932")
    except UnicodeEncodeError:
        continue
    pairs.append((code, b[0] if len(b) == 1 else (b[0] << 8) | b[1]))

lines = ["// 自動で作ったファイル。手で直さない（port/tools/gen_cp932.py が、Python の cp932 から作る）。",
         "// { Unicode, Shift-JIS } の組。Unicode の小さい順。Shift-JIS が 0xFF 以下なら 1 バイト（半角カナ）。",
         "constexpr int kCp932Count = %d;" % len(pairs),
         "const unsigned short kCp932[kCp932Count][2] = {"]
row = []
for u, s in pairs:
    row.append("{0x%04X,0x%04X}" % (u, s))
    if len(row) == 8:
        lines.append("    " + ",".join(row) + ",")
        row = []
if row:
    lines.append("    " + ",".join(row) + ",")
lines.append("};")
with open(OUT, "w", encoding="utf-8", newline="\n") as f:
    f.write("\n".join(lines) + "\n")
print("wrote", OUT, len(pairs))
