# -*- coding: utf-8 -*-
"""PMX の材質の一覧（番号・名前・テクスチャ・面の数）を出す。

見た目の調整で、どの番号が眉・目・髪かを知るための道具（ビューアのカードは番号とテクスチャ名で出す）。
使い方:  python pmx_materials.py model.pmx
"""
import struct
import sys


def read_materials(path):
    data = open(path, "rb").read()
    at = [0]

    def take(fmt):
        values = struct.unpack_from("<" + fmt, data, at[0])
        at[0] += struct.calcsize("<" + fmt)
        return values if len(values) > 1 else values[0]

    assert data[:4] == b"PMX ", "PMX ではない"
    at[0] = 4
    take("f")
    flags = data[at[0] + 1:at[0] + 1 + take("B")]
    at[0] += len(flags)
    encoding = "utf-16-le" if flags[0] == 0 else "utf-8"
    extra_uv, vertex_size, texture_size, _material_size, bone_size = flags[1], flags[2], flags[3], flags[4], flags[5]

    def text():
        size = take("i")
        value = data[at[0]:at[0] + size].decode(encoding, "replace")
        at[0] += size
        return value

    for _ in range(4):  # モデル名・コメント（日・英）
        text()
    # 頂点: 変形の方式で長さが変わるので、1 つずつ飛ばす。
    for _ in range(take("i")):
        at[0] += 12 + 12 + 8 + 16 * extra_uv
        deform = take("B")
        at[0] += {0: bone_size, 1: bone_size * 2 + 4, 2: bone_size * 4 + 16,
                  3: bone_size * 2 + 4 + 36, 4: bone_size * 4 + 16}[deform]
        at[0] += 4
    face_indices = take("i")  # 面（先に数を読む。at[0] += take(...) と書くと、読んだ 4 バイトの分が消える）
    at[0] += face_indices * vertex_size
    textures = [text() for _ in range(take("i"))]
    index_format = {1: "b", 2: "h", 4: "i"}[texture_size]
    materials = []
    for index in range(take("i")):
        name = text()
        text()
        at[0] += 16 + 12 + 4 + 12  # 拡散色・スペキュラ・鋭さ・環境色
        draw_flags = take("B")
        at[0] += 16 + 4  # 輪郭線の色・太さ
        texture = take(index_format)
        take(index_format)
        take("B")
        shared = take("B")
        at[0] += 1 if shared else texture_size
        text()
        count = take("i")
        materials.append({"index": index, "name": name,
                          "texture": textures[texture] if 0 <= texture < len(textures) else "",
                          "faces": count // 3, "double_sided": bool(draw_flags & 1),
                          "edge": bool(draw_flags & 0x10)})
    return materials


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    for m in read_materials(sys.argv[1]):
        print("%3d  %-24s %-34s 面 %6d%s%s" % (m["index"], m["name"], m["texture"], m["faces"],
                                              "  両面" if m["double_sided"] else "",
                                              "  輪郭線" if m["edge"] else ""))
