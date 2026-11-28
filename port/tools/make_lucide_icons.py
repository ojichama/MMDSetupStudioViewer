# Lucide のアイコン（SVG）を、ビューアが ImDrawList で描ける「折れ線の表」に変える。
#   python port/tools/make_lucide_icons.py
# 入力: port/third_party/lucide-1.72.0/icons/*.svg（公式の lucide-static 1.72.0 から取ったもの）
# 出力: port/viewer/lucide_icons.inc（C++ の表。手で直さない）
#
# SVG は 24×24 の枠に、太さ 2・端と角が丸い線で描かれている。塗りは無い。
# ここでは path / circle / line / rect / polyline / polygon / ellipse を、
# 曲線と弧を細かい点に分けた折れ線にする（閉じた形は closed）。
import math
import os
import re
import xml.etree.ElementTree as ET

here = os.path.dirname(os.path.abspath(__file__))
port = os.path.dirname(here)
src = os.path.join(port, 'third_party', 'lucide-1.72.0', 'icons')
out = os.path.join(port, 'viewer', 'lucide_icons.inc')

CURVE_STEPS = 10  # 3 次・2 次ベジェ 1 本あたりの分割


def arc_points(x1, y1, rx, ry, phi_deg, large, sweep, x2, y2):
    """SVG の弧（端点の形式）を点の列にする（始点は含めない）。"""
    if rx == 0 or ry == 0 or (x1 == x2 and y1 == y2):
        return [(x2, y2)]
    phi = math.radians(phi_deg)
    cp, sp = math.cos(phi), math.sin(phi)
    dx, dy = (x1 - x2) / 2.0, (y1 - y2) / 2.0
    x1p = cp * dx + sp * dy
    y1p = -sp * dx + cp * dy
    rx, ry = abs(rx), abs(ry)
    lam = (x1p * x1p) / (rx * rx) + (y1p * y1p) / (ry * ry)
    if lam > 1:
        s = math.sqrt(lam)
        rx, ry = rx * s, ry * s
    num = rx * rx * ry * ry - rx * rx * y1p * y1p - ry * ry * x1p * x1p
    den = rx * rx * y1p * y1p + ry * ry * x1p * x1p
    coef = math.sqrt(max(0.0, num / den)) if den != 0 else 0.0
    if large == sweep:
        coef = -coef
    cxp = coef * rx * y1p / ry
    cyp = -coef * ry * x1p / rx
    cx = cp * cxp - sp * cyp + (x1 + x2) / 2.0
    cy = sp * cxp + cp * cyp + (y1 + y2) / 2.0

    def angle(ux, uy, vx, vy):
        a = math.atan2(ux * vy - uy * vx, ux * vx + uy * vy)
        return a

    t1 = angle(1, 0, (x1p - cxp) / rx, (y1p - cyp) / ry)
    dt = angle((x1p - cxp) / rx, (y1p - cyp) / ry, (-x1p - cxp) / rx, (-y1p - cyp) / ry)
    if not sweep and dt > 0:
        dt -= 2 * math.pi
    elif sweep and dt < 0:
        dt += 2 * math.pi
    n = max(4, int(math.ceil(abs(dt) / math.radians(12))))
    pts = []
    for i in range(1, n + 1):
        t = t1 + dt * i / n
        ex, ey = rx * math.cos(t), ry * math.sin(t)
        pts.append((cp * ex - sp * ey + cx, sp * ex + cp * ey + cy))
    pts[-1] = (x2, y2)
    return pts


def cubic(p0, p1, p2, p3):
    pts = []
    for i in range(1, CURVE_STEPS + 1):
        t = i / CURVE_STEPS
        u = 1 - t
        pts.append((u * u * u * p0[0] + 3 * u * u * t * p1[0] + 3 * u * t * t * p2[0] + t * t * t * p3[0],
                    u * u * u * p0[1] + 3 * u * u * t * p1[1] + 3 * u * t * t * p2[1] + t * t * t * p3[1]))
    return pts


def quad(p0, p1, p2):
    pts = []
    for i in range(1, CURVE_STEPS + 1):
        t = i / CURVE_STEPS
        u = 1 - t
        pts.append((u * u * p0[0] + 2 * u * t * p1[0] + t * t * p2[0], u * u * p0[1] + 2 * u * t * p1[1] + t * t * p2[1]))
    return pts


TOKEN = re.compile(r'[MmLlHhVvCcSsQqTtAaZz]|[-+]?(?:\d*\.\d+|\d+\.?)(?:[eE][-+]?\d+)?')


