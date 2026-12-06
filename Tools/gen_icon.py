"""exe とウィンドウのアイコン（Assets/Icon/App.ico）を描く。

    python -I Tools/gen_icon.py            アイコンを書き出す
    python -I Tools/gen_icon.py --preview  Tools/raw/icon_preview.png に各サイズを並べて書き出す

藍の札の上に金の三日月と星。縁は褪せた金。小さいサイズ（16〜32px）は線を太く・形を簡単にして潰れないようにする。
"""

from __future__ import annotations

import math
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "Assets" / "Icon" / "App.ico"
SIZES = [256, 128, 64, 48, 32, 24, 16]
SS = 4  # 書くときの拡大率（縮めて滑らかにする）

INDIGO_TOP = (34, 30, 74)
INDIGO_BOTTOM = (14, 12, 34)
GOLD = (222, 178, 92)
GOLD_DARK = (150, 104, 44)


def star(d: ImageDraw.ImageDraw, cx: float, cy: float, r_out: float, r_in: float, points: int, color) -> None:
    pts = []
    for i in range(points * 2):
        r = r_out if i % 2 == 0 else r_in
        a = -math.pi / 2 + i * math.pi / points
        pts.append((cx + math.cos(a) * r, cy + math.sin(a) * r))
    d.polygon(pts, fill=color)


def draw(size: int) -> Image.Image:
    small = size <= 32
    s = size * SS
    img = Image.new("RGBA", (s, s), (0, 0, 0, 0))

    # 札の形（少し縦長、角を丸める）。小さいサイズでは枠いっぱいに使う
    margin_x = s * (0.12 if not small else 0.08)
    margin_y = s * (0.04 if not small else 0.02)
    box = (margin_x, margin_y, s - margin_x, s - margin_y)
    radius = s * (0.08 if not small else 0.1)

    # 藍の縦のグラデーション
    grad = Image.new("RGBA", (s, s))
    gd = ImageDraw.Draw(grad)
    for y in range(s):
        t = y / (s - 1)
        c = tuple(int(INDIGO_TOP[k] * (1 - t) + INDIGO_BOTTOM[k] * t) for k in range(3))
        gd.line([(0, y), (s, y)], fill=c + (255,))
    mask = Image.new("L", (s, s), 0)
    ImageDraw.Draw(mask).rounded_rectangle(box, radius=radius, fill=255)
    img.paste(grad, (0, 0), mask)

    d = ImageDraw.Draw(img)
    # 褪せた金の縁（小さいほど太く）
    border = s * (0.035 if not small else 0.07)
    d.rounded_rectangle(box, radius=radius, outline=GOLD_DARK + (255,), width=int(border))
    if not small:
        inset = s * 0.065
        inner = (box[0] + inset, box[1] + inset, box[2] - inset, box[3] - inset)
        d.rounded_rectangle(inner, radius=radius * 0.6, outline=GOLD + (200,), width=int(s * 0.012))

    cx, cy = s / 2, s * 0.47
    # 三日月：金の円から、少しずらした藍の円を抜く
    r = s * (0.24 if not small else 0.3)
    moon = Image.new("L", (s, s), 0)
    md = ImageDraw.Draw(moon)
    md.ellipse((cx - r, cy - r, cx + r, cy + r), fill=255)
    off = r * 0.48
    md.ellipse((cx - r + off, cy - r - off * 0.35, cx + r + off, cy + r - off * 0.35), fill=0)
    gold_layer = Image.new("RGBA", (s, s), GOLD + (255,))
    img.paste(gold_layer, (0, 0), moon)

    # 星（小さいサイズは 1 つだけ大きく）
    if small:
        star(d, cx + r * 0.62, cy - r * 0.5, r * 0.42, r * 0.17, 4, GOLD + (255,))
    else:
        star(d, cx + r * 0.75, cy - r * 0.55, r * 0.3, r * 0.11, 4, GOLD + (255,))
        for k, (dx, dy, rr) in enumerate([(-0.9, -1.05, 0.09), (1.05, 0.55, 0.07), (-0.2, 1.25, 0.06), (0.95, -1.2, 0.05)]):
            star(d, cx + r * dx, cy + r * dy, r * rr * 1.6, r * rr * 0.6, 4, GOLD + (220,))
        # 下に細い金の線（札の名前の欄の名残）
        y = s * 0.84
        d.line([(s * 0.3, y), (s * 0.7, y)], fill=GOLD_DARK + (230,), width=int(s * 0.01))

    # ほのかな金の光（大きいサイズだけ）
    if not small:
        glow = Image.new("RGBA", (s, s), (0, 0, 0, 0))
        ImageDraw.Draw(glow).ellipse((cx - r * 1.5, cy - r * 1.5, cx + r * 1.5, cy + r * 1.5), fill=GOLD + (40,))
        glow = glow.filter(ImageFilter.GaussianBlur(s * 0.06))
        base = Image.new("RGBA", (s, s), (0, 0, 0, 0))
        base.paste(glow, (0, 0), mask)
        base.alpha_composite(img)
        img = base

    return img.resize((size, size), Image.LANCZOS)


def main() -> int:
    sys.stdout.reconfigure(encoding="utf-8")
    OUT.parent.mkdir(parents=True, exist_ok=True)
    images = [draw(size) for size in SIZES]
    images[0].save(OUT, format="ICO", sizes=[(s, s) for s in SIZES], append_images=images[1:])
    print(f"書き出しました: {OUT}")
    if "--preview" in sys.argv:
        sheet = Image.new("RGBA", (sum(SIZES) + 16 * (len(SIZES) + 1), 256 + 32), (60, 60, 64, 255))
        x = 16
        for im in images:
            sheet.alpha_composite(im, (x, 16))
            x += im.width + 16
        raw = ROOT / "Tools" / "raw"
        raw.mkdir(parents=True, exist_ok=True)
        sheet.save(raw / "icon_preview.png")
        print("preview:", raw / "icon_preview.png")
    return 0


if __name__ == "__main__":
    sys.exit(main())
