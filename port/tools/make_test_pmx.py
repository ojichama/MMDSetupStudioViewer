#!/usr/bin/env python3
"""確かめる用の、いちばん小さな PMX（色付きの箱 1 つ・ボーン 1 本・材質 1 つ）を作る。

    python3 port/tools/make_test_pmx.py out/box.pmx

だれのモデルでもないので、CI（GitHub Actions）の画面の確認に使える。テクスチャは使わない。
"""
import struct
import sys


def text(s):
    b = s.encode("utf-16-le")
    return struct.pack("<i", len(b)) + b


def main(path):
    out = bytearray()
    out += b"PMX " + struct.pack("<f", 2.0)
    # 文字コード UTF-16、追加 UV 0、頂点 2 バイト、テクスチャ・材質・ボーン・モーフ・剛体 1 バイト
    out += bytes([8, 0, 0, 2, 1, 1, 1, 1, 1])
    out += text("箱") + text("Box") + text("test model") + text("test model")

    # 箱（幅 4・高さ 8・奥行 4、底が原点）。面ごとに 4 頂点（法線を分ける）
    w, h, d = 2.0, 8.0, 2.0
    faces = [  # (法線, 4 隅)
        ((0, 0, -1), [(-w, 0, -d), (-w, h, -d), (w, h, -d), (w, 0, -d)]),
        ((0, 0, 1), [(w, 0, d), (w, h, d), (-w, h, d), (-w, 0, d)]),
        ((-1, 0, 0), [(-w, 0, d), (-w, h, d), (-w, h, -d), (-w, 0, -d)]),
        ((1, 0, 0), [(w, 0, -d), (w, h, -d), (w, h, d), (w, 0, d)]),
        ((0, 1, 0), [(-w, h, -d), (-w, h, d), (w, h, d), (w, h, -d)]),
        ((0, -1, 0), [(-w, 0, d), (-w, 0, -d), (w, 0, -d), (w, 0, d)]),
    ]
    verts = []
    idx = []
    for n, quad in faces:
        base = len(verts)
        for i, p in enumerate(quad):
            verts.append((p, n, ((i in (2, 3)) * 1.0, (i in (1, 2)) * 1.0)))
        idx += [base, base + 1, base + 2, base, base + 2, base + 3]
    out += struct.pack("<i", len(verts))
    for p, n, uv in verts:
        out += struct.pack("<3f3f2f", *p, *n, *uv)
        out += bytes([0]) + struct.pack("<b", 0)      # BDEF1、ボーン 0
        out += struct.pack("<f", 1.0)                 # エッジ倍率
    out += struct.pack("<i", len(idx))
    out += b"".join(struct.pack("<H", i) for i in idx)

    out += struct.pack("<i", 0)  # テクスチャ

    out += struct.pack("<i", 1)  # 材質
    out += text("箱") + text("box")
    out += struct.pack("<4f", 0.9, 0.55, 0.25, 1.0)   # 拡散色
    out += struct.pack("<3f", 0.2, 0.2, 0.2) + struct.pack("<f", 10.0)
    out += struct.pack("<3f", 0.45, 0.28, 0.12)       # 環境色
    out += bytes([0x10 | 0x02 | 0x04 | 0x08])         # 輪郭線・地面影・セルフ影マップ・セルフ影
    out += struct.pack("<4f", 0, 0, 0, 1) + struct.pack("<f", 1.0)
    out += struct.pack("<b", -1) + struct.pack("<b", -1) + bytes([0])  # テクスチャ・スフィアなし
    out += bytes([1, 0])                              # 共有トゥーン 0
    out += text("")
    out += struct.pack("<i", len(idx))

    out += struct.pack("<i", 1)  # ボーン
    out += text("センター") + text("center")
    out += struct.pack("<3f", 0, 0, 0) + struct.pack("<b", -1) + struct.pack("<i", 0)
    out += struct.pack("<H", 0x0002 | 0x0004 | 0x0008 | 0x0010)  # 回転・移動・表示・操作（表示先はオフセット）
    out += struct.pack("<3f", 0, 1, 0)

    out += struct.pack("<i", 0)  # モーフ
    # 表示枠（Root と 表情）。MMD のモデルには必ずある。0 個だとビューアが閉じるときに落ちる（2026-11-28）
    out += struct.pack("<i", 2)
    out += text("Root") + text("Root") + bytes([1]) + struct.pack("<i", 1) + bytes([0]) + struct.pack("<b", 0)
    out += text("表情") + text("Exp") + bytes([1]) + struct.pack("<i", 0)
    out += struct.pack("<i", 0)  # 剛体
    out += struct.pack("<i", 0)  # ジョイント
    with open(path, "wb") as f:
        f.write(out)


if __name__ == "__main__":
    main(sys.argv[1])