def parse_path(d):
    """path の d を折れ線のリストにする。[(points, closed), ...]"""
    toks = TOKEN.findall(d)
    strokes = []
    i = 0
    cmd = None
    cur = (0.0, 0.0)
    start = (0.0, 0.0)
    pts = []
    last_ctrl = None  # S / T のための、直前の制御点
    last_cmd = None

    def num():
        nonlocal i
        v = float(toks[i])
        i += 1
        return v

    def flag():
        # 弧の旗（0/1）は "01" のように数字がくっつくことがある
        nonlocal i
        t = toks[i]
        if len(t) > 1 and t[0] in '01' and t[1] in '0123456789.':
            toks[i] = t[1:]
            return int(t[0])
        i += 1
        return int(float(t))

    def flush(closed=False):
        nonlocal pts
        if len(pts) >= 2:
            strokes.append((pts, closed))
        pts = []

    while i < len(toks):
        t = toks[i]
        if re.match(r'[A-Za-z]', t):
            cmd = t
            i += 1
            if cmd in 'Zz':
                if pts:
                    if pts[-1] != start:
                        pts.append(start)
                    flush(True)
                cur = start
                last_cmd = cmd
                continue
        rel = cmd.islower()
        c = cmd.upper()
        if c == 'M':
            flush()
            x, y = num(), num()
            if rel:
                x, y = cur[0] + x, cur[1] + y
            cur = start = (x, y)
            pts = [cur]
            cmd = 'l' if rel else 'L'  # 続く座標は線
            last_ctrl = None
        elif c == 'L':
            x, y = num(), num()
            if rel:
                x, y = cur[0] + x, cur[1] + y
            cur = (x, y)
            pts.append(cur)
            last_ctrl = None
        elif c == 'H':
            x = num()
            cur = (cur[0] + x if rel else x, cur[1])
            pts.append(cur)
            last_ctrl = None
        elif c == 'V':
            y = num()
            cur = (cur[0], cur[1] + y if rel else y)
            pts.append(cur)
            last_ctrl = None
        elif c == 'C':
            v = [num() for _ in range(6)]
            if rel:
                v = [v[k] + (cur[0] if k % 2 == 0 else cur[1]) for k in range(6)]
            p1, p2, p3 = (v[0], v[1]), (v[2], v[3]), (v[4], v[5])
            pts.extend(cubic(cur, p1, p2, p3))
            last_ctrl, cur = p2, p3
        elif c == 'S':
            v = [num() for _ in range(4)]
            if rel:
                v = [v[k] + (cur[0] if k % 2 == 0 else cur[1]) for k in range(4)]
            if last_cmd and last_cmd.upper() in 'CS' and last_ctrl:
                p1 = (2 * cur[0] - last_ctrl[0], 2 * cur[1] - last_ctrl[1])
            else:
                p1 = cur
            p2, p3 = (v[0], v[1]), (v[2], v[3])
            pts.extend(cubic(cur, p1, p2, p3))
            last_ctrl, cur = p2, p3
        elif c == 'Q':
            v = [num() for _ in range(4)]
            if rel:
                v = [v[k] + (cur[0] if k % 2 == 0 else cur[1]) for k in range(4)]
            p1, p2 = (v[0], v[1]), (v[2], v[3])
            pts.extend(quad(cur, p1, p2))
            last_ctrl, cur = p1, p2
        elif c == 'T':
            x, y = num(), num()
            if rel:
                x, y = cur[0] + x, cur[1] + y
            if last_cmd and last_cmd.upper() in 'QT' and last_ctrl:
                p1 = (2 * cur[0] - last_ctrl[0], 2 * cur[1] - last_ctrl[1])
            else:
                p1 = cur
            pts.extend(quad(cur, p1, (x, y)))
            last_ctrl, cur = p1, (x, y)
        elif c == 'A':
            rx, ry, rot = num(), num(), num()
            large, sweep = flag(), flag()
            x, y = num(), num()
            if rel:
                x, y = cur[0] + x, cur[1] + y
            pts.extend(arc_points(cur[0], cur[1], rx, ry, rot, large, sweep, x, y))
            cur = (x, y)
            last_ctrl = None
        else:
            raise ValueError('unknown command ' + cmd)
        last_cmd = cmd
    flush()
    return strokes


