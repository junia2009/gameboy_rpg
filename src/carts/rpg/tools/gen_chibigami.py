#!/usr/bin/env python3
"""src/carts/rpg/assets/chibigami.txt から chibigami_art.inc / chibigami_back.inc をつくる。
   python3 src/carts/rpg/tools/gen_chibigami.py [--preview out.png]
   --preview で 一覧の画像も出せる (Pillow が必要)。"""
import sys, pathlib

CART = pathlib.Path(__file__).resolve().parent.parent   # src/carts/rpg
ROOT = CART.parent.parent.parent
# じゅんばん = SpeciesId の じゅんばん。手がき のあとに shape_chibigami.py の ぶん
SRCS = [CART / "assets" / "chibigami.txt", CART / "assets" / "chibigami_shapes.txt"]
OUT = CART / "chibigami_art.inc"
OUT_BACK = CART / "chibigami_back.inc"


def load():
    mons, cur = [], None
    lines = [l for src in SRCS if src.exists() for l in src.read_text(encoding="utf-8").splitlines()]
    for line in lines:
        if not line or line.startswith("#"):
            continue
        if line.startswith("@"):
            cur = {"name": line[1:], "pal": {}, "rows": [], "back": []}
            mons.append(cur)
        elif line.startswith("pal "):
            for kv in line[4:].split():
                k, v = kv.split("=")
                cur["pal"][k] = v
        elif line.startswith("back"):
            # back 7=2 a=2:0-24  … うしろすがたでは 7 を 2 に (a は 0〜24 ぎょうめだけ)
            for kv in line[4:].split():
                k, v = kv.split("=")
                lo, hi = 0, 31
                if ":" in v:
                    v, rng = v.split(":")
                    lo, hi = map(int, rng.split("-"))
                cur["back"].append((k, v, lo, hi))
        else:
            row = line if len(line) == 32 else line + line[::-1]
            assert len(row) == 32, (cur["name"], line)
            cur["rows"].append(row)
    for m in mons:
        assert len(m["rows"]) == 32, (m["name"], len(m["rows"]))
    return mons


def back_rows(m):
    """しょうめんの えから かおを ぬりつぶして うしろすがたを つくる。"""
    rows = []
    for y, row in enumerate(m["rows"]):
        r = list(row)
        for k, v, lo, hi in m["back"]:
            if lo <= y <= hi:
                r = [v if ch == k else ch for ch in r]
        rows.append("".join(r))
    return rows


def emit_one(path, mons, rows_of):
    out = ["// src/carts/rpg/tools/gen_chibigami.py が assets/chibigami.txt から つくったファイル。手で書きかえない。"]
    for m in mons:
        pal = ["kClear"] * 16
        for k, v in m["pal"].items():
            pal[int(k, 16)] = f"hex(0x{v})"
        out.append(f"// {m['name']}")
        out.append("{{" + ", ".join(pal) + "},")
        out.append(" {" + ",\n  ".join(f'"{r}"' for r in rows_of(m)) + "}},")
    path.write_text("\n".join(out) + "\n", encoding="utf-8")


def emit(mons):
    emit_one(OUT, mons, lambda m: m["rows"])
    emit_one(OUT_BACK, mons, back_rows)


def preview(mons, path, back=False):
    from PIL import Image
    s = 6
    cols = min(len(mons), 10)
    img = Image.new("RGB", (cols * 34 * s, ((len(mons) + cols - 1) // cols) * 34 * s), (90, 140, 90))
    for k, m in enumerate(mons):
        for y, row in enumerate(m["rows"] if not back else back_rows(m)):
            for x, ch in enumerate(row):
                if ch == ".":
                    continue
                c = m["pal"][ch]
                rgb = tuple(int(c[j:j + 2], 16) for j in (0, 2, 4))
                for dy in range(s):
                    for dx in range(s):
                        img.putpixel((((k % cols) * 34 + 1 + x) * s + dx, ((k // cols) * 34 + 1 + y) * s + dy), rgb)
    img.save(path)


if __name__ == "__main__":
    mons = load()
    emit(mons)
    if len(sys.argv) > 2 and sys.argv[1] == "--preview":
        preview(mons, sys.argv[2])
        preview(mons, sys.argv[2].replace(".png", "_back.png"), back=True)
    print(f"{len(mons)} chibigami -> {OUT.relative_to(ROOT)}")
