"""雰囲気に合わせた UI 素材を手続き生成する（Pillow のみ。乱数は固定シードなので毎回同じ絵になる）。

    python -I Tools/gen_ui.py            Assets/Textures/UI/ と Assets/Textures/Table/ に書き出す
    python -I Tools/gen_ui.py --preview  Tools/raw/preview.png に一覧も出す

方針（「夜更けの占い師の小部屋」）:
  - 均一な角丸・単色・左右対称を避ける。輪郭は手で切ったように揺らし、角ごとに飾りを変える
  - 古紙はシミ・焼け・ムラ、金はかすれと太さのムラ。純白・純黒・高彩度は使わない
  - 傾き（±1〜3°）は画像に焼き込む。エンジン側では回さずに済む
  - 文字は焼き込まない（ゲーム内でエンジンのフォントで書く）
"""

from __future__ import annotations

import math
import random
import sys
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parent.parent
UI_DIR = ROOT / "Assets" / "Textures" / "UI"
TABLE_DIR = ROOT / "Assets" / "Textures" / "Table"
RAW_DIR = ROOT / "Tools" / "raw"

# 色（sRGB, 0-255）。画像はそのまま sRGB で保存する
PAPER = (230, 204, 158)
PAPER_DARK = (146, 100, 56)
INK = (58, 34, 30)
GOLD_HI = (238, 205, 130)
GOLD_MID = (186, 142, 72)
GOLD_LO = (104, 72, 36)
INDIGO = (30, 28, 58)
WINE = (92, 22, 34)
VELVET = (74, 20, 30)


