#!/usr/bin/env python3
"""美咲ゴシック (8x8) から C++ 用のフォントテーブルを生成するツール。

使い方:
    pip install pillow
    python3 tools/gen_font.py

出力: src/core/font_data.inc
  - 1文字 = 8バイト (1バイト = 1行, MSB が左端)
  - コードポイント昇順に並ぶので二分探索で引ける
  - ASCII は全角字形にマッピングして 8x8 で描く (ゲームボーイ風の等幅表示)
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
FONT = ROOT / "assets/fonts/misaki_gothic.ttf"
OUT = ROOT / "src/core/font_data.inc"

# 収録する文字 (ゲームボーイの RPG は基本かな表記なので漢字は最小限)
chars = set()
chars.update(chr(c) for c in range(0x3041, 0x3097))  # ひらがな
chars.update(chr(c) for c in range(0x30A1, 0x30FB))  # カタカナ
chars.update("ー、。「」『』・！？…～♪→←↑↓▲▼◆◇■□●○★☆×：／（）")
# 追加で使いたい漢字があればここに足す
chars.update("年月日時分火水木金土")

def to_fullwidth(ch: str) -> str:
    c = ord(ch)
    if ch == " ":
        return "\u3000"
    if 0x21 <= c <= 0x7E:
        return chr(c + 0xFEE0)
    return ch

font = ImageFont.truetype(str(FONT), 8)

def raster(ch: str):
    im = Image.new("1", (8, 8), 0)
    ImageDraw.Draw(im).text((0, 0), ch, font=font, fill=1)
    rows = []
    for y in range(8):
        b = 0
        for x in range(8):
            if im.getpixel((x, y)):
                b |= 0x80 >> x
        rows.append(b)
    return rows

entries = {}
for c in range(0x20, 0x7F):  # ASCII -> 全角字形
    entries[c] = raster(to_fullwidth(chr(c)))
for ch in chars:
    entries[ord(ch)] = raster(ch)

lines = [
    "// 自動生成ファイル: tools/gen_font.py で生成。手で編集しないこと。",
    "// 美咲フォント Copyright(C) 2002-2019 Num Kadoma (assets/fonts/misaki.txt)",
]
for cp in sorted(entries):
    rows = ", ".join(f"0x{b:02X}" for b in entries[cp])
    lines.append(f"{{0x{cp:04X}, {{{rows}}}}},")
OUT.write_text("\n".join(lines) + "\n", encoding="utf-8")
print(f"wrote {len(entries)} glyphs -> {OUT.relative_to(ROOT)}")
