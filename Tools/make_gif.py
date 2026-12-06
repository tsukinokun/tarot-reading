"""Tools/capture_frames.ps1 で撮ったコマを、README 用のループする GIF にまとめる。

    python -I Tools/make_gif.py Logs/frames Docs/images/demo.gif --fps 12 --width 640

コマは横幅をそろえて縮め、全コマ共通の 256 色（ディザなし）に減らす。共通の色にすると、
コマごとに色が揺れてちらつくのを防げる。
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

from PIL import Image


def main() -> int:
    sys.stdout.reconfigure(encoding="utf-8")
    parser = argparse.ArgumentParser()
    parser.add_argument("frames", type=Path, help="frame_0000.png … のあるフォルダ")
    parser.add_argument("out", type=Path, help="書き出す GIF")
    parser.add_argument("--fps", type=float, default=12)
    parser.add_argument("--width", type=int, default=640)
    parser.add_argument("--colors", type=int, default=256)
    parser.add_argument("--skip", type=int, default=0, help="先頭から捨てるコマ数")
    parser.add_argument("--count", type=int, default=None, help="使うコマ数（省くと最後まで）")
    parser.add_argument("--hold", type=float, default=1.5, help="最後のコマで止める秒数")
    args = parser.parse_args()

    paths = sorted(args.frames.glob("frame_*.png"))[args.skip:][:args.count]
    if not paths:
        print(f"コマがない: {args.frames}")
        return 1

    frames: list[Image.Image] = []
    for path in paths:
        img = Image.open(path).convert("RGB")
        height = round(img.height * args.width / img.width)
        frames.append(img.resize((args.width, height), Image.LANCZOS))

    # 色の表は、全体から等間隔に選んだコマを縦に並べた 1 枚から作る。
    # 暗い背景と紙のなだらかさ（MEDIANCUT）と、札や封蝋の赤・金の鮮やかさ（MAXCOVERAGE）に半分ずつ色を割り当てる
    samples = frames[:: max(1, len(frames) // 12)]
    sheet = Image.new("RGB", (args.width, sum(f.height for f in samples)))
    y = 0
    for f in samples:
        sheet.paste(f, (0, y))
        y += f.height
    half = args.colors // 2
    colors: list[int] = []
    for method in (Image.Quantize.MEDIANCUT, Image.Quantize.MAXCOVERAGE):
        colors += sheet.quantize(colors=half, method=method).getpalette()[:half * 3]
    palette = Image.new("P", (1, 1))
    palette.putpalette(colors)
    quantized = [f.quantize(palette=palette, dither=Image.Dither.NONE) for f in frames]

    frame_ms = round(1000 / args.fps)
    durations = [frame_ms] * len(quantized)
    durations[-1] = max(frame_ms, round(args.hold * 1000))
    args.out.parent.mkdir(parents=True, exist_ok=True)
    quantized[0].save(args.out, save_all=True, append_images=quantized[1:], duration=durations,
                      loop=0, optimize=True, disposal=1)
    size_mb = args.out.stat().st_size / (1024 * 1024)
    print(f"{args.out}: {len(quantized)} コマ, {args.width}x{frames[0].height}, {size_mb:.1f} MB")
    return 0


if __name__ == "__main__":
    sys.exit(main())
