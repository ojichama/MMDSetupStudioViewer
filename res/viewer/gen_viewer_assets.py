# MikuDanceViewer 専用リソースを生成する。
#
# ビューアの exe に埋め込む素材はすべてここで作る自作品で、原版 MikuMikuDance
# から抜き出した res/assets/ の素材は一切使わない（配布できるようにするため）。
# 生成物（png / ico / fx）は viewer.rc から参照される。
#
#   python res/viewer/gen_viewer_assets.py
#
# 必要: Pillow
import io
import math
import os

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))


def out(name):
    return os.path.join(HERE, name)


# ---------------------------------------------------------------------------
# トゥーン (PNG 103..113, 32x32)
# ---------------------------------------------------------------------------
# 103 は「トゥーン無し」で真っ白。104..113 は上半分が白、下半分が陰の色。
# 境目を 2 行だけなだらかにして、縮小時にジャギーが出ないようにする。
TOON_SHADES = [
    (205, 205, 205),  # 01 無彩色・中
    (236, 214, 214),  # 02 淡い赤み
    (160, 160, 160),  # 03 無彩色・濃
    (214, 214, 236),  # 04 淡い青み
    (255, 232, 222),  # 05 肌向けの薄橙
    (222, 236, 222),  # 06 淡い緑み
    (236, 228, 208),  # 07 淡い黄み
    (200, 208, 224),  # 08 青灰
    (224, 200, 208),  # 09 赤灰
    (255, 255, 255),  # 10 白（陰なし）
]


def gen_toons():
    white = Image.new("RGB", (32, 32), (255, 255, 255))
    white.save(out("toon00.png"))
    for i, shade in enumerate(TOON_SHADES, start=1):
        im = Image.new("RGB", (32, 32), (255, 255, 255))
        px = im.load()
        for y in range(32):
            # 0..14 白 / 15,16 なだらか / 17.. 陰
            if y <= 14:
                t = 0.0
            elif y >= 17:
                t = 1.0
            else:
                t = (y - 14) / 3.0
            c = tuple(int(round(255 + (s - 255) * t)) for s in shade)
            for x in range(32):
                px[x, y] = c
        im.save(out("toon%02d.png" % i))


# ---------------------------------------------------------------------------
# HUD スプライト (PNG 102, 512x512 RGBA)
# ---------------------------------------------------------------------------
# 移植側 sprite_overlay.cpp が参照する UV 位置に合わせて描く。
#   左ブロック (x 1..119):
#     行 r = 0..7   : y = 1+30r .. 30+30r、列 c = 0..2 : x = 1+40c .. 40+40c
#                     r 0..3 = 移動 X/Y/Z、r 4..7 = 回転 X/Y/Z
#                     （画面では y=121.. の段が上、y=1.. の段が下に出る）
#                     （r%4: 0 通常, 1 強調, 2 無効, 3 補助）
#     行 8..10      : y = 241.. / 271.. / 301.. に local / global / accessory
#   マーカー列 (x 238..255): 18px 刻みのセル k = 0..22、ボーンの種類と状態
# 右半分は参照されないので空のまま。
RED = (232, 72, 60, 255)
GREEN = (64, 190, 80, 255)
BLUE = (70, 120, 240, 255)
GRAY = (150, 150, 150, 255)
INK = (44, 59, 77, 255)
LABEL = (90, 110, 230, 255)

AXIS_COLORS = [RED, GREEN, BLUE]


def shade(c, k):
    return tuple(min(255, int(v * k)) for v in c[:3]) + (c[3],)


def draw_letter(d, letter, cx, cy, size, color, width):
    """X / Y / Z を線で描く（フォントに頼らない）。"""
    h = size / 2.0
    w = size * 0.4
    if letter == "X":
        d.line([(cx - w, cy - h), (cx + w, cy + h)], fill=color, width=width)
        d.line([(cx + w, cy - h), (cx - w, cy + h)], fill=color, width=width)
    elif letter == "Y":
        d.line([(cx - w, cy - h), (cx, cy)], fill=color, width=width)
        d.line([(cx + w, cy - h), (cx, cy)], fill=color, width=width)
        d.line([(cx, cy), (cx, cy + h)], fill=color, width=width)
    else:
        d.line([(cx - w, cy - h), (cx + w, cy - h)], fill=color, width=width)
        d.line([(cx + w, cy - h), (cx - w, cy + h)], fill=color, width=width)
        d.line([(cx - w, cy + h), (cx + w, cy + h)], fill=color, width=width)


