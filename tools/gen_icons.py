#!/usr/bin/env python3
"""アプリアイコンと OGP 画像をドット絵から生成する。

    python3 tools/gen_icons.py   ->  web/icons/*.png
ウリボーのドット絵・色は src/core/art.cpp と同じもの。
"""
from pathlib import Path
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "web/icons"
PAL = [(255, 255, 255), (240, 208, 152), (160, 100, 58), (58, 34, 18), (244, 160, 168)]
BG = (20, 24, 36)
SKY = (196, 219, 246)

URIBO = [
    "....................",
    ".............3......",
    ".............33.....",
    "....333333333.33....",
    ".3.311111111232233..",
    "3.3222222222222303..",
    "3311111111112222243.",
    ".322222222222222243.",
    "..31111111112222233.",
    "...32222222223333...",
    "....323333323.......",
    "....33.....33.......",
    "....33.....33.......",
]


def sprite(rows, scale):
    w, h = len(rows[0]), len(rows)
    im = Image.new("RGBA", (w * scale, h * scale), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    for y, r in enumerate(rows):
        for x, c in enumerate(r):
            if c in "01234":
                d.rectangle([x * scale, y * scale, (x + 1) * scale - 1, (y + 1) * scale - 1], PAL[int(c)])
    return im


def icon(size):
    im = Image.new("RGB", (size, size), SKY)
    s = max(1, int(size * 0.72) // 20)
    sp = sprite(URIBO, s)
    im.paste(sp, ((size - sp.width) // 2, (size - sp.height) // 2 + s), sp)
    return im


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    for n in (180, 192, 512):
        icon(n).save(OUT / f"icon-{n}.png")
    og = Image.new("RGB", (1200, 630), BG)
    lcd = Image.new("RGB", (720, 480), SKY)
    sp = sprite(URIBO, 20)
    lcd.paste(sp, ((720 - sp.width) // 2, (480 - sp.height) // 2), sp)
    og.paste(lcd, (240, 75))
    og.save(OUT / "ogp.png")
    print("icons ->", OUT.relative_to(ROOT))


if __name__ == "__main__":
    main()