# ---------------------------------------------------------------------------
# 基本の道具
# ---------------------------------------------------------------------------
def noise(w: int, h: int, cell: int, rng: random.Random, wrap: bool = False) -> Image.Image:
    """値ノイズ（L）。cell が大きいほどゆるやかに変わる。wrap なら上下左右がつながる。"""
    sw, sh = max(2, w // cell), max(2, h // cell)
    small = Image.new("L", (sw, sh))
    small.putdata([rng.randrange(256) for _ in range(sw * sh)])
    if not wrap:
        return small.resize((w, h), Image.BICUBIC)
    tiled = Image.new("L", (sw * 3, sh * 3))
    for y in range(3):
        for x in range(3):
            tiled.paste(small, (x * sw, y * sh))
    big = tiled.resize((w * 3, h * 3), Image.BICUBIC)
    return big.crop((w, h, w * 2, h * 2))


def fbm(w: int, h: int, rng: random.Random, cells=(64, 24, 8, 3), weights=(0.5, 0.28, 0.15, 0.07), wrap=False) -> Image.Image:
    """何段かのノイズを重ねた雲模様（L）。"""
    acc = Image.new("L", (w, h), 0)
    total = 0.0
    for c, wt in zip(cells, weights):
        layer = noise(w, h, c, rng, wrap)
        total += wt
        acc = Image.blend(acc, layer, wt / total)
    return acc


def smooth_offsets(n: int, amp: float, rng: random.Random, period: int = 9) -> list[float]:
    """閉じた輪郭用の、なめらかに揺れる 1 次元の値（周期的）。"""
    keys = [rng.uniform(-amp, amp) for _ in range(max(3, n // period))]
    out = []
    for i in range(n):
        t = i / n * len(keys)
        k = int(t)
        f = t - k
        a, b = keys[k % len(keys)], keys[(k + 1) % len(keys)]
        f = f * f * (3 - 2 * f)
        out.append(a + (b - a) * f)
    return out


def wobbly_poly(points: list[tuple[float, float]], amp: float, rng: random.Random, step: float = 5.0) -> list[tuple[float, float]]:
    """多角形の辺を細かく分けて、法線方向に揺らす（手で切った紙の縁）。"""
    dense: list[tuple[float, float, float, float]] = []
    for i, (x0, y0) in enumerate(points):
        x1, y1 = points[(i + 1) % len(points)]
        length = math.hypot(x1 - x0, y1 - y0)
        n = max(1, int(length / step))
        nx, ny = (y1 - y0) / length, -(x1 - x0) / length
        for j in range(n):
            t = j / n
            dense.append((x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, nx, ny))
    offs = smooth_offsets(len(dense), amp, rng)
    jitter = [rng.uniform(-amp * 0.25, amp * 0.25) for _ in dense]
    return [(x + nx * (o + j), y + ny * (o + j)) for (x, y, nx, ny), o, j in zip(dense, offs, jitter)]


def mask_from_poly(size: tuple[int, int], poly, blur: float = 0.8) -> Image.Image:
    # 4 倍で描いて縮め、縁のギザギザを消す
    s = 4
    big = Image.new("L", (size[0] * s, size[1] * s), 0)
    ImageDraw.Draw(big).polygon([(x * s, y * s) for x, y in poly], fill=255)
    m = big.resize(size, Image.LANCZOS)
    return m.filter(ImageFilter.GaussianBlur(blur)) if blur else m


def colorize(gray: Image.Image, dark, light) -> Image.Image:
    """L 画像を 2 色のあいだで塗る。"""
    lut = []
    for ch in range(3):
        lut += [int(dark[ch] + (light[ch] - dark[ch]) * i / 255) for i in range(256)]
    return Image.merge("RGB", [gray] * 3).point(lut)


def inner_distance(mask: Image.Image, radius: int) -> Image.Image:
    """縁からの近さ（縁で 255、内側 radius px で 0）。焼けや影に使う。"""
    inv = ImageChops.invert(mask.point(lambda v: 255 if v > 127 else 0))
    spread = inv.filter(ImageFilter.GaussianBlur(radius))
    return ImageChops.multiply(spread.point(lambda v: min(255, v * 2)), mask)


def rotate_rgba(img: Image.Image, deg: float) -> Image.Image:
    return img.rotate(deg, resample=Image.BICUBIC, expand=True)


def pad(img: Image.Image, margin: int) -> Image.Image:
    out = Image.new("RGBA", (img.width + margin * 2, img.height + margin * 2), (0, 0, 0, 0))
    out.paste(img, (margin, margin))
    return out


def drop_shadow(img: Image.Image, offset=(3, 6), blur=7, alpha=0.55) -> Image.Image:
    """紙が少し浮いて見えるように、ぼかした影を敷く（影は暖色寄りの黒）。"""
    a = img.getchannel("A")
    shadow = Image.new("RGBA", img.size, (20, 10, 14, 0))
    shadow.putalpha(a.point(lambda v: int(v * alpha)).filter(ImageFilter.GaussianBlur(blur)))
    base = Image.new("RGBA", img.size, (0, 0, 0, 0))
    base.alpha_composite(shadow, offset)
    base.alpha_composite(img)
    return base


# ---------------------------------------------------------------------------
# 紙と金
# ---------------------------------------------------------------------------
def parchment(size: tuple[int, int], poly, rng: random.Random, tint=PAPER, burn=26, stains=4) -> Image.Image:
    """不定形の古紙（RGBA）。"""
    w, h = size
    mask = mask_from_poly(size, poly)
    clouds = fbm(w, h, rng)
    paper = colorize(clouds, tuple(int(c * 0.78) for c in tint), tint)
    # 繊維っぽい細かいざらつき
    grain = Image.effect_noise((w, h), 28).filter(ImageFilter.GaussianBlur(0.6))
    paper = ImageChops.multiply(paper, colorize(grain, (205, 200, 192), (255, 255, 255)))
    # シミ: 濃いめの楕円をぼかして重ねる（縁が少し濃い輪じみも）
    for _ in range(stains):
        sm = Image.new("L", size, 0)
        d = ImageDraw.Draw(sm)
        cx, cy = rng.uniform(0, w), rng.uniform(0, h)
        r = rng.uniform(min(w, h) * 0.06, min(w, h) * 0.22)
        d.ellipse((cx - r, cy - r * rng.uniform(0.6, 1.0), cx + r, cy + r), fill=rng.randint(40, 80))
        sm = sm.filter(ImageFilter.GaussianBlur(r * 0.35))
        ring = sm.filter(ImageFilter.FIND_EDGES).filter(ImageFilter.GaussianBlur(2)).point(lambda v: min(255, v * 6))
        paper = Image.composite(colorize(clouds, PAPER_DARK, tint), paper, ImageChops.add(sm, ring))
    # 縁の焼け
    edge = inner_distance(mask, burn)
    edge = ImageChops.multiply(edge, fbm(w, h, rng, cells=(30, 10, 4), weights=(0.5, 0.3, 0.2)).point(lambda v: min(255, v + 90)))
    paper = Image.composite(colorize(clouds, (70, 40, 24), PAPER_DARK), paper, edge)
    out = paper.convert("RGBA")
    out.putalpha(mask)
    return out


def gold_layer(size: tuple[int, int], rng: random.Random) -> Image.Image:
    """金箔の色（ムラのあるグラデーション）。"""
    w, h = size
    g = fbm(w, h, rng, cells=(40, 14, 5), weights=(0.55, 0.3, 0.15))
    # 斜めの光
    ramp = Image.linear_gradient("L").rotate(rng.uniform(25, 55), expand=False).resize(size)
    g = Image.blend(g, ramp, 0.45)
    lut = []
    for ch in range(3):
        for i in range(256):
            t = i / 255
            if t < 0.5:
                v = GOLD_LO[ch] + (GOLD_MID[ch] - GOLD_LO[ch]) * (t / 0.5)
            else:
                v = GOLD_MID[ch] + (GOLD_HI[ch] - GOLD_MID[ch]) * ((t - 0.5) / 0.5)
            lut.append(int(v))
    return Image.merge("RGB", [g] * 3).point(lut)


def worn(mask: Image.Image, rng: random.Random, amount: float = 0.18) -> Image.Image:
    """線をところどころかすれさせる。"""
    w, h = mask.size
    # 大きなムラで「どこが擦れるか」を決め、その中だけ細かく欠く（全体に均一な点々にしない）
    region = noise(w, h, 18, rng)
    fine = noise(w, h, 2, rng)
    holes = ImageChops.add(fine, region.point(lambda v: 0 if v > 170 else 140))
    holes = holes.point(lambda v: 0 if v < 255 * amount * 1.4 else 255).filter(ImageFilter.GaussianBlur(0.6))
    return ImageChops.multiply(mask, holes)


def stroke_mask(size, draw_fn, scale: int = 4) -> Image.Image:
    """draw_fn(draw, s) で 4 倍の大きさに描いて縮めた線のマスク。"""
    big = Image.new("L", (size[0] * scale, size[1] * scale), 0)
    draw_fn(ImageDraw.Draw(big), scale)
    return big.resize(size, Image.LANCZOS)


def apply_gold(img: Image.Image, mask: Image.Image, rng: random.Random, emboss: bool = True) -> Image.Image:
    """mask の形に金を載せる（下に薄い影を付け、少し盛り上がって見せる）。"""
    gold = gold_layer(img.size, rng).convert("RGBA")
    if emboss:
        sh = Image.new("RGBA", img.size, (40, 22, 12, 0))
        sh.putalpha(mask.filter(ImageFilter.GaussianBlur(1.2)).point(lambda v: int(v * 0.6)))
        img.alpha_composite(sh, (1, 2))
    gold.putalpha(ImageChops.multiply(mask, img.getchannel("A")))
    img.alpha_composite(gold)
    return img


def uneven_polyline(d: ImageDraw.ImageDraw, pts, base_w: float, rng: random.Random, s: int) -> None:
    """太さにムラのある線（細かい区間ごとに太さを変える）。"""
    widths = smooth_offsets(len(pts), base_w * 0.45, rng, period=6)
    for i in range(len(pts) - 1):
        wdt = max(1, int((base_w + widths[i]) * s))
        d.line([(pts[i][0] * s, pts[i][1] * s), (pts[i + 1][0] * s, pts[i + 1][1] * s)], fill=255, width=wdt)
        d.ellipse((pts[i][0] * s - wdt / 2, pts[i][1] * s - wdt / 2, pts[i][0] * s + wdt / 2, pts[i][1] * s + wdt / 2), fill=255)


def inset_poly(poly, cx, cy, k):
    return [(cx + (x - cx) * k, cy + (y - cy) * k) for x, y in poly]


# ---------------------------------------------------------------------------
# 飾り
# ---------------------------------------------------------------------------
def curl(d, cx, cy, r, turns, start, direction, s, width):
    """渦巻き（隅飾り）。"""
    pts = []
    n = int(60 * turns)
    for i in range(n + 1):
        t = i / n
        a = start + direction * t * turns * 2 * math.pi
        rr = r * (1 - 0.82 * t)
        pts.append(((cx + math.cos(a) * rr) * s, (cy + math.sin(a) * rr) * s))
    d.line(pts, fill=255, width=int(width * s), joint="curve")


def star(d, cx, cy, r_out, r_in, points, rot, s):
    pts = []
    for i in range(points * 2):
        r = r_out if i % 2 == 0 else r_in
        a = rot + i * math.pi / points
        pts.append(((cx + math.cos(a) * r) * s, (cy + math.sin(a) * r) * s))
    d.polygon(pts, fill=255)


def crescent(d, cx, cy, r, s, phase=0.42, tilt=-0.5):
    """三日月（大きい円から少しずらした円を抜く）。"""
    big = Image.new("L", d.im.size, 0)
    bd = ImageDraw.Draw(big)
    bd.ellipse(((cx - r) * s, (cy - r) * s, (cx + r) * s, (cy + r) * s), fill=255)
    ox, oy = math.cos(tilt) * r * phase, math.sin(tilt) * r * phase
    bd.ellipse(((cx - r * 0.9 + ox) * s, (cy - r * 0.9 + oy) * s, (cx + r * 0.9 + ox) * s, (cy + r * 0.9 + oy) * s), fill=0)
    d.bitmap((0, 0), big, fill=255)


def corner_ornaments(size, poly_box, rng, s_width=2.2) -> Image.Image:
    """四隅にそれぞれ違う飾りを描いたマスク。"""
    x0, y0, x1, y1 = poly_box
    kinds = ["curl", "diamond", "leaf", "dots"]
    rng.shuffle(kinds)
    corners = [(x0, y0, 1, 1), (x1, y0, -1, 1), (x1, y1, -1, -1), (x0, y1, 1, -1)]

    def draw(d, s):
        for (cx, cy, sx, sy), kind in zip(corners, kinds):
            if kind == "curl":
                curl(d, cx + sx * 16, cy + sy * 16, 12, 1.3, math.atan2(-sy, -sx), sx * sy, s, s_width)
            elif kind == "diamond":
                r = rng.uniform(6, 9)
                px, py = cx + sx * 13, cy + sy * 13
                d.polygon([((px) * s, (py - r) * s), ((px + r * 0.7) * s, py * s), (px * s, (py + r) * s), ((px - r * 0.7) * s, py * s)], fill=255)
                d.line([((cx + sx * 26) * s, (cy + sy * 4) * s), ((cx + sx * 48) * s, (cy + sy * 4) * s)], fill=255, width=int(1.4 * s))
            elif kind == "leaf":
                for k in range(3):
                    a = math.atan2(sy, sx) + (k - 1) * 0.55
                    lx, ly = cx + sx * 10 + math.cos(a) * 12, cy + sy * 10 + math.sin(a) * 12
                    d.ellipse(((lx - 5) * s, (ly - 2.6) * s, (lx + 5) * s, (ly + 2.6) * s), fill=255)
            else:
                for k in range(4):
                    r = 2.6 - k * 0.5
                    px, py = cx + sx * (10 + k * 9), cy + sy * 9
                    d.ellipse(((px - r) * s, (py - r) * s, (px + r) * s, (py + r) * s), fill=255)
    return stroke_mask(size, draw)


def gold_frame(img: Image.Image, poly_outer, inset: float, rng: random.Random, double: bool = True, ornaments: bool = True) -> Image.Image:
    """紙の縁の少し内側に、揺れた金の線（二重線＋四隅の飾り）を入れる。"""
    w, h = img.size
    xs = [p[0] for p in poly_outer]
    ys = [p[1] for p in poly_outer]
    cx, cy = (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2
    kx = 1 - inset * 2 / (max(xs) - min(xs))
    ky = 1 - inset * 2 / (max(ys) - min(ys))
    line = [(cx + (x - cx) * kx, cy + (y - cy) * ky) for x, y in poly_outer]
    line = wobbly_poly(line, 0.9, rng, step=6)

    def draw(d, s):
        uneven_polyline(d, line + line[:1], 2.4, rng, s)
        if double:
            k2 = 1 - 7 / ((max(xs) - min(xs)) / 2)
            inner = [(cx + (x - cx) * k2, cy + (y - cy) * k2) for x, y in line]
            uneven_polyline(d, inner + inner[:1], 0.9, rng, s)

    mask = stroke_mask((w, h), draw)
    if ornaments:
        lx = [p[0] for p in line]
        ly = [p[1] for p in line]
        mask = ImageChops.lighter(mask, corner_ornaments((w, h), (min(lx) + 4, min(ly) + 4, max(lx) - 4, max(ly) - 4), rng))
    return apply_gold(img, worn(mask, rng, 0.16), rng)


# ---------------------------------------------------------------------------
# 個々の素材
# ---------------------------------------------------------------------------
def make_panel(name: str, w: int, h: int, seed: int, tilt: float, notch: bool = False) -> Image.Image:
    """結果やタイトルを載せる古紙のパネル。"""
    rng = random.Random(seed)
    m = 14
    pts = [(m + rng.uniform(-3, 3), m + rng.uniform(-2, 4)), (w - m + rng.uniform(-3, 3), m + rng.uniform(-4, 2)),
           (w - m + rng.uniform(-2, 3), h - m + rng.uniform(-3, 3)), (m + rng.uniform(-3, 2), h - m + rng.uniform(-2, 3))]
    if notch:  # 右下の角を斜めに切り落とす
        x, y = pts[2]
        pts[2:3] = [(x, y - 34), (x - 40, y)]
    poly = wobbly_poly(pts, 2.2, rng)
    img = parchment((w, h), poly, rng, stains=5)
    img = gold_frame(img, pts, 12, rng)
    return rotate_rgba(drop_shadow(pad(img, 12)), tilt)


def make_spread_charm(kind: str, seed: int) -> Image.Image:
    """スプレッド選択の札。形・大きさ・意匠を 1 枚ずつ変える。"""
    rng = random.Random(seed)
    if kind == "oracle":  # 月: 細長く、上が山形
        w, h = 190, 300
        pts = [(16, 64), (w / 2 + 4, 14), (w - 16, 60), (w - 14, h - 18), (18, h - 14)]
        tilt = -2.6
    elif kind == "three":  # 三つ星: 幅広で、下が燕尾
        w, h = 236, 268
        pts = [(14, 18), (w - 16, 14), (w - 12, h - 52), (w * 0.5 + 6, h - 16), (16, h - 46)]
        tilt = 1.4
    else:  # 十字: 角を落とした古いカード型
        w, h = 214, 318
        c = 30
        pts = [(16 + c, 16), (w - 16 - c + 6, 14), (w - 14, 16 + c), (w - 16, h - 16 - c), (w - 16 - c, h - 14),
               (16 + c - 4, h - 16), (16, h - 16 - c), (14, 16 + c + 4)]
        tilt = -0.8
    poly = wobbly_poly(pts, 2.0, rng)
    img = parchment((w, h), poly, rng, tint=(214, 194, 156), stains=3, burn=22)
    img = gold_frame(img, pts, 11, rng, ornaments=False)

    cx, cy = w / 2 + rng.uniform(-3, 3), h * 0.42

    def emblem(d, s):
        if kind == "oracle":
            crescent(d, cx, cy, 40, s)
            for k in range(5):
                a = -2.4 + k * 0.42
                star(d, cx + math.cos(a) * 64, cy + math.sin(a) * 64, 3.6, 1.4, 4, a, s)
        elif kind == "three":
            for k, (dx, dy, r) in enumerate([(-58, 18, 17), (0, -16, 24), (56, 14, 15)]):
                star(d, cx + dx, cy + dy, r, r * 0.38, 8 if k == 1 else 6, rng.uniform(0, 1), s)
            d.arc(((cx - 80) * s, (cy - 60) * s, (cx + 80) * s, (cy + 90) * s), 200, 340, fill=255, width=int(1.6 * s))
        else:
            arm, thick = 52, 9
            d.rectangle(((cx - thick) * s, (cy - arm) * s, (cx + thick) * s, (cy + arm + 26) * s), fill=255)
            d.rectangle(((cx - arm + 6) * s, (cy - thick) * s, (cx + arm - 6) * s, (cy + thick) * s), fill=255)
            d.ellipse(((cx - 30) * s, (cy - 30) * s, (cx + 30) * s, (cy + 30) * s), outline=255, width=int(5 * s))

    mask = stroke_mask((w, h), emblem)
    img = apply_gold(img, worn(mask, rng, 0.07), rng)
    # 下のほうに、文字を置く場所の細い区切り線
    line_y = h * (0.76 if kind != "three" else 0.70)

    def rule(d, s):
        pts2 = [(w * 0.24 + i * (w * 0.52) / 20, line_y + math.sin(i * 0.9) * 0.8) for i in range(21)]
        uneven_polyline(d, pts2, 1.2, rng, s)
    img = apply_gold(img, worn(stroke_mask((w, h), rule), rng, 0.2), rng, emboss=False)
    return rotate_rgba(drop_shadow(pad(img, 12)), tilt)


def make_slip(kind: str, seed: int) -> Image.Image:
    """「ほかの占い」の短冊。札より小さく、形と意匠を 1 枚ずつ変える。"""
    rng = random.Random(seed)
    if kind == "twochoice":  # 上が二股に切れた短冊
        w, h, tilt = 146, 212, 3.2
        pts = [(12, 14), (w * 0.46, 26), (w - 14, 12), (w - 12, h - 14), (14, h - 12)]
    elif kind == "hexagram":  # 六角に近い古札
        w, h, tilt = 152, 206, -2.4
        pts = [(w / 2, 12), (w - 14, 46), (w - 13, h - 46), (w / 2 + 3, h - 12), (14, h - 44), (12, 48)]
    elif kind == "horseshoe":  # 下が丸い縦長
        w, h, tilt = 144, 216, 1.1
        pts = [(14, 14), (w - 14, 16)] + [(w / 2 + (w / 2 - 14) * math.cos(a), h - 70 + 56 * math.sin(a))
                                           for a in [i * math.pi / 8 for i in range(0, 9)]] + [(14, 16)]
    else:  # horoscope: 角の欠けた正方に近い札
        w, h, tilt = 156, 208, -3.6
        pts = [(26, 12), (w - 14, 14), (w - 12, h - 26), (w - 30, h - 12), (12, h - 14), (13, 30)]
    poly = wobbly_poly(pts, 1.8, rng)
    img = parchment((w, h), poly, rng, tint=(208, 186, 148), stains=2, burn=20)
    img = gold_frame(img, pts, 9, rng, double=False, ornaments=False)
    cx, cy = w / 2 + rng.uniform(-2, 2), h * 0.4

    def emblem(d, s):
        if kind == "twochoice":
            d.line(((cx * s, (cy + 40) * s), (cx * s, (cy + 4) * s)), fill=255, width=int(3 * s))
            d.line(((cx * s, (cy + 4) * s), ((cx - 30) * s, (cy - 30) * s)), fill=255, width=int(3 * s))
            d.line(((cx * s, (cy + 4) * s), ((cx + 30) * s, (cy - 30) * s)), fill=255, width=int(3 * s))
            star(d, cx - 32, cy - 36, 7, 2.8, 5, 0.2, s)
            star(d, cx + 32, cy - 36, 7, 2.8, 5, 0.5, s)
        elif kind == "hexagram":
            r = 34
            for rot in (math.pi / 2, -math.pi / 2):
                tri = [((cx + r * math.cos(rot + k * 2 * math.pi / 3)) * s, (cy - r * math.sin(rot + k * 2 * math.pi / 3)) * s) for k in range(3)]
                d.line(tri + [tri[0]], fill=255, width=int(2.4 * s))
        elif kind == "horseshoe":
            for k in range(7):
                a = math.pi * (0.1 + 0.8 * k / 6)
                x, y = cx - 36 * math.cos(a), cy - 10 + 34 * math.sin(a)
                d.ellipse(((x - 5) * s, (y - 5) * s, (x + 5) * s, (y + 5) * s), fill=255)
        else:
            d.ellipse(((cx - 34) * s, (cy - 34) * s, (cx + 34) * s, (cy + 34) * s), outline=255, width=int(2.4 * s))
            for k in range(12):
                a = k * math.pi / 6
                d.line((((cx + 28 * math.cos(a)) * s, (cy + 28 * math.sin(a)) * s), ((cx + 40 * math.cos(a)) * s, (cy + 40 * math.sin(a)) * s)),
                       fill=255, width=int(2 * s))
            star(d, cx, cy, 9, 3.4, 8, 0.0, s)

    img = apply_gold(img, worn(stroke_mask((w, h), emblem), rng, 0.08), rng)
    return rotate_rgba(drop_shadow(pad(img, 10), offset=(2, 5), blur=5), tilt)


def make_chip(seed: int) -> Image.Image:
    """設定の選択肢の小さな札。縁飾りは付けず、細い金の縁だけ（小さくても紙の面が残るように）。"""
    rng = random.Random(seed)
    w, h = 132, 54
    pts = [(4, 5), (w - 6, 3), (w - 4, h - 5), (5, h - 4)]
    poly = wobbly_poly(pts, 1.0, rng)
    img = parchment((w, h), poly, rng, tint=(214, 192, 152), stains=1, burn=10)
    img = gold_frame(img, pts, 5, rng, double=False, ornaments=False)
    return drop_shadow(pad(img, 6), offset=(1, 3), blur=3, alpha=0.45)


def make_name_tag(seed: int) -> Image.Image:
    """紐で吊った小さな名札（ポジション名用）。紐は上にのびる。"""
    rng = random.Random(seed)
    w, h = 176, 120
    top = 52  # 紐の分
    pts = [(10, top + 6), (w - 34, top + 2), (w - 10, top + 30), (w - 32, h - 8), (12, h - 10)]
    poly = wobbly_poly(pts, 1.6, rng)
    img = parchment((w, h), poly, rng, tint=(210, 188, 148), stains=2, burn=16)
    # 穴と紐
    hx, hy = w - 34, top + 30
    hole = stroke_mask((w, h), lambda d, s: d.ellipse(((hx - 5) * s, (hy - 5) * s, (hx + 5) * s, (hy + 5) * s), fill=255))
    a = img.getchannel("A")
    img.putalpha(ImageChops.subtract(a, hole))

    def string(d, s):
        pts2 = []
        for i in range(31):
            t = i / 30
            x = hx + (rng.uniform(-0.4, 0.4)) + math.sin(t * 3.1) * 10 * (1 - t) - t * 26
            y = hy - t * (hy - 2)
            pts2.append((x * s, y * s))
        d.line(pts2, fill=255, width=int(2.2 * s), joint="curve")
    smask = stroke_mask((w, h), string)
    cord = Image.new("RGBA", (w, h), (118, 34, 40, 0))
    cord.putalpha(smask)
    img.alpha_composite(cord)
    img = gold_frame(img, pts, 7, rng, double=False, ornaments=False)
    return rotate_rgba(drop_shadow(pad(img, 8), offset=(2, 4), blur=4), rng.uniform(-3, 3))


def make_wax_seal(seed: int) -> Image.Image:
    """蝋の封印（ボタンの飾りや「もう一度」に）。"""
    rng = random.Random(seed)
    w = h = 120
    pts = []
    for i in range(40):
        a = i / 40 * 2 * math.pi
        r = 46 + rng.uniform(-4, 5) + (8 if rng.random() < 0.15 else 0)
        pts.append((w / 2 + math.cos(a) * r, h / 2 + math.sin(a) * r))
    mask = mask_from_poly((w, h), wobbly_poly(pts, 1.4, rng, step=3), blur=1.0)
    shade = fbm(w, h, rng, cells=(30, 10, 4), weights=(0.5, 0.3, 0.2))
    body = colorize(shade, (52, 10, 18), (132, 36, 44)).convert("RGBA")
    # 押し跡の輪とハイライト
    ring = stroke_mask((w, h), lambda d, s: d.ellipse((30 * s, 30 * s, 90 * s, 90 * s), outline=255, width=int(4 * s)))
    hl = Image.new("RGBA", (w, h), (255, 190, 170, 0))
    hl.putalpha(ring.filter(ImageFilter.GaussianBlur(1)).point(lambda v: v // 3))
    body.alpha_composite(hl, (-1, -1))
    dk = Image.new("RGBA", (w, h), (30, 4, 8, 0))
    dk.putalpha(ring.point(lambda v: v // 2))
    body.alpha_composite(dk, (1, 1))
    star_m = stroke_mask((w, h), lambda d, s: star(d, w / 2, h / 2, 16, 6, 8, 0.2, s))
    dk2 = Image.new("RGBA", (w, h), (36, 6, 10, 0))
    dk2.putalpha(star_m.point(lambda v: int(v * 0.7)))
    body.alpha_composite(dk2, (1, 1))
    body.putalpha(mask)
    return drop_shadow(pad(body, 8), offset=(2, 4), blur=4)


def make_vignette() -> Image.Image:
    """画面の周辺を落とす暗がり。中心から少し下・左にずらす（蝋燭の位置）。"""
    rng = random.Random(7)
    w, h = 640, 360
    cx, cy = w * 0.46, h * 0.56  # 光の中心は少し左下
    a = Image.new("L", (w, h))
    px = []
    for y in range(h):
        for x in range(w):
            d = math.hypot((x - cx) / (w * 0.62), (y - cy) / (h * 0.66))
            px.append(int(240 * min(1.0, max(0.0, (d - 0.38) / 0.62)) ** 1.5))
    a.putdata(px)
    a = ImageChops.multiply(a, fbm(w, h, rng, cells=(80, 30), weights=(0.6, 0.4)).point(lambda v: 150 + v * 105 // 255))
    out = Image.new("RGBA", (w, h), (10, 6, 14, 0))
    out.putalpha(a.filter(ImageFilter.GaussianBlur(6)))
    return out


def make_soft_dot(size=32, core=0.15) -> Image.Image:
    """埃の粒（加算合成で使う白い柔らかい点）。"""
    g = Image.radial_gradient("L").resize((size, size))
    a = g.point(lambda v: int(255 * max(0, 1 - v / 255) ** 2.2))
    out = Image.new("RGBA", (size, size), (255, 236, 200, 0))
    out.putalpha(a)
    return out


def make_smoke(seed: int) -> Image.Image:
    rng = random.Random(seed)
    w, h = 160, 220
    g = Image.radial_gradient("L").resize((w, h))
    a = g.point(lambda v: int(255 * max(0, 1 - v / 255) ** 1.6))
    a = ImageChops.multiply(a, fbm(w, h, rng, cells=(40, 16, 6), weights=(0.5, 0.3, 0.2)).point(lambda v: min(255, v * 3 // 2)))
    out = Image.new("RGBA", (w, h), (200, 190, 200, 0))
    out.putalpha(a.filter(ImageFilter.GaussianBlur(4)).point(lambda v: v * 2 // 3))
    return out


def make_spark(size: int = 64) -> Image.Image:
    """火花の粒子。白い芯から四方に細い光の筋（加算で金色に染めて使う）。"""
    c = size / 2
    img = Image.new("L", (size, size), 0)
    px = img.load()
    for y in range(size):
        for x in range(size):
            dx, dy = (x + 0.5 - c) / c, (y + 0.5 - c) / c
            r = math.hypot(dx, dy)
            core = max(0.0, 1.0 - r / 0.32) ** 2
            # 縦横の筋と、細い斜めの筋
            streak = max(0.0, 1.0 - abs(dx) * 14) * max(0.0, 1.0 - abs(dy)) + max(0.0, 1.0 - abs(dy) * 14) * max(0.0, 1.0 - abs(dx))
            diag = (max(0.0, 1.0 - abs(dx - dy) * 10) + max(0.0, 1.0 - abs(dx + dy) * 10)) * max(0.0, 1.0 - r) * 0.45
            px[x, y] = int(min(1.0, core + streak * 0.85 + diag) * 255)
    out = Image.new("RGBA", (size, size), (255, 255, 255, 0))
    out.putalpha(img)
    return out


def make_ember(size: int = 64) -> Image.Image:
    """火の粉・漂う光の粒子。やわらかく丸い光。"""
    c = size / 2
    img = Image.new("L", (size, size), 0)
    px = img.load()
    for y in range(size):
        for x in range(size):
            r = math.hypot(x + 0.5 - c, y + 0.5 - c) / c
            px[x, y] = int(max(0.0, 1.0 - r) ** 2.2 * 255)
    out = Image.new("RGBA", (size, size), (255, 255, 255, 0))
    out.putalpha(img)
    return out


def make_glint() -> Image.Image:
    """金の縁を流れる光（横長の柔らかい帯。少し斜め）。"""
    w, h = 96, 256
    g = Image.linear_gradient("L").rotate(90).resize((w, h))
    a = g.point(lambda v: int(255 * math.exp(-((v - 128) / 34) ** 2)))
    fade = Image.linear_gradient("L").resize((w, h)).point(lambda v: int(255 * math.sin(math.pi * v / 255) ** 1.5))
    a = ImageChops.multiply(a, fade)
    w, h = w + 80, h + 80  # 回したときに切れないよう余白を取る
    a = pad(Image.merge("RGBA", [a] * 4), 40).getchannel("A")
    out = Image.new("RGBA", (w, h), (255, 226, 160, 0))
    out.putalpha(a)
    return out.rotate(-18, resample=Image.BICUBIC, expand=True)


def make_card_back() -> Image.Image:
    """3D カードの裏面（RWS の表に合わせて、白っぽい余白＋墨紺の地＋金の月と太陽）。"""
    rng = random.Random(1909)
    w, h = 600, 1036
    img = Image.new("RGBA", (w, h))
    # 余白（カードの紙）
    paper = colorize(fbm(w, h, rng), (206, 192, 164), (236, 226, 204)).convert("RGBA")
    img.alpha_composite(paper)
    # 地
    m = 30
    field = colorize(fbm(w, h, rng, cells=(90, 30, 9, 3)), (20, 18, 42), (46, 40, 84)).convert("RGBA")
    fm = mask_from_poly((w, h), wobbly_poly([(m, m), (w - m, m), (w - m, h - m), (m, h - m)], 1.0, rng, step=8))
    field.putalpha(fm)
    img.alpha_composite(field)
    cx, cy = w / 2, h / 2

    def motif(d, s):
        # 細い枠
        d.rectangle(((m + 16) * s, (m + 16) * s, (w - m - 16) * s, (h - m - 16) * s), outline=255, width=int(3 * s))
        d.rectangle(((m + 26) * s, (m + 26) * s, (w - m - 26) * s, (h - m - 26) * s), outline=255, width=int(1.2 * s))
        # 中央の太陽（光線の長さを交互に）と、その中の三日月
        for i in range(24):
            a = i / 24 * 2 * math.pi
            r1, r2 = 92, 150 if i % 2 == 0 else 122
            d.line([((cx + math.cos(a) * r1) * s, (cy + math.sin(a) * r1) * s), ((cx + math.cos(a) * r2) * s, (cy + math.sin(a) * r2) * s)],
                   fill=255, width=int((4 if i % 2 == 0 else 2) * s))
        d.ellipse(((cx - 84) * s, (cy - 84) * s, (cx + 84) * s, (cy + 84) * s), outline=255, width=int(4 * s))
        crescent(d, cx, cy, 58, s, phase=0.4, tilt=-0.7)
        # 上下の小さな星座のような星（上下で配置をずらす。点対称にしない）
        for k in range(18):
            x = rng.uniform(m + 50, w - m - 50)
            y = rng.uniform(m + 50, cy - 190) if k % 2 == 0 else rng.uniform(cy + 190, h - m - 50)
            r = rng.uniform(2.5, 7)
            star(d, x, y, r, r * 0.4, 4 if r < 5 else 8, rng.uniform(0, 1), s)
        # 四隅の三日月
        for (px, py, t) in [(m + 60, m + 60, 0.6), (w - m - 60, m + 60, 2.2), (w - m - 60, h - m - 60, -2.4), (m + 60, h - m - 60, -0.9)]:
            crescent(d, px, py, 16, s, phase=0.45, tilt=t)

    mask = stroke_mask((w, h), motif, scale=2)
    img = apply_gold(img, worn(mask, rng, 0.1), rng)
    return img


def make_table() -> Image.Image:
    """卓のビロード（上下左右がつながる）。中央に向かって毛足が少し寝た明るい筋。"""
    rng = random.Random(42)
    w = h = 1024
    base = fbm(w, h, rng, cells=(160, 64, 20, 6), weights=(0.45, 0.3, 0.17, 0.08), wrap=True)
    img = colorize(base, (40, 10, 18), (104, 30, 42))
    # 毛足の方向のこすれ（横に長いノイズ）
    streak = noise(w // 8, h, 6, rng, wrap=True).resize((w, h), Image.BICUBIC)
    img = Image.blend(img, colorize(streak, (52, 14, 22), (120, 40, 52)), 0.22)
    grain = Image.effect_noise((w, h), 20).filter(ImageFilter.GaussianBlur(0.5))
    img = ImageChops.multiply(img, colorize(grain, (215, 210, 210), (255, 255, 255)))
    return img


# ---------------------------------------------------------------------------
def main() -> int:
    sys.stdout.reconfigure(encoding="utf-8")
    UI_DIR.mkdir(parents=True, exist_ok=True)
    TABLE_DIR.mkdir(parents=True, exist_ok=True)
    out: dict[str, Image.Image] = {
        "panel_result": make_panel("result", 420, 500, 11, tilt=1.6, notch=True),
        "panel_title": make_panel("title", 520, 200, 23, tilt=-2.2),
        "panel_small": make_panel("small", 300, 150, 37, tilt=2.8),
        "panel_options": make_panel("options", 720, 540, 47, tilt=-1.1),
        "chip": make_chip(53),
        "charm_oracle": make_spread_charm("oracle", 101),
        "charm_three": make_spread_charm("three", 202),
        "charm_celtic": make_spread_charm("celtic", 303),
        "slip_twochoice": make_slip("twochoice", 404),
        "slip_hexagram": make_slip("hexagram", 505),
        "slip_horseshoe": make_slip("horseshoe", 606),
        "slip_horoscope": make_slip("horoscope", 707),
        "name_tag_a": make_name_tag(5),
        "name_tag_b": make_name_tag(6),
        "name_tag_c": make_name_tag(9),
        "wax_seal": make_wax_seal(13),
        "vignette": make_vignette(),
        "dust": make_soft_dot(),
        "smoke": make_smoke(3),
        "glint": make_glint(),
        "spark": make_spark(),
        "ember": make_ember(),
    }
    for name, img in out.items():
        img.save(UI_DIR / f"{name}.png", optimize=True)
    make_card_back().convert("RGB").save(ROOT / "Assets" / "Textures" / "Cards" / "back.jpg", quality=90)
    make_table().save(TABLE_DIR / "velvet.jpg", quality=90)
    print(f"UI {len(out)} 枚、カード裏面、卓のビロードを書き出しました")

    if "--preview" in sys.argv:
        RAW_DIR.mkdir(parents=True, exist_ok=True)
        sheet = Image.new("RGBA", (1600, 1100), (24, 20, 34, 255))
        x = y = 16
        row_h = 0
        for name, img in out.items():
            im = img.copy()
            if name in ("dust", "glint", "smoke", "spark", "ember"):
                bg = Image.new("RGBA", im.size, (24, 20, 34, 255))
                bg.alpha_composite(im)
                im = bg
            if im.width > 560:
                im = im.resize((im.width // 2, im.height // 2))
            if x + im.width > sheet.width - 16:
                x, y = 16, y + row_h + 16
                row_h = 0
            sheet.alpha_composite(im, (x, y))
            x += im.width + 16
            row_h = max(row_h, im.height)
        back = Image.open(ROOT / "Assets" / "Textures" / "Cards" / "back.jpg").resize((150, 259)).convert("RGBA")
        table = Image.open(TABLE_DIR / "velvet.jpg").resize((256, 256)).convert("RGBA")
        sheet.alpha_composite(back, (sheet.width - 170, sheet.height - 280))
        sheet.alpha_composite(table, (sheet.width - 440, sheet.height - 280))
        sheet.save(RAW_DIR / "preview.png")
        print("preview:", RAW_DIR / "preview.png")
    return 0


if __name__ == "__main__":
    sys.exit(main())