def draw_arrow_head(d, tip, direction, size, color):
    dx, dy = direction
    px, py = -dy, dx
    base = (tip[0] - dx * size, tip[1] - dy * size)
    d.polygon([tip, (base[0] + px * size * 0.6, base[1] + py * size * 0.6),
               (base[0] - px * size * 0.6, base[1] - py * size * 0.6)], fill=color)


def draw_rotate_icon(d, x0, y0, letter, color):
    """40x30 のセル。文字の周りに回転矢印。"""
    cx, cy = x0 + 20, y0 + 15
    d.arc([cx - 13, cy - 11, cx + 13, cy + 11], start=200, end=340, fill=color, width=3)
    draw_arrow_head(d, (cx + 12.5, cy - 4), (0.25, 1.0), 6, color)
    draw_letter(d, letter, cx, cy + 2, 14, color, 3)


def draw_move_icon(d, x0, y0, letter, color):
    """40x30 のセル。文字の左右に直線矢印。"""
    cx, cy = x0 + 20, y0 + 15
    d.line([(x0 + 3, cy), (x0 + 11, cy)], fill=color, width=3)
    d.line([(x0 + 29, cy), (x0 + 37, cy)], fill=color, width=3)
    draw_arrow_head(d, (x0 + 2, cy), (-1, 0), 5, color)
    draw_arrow_head(d, (x0 + 38, cy), (1, 0), 5, color)
    draw_letter(d, letter, cx, cy, 14, color, 3)


def label_font(size):
    try:
        return ImageFont.load_default(size=size)  # Pillow 同梱のフォント
    except TypeError:
        return ImageFont.load_default()


def draw_marker(d, x0, y0, shape, color):
    """18x18 のセルにボーンマーカーを描く。"""
    cx, cy = x0 + 9, y0 + 9
    light = tuple(min(255, int(v + (255 - v) * 0.6)) for v in color[:3]) + (255,)
    if shape == "disc":
        d.ellipse([cx - 7, cy - 7, cx + 7, cy + 7], fill=light, outline=color, width=2)
        d.ellipse([cx - 2, cy - 2, cx + 2, cy + 2], fill=color)
    elif shape == "square":
        d.rectangle([cx - 6, cy - 6, cx + 6, cy + 6], fill=light, outline=color, width=2)
        d.rectangle([cx - 2, cy - 2, cx + 2, cy + 2], fill=color)
    elif shape == "ring":
        d.ellipse([cx - 7, cy - 7, cx + 7, cy + 7], outline=color, width=2)
    elif shape == "cross":
        d.ellipse([cx - 7, cy - 7, cx + 7, cy + 7], outline=color, width=2)
        d.line([(cx - 4, cy - 4), (cx + 4, cy + 4)], fill=color, width=2)
        d.line([(cx + 4, cy - 4), (cx - 4, cy + 4)], fill=color, width=2)
    elif shape == "diamond":
        d.polygon([(cx, cy - 7), (cx + 7, cy), (cx, cy + 7), (cx - 7, cy)], fill=light,
                  outline=color)


# セル k の意味は移植側の UV 定数から読み取ったもの。
#   種類: disc = 回転ボーン, square = 移動ボーン, ring = 表示のみ,
#         cross = 操作中心/IK 系, diamond = 補助
#   色   : 青 = 通常, 赤 = 選択, 緑 = 登録済み, 橙 = IK, 灰 = 無効
MARK_BLUE = (80, 110, 235, 255)
MARK_RED = (235, 70, 70, 255)
MARK_GREEN = (60, 185, 90, 255)
MARK_PINK = (225, 80, 190, 255)
MARK_ORANGE = (240, 150, 50, 255)
MARK_GRAY = (140, 140, 140, 255)