def ellipse(cx, cy, rx, ry):
    n = 32
    return [(cx + rx * math.cos(2 * math.pi * k / n), cy + ry * math.sin(2 * math.pi * k / n)) for k in range(n)]


def rect(x, y, w, h, rx, ry):
    if rx <= 0 and ry <= 0:
        return [(x, y), (x + w, y), (x + w, y + h), (x, y + h)]
    rx = min(rx or ry, w / 2)
    ry = min(ry or rx, h / 2)
    pts = []
    corners = [(x + w - rx, y + ry, -90), (x + w - rx, y + h - ry, 0), (x + rx, y + h - ry, 90), (x + rx, y + ry, 180)]
    for cx, cy, a0 in corners:
        for k in range(0, 7):
            a = math.radians(a0 + 90 * k / 6)
            pts.append((cx + rx * math.cos(a), cy + ry * math.sin(a)))
    return pts


def f(e, k, default=0.0):
    v = e.get(k)
    return float(v) if v is not None else default


def icon_strokes(path):
    root = ET.parse(path).getroot()
    strokes = []
    for e in root.iter():
        tag = e.tag.split('}')[-1]
        if tag == 'path':
            strokes += parse_path(e.get('d', ''))
        elif tag == 'circle':
            strokes.append((ellipse(f(e, 'cx'), f(e, 'cy'), f(e, 'r'), f(e, 'r')), True))
        elif tag == 'ellipse':
            strokes.append((ellipse(f(e, 'cx'), f(e, 'cy'), f(e, 'rx'), f(e, 'ry')), True))
        elif tag == 'line':
            strokes.append(([(f(e, 'x1'), f(e, 'y1')), (f(e, 'x2'), f(e, 'y2'))], False))
        elif tag == 'rect':
            rx = f(e, 'rx', 0.0)
            ry = f(e, 'ry', rx)
            strokes.append((rect(f(e, 'x'), f(e, 'y'), f(e, 'width'), f(e, 'height'), rx, ry), True))
        elif tag in ('polyline', 'polygon'):
            nums = [float(v) for v in re.findall(r'[-+]?(?:\d*\.\d+|\d+\.?)', e.get('points', ''))]
            strokes.append(([(nums[k], nums[k + 1]) for k in range(0, len(nums) - 1, 2)], tag == 'polygon'))
    # 同じ点が続くと太い線のつなぎ目が乱れるので除く
    cleaned = []
    for pts, closed in strokes:
        q = []
        for p in pts:
            if not q or abs(q[-1][0] - p[0]) > 1e-4 or abs(q[-1][1] - p[1]) > 1e-4:
                q.append(p)
        if closed and len(q) > 2 and abs(q[0][0] - q[-1][0]) < 1e-4 and abs(q[0][1] - q[-1][1]) < 1e-4:
            q.pop()
        if len(q) >= 2:
            cleaned.append((q, closed))
    return cleaned


def ident(name):
    return 'k' + ''.join(part.capitalize() for part in name.split('-'))


names = sorted(n[:-4] for n in os.listdir(src) if n.endswith('.svg'))
lines = ['// 自動生成（port/tools/make_lucide_icons.py）。手で直さない。',
         '// 元: Lucide 1.72.0（ISC License、port/third_party/lucide-1.72.0/LICENSE）。',
         '// 座標は 24×24 の枠。線の太さは 2、端と角は丸い。', '']
point_rows = []
stroke_rows = []
icon_rows = []
for name in names:
    first_stroke = len(stroke_rows)
    for pts, closed in icon_strokes(os.path.join(src, name + '.svg')):
        stroke_rows.append('    {%d, %d, %s},' % (len(point_rows), len(pts), 'true' if closed else 'false'))
        for x, y in pts:
            point_rows.append('    {%.3ff, %.3ff},' % (x, y))
    icon_rows.append('    {"%s", %d, %d},' % (name, first_stroke, len(stroke_rows) - first_stroke))
lines.append('constexpr LucidePoint kLucidePoints[] = {')
lines += point_rows
lines.append('};')
lines.append('constexpr LucideStroke kLucideStrokes[] = {')
lines += stroke_rows
lines.append('};')
lines.append('constexpr LucideIcon kLucideIcons[] = {')
lines += icon_rows
lines.append('};')
with open(out, 'w', encoding='utf-8', newline='\n') as fp:
    fp.write('\n'.join(lines) + '\n')
print('icons=%d strokes=%d points=%d -> %s' % (len(names), len(stroke_rows), len(point_rows), out))
