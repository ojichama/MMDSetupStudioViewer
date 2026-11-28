# 共有のトゥーン画像 toon00〜toon10（32x32、上が明るい側・下が影の側）を作る。
#
# 本家 MikuMikuDance の実行ファイルから取り出した画像（res/assets/toon*.png）は
# MIT の対象外で配れないため、SDL 版はこのスクリプトで作った自作の画像を使う。
# モデルが「toon02 は肌の影」のように番号で使い分けているので、番号ごとの役割
# （白・灰・肌・濃い灰・淡い肌・ぼかした肌・黄色、07〜10 は影なし）だけを合わせ、
# 色と境目の作りはここで決めたものにしている。
#
# 使い方: python port/tools/make_toon.py [出力フォルダ]
#   既定の出力先は port/app/toon（配布物とビルドはここから写す）。
# Pillow などは使わず、標準ライブラリだけで PNG を書く。
import os
import struct
import sys
import zlib

SIZE = 32

# (明るい側, 影の側, 境目の行, 境目のぼかし幅[行])
TOONS = {
    0: ((255, 255, 255), (255, 255, 255), 16, 1),
    1: ((255, 255, 255), (198, 198, 204), 15, 2),   # 灰（服・髪）
    2: ((255, 255, 255), (243, 219, 216), 15, 2),   # 肌
    3: ((255, 255, 255), (146, 146, 156), 15, 2),   # 濃い灰
    4: ((255, 255, 255), (247, 237, 232), 15, 2),   # 淡い肌
    5: ((255, 255, 255), (253, 229, 219), 17, 8),   # ぼかした肌（顔など）
    6: ((253, 234, 112), (192, 168, 22), 21, 3),    # 黄色
    7: ((255, 255, 255), (255, 255, 255), 16, 1),   # 07〜10 は影なし
    8: ((255, 255, 255), (255, 255, 255), 16, 1),
    9: ((255, 255, 255), (255, 255, 255), 16, 1),
    10: ((255, 255, 255), (255, 255, 255), 16, 1),
}


def smoothstep(t):
    t = min(1.0, max(0.0, t))
    return t * t * (3.0 - 2.0 * t)


def rows(light, shadow, edge, blur):
    out = []
    for y in range(SIZE):
        t = smoothstep((y + 0.5 - (edge - blur / 2.0)) / blur)
        out.append(tuple(round(a + (b - a) * t) for a, b in zip(light, shadow)))
    return out


def write_png(path, row_colors):
    raw = b"".join(b"\x00" + bytes(c) * SIZE for c in row_colors)

    def chunk(kind, data):
        body = kind + data
        return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body) & 0xFFFFFFFF)

    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", SIZE, SIZE, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(raw, 9))
    png += chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, "..", "app", "toon")
    os.makedirs(out, exist_ok=True)
    for n, (light, shadow, edge, blur) in TOONS.items():
        write_png(os.path.join(out, "toon%02d.png" % n), rows(light, shadow, edge, blur))
    print("wrote %d toon images to %s" % (len(TOONS), os.path.abspath(out)))


if __name__ == "__main__":
    main()
