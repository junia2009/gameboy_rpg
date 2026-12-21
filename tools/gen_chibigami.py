#!/usr/bin/env python3
"""assets/chibigami.txt から src/carts/rpg/chibigami_art.inc をつくる。
   --preview out.png で 一覧の画像も出せる (Pillow が必要)。"""
import sys, pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = ROOT / "assets" / "chibigami.txt"
OUT = ROOT / "src" / "carts" / "rpg" / "chibigami_art.inc"


def load():
    mons, cur = [], None
    for line in SRC.read_text(encoding="utf-8").splitlines():
        if not line or line.startswith("#"):
            continue
        if line.startswith("@"):
            cur = {"name": line[1:], "pal": {}, "rows": []}
            mons.append(cur)
        elif line.startswith("pal "):
            for kv in line[4:].split():
                k, v = kv.split("=")
                cur["pal"][k] = v
        else:
            row = line if len(line) == 32 else line + line[::-1]
            assert len(row) == 32, (cur["name"], line)
            cur["rows"].append(row)
    for m in mons:
        assert len(m["rows"]) == 32, (m["name"], len(m["rows"]))
    return mons


def emit(mons):
    out = ["// tools/gen_chibigami.py が assets/chibigami.txt から つくったファイル。手で書きかえない。"]
    for m in mons:
        pal = ["kClear"] * 16
        for k, v in m["pal"].items():
            pal[int(k, 16)] = f"hex(0x{v})"
        out.append(f"// {m['name']}")
        out.append("{{" + ", ".join(pal) + "},")
        out.append(" {" + ",\n  ".join(f'"{r}"' for r in m["rows"]) + "}},")
    OUT.write_text("\n".join(out) + "\n", encoding="utf-8")


def preview(mons, path):
    from PIL import Image
    s = 6
    img = Image.new("RGB", (len(mons) * 34 * s, 34 * s), (90, 140, 90))
    for i, m in enumerate(mons):
        for y, row in enumerate(m["rows"]):
            for x, ch in enumerate(row):
                if ch == ".":
                    continue
                c = m["pal"][ch]
                rgb = tuple(int(c[j:j + 2], 16) for j in (0, 2, 4))
                for dy in range(s):
                    for dx in range(s):
                        img.putpixel(((i * 34 + 1 + x) * s + dx, (1 + y) * s + dy), rgb)
    img.save(path)


if __name__ == "__main__":
    mons = load()
    emit(mons)
    if len(sys.argv) > 2 and sys.argv[1] == "--preview":
        preview(mons, sys.argv[2])
    print(f"{len(mons)} chibigami -> {OUT.relative_to(ROOT)}")