MARKER_CELLS = [
    ("ring", MARK_RED),      # 0
    ("disc", MARK_RED),      # 1  Move/Rotate 通常 (v 0.0345..0.0691)
    ("square", MARK_RED),    # 2
    ("disc", MARK_RED),      # 3  (v 0.1048..0.1394)
    ("cross", MARK_RED),     # 4
    ("ring", MARK_GREEN),    # 5  (v 0.1751..0.2097)
    ("disc", MARK_GREEN),    # 6
    ("square", MARK_GREEN),  # 7
    ("disc", MARK_GREEN),    # 8
    ("cross", MARK_GREEN),   # 9
    ("ring", MARK_PINK),     # 10 (v 0.3509..0.3855)
    ("disc", MARK_PINK),     # 11
    ("square", MARK_PINK),   # 12
    ("disc", MARK_PINK),     # 13
    ("cross", MARK_PINK),    # 14
    ("ring", MARK_BLUE),     # 15 (v 0.5266..0.5612)
    ("disc", MARK_BLUE),     # 16
    ("square", MARK_BLUE),   # 17
    ("disc", MARK_BLUE),     # 18
    ("cross", MARK_BLUE),    # 19
    ("cross", MARK_ORANGE),  # 20 IK
    ("cross", MARK_ORANGE),  # 21 IK
    ("cross", MARK_ORANGE),  # 22 IK
]


def gen_hud():
    im = Image.new("RGBA", (512, 512), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    for r in range(8):
        y0 = 1 + 30 * r
        state = r % 4
        rotate = r >= 4
        for c in range(3):
            x0 = 1 + 40 * c
            color = AXIS_COLORS[c]
            if state == 1:
                color = shade(color, 1.25)
            elif state == 2:
                color = GRAY
            elif state == 3:
                color = shade(color, 0.8)
            if rotate:
                draw_rotate_icon(d, x0, y0, "XYZ"[c], color)
            else:
                draw_move_icon(d, x0, y0, "XYZ"[c], color)
    font = label_font(20)
    for i, text in enumerate(["local", "global", "accessory"]):
        y0 = 241 + 30 * i
        d.text((60, y0 + 15), text, fill=LABEL, font=font, anchor="mm")
    for k, (shape, color) in enumerate(MARKER_CELLS):
        draw_marker(d, 238, 18 * k, shape, color)
    im.save(out("hud_sprites.png"))


# ---------------------------------------------------------------------------
# アイコン (ICON 100)
# ---------------------------------------------------------------------------
def gen_icon():
    sizes = [256, 128, 64, 48, 32, 16]
    base = Image.new("RGBA", (256, 256), (0, 0, 0, 0))
    d = ImageDraw.Draw(base)
    d.rounded_rectangle([8, 8, 248, 248], radius=56, fill=(44, 59, 77, 255))
    # 関節が二つある「ボーン」の図案
    bone = (255, 177, 98, 255)
    d.line([(76, 180), (180, 76)], fill=bone, width=34)
    d.ellipse([44, 148, 108, 212], fill=bone)
    d.ellipse([148, 44, 212, 108], fill=bone)
    d.ellipse([62, 166, 90, 194], fill=(44, 59, 77, 255))
    d.ellipse([166, 62, 194, 90], fill=(44, 59, 77, 255))
    frames = [base.resize((s, s), Image.LANCZOS) for s in sizes]
    frames[0].save(out("viewer.ico"), format="ICO",
                   sizes=[(s, s) for s in sizes], append_images=frames[1:])


# ---------------------------------------------------------------------------
# スキンシェーダ (RCDATA 117 = SM2, 118 = SM3)
# ---------------------------------------------------------------------------
def gen_shaders():
    with io.open(out("skin.fx.in"), encoding="utf-8") as f:
        src = f.read()
    for sm, name in ((2, "skin_sm2.fx"), (3, "skin_sm3.fx")):
        text = "#define VIEWER_SM %d\n" % sm + src
        with io.open(out(name), "w", encoding="ascii", newline="\n") as f:
            f.write(text)


if __name__ == "__main__":
    gen_toons()
    gen_hud()
    gen_icon()
    gen_shaders()
    print("ok")
