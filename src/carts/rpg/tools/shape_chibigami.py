#!/usr/bin/env python3
"""かたち (だえん・たかっけい) を くみあわせて ちびがみの ドット絵を かく 下書きツール。
   python3 src/carts/rpg/tools/shape_chibigami.py   → assets/chibigami_shapes.txt
   そのあと gen_chibigami.py で .inc に する。

   1 ぴき = 1 つの かんすう。Canvas に かいて、さいごに outline() で ふちどりする。
   パレットの きまり (手がきの assets/chibigami.txt と おなじ):
     1 = ふちどり, 2 = からだ, 3 = かげ, 4 = ハイライト, 7 = め, 8 = めの ひかり, 9 = ほっぺ
"""
import math
import pathlib

CART = pathlib.Path(__file__).resolve().parent.parent
OUT = CART / "assets" / "chibigami_shapes.txt"


class Canvas:
    def __init__(self):
        self.px = [["."] * 32 for _ in range(32)]

    def set(self, x, y, c):
        x, y = int(x), int(y)
        if 0 <= x < 32 and 0 <= y < 32:
            self.px[y][x] = c

    def get(self, x, y):
        return self.px[y][x] if 0 <= x < 32 and 0 <= y < 32 else "."

    # だえん。shade = したみぎの かげの いろ、light = ひだりうえの ひかりの いろ
    def ell(self, cx, cy, rx, ry, c, shade=None, light=None, k=0.55, only=None):
        for y in range(32):
            for x in range(32):
                dx, dy = (x + 0.5 - cx) / rx, (y + 0.5 - cy) / ry
                if dx * dx + dy * dy > 1:
                    continue
                if only and self.px[y][x] not in only:
                    continue
                col = c
                if shade and dy * 0.85 + dx * 0.25 > k:
                    col = shade
                if light and dy * 0.8 + dx * 0.4 < -0.62:
                    col = light
                self.px[y][x] = col

    def poly(self, pts, c, only=None):
        n = len(pts)
        for y in range(32):
            for x in range(32):
                px, py = x + 0.5, y + 0.5
                inside = False
                for i in range(n):
                    x1, y1 = pts[i]
                    x2, y2 = pts[(i + 1) % n]
                    if (y1 > py) != (y2 > py) and px < (x2 - x1) * (py - y1) / (y2 - y1) + x1:
                        inside = not inside
                if inside and (not only or self.px[y][x] in only):
                    self.px[y][x] = c

    def rect(self, x0, y0, x1, y1, c):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                self.set(x, y, c)

    def line(self, x0, y0, x1, y1, c):
        n = int(max(abs(x1 - x0), abs(y1 - y0))) + 1
        for i in range(n + 1):
            t = i / n
            self.set(round(x0 + (x1 - x0) * t), round(y0 + (y1 - y0) * t), c)

    def mirror(self):
        """ひだり はんぶんを みぎに うつす (左右対称の キャラ)。"""
        for y in range(32):
            for x in range(16):
                self.px[y][31 - x] = self.px[y][x]

    def outline(self, c="1"):
        add = []
        for y in range(32):
            for x in range(32):
                if self.px[y][x] != ".":
                    continue
                if any(self.get(x + dx, y + dy) not in (".", c) for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                    add.append((x, y))
        for x, y in add:
            self.px[y][x] = c

    def edge(self, a, b, c="1"):
        """いろ a と b の さかいめに せんを ひく (a がわに)。"""
        add = []
        for y in range(32):
            for x in range(32):
                if self.px[y][x] == a and any(self.get(x + dx, y + dy) in b for dx, dy in ((1, 0), (0, 1), (-1, 0), (0, -1))):
                    add.append((x, y))
        for x, y in add:
            self.px[y][x] = c

    # かお: め (3x3 + した 1), ほっぺ。x は ひだりめの ひだりはし
    def face(self, lx, ey, gap, blush=True, mouth=None):
        rx = 31 - lx - 2  # みぎめ (左右対称)
        for ex, hl in ((lx, lx), (rx, rx + 2)):
            for j in range(3):
                for i in range(3):
                    self.set(ex + i, ey + j, "7")
            self.set(hl, ey + 1, "8")
        self.set(lx + 2, ey + 3, "7")
        self.set(rx, ey + 3, "7")
        if blush:
            for x in (lx - 2, lx - 1, rx + 3, rx + 4):
                self.set(x, ey + 4, "9")
        if mouth == "smile":
            self.set(15, ey + 4, "7"), self.set(16, ey + 4, "7")
        elif mouth == "o":
            self.rect(15, ey + 4, 16, ey + 5, "7")

    def rows(self):
        return ["".join(r) for r in self.px]


def entry(name, pal, back, cv):
    lines = [f"@{name}", "pal " + " ".join(f"{k}={v}" for k, v in pal.items())]
    if back:
        lines.append("back " + back)
    lines += cv.rows()
    return "\n".join(lines)


# ================================================================ ひ: ほのこ の しんか
def flame(cv, x, y, s, dir_=-1):
    """しっぽの ほのお。(x, y) = ねもと、s = おおきさ、dir_ = むき (-1 ひだり)"""
    tip = (x + dir_ * s * 0.9, y - s * 1.9)
    cv.poly([(x, y + s * 0.4), (x + dir_ * s * 1.3, y - s * 0.2), tip, (x + dir_ * s * 0.1, y - s * 0.7)], "c")
    cv.poly([(x + dir_ * s * 0.2, y + s * 0.1), (x + dir_ * s * 1.0, y - s * 0.3), (x + dir_ * s * 0.75, y - s * 1.3),
             (x + dir_ * s * 0.25, y - s * 0.6)], "d")
    cv.poly([(x + dir_ * s * 0.35, y - s * 0.1), (x + dir_ * s * 0.8, y - s * 0.4), (x + dir_ * s * 0.6, y - s * 0.95)], "b")


def homurako():
    cv = Canvas()
    flame(cv, 7, 24, 5.5)          # ほのおの しっぽ (2ほん)
    flame(cv, 9, 18, 4.2)
    cv.ell(16, 22, 7.5, 6.5, "2", shade="3")                       # からだ
    cv.ell(16, 22.5, 4, 4.5, "5")                                  # むね
    cv.poly([(5, 2), (7, 2), (12.5, 8), (6, 10)], "2")             # みみ
    cv.poly([(6, 4), (7, 4), (10.5, 8), (7, 9)], "a")
    cv.ell(16, 11.5, 10.5, 7.5, "2", shade="3", light="4")         # あたま
    cv.rect(10, 27, 12, 28, "2")
    cv.mirror()
    cv.outline()
    cv.ell(16, 15.5, 3.2, 2.2, "5", only="23")                     # はなさき
    cv.face(9, 9, 0)
    cv.rect(15, 14, 16, 14, "7")
    return entry("homurako", {"1": "302030", "2": "F08838", "3": "C86020", "4": "F8B868", "5": "FFF0D8", "7": "302030",
                              "8": "FFFFFF", "9": "F87878", "a": "F8A0A0", "b": "F8E048", "c": "E83820", "d": "F89028"},
                 "5=2 7=2 8=2 9=2 a=3", cv)


def ukanobi():
    cv = Canvas()
    for (x, y, s) in ((5, 22, 5.0), (6, 15, 4.6), (9, 9, 3.8)):   # 3ぼんの ほのおの しっぽ (うしろに ひろがる)
        flame(cv, x, y, s)
    cv.ell(16, 22, 8, 7, "2", shade="3")
    cv.ell(16, 22.5, 4.5, 5, "5")
    cv.poly([(6, 0), (8, 0), (13, 7), (6.5, 9)], "2")
    cv.poly([(7, 2), (8, 2), (11, 7), (7.5, 8)], "c")
    cv.ell(16, 11, 10, 7.5, "2", shade="3", light="4")
    cv.rect(9, 27, 12, 28, "2")
    cv.mirror()
    cv.outline()
    # ひたいの しるし と いなほの くびかざり
    cv.rect(15, 5, 16, 6, "c")
    for x in range(10, 22):
        cv.set(x, 19, "b" if x % 2 else "e")
    cv.ell(16, 14.5, 3.5, 2.2, "5", only="234")
    cv.face(9, 9, 0, blush=False)
    for x in (6, 7, 24, 25):
        cv.set(x, 12, "c")
    cv.rect(15, 13, 16, 13, "7")
    return entry("ukanobi", {"1": "301828", "2": "FFF4E0", "3": "E0C8A8", "4": "FFFFFF", "5": "FFFFFF", "7": "302030",
                             "8": "FFFFFF", "9": "F87878", "a": "F8A0A0", "b": "F8D040", "c": "E83820", "d": "F89028",
                             "e": "C89820"},
                 "7=2 8=2 c=2:9-14", cv)


# ================================================================ みず
def mikumaru():
    cv = Canvas()
    # しずく + あたまの なみ
    cv.poly([(16, 1), (24, 10), (27, 17), (5, 17), (8, 10)], "2")
    cv.ell(16, 19, 11.5, 9, "2", shade="3", light="4")
    cv.poly([(16, 1), (22, 8), (19, 9)], "4")
    # よこの ひれ (みずを くばる て)
    cv.ell(4, 21, 3, 2.2, "5")
    cv.mirror()
    cv.outline()
    cv.edge("5", "23")
    # ひたいの みずの もよう
    cv.line(12, 11, 14, 9, "4"), cv.line(14, 9, 16, 11, "4"), cv.line(16, 11, 18, 9, "4"), cv.line(18, 9, 20, 11, "4")
    cv.face(9, 15, 0, mouth="smile")
    return entry("mikumaru", {"1": "203060", "2": "70B8F8", "3": "4888D8", "4": "C8E8FF", "5": "98D0F8", "7": "203048",
                              "8": "FFFFFF", "9": "F8A0B8"}, "7=2 8=2 9=2", cv)


def mizuhame():
    cv = Canvas()
    # ながれる かみ (みず)
    cv.poly([(16, 2), (5, 9), (1, 28), (8, 29), (10, 18)], "5")
    cv.ell(16, 14, 10.5, 9.5, "2", shade="3", light="4")
    cv.ell(16, 25, 8, 5, "6", shade="3")             # ころも
    cv.mirror()
    cv.outline()
    cv.edge("5", "26")
    cv.edge("6", "2")
    # かみかざり (しんじゅ)
    cv.ell(16, 4.5, 2.2, 2.2, "a")
    cv.set(15, 3, "8")
    cv.face(9, 12, 0, mouth="smile")
    return entry("mizuhame", {"1": "1C2C60", "2": "90D0F8", "3": "5898E0", "4": "E0F4FF", "5": "4878D8", "6": "F8F8FF",
                              "7": "203048", "8": "FFFFFF", "9": "F8A0B8", "a": "F8E8F0"}, "7=2 8=2 9=2", cv)


# ================================================================ き
def kodamaru():
    cv = Canvas()
    cv.ell(16, 7, 8, 6, "a", shade="b")              # あたまの こんもり した は
    cv.ell(9, 9, 4, 3.5, "a", shade="b")
    cv.rect(15, 11, 16, 14, "c")                      # みき
    cv.ell(16, 21, 11, 8, "2", shade="3", light="4")
    cv.ell(4, 22, 2.5, 2, "a")                        # はっぱの て
    cv.mirror()
    cv.outline()
    cv.edge("c", "2")
    cv.face(9, 18, 0, mouth="smile")
    return entry("kodamaru", {"1": "204020", "2": "78C858", "3": "4E9A40", "4": "B0E890", "7": "203020", "8": "FFFFFF",
                              "9": "F8A0A0", "a": "90E070", "b": "58B048", "c": "8A6038"}, "7=2 8=2 9=2", cv)


def himorogi():
    cv = Canvas()
    cv.ell(16, 6, 11, 6, "a", shade="b")              # ご神木の は
    cv.rect(14, 9, 17, 15, "c")                       # みき
    cv.ell(16, 22, 13, 9, "2", shade="3", light="4")
    cv.mirror()
    cv.outline()
    cv.edge("c", "2")
    # しめなわ と しで
    for x in range(4, 28):
        y = 17 + int(1.2 * math.cos((x - 15.5) / 6))
        cv.set(x, y, "e")
        cv.set(x, y + 1, "d" if x % 3 else "e")
    for sx in (5, 15, 25):
        cv.set(sx, 19, "f"), cv.set(sx + 1, 20, "f"), cv.set(sx, 21, "f"), cv.set(sx + 1, 22, "f")
    cv.face(9, 21, 0)
    return entry("himorogi", {"1": "1C3818", "2": "68B850", "3": "448C38", "4": "A8E088", "7": "203020", "8": "FFFFFF",
                              "9": "F8A0A0", "a": "70C850", "b": "3E9838", "c": "7A5030", "d": "E8D8A0", "e": "C8B070",
                              "f": "FFFFFF"}, "7=2 8=2 9=2", cv)


# ================================================================ さと: ころもち
def kagamimochi():
    cv = Canvas()
    cv.ell(16, 23, 12.5, 5.5, "2", shade="3")          # したの もち
    cv.ell(16, 15.5, 9.5, 4.5, "2", shade="3", light="4")  # うえの もち
    cv.ell(16, 8.5, 4, 3.5, "a", shade="b")           # だいだい
    cv.ell(13, 5, 2.5, 1.5, "c")                       # は
    cv.outline()
    cv.edge("2", "3", "2")
    cv.face(9, 20, 0)
    return entry("kagamimochi", {"1": "605860", "2": "FFFFFF", "3": "D8D0E0", "4": "FFFFFF", "7": "403840", "8": "FFFFFF",
                                 "9": "F8B0C0", "a": "F8A030", "b": "E07818", "c": "58B048"}, "7=2 9=2", cv)


def toshigami():
    cv = Canvas()
    cv.ell(16, 13, 15, 12, "e")                       # うしろの ひかりの わ
    cv.ell(16, 13, 13, 10, ".", only="e")
    cv.rect(5, 26, 26, 29, "d")                       # さんぽう (だい)
    cv.rect(8, 30, 23, 30, "d")
    cv.ell(16, 21, 13, 5.5, "2", shade="3")
    cv.ell(16, 13.5, 10, 4.5, "2", shade="3", light="4")
    cv.ell(16, 7, 4, 3.5, "a", shade="b")
    cv.ell(12, 3.5, 3, 1.5, "c")
    cv.ell(20, 3.5, 3, 1.5, "c")
    cv.outline()
    # あかい ひも
    for x in range(4, 28):
        cv.set(x, 17, "d") if cv.get(x, 17) in "23" else None
    cv.face(9, 19, 0, mouth="smile")
    return entry("toshigami", {"1": "504850", "2": "FFFFFF", "3": "D8D0E0", "4": "FFFFFF", "7": "403840", "8": "FFFFFF",
                               "9": "F8B0C0", "a": "F8A030", "b": "E07818", "c": "48A040", "d": "D83830", "e": "F8D850"},
                 "7=2 9=2", cv)


# ================================================================ かぜ: ちゅんぴ
def fukurasuzu():
    cv = Canvas()
    cv.ell(16, 17, 13, 11.5, "2", shade="3")          # まんまるの からだ
    cv.ell(16, 19, 9.5, 8, "5")                       # おなかと かお
    cv.ell(16, 7.5, 7, 3, "2", light="4")             # あたまの ぼうし
    cv.ell(3.5, 20, 2.5, 4, "b")                      # はね
    cv.mirror()
    cv.outline()
    cv.edge("b", "235")
    cv.face(9, 14, 0)
    cv.poly([(14, 18), (18, 18), (16, 20)], "a")      # くちばし
    for x in (11, 12, 19, 20):
        cv.set(x, 29, "a")
    return entry("fukurasuzu", {"1": "382418", "2": "A86838", "3": "805028", "4": "C88850", "5": "F8E8C8", "7": "302020",
                                "8": "FFFFFF", "9": "F8A090", "a": "F8A030", "b": "7A4A28"},
                 "5=2 7=2 8=2 9=2 a=2:0-24", cv)


# ================================================================ き: どんぐりん
def kashiwamori():
    cv = Canvas()
    # かしわの はっぱ (あたまの うえ)
    cv.poly([(16, 0), (21, 3), (19, 5), (23, 6), (20, 9), (12, 9), (9, 6), (13, 5), (11, 3)], "a")
    cv.poly([(2, 10), (8, 7), (11, 11), (7, 14)], "a")   # よこの は
    cv.ell(16, 13, 11, 4, "b", shade="d")               # ぼうし
    cv.ell(16, 21, 10, 8.5, "2", shade="3", light="4")
    cv.mirror()
    cv.outline()
    cv.edge("a", "bd")
    cv.edge("b", "234")
    cv.line(16, 1, 16, 8, "c")
    cv.face(9, 18, 0)
    return entry("kashiwamori", {"1": "3A2410", "2": "D8A060", "3": "B07838", "4": "F0C888", "7": "302010", "8": "FFFFFF",
                                 "9": "F8A090", "a": "68B848", "b": "8A5A30", "c": "3E8A30", "d": "6A4020"},
                 "7=2 8=2 9=2", cv)


# ================================================================ つち: もぐっち
def moguradon():
    cv = Canvas()
    cv.ell(3.5, 22, 3.5, 3, "a")                        # おおきな つめ
    cv.ell(16, 18, 12.5, 10, "2", shade="3", light="4")
    cv.ell(16, 23, 8, 5, "5")
    cv.rect(6, 8, 25, 9, "b")                           # はちまき
    cv.mirror()
    cv.outline()
    for (x, y) in ((1, 20), (3, 19), (5, 20)):
        cv.set(x, y, "1")
    cv.set(26, 9, "b"), cv.set(27, 10, "b"), cv.set(27, 8, "b")
    cv.face(9, 12, 0, blush=False)
    cv.rect(14, 15, 17, 16, "9")                        # はな
    return entry("moguradon", {"1": "2A1E18", "2": "7A5A48", "3": "5A4034", "4": "9A7A64", "5": "C8A890", "7": "181010",
                               "8": "FFFFFF", "9": "F890A8", "a": "F0D8C0", "b": "E8E0D8"}, "5=2 7=2 8=2 9=2", cv)


def haniyasu():
    cv = Canvas()
    cv.ell(3.5, 23, 3.5, 3.5, "a")
    cv.ell(16, 17, 13.5, 11.5, "2", shade="3", light="4")
    cv.ell(16, 23, 9, 5.5, "5")
    cv.mirror()
    cv.outline()
    # じょうもんの なわ もよう
    for x in range(5, 27):
        if cv.get(x, 8) in "234":
            cv.set(x, 8 + (x % 2), "b")
    # まがたまの くびかざり
    for x in range(9, 23, 3):
        cv.set(x, 18, "c"), cv.set(x + 1, 18, "c"), cv.set(x, 19, "c")
    cv.face(9, 11, 0, blush=False)
    cv.rect(14, 15, 17, 16, "9")
    return entry("haniyasu", {"1": "301C10", "2": "C07040", "3": "984E2C", "4": "E09868", "5": "E8C8A0", "7": "201008",
                              "8": "FFFFFF", "9": "F890A8", "a": "F0D8C0", "b": "F0D0A0", "c": "40B070"},
                 "5=2 7=2 8=2 9=2 c=2", cv)


# ================================================================ つち: うりぼー
BOAR = {"1": "2E1C10", "2": "8A5A34", "3": "6A4024", "4": "A87448", "5": "D8B888", "6": "C89070", "7": "201008",
        "8": "FFFFFF", "9": "F8A090", "a": "F0E8D8", "b": "D83830", "c": "F8D040"}


def boar_snout(cv, cy, rx, ry):
    cv.ell(16, cy, rx, ry, "6")
    cv.edge("6", "234")
    cv.set(14, int(cy), "7"), cv.set(17, int(cy), "7")


def uribo():
    cv = Canvas()
    cv.poly([(7, 9), (10, 7), (11, 12)], "3")                  # みみ
    cv.ell(16, 19, 11.5, 8.5, "2", shade="3", light="4")
    for x in (10, 13):                                           # せなかの しま
        cv.line(x, 11, x - 1, 16, "5")
    cv.rect(9, 26, 11, 27, "3")
    cv.mirror()
    cv.outline()
    cv.face(9, 15, 0, blush=False)
    boar_snout(cv, 22, 3.6, 2.4)
    for x in (6, 7, 24, 25):
        cv.set(x, 19, "9")
    return entry("uribo", BOAR, "6=2 7=2 8=2 9=2", cv)


def inoshin():
    cv = Canvas()
    for i, x in enumerate(range(9, 16, 2)):                      # せなかの けが たつ
        cv.poly([(x, 7), (x + 1.5, 2 + (i % 2)), (x + 3, 7)], "3")
    cv.poly([(5, 8), (9, 6), (10, 12)], "3")
    cv.ell(16, 18, 12.5, 9.5, "2", shade="3", light="4")
    cv.rect(8, 26, 11, 28, "3")
    cv.mirror()
    cv.outline()
    cv.face(8, 13, 0, blush=False)
    boar_snout(cv, 21, 4.2, 2.8)
    cv.poly([(10, 22), (12, 22), (9, 17)], "a")                  # きば
    cv.poly([(22, 22), (20, 22), (23, 17)], "a")
    return entry("inoshin", BOAR, "6=2 7=2 8=2 9=2 a=3", cv)


def gooujishi():
    cv = Canvas()
    for i, x in enumerate(range(6, 16, 2)):                      # こがねの たてがみ
        cv.poly([(x, 8), (x + 1.5, 1 + (i % 2) * 2), (x + 3, 8)], "c")
    cv.poly([(3, 9), (8, 6), (9, 12)], "3")
    cv.ell(16, 18, 14, 10.5, "2", shade="3", light="4")
    cv.rect(6, 27, 10, 29, "3")
    cv.mirror()
    cv.outline()
    # しめなわ
    for x in range(3, 29):
        if cv.get(x, 24) in "234":
            cv.set(x, 24, "a" if x % 3 else "b")
    cv.face(8, 12, 0, blush=False)
    boar_snout(cv, 19.5, 4.5, 3)
    cv.poly([(9, 21), (12, 21), (7, 14)], "a")
    cv.poly([(23, 21), (20, 21), (25, 14)], "a")
    return entry("gooujishi", {**BOAR, "2": "6A4428", "3": "4E301A", "4": "8A5E3A"}, "6=2 7=2 8=2 9=2 a=3:0-22", cv)


# ================================================================ ひかり: ほたるっこ
FLY = {"1": "1E2420", "2": "F0F070", "3": "C8D840", "4": "FFFFD0", "5": "3A3838", "6": "C8E8F0", "7": "202020",
       "8": "FFFFFF", "9": "F8A0A0", "a": "F84838", "b": "FFFFE8"}


def hotarukko():
    cv = Canvas()
    cv.ell(6, 16, 5, 3.5, "6")                                   # はね
    cv.ell(16, 21, 9, 7.5, "2", shade="3", light="4")            # ひかる おしり
    cv.ell(16, 11, 7, 5.5, "5")                                  # あたま
    cv.line(13, 5, 11, 2, "5")                                   # しょっかく
    cv.mirror()
    cv.outline()
    cv.face(10, 9, 0, blush=False)
    for x, y in ((4, 24), (27, 22), (6, 28)):
        cv.set(x, y, "b")
    return entry("hotarukko", {**FLY, "7": "FFFFFF", "8": "202020"}, "7=5 8=5", cv)


def hikaribotaru():
    cv = Canvas()
    cv.ell(5, 13, 5.5, 4.5, "6")
    cv.ell(6, 20, 4.5, 3.5, "6")
    cv.ell(16, 21, 10, 8.5, "2", shade="3", light="4")
    cv.ell(16, 10, 7.5, 6, "5")
    cv.line(13, 4, 10, 0, "5")
    cv.rect(10, 0, 11, 1, "2")
    cv.mirror()
    cv.outline()
    cv.face(10, 8, 0, blush=False)
    for x, y in ((2, 27), (29, 26), (1, 6), (30, 8), (15, 31)):
        cv.set(x, y, "b")
    return entry("hikaribotaru", {**FLY, "7": "FFFFFF", "8": "202020"}, "7=5 8=5", cv)


# ================================================================ よる: ほうほう
OWL = {"1": "282030", "2": "8A7A90", "3": "6A5A70", "4": "A898B0", "5": "E8DCC8", "6": "5A4A60", "7": "201820",
       "8": "FFFFFF", "9": "F8A0A0", "a": "F0B040", "b": "B89838"}


def houhou():
    cv = Canvas()
    cv.ell(16, 18, 11.5, 10.5, "2", shade="3", light="4")
    cv.ell(11.5, 15, 4.5, 4.2, "5")                              # かおの まる
    cv.ell(4.5, 20, 2.5, 5, "6")
    cv.mirror()
    cv.outline()
    cv.face(10, 13, 0, blush=False)
    cv.poly([(15, 18), (17, 18), (16, 20)], "a")
    for x in (12, 13, 18, 19):
        cv.set(x, 29, "a")
    return entry("houhou", OWL, "5=2 7=2 8=2 a=2:0-24", cv)


def fukurouji():
    cv = Canvas()
    cv.poly([(5, 2), (9, 7), (6, 9)], "3")                       # みみの はね
    cv.ell(16, 17, 13, 12.5, "2", shade="3", light="4")
    cv.ell(11.5, 13.5, 4.8, 4.5, "5")
    cv.ell(3.5, 20, 3, 6.5, "6")
    cv.mirror()
    cv.outline()
    # まるい めがね
    for cx in (11.5, 20.5):
        for a in range(0, 360, 12):
            import math as _m
            cv.set(cx + 3.6 * _m.cos(_m.radians(a)), 13.5 + 3.6 * _m.sin(_m.radians(a)), "b")
    cv.rect(15, 13, 16, 13, "b")
    cv.face(10, 12, 0, blush=False)
    cv.poly([(15, 17), (17, 17), (16, 19)], "a")
    for x in (11, 12, 19, 20):
        cv.set(x, 30, "a")
    return entry("fukurouji", OWL, "5=2 7=2 8=2 b=2 a=2:0-24", cv)


# ================================================================ よる: ぽんぽこ
TANUKI = {"1": "2A1E14", "2": "9A7050", "3": "785034", "4": "B88C68", "5": "F0DCB8", "6": "4A3020", "7": "181008",
          "8": "FFFFFF", "9": "F8A090", "a": "68B848", "b": "3E8A30", "c": "D8C090"}


def tanuki_mask(cv, y):
    cv.ell(11, y, 3.8, 2.8, "6", only="234")
    cv.ell(21, y, 3.8, 2.8, "6", only="234")


def ponpoko():
    cv = Canvas()
    cv.ell(8.5, 7, 2.5, 2.5, "3")                                # みみ
    cv.ell(16, 19, 11, 9, "2", shade="3", light="4")
    cv.ell(16, 22.5, 6, 5, "5")                                  # おなか
    cv.mirror()
    cv.poly([(16, 4), (20, 8), (16, 10), (12, 8)], "a")          # あたまの はっぱ
    cv.outline()
    cv.line(16, 5, 16, 9, "b")
    tanuki_mask(cv, 15)
    cv.face(9, 14, 0, blush=False)
    cv.rect(15, 18, 16, 18, "7")
    return entry("ponpoko", TANUKI, "5=2 6=2 7=2 8=2", cv)


def haratsuzumi():
    cv = Canvas()
    cv.ell(7.5, 5, 2.8, 2.8, "3")
    cv.ell(16, 18, 13.5, 11.5, "2", shade="3", light="4")
    cv.ell(16, 22, 9, 7.5, "5")
    cv.ell(3, 19, 2.5, 3, "2")                                   # て
    cv.mirror()
    cv.poly([(16, 0), (21, 4), (16, 6), (11, 4)], "a")
    cv.outline()
    cv.line(16, 1, 16, 5, "b")
    cv.ell(16, 22, 6, 5, "c", only="5")                          # たいこの おなか
    tanuki_mask(cv, 12)
    cv.face(9, 11, 0, blush=False)
    cv.rect(15, 15, 16, 15, "7")
    return entry("haratsuzumi", TANUKI, "5=2 6=2 7=2 8=2 c=2", cv)


# ================================================================ かぜ: からすっこ
CROW = {"1": "101018", "2": "38384A", "3": "242432", "4": "58587A", "5": "F8F8F8", "6": "C83828", "7": "101010",
        "8": "FFFFFF", "9": "C86070", "a": "F0A030", "b": "E8D8B0", "c": "58A040", "d": "E05040"}


def karasukko():
    cv = Canvas()
    cv.ell(16, 19, 10.5, 9.5, "2", shade="3", light="4")
    cv.ell(5, 21, 2.5, 4.5, "3")
    cv.mirror()
    cv.outline()
    cv.face(10, 14, 0, blush=False)
    cv.poly([(14, 19), (18, 19), (16, 22)], "a")
    for x in (12, 13, 18, 19):
        cv.set(x, 29, "a")
    return entry("karasukko", {**CROW, "7": "F8F8F8", "8": "101010"}, "7=2 8=2 a=2:0-24", cv)


def karasuten():
    cv = Canvas()
    cv.poly([(1, 12), (9, 13), (10, 26), (3, 22)], "3")          # ひろげた はね
    cv.ell(16, 19, 9, 9, "2", shade="3", light="4")
    cv.ell(16, 23, 5, 5, "5")                                    # しろい ころも
    cv.mirror()
    cv.ell(16, 6.5, 3, 2.2, "3")                                 # ときん
    cv.outline()
    cv.face(10, 13, 0, blush=False)
    cv.poly([(14, 17), (18, 17), (16, 21)], "a")
    return entry("karasuten", {**CROW, "7": "F8F8F8", "8": "101010"}, "5=2 7=2 8=2 a=2:0-21", cv)


def ootengu():
    cv = Canvas()
    cv.poly([(0, 8), (8, 11), (9, 27), (1, 21)], "3")
    cv.ell(16, 23, 9.5, 7.5, "5", shade="b")                     # しろい ころも
    cv.ell(16, 13, 8.5, 8, "6", shade="d")                       # あかい かお
    cv.ell(8, 14, 2.5, 5, "b")                                   # しろい かみ
    cv.mirror()
    cv.ell(16, 4.5, 3, 2, "3")
    # やつでの うちわ (みぎて)
    cv.ell(27, 21, 4, 4, "c")
    cv.line(25, 24, 23, 28, "b")
    cv.outline()
    cv.edge("5", "6")
    cv.rect(15, 14, 16, 18, "d")                                 # ながい はな
    cv.set(15, 19, "d"), cv.set(16, 19, "d")
    cv.face(10, 10, 0, blush=False)
    return entry("ootengu", {**CROW, "7": "201010"}, "6=b d=b 7=b 8=b", cv)


# ================================================================ たま: ひとだま
WISP = {"1": "283058", "2": "A8D8F8", "3": "78A8E8", "4": "E8F8FF", "5": "5878D0", "7": "202848", "8": "FFFFFF",
        "9": "F8A8C8", "a": "F8E890", "b": "D8B040", "c": "B890E0"}


def wisp(cv, cx, cy, r, top, c="2", sh="3", li="4"):
    cv.poly([(cx - r * 0.8, cy - r * 0.2), (cx - r * 0.2, top + r * 0.6), (cx, top), (cx + r * 0.3, top + r * 0.9),
             (cx + r * 0.8, cy - r * 0.2)], c)
    cv.ell(cx, cy, r, r * 0.9, c, shade=sh, light=li)


def hitodama():
    cv = Canvas()
    wisp(cv, 16, 20, 8.5, 4)
    cv.outline()
    cv.face(10, 18, 0)
    return entry("hitodama", WISP, "7=2 8=2 9=2", cv)


def onibi():
    cv = Canvas()
    for x, t in ((7, 8), (25, 8)):                               # まわりの ほのお
        wisp(cv, x, 22, 4, t, "5", "5", "3")
    wisp(cv, 16, 19, 10, 1)
    cv.outline()
    cv.poly([(11, 9), (12, 5), (13.5, 9)], "a")                  # ちいさな つの
    cv.poly([(18.5, 9), (20, 5), (21, 9)], "a")
    cv.face(10, 16, 0, mouth="smile")
    return entry("onibi", WISP, "7=2 8=2 9=2", cv)


def mitama():
    cv = Canvas()
    cv.ell(16, 16, 15, 15, "c")                                  # ひかりの わ
    cv.ell(16, 16, 13.5, 13.5, ".", only="c")
    cv.ell(16, 17, 10.5, 10, "4", shade="2")
    cv.poly([(10, 9), (16, 2), (22, 9)], "4")                    # ほのおの かんむり
    cv.poly([(12, 8), (16, 4), (20, 8)], "a")
    cv.outline()
    cv.face(10, 15, 0)
    # まがたま (した)
    cv.ell(16, 27.5, 2.5, 2, "b")
    cv.set(18, 29, "b"), cv.set(19, 30, "b")
    return entry("mitama", WISP, "7=4 8=4 9=4", cv)

# ================================================================ みず: かわっぱ
KAPPA = {"1": "143018", "2": "68B858", "3": "48903E", "4": "98D880", "5": "F0F0E0", "6": "70B8F0", "7": "102010",
         "8": "FFFFFF", "9": "F8A0A0", "a": "F0B030", "b": "6A8A40", "c": "D83830", "d": "F8F0E8"}


def kawappa():
    cv = Canvas()
    cv.ell(16, 20, 10.5, 9, "2", shade="3", light="4")
    cv.ell(4.5, 22, 2.5, 2.5, "2")
    cv.mirror()
    cv.ell(16, 9, 7, 2.6, "5")                                   # おさら
    cv.ell(16, 8.8, 5, 1.4, "6")
    cv.outline()
    cv.face(10, 15, 0)
    cv.poly([(13.5, 20), (18.5, 20), (16, 23)], "a")             # くちばし
    return entry("kawappa", KAPPA, "7=2 8=2 9=2 a=3:0-24", cv)


def kawanonushi():
    cv = Canvas()
    cv.ell(4, 18, 4, 8, "b")                                     # こうら (よこ)
    cv.ell(16, 18, 12, 11, "2", shade="3", light="4")
    cv.ell(3, 22, 3, 3, "2")
    cv.mirror()
    cv.ell(16, 6.5, 8, 3, "5")
    cv.ell(16, 6.3, 6, 1.7, "6")
    cv.outline()
    for x in range(6, 26):                                       # まわし
        for y in (24, 25):
            if cv.get(x, y) in "234":
                cv.set(x, y, "d" if y == 24 else "c")
    cv.face(10, 12, 0)
    cv.poly([(13, 17), (19, 17), (16, 21)], "a")
    return entry("kawanonushi", KAPPA, "7=2 8=2 9=2 a=3:0-22", cv)


# ================================================================ みず: しじみん
CLAM = {"1": "2A2030", "2": "E8D8C8", "3": "C0A898", "4": "FFF4E8", "5": "6A5A6A", "6": "8A7A8A", "7": "302030",
        "8": "FFFFFF", "9": "F8A0B0", "a": "F8C8D8", "b": "E8A0C0", "c": "D8F0FF"}


def shijimin():
    cv = Canvas()
    cv.poly([(4, 18), (9, 9), (16, 7), (23, 9), (28, 18)], "5")  # うえの から
    cv.ell(16, 21, 10, 6.5, "2", shade="3", light="4")           # かお
    cv.mirror()
    cv.outline()
    for x in (10, 13, 16, 19, 22):
        cv.line(16, 8, x, 16, "6") if x != 16 else cv.line(16, 8, 16, 16, "6")
    cv.edge("5", "2")
    cv.face(10, 18, 0)
    return entry("shijimin", CLAM, "7=2 8=2 9=2", cv)


def hamagurime():
    cv = Canvas()
    for x, y in ((3, 4), (7, 2), (24, 3), (28, 6)):              # しんきろうの もや
        cv.ell(x, y, 2.5, 1.5, "c")
    cv.poly([(2, 18), (7, 8), (16, 5), (25, 8), (30, 18)], "a")
    cv.ell(16, 22, 12, 7.5, "2", shade="3", light="4")
    cv.mirror()
    cv.outline()
    for x in (8, 12, 20, 24):
        cv.line(16, 6, x, 16, "b")
    cv.line(16, 6, 16, 16, "b")
    cv.edge("a", "2")
    cv.ell(16, 28.5, 2, 1.8, "8")                                # しんじゅ
    cv.face(9, 19, 0, mouth="smile")
    return entry("hamagurime", CLAM, "7=2 8=2 9=2", cv)


# ================================================================ いかずち: ごろすけ
THUNDER = {"1": "302010", "2": "F8D040", "3": "D8A820", "4": "FFF0A0", "5": "302828", "6": "E8E8F0", "7": "302010",
           "8": "FFFFFF", "9": "F8A090", "a": "D84828", "b": "F8F8F8", "c": "B8B8C8"}


def tiger_belt(cv, y, x0=4, x1=28):
    for x in range(x0, x1):
        for yy in (y, y + 1):
            if cv.get(x, yy) in "234":
                cv.set(x, yy, "5" if (x // 2) % 2 else "2")


def drum(cv, cx, cy, r):
    cv.ell(cx, cy, r, r, "a")
    cv.ell(cx, cy, r * 0.55, r * 0.55, "b")


def gorosuke():
    cv = Canvas()
    cv.poly([(10, 9), (11, 5), (13, 9)], "6")                    # つの
    cv.ell(16, 18, 10, 9.5, "2", shade="3", light="4")
    cv.mirror()
    cv.outline()
    tiger_belt(cv, 24)
    cv.face(10, 14, 0, mouth="o")
    return entry("gorosuke", THUNDER, "7=2 8=2 9=2", cv)


def raiko():
    cv = Canvas()
    cv.ell(16, 28, 13, 3.5, "6", shade="c")                      # のっている くも
    drum(cv, 4, 14, 3.5)
    cv.poly([(9, 8), (10, 3), (12.5, 8)], "6")
    cv.ell(16, 16, 10.5, 10, "2", shade="3", light="4")
    cv.mirror()
    cv.outline()
    tiger_belt(cv, 22)
    cv.face(10, 12, 0, mouth="o")
    return entry("raiko", THUNDER, "7=2 8=2 9=2", cv)


def narukami():
    cv = Canvas()
    import math as _m
    for k in range(8):                                           # せなかの たいこの わ
        a = _m.radians(180 + k * 25.7)
        drum(cv, 16 + 13 * _m.cos(a), 16 + 13 * _m.sin(a), 2.8)
    cv.ell(16, 17, 10, 10, "2", shade="3", light="4")
    cv.poly([(9, 8), (10, 2), (13, 7)], "6")
    cv.poly([(23, 8), (22, 2), (19, 7)], "6")
    cv.outline()
    # いなずま
    cv.poly([(3, 26), (7, 22), (6, 25), (9, 24), (4, 30), (5, 27)], "4")
    cv.poly([(29, 26), (25, 22), (26, 25), (23, 24), (28, 30), (27, 27)], "4")
    tiger_belt(cv, 23)
    cv.face(10, 13, 0, mouth="o")
    return entry("narukami", THUNDER, "7=2 8=2 9=2", cv)



# ================================================================ だい1しょう: いなほの あぜみち・ひのもと まち
RICE = {"1": "3A2810", "2": "F0D060", "3": "C8A038", "4": "FFF0A8", "5": "8A6A28", "6": "78B048", "7": "2A1808",
        "8": "FFFFFF", "9": "F8A080", "a": "E8C050", "b": "B88A30", "c": "D8D0B8", "d": "6A5040", "e": "C84830"}


def rice_ear(cv, x0, y0, n, dx=1.2, dy=-1.6, bend=0.25):
    """いなほ: (x0,y0) から つぶを つらねる。おもさで したに たれる。"""
    x, y, vx, vy = x0, y0, dx, dy
    for i in range(n):
        cv.ell(x, y, 2, 1.5, "a", shade="b")
        cv.set(x - 0.5, y - 0.5, "4")
        x, y = x + vx, y + vy
        vy += bend


def inahokko():
    cv = Canvas()
    cv.line(16, 3, 16, 12, "6")
    cv.line(17, 3, 17, 12, "6")
    rice_ear(cv, 15, 3, 6, dx=-1.7, dy=0.2, bend=0.5)
    cv.ell(16, 21, 9.5, 8.5, "2", shade="3", light="4")
    cv.ell(7, 24, 2, 2, "2")
    cv.ell(25, 24, 2, 2, "2")
    cv.outline()
    cv.face(10, 18, 0)
    return entry("inahokko", RICE, "7=2 8=2 9=2", cv)


def kuebiko():
    cv = Canvas()
    cv.rect(15, 22, 16, 31, "5")                                 # あし (いっぽん)
    cv.rect(2, 16, 29, 18, "5")                                  # うで (よこぼう)
    for x in (2, 29):
        cv.ell(x, 19, 1.5, 2.5, "a")                             # わらの て
    cv.poly([(9, 14), (23, 14), (25, 27), (7, 27)], "e")         # きもの
    cv.poly([(12, 14), (20, 14), (21, 27), (11, 27)], "c")
    cv.ell(16, 11, 6.5, 6, "c", shade="d")                       # かお (ぬの)
    cv.ell(16, 5.5, 13, 3.2, "2", shade="3", light="4")          # すげがさ
    cv.ell(16, 3.5, 4, 2.5, "2", light="4")
    cv.outline()
    cv.face(11, 9, 0, blush=False, mouth="smile")
    return entry("kuebiko", RICE, "7=c 8=c 9=c", cv)


MUD = {"1": "2A1808", "2": "8A6040", "3": "6A4428", "4": "B08860", "5": "5A3A20", "6": "78B048", "7": "F8F0E0",
       "8": "201008", "9": "D08868", "a": "A07850"}


def doronko():
    cv = Canvas()
    cv.ell(16, 22, 11, 7.5, "2", shade="3", light="4")
    cv.ell(16, 14, 7, 6, "2", light="4")
    for x, h in ((6, 29), (10, 30), (21, 30)):                   # したたる どろ
        cv.ell(x, h - 1.5, 1.5, 2, "3")
    cv.ell(11, 9, 1.5, 1.5, "a")
    cv.ell(22, 12, 1.2, 1.2, "a")
    cv.outline()
    # め (しろめ に くろ)
    for ex in (10, 19):
        cv.rect(ex, 16, ex + 2, 18, "7")
        cv.set(ex + 1, 17, "8"), cv.set(ex + 1, 18, "8")
    cv.set(15, 21, "1"), cv.set(16, 21, "1"), cv.set(17, 21, "1")
    return entry("doronko", MUD, "7=2 8=2", cv)


def dorotabou():
    cv = Canvas()
    cv.ell(16, 23, 14, 8, "2", shade="3", light="4")             # どろたの ぬま
    cv.ell(16, 14, 8, 10, "2", shade="3", light="4")
    cv.poly([(5, 15), (2, 4), (4, 4), (8, 13)], "2")             # あげた うで
    cv.poly([(27, 15), (30, 4), (28, 4), (24, 13)], "2")
    for x in (1, 3, 5):
        cv.line(3, 5, x, 1, "2")
    for x in (27, 29, 31):
        cv.line(29, 5, x, 1, "2")
    cv.ell(7, 28, 3, 1.2, "6")                                   # いね
    cv.ell(26, 28, 3, 1.2, "6")
    cv.outline()
    cv.ell(16, 12, 3.2, 3, "7")                                  # ひとつめ
    cv.ell(16, 12.5, 1.6, 1.8, "8")
    cv.set(15, 11, "7")
    cv.rect(13, 19, 18, 19, "1")
    return entry("dorotabou", MUD, "7=2 8=2", cv)


VINE = {"1": "103010", "2": "70C050", "3": "489838", "4": "A8E888", "5": "306828", "6": "F8A0C8", "7": "102010",
        "8": "FFFFFF", "9": "F8A0A0", "a": "F8E070", "b": "98D070"}


def tsururin():
    cv = Canvas()
    cv.ell(16, 21, 9.5, 8.5, "2", shade="3", light="4")
    for k in range(18):                                          # あたまの くるくる つる
        a = k * 0.55
        r = 4.5 - k * 0.22
        cv.set(16 + r * math.cos(a), 8 - r * math.sin(a) * 0.9, "5")
    cv.line(16, 12, 16, 8, "5")
    cv.ell(22, 11, 2.5, 1.5, "b")                                # は
    cv.outline()
    cv.face(10, 18, 0)
    return entry("tsururin", VINE, "7=2 8=2 9=2", cv)


def kazurahime():
    cv = Canvas()
    cv.ell(16, 13, 9, 8, "5")                                    # かみ (つる)
    cv.poly([(7, 13), (4, 30), (9, 30), (10, 16)], "5")
    cv.ell(16, 22, 8, 8, "2", shade="3", light="4")
    cv.ell(16, 14, 7, 6.5, "2", light="4")
    cv.mirror()
    for y in (18, 23, 28):
        cv.ell(5.5, y, 2, 1.2, "b")
        cv.ell(26.5, y, 2, 1.2, "b")
    cv.ell(10, 7, 2.2, 2.2, "6")                                 # はな
    cv.set(10, 7, "a")
    cv.outline()
    cv.face(10, 13, 0)
    return entry("kazurahime", VINE, "7=2 8=2 9=2", cv)


BIRD = {"1": "202030", "2": "A8B0C8", "3": "8088A8", "4": "D0D8E8", "5": "58A878", "6": "9068B0", "7": "181020",
        "8": "FFFFFF", "9": "F8A0A0", "a": "F0A040", "b": "F8F8F8", "c": "D8DCE8", "d": "E85030", "e": "F8D040",
        "f": "305848"}


def kuruppo():
    cv = Canvas()
    cv.ell(16, 21, 10.5, 8.5, "2", shade="3", light="4")
    cv.ell(16, 11, 6.5, 5.5, "2", light="4")
    cv.ell(5.5, 21, 3, 5, "3")                                   # はね
    cv.mirror()
    for x in range(8, 24):                                       # くびの にじいろ
        cv.set(x, 15, "5" if x % 3 else "6")
        cv.set(x, 16, "6" if x % 3 else "5")
    cv.outline()
    cv.face(11, 9, 0, blush=False)
    cv.poly([(14.5, 13), (17.5, 13), (16, 15)], "a")
    cv.rect(12, 29, 13, 30, "a"), cv.rect(18, 29, 19, 30, "a")
    return entry("kuruppo", BIRD, "7=2 8=2 9=2 a=2:0-26", cv)


def yahatabato():
    cv = Canvas()
    cv.poly([(14, 18), (1, 8), (0, 13), (3, 18), (2, 22), (12, 24)], "b")   # ひろげた はね
    for i in range(4):
        cv.line(3 + i * 2, 12 + i * 2, 11, 21, "c")
    cv.ell(16, 21, 8.5, 8, "b", shade="c")
    cv.ell(16, 11, 6, 5.5, "b", shade="c")
    cv.mirror()
    cv.outline()
    cv.face(11, 9, 0, blush=False)
    cv.poly([(14.5, 13), (17.5, 13), (16, 15)], "a")
    cv.ell(16, 18.5, 2.5, 1.2, "d")                              # くびの たま (しるし)
    cv.rect(12, 29, 13, 30, "a"), cv.rect(18, 29, 19, 30, "a")
    return entry("yahatabato", BIRD, "7=b 8=b 9=b a=b:0-26 d=b", cv)


def hiyokko():
    cv = Canvas()
    cv.ell(16, 21, 9, 8.5, "e", shade="a", light="b")
    cv.ell(7, 20, 2.5, 3.5, "a")
    cv.mirror()
    cv.line(15, 11, 14, 9, "e"), cv.line(17, 11, 18, 9, "e")     # あたまの け
    cv.outline()
    cv.face(10, 17, 0)
    cv.poly([(14, 21), (18, 21), (16, 23)], "d")
    cv.rect(12, 30, 13, 31, "d"), cv.rect(18, 30, 19, 31, "d")
    return entry("hiyokko", BIRD, "7=e 8=e 9=e d=a:0-26", cv)


def nagonaki():
    cv = Canvas()
    for k, c in enumerate(("f", "5", "f")):                      # しっぽ
        cv.poly([(7, 20), (2 + k * 2, 3 + k * 3), (5 + k * 2, 5 + k * 3), (10, 18)], c)
    cv.ell(17, 21, 9, 8, "b", shade="c")
    cv.ell(19, 11, 5.5, 5.5, "b", shade="c")
    cv.poly([(16, 7), (17, 2), (19, 5), (20, 1), (22, 5), (24, 3), (23, 8)], "d")    # とさか
    cv.ell(20, 17, 1.5, 2, "d")                                  # にくだれ
    cv.poly([(23, 10), (28, 11.5), (23, 13)], "e")               # くちばし
    cv.outline()
    cv.rect(19, 9, 20, 10, "7"), cv.set(19, 9, "8")
    cv.line(14, 29, 13, 31, "e"), cv.line(20, 29, 21, 31, "e")
    return entry("nagonaki", BIRD, "7=b 8=b", cv)


TERU = {"1": "302838", "2": "F8F8F8", "3": "D8D8E8", "4": "FFFFFF", "5": "E85048", "6": "F8C040", "7": "282030",
        "8": "FFFFFF", "9": "F8A0B0", "a": "F8E8A0", "b": "F09030"}


def teruteru():
    cv = Canvas()
    cv.poly([(9, 18), (5, 30), (10, 28), (13, 31), (16, 28), (16, 18)], "2")  # すそ
    cv.ell(16, 12, 8.5, 8, "2", shade="3", light="4")
    cv.mirror()
    cv.rect(9, 19, 22, 20, "5")                                  # ひも
    cv.line(16, 0, 16, 3, "3")
    cv.outline()
    cv.face(10, 10, 0, mouth="smile")
    return entry("teruteru", TERU, "7=2 8=2 9=2", cv)


def teruterusama():
    cv = Canvas()
    for k in range(12):                                          # おひさまの わ
        a = k * math.pi / 6
        cv.line(16 + 11 * math.cos(a), 12 + 11 * math.sin(a), 16 + 15 * math.cos(a), 12 + 15 * math.sin(a), "b")
    cv.ell(16, 12, 11.5, 11.5, "6")
    cv.poly([(9, 18), (4, 31), (10, 29), (13, 31), (16, 29), (16, 18)], "2")
    cv.ell(16, 12, 9, 8.5, "2", shade="3", light="4")
    cv.mirror()
    cv.rect(8, 19, 23, 20, "5")
    cv.ell(16, 20.5, 1.8, 1.5, "a")
    cv.outline()
    cv.face(10, 10, 0, mouth="smile")
    return entry("teruterusama", TERU, "7=2 8=2 9=2", cv)


KAMADO = {"1": "301810", "2": "D88858", "3": "B06840", "4": "F0B080", "5": "402020", "6": "F8D040", "7": "201010",
          "8": "FFFFFF", "9": "F89070", "a": "E85020", "b": "303038", "c": "585868", "d": "E8E0D0"}


def kamadon():
    cv = Canvas()
    cv.ell(16, 20, 11, 9.5, "2", shade="3", light="4")
    cv.rect(6, 13, 25, 15, "3")                                  # ふち
    cv.ell(16, 13, 9.5, 2.5, "5")                                # うえの あな
    cv.ell(16, 12.5, 6, 1.5, "a")
    cv.outline()
    cv.face(10, 17, 0)
    cv.ell(16, 26.5, 3.5, 2.5, "5")                              # たきぐち
    cv.ell(16, 27, 2.2, 1.6, "a")
    cv.set(16, 26, "6")
    return entry("kamadon", KAMADO, "7=2 8=2 9=2 5=3:20-31 a=3:20-31 6=3:20-31", cv)


def hettsui():
    cv = Canvas()
    cv.ell(16, 4.5, 4, 3, "d")                                   # ゆげ
    cv.ell(13, 2, 2.5, 2, "d")
    cv.ell(16, 10, 9, 5, "b", shade="b", light="c")              # おかま
    cv.rect(5, 12, 26, 13, "c")
    cv.ell(16, 22, 13, 9, "2", shade="3", light="4")
    cv.rect(3, 15, 28, 16, "3")
    cv.outline()
    cv.line(9, 17, 13, 19, "1"), cv.line(22, 17, 18, 19, "1")     # まゆ (おこりがお)
    cv.face(10, 19, 0, blush=False)
    for x in (9, 16, 23):                                        # たきぐち 3つ
        cv.ell(x, 27.5, 2.5, 2, "5")
        cv.ell(x, 28, 1.5, 1.2, "a")
    return entry("hettsui", KAMADO, "7=2 8=2 9=2 5=3:24-31 a=3:24-31", cv)


LANTERN = {"1": "301010", "2": "F05040", "3": "C83028", "4": "F8A090", "5": "303030", "6": "F8F0E0", "7": "201010",
           "8": "FFFFFF", "9": "F8C0A0", "a": "F8D050", "b": "F8F0A0", "c": "F09030", "d": "FFFFFF"}


def chouchibi():
    cv = Canvas()
    cv.rect(11, 3, 20, 5, "5")
    cv.rect(11, 27, 20, 29, "5")
    cv.ell(16, 16, 10, 11.5, "2", shade="3", light="4")
    cv.outline()
    for y in (8, 12, 20, 24):                                    # ほね
        for x in range(4, 28):
            if cv.get(x, y) in "234":
                cv.set(x, y, "3")
    cv.rect(12, 30, 13, 31, "c"), cv.rect(18, 30, 19, 31, "c")
    cv.face(10, 14, 0, mouth="o")
    return entry("chouchibi", LANTERN, "7=2 8=2 9=2", cv)


def matsuribi():
    cv = Canvas()
    for x, y in ((3, 8), (28, 6), (4, 24), (27, 22)):            # まわりの ひ
        cv.ell(x, y, 1.6, 2.2, "c")
        cv.ell(x, y + 0.5, 0.8, 1, "b")
    cv.rect(10, 2, 21, 4, "5")
    cv.rect(10, 26, 21, 28, "5")
    cv.ell(16, 15, 10.5, 11.5, "a", shade="c", light="b")
    cv.outline()
    for y in (7, 11, 19, 23):
        for x in range(5, 27):
            if cv.get(x, y) in "abc":
                cv.set(x, y, "c")
    cv.rect(14, 29, 17, 31, "2")                                 # ふさ
    cv.face(10, 13, 0, mouth="smile")
    return entry("matsuribi", LANTERN, "7=a 8=a 9=a", cv)


MASK = {"1": "282028", "2": "F8F4F0", "3": "D8D0D0", "4": "FFFFFF", "5": "E04040", "6": "F8C050", "7": "201820",
        "8": "FFFFFF", "9": "F8A0A8", "a": "E8B080", "b": "C88858", "c": "6040A0", "d": "F08030", "e": "98C0F8"}


def omenko():
    cv = Canvas()
    cv.line(3, 14, 6, 16, "5"), cv.line(28, 14, 25, 16, "5")     # ひも
    cv.poly([(8, 9), (9, 2), (13, 8)], "2")                      # きつねの みみ
    cv.ell(16, 16, 10, 11, "2", shade="3", light="4")
    cv.mirror()
    cv.poly([(9.5, 4), (10, 7), (12, 7.5)], "5")
    cv.poly([(22.5, 4), (22, 7), (20, 7.5)], "5")
    cv.outline()
    cv.line(9, 13, 13, 15, "5"), cv.line(23, 13, 19, 15, "5")    # くまどり
    cv.face(10, 15, 0, blush=False)
    cv.rect(15, 23, 16, 23, "7")
    cv.ell(16, 7, 1.2, 1.5, "5")
    return entry("omenko", MASK, "7=2 8=2 9=2 5=3:6-26", cv)


def hyottoko():
    cv = Canvas()
    cv.ell(25, 26, 2.5, 3, "d")                                  # ふく ひ
    cv.ell(28, 24, 1.8, 2.2, "6")
    cv.ell(16, 16, 10.5, 11.5, "a", shade="b", light="2")
    cv.rect(5, 6, 26, 9, "e")                                    # てぬぐい
    cv.outline()
    # め (かたほう ちいさい)
    cv.rect(9, 13, 12, 15, "7"), cv.set(10, 14, "8")
    cv.rect(20, 14, 22, 15, "7")
    cv.line(8, 11, 12, 11, "1"), cv.line(19, 12, 23, 11, "1")
    cv.ell(21, 23, 2.2, 2, "1")                                  # とがった くち
    cv.ell(21, 23, 1, 1, "5")
    cv.ell(9, 19, 1.8, 1, "9"), cv.ell(23, 19, 1.8, 1, "9")
    return entry("hyottoko", MASK, "7=a 8=a 9=a 5=a 1=1", cv)


def hannyamen():
    cv = Canvas()
    cv.poly([(7, 10), (3, 0), (6, 1), (11, 8)], "6")             # つの
    cv.ell(16, 17, 11, 12, "2", shade="3", light="4")
    cv.ell(16, 5, 9, 3, "c")                                     # かみ
    cv.mirror()
    cv.outline()
    cv.poly([(7, 12), (13, 14), (13, 17), (8, 16)], "6")         # め (きん)
    cv.poly([(25, 12), (19, 14), (19, 17), (24, 16)], "6")
    cv.rect(10, 15, 11, 16, "7"), cv.rect(21, 15, 22, 16, "7")
    cv.line(6, 10, 13, 13, "1"), cv.line(26, 10, 19, 13, "1")
    cv.poly([(8, 21), (24, 21), (21, 27), (11, 27)], "5")        # おおきな くち
    cv.rect(10, 21, 22, 22, "4")
    cv.poly([(10, 22), (11, 25), (12, 22)], "4"), cv.poly([(22, 22), (21, 25), (20, 22)], "4")
    return entry("hannyamen", MASK, "7=2 6=3:10-20 5=2 4=2:20-28", cv)


CAT = {"1": "302020", "2": "F8F4EC", "3": "D8D0C8", "4": "FFFFFF", "5": "E04848", "6": "F8C840", "7": "201818",
       "8": "FFFFFF", "9": "F8A0B0", "a": "F09040", "b": "302828", "c": "F8E080", "d": "C89828"}


def manekikko():
    cv = Canvas()
    cv.poly([(8, 11), (8, 4), (13, 8)], "2")
    cv.ell(16, 20, 10, 9.5, "2", shade="3", light="4")
    cv.mirror()
    cv.ell(26, 9, 3, 3.5, "2", light="4")                        # あげた て (みぎ)
    cv.rect(25, 12, 27, 15, "2")
    cv.ell(11, 13, 2.5, 2, "a")                                  # ぶち
    cv.outline()
    cv.face(10, 16, 0, mouth="smile")
    cv.rect(9, 23, 22, 24, "5")                                  # くびわ
    cv.ell(16, 25.5, 1.8, 1.8, "6")
    return entry("manekikko", CAT, "7=2 8=2 9=2 6=2", cv)


def manekineko():
    cv = Canvas()
    cv.poly([(8, 11), (8, 4), (13, 8)], "2")
    cv.ell(16, 20, 11, 10, "2", shade="3", light="4")
    cv.ell(4, 8, 3, 3.5, "2", light="4")                         # りょうて
    cv.rect(3, 11, 5, 15, "2")
    cv.mirror()
    cv.ell(11, 12, 2.5, 2, "a")
    cv.ell(21, 13, 2, 1.5, "b")
    cv.outline()
    cv.face(10, 15, 0, mouth="smile")
    cv.rect(8, 21, 23, 22, "5")
    cv.ell(16, 27, 5, 3, "6", shade="d")                         # こばん
    cv.rect(14, 26, 17, 26, "d")
    return entry("manekineko", CAT, "7=2 8=2 9=2 6=2:22-31 d=2:22-31", cv)


KOMA = {"1": "202428", "2": "B8C0C0", "3": "8A9498", "4": "D8E0E0", "5": "68767A", "6": "E8B040", "7": "181818",
        "8": "FFFFFF", "9": "F0A0A0", "a": "C89030", "b": "F8E0A0", "c": "E05040"}


def curls(cv, pts, r, c):
    for x, y in pts:
        cv.ell(x, y, r, r, c)
        cv.set(x, y, "3")


def komakko():
    cv = Canvas()
    cv.ell(16, 21, 10, 9, "2", shade="3", light="4")
    cv.ell(7, 11, 3, 3.5, "5")                                   # まきみみ
    cv.mirror()
    curls(cv, ((12, 12), (16, 11), (20, 12)), 2, "5")
    cv.outline()
    cv.face(10, 17, 0, mouth="o")
    return entry("komakko", KOMA, "7=2 8=2 9=2", cv)


def komainu():
    cv = Canvas()
    curls(cv, ((5, 12), (5, 18), (7, 7), (11, 4)), 3.2, "5")     # たてがみ
    cv.ell(16, 23, 10, 8, "2", shade="3", light="4")
    cv.ell(16, 13, 8, 7, "2", shade="3", light="4")
    cv.mirror()
    curls(cv, ((16, 4),), 3, "5")
    cv.ell(16, 18, 3.5, 2.2, "4")                                # はな
    cv.outline()
    cv.face(10, 11, 0, blush=False)
    cv.rect(14, 17, 17, 18, "7")
    cv.rect(13, 20, 18, 20, "1")
    curls(cv, ((24, 28),), 2.2, "5")
    return entry("komainu", KOMA, "7=2 8=2 9=2", cv)


def aunjishi():
    cv = Canvas()
    curls(cv, ((4, 12), (3, 19), (6, 6), (10, 3), (5, 25)), 3.6, "a")     # きんの たてがみ
    cv.poly([(15, 6), (16, 0), (17, 6)], "b")                    # つの
    cv.ell(16, 23, 10.5, 8, "2", shade="3", light="4")
    cv.ell(16, 13, 8.5, 7.5, "2", shade="3", light="4")
    cv.mirror()
    cv.ell(16, 18, 3.8, 2.4, "4")
    cv.outline()
    cv.line(8, 9, 12, 10, "1"), cv.line(23, 9, 19, 10, "1")
    cv.face(10, 11, 0, blush=False)
    cv.rect(14, 17, 17, 18, "7")
    cv.poly([(12, 20), (19, 20), (18, 23), (13, 23)], "c")       # あ の くち
    cv.rect(10, 26, 21, 27, "c")                                 # まえかけ
    cv.ell(16, 28.5, 2, 1.5, "6")
    return entry("aunjishi", KOMA, "7=2 8=2 9=2 c=2:18-24", cv)


# ================================================================ だい2しょう: ほのおの やま・かみなり とうげ・なるかみの さと
LAVA = {"1": "201010", "2": "504048", "3": "383038", "4": "686070", "5": "F86020", "6": "F8B030", "7": "FFE080",
        "8": "FFFFFF", "9": "F89070", "a": "E04018", "b": "A82810", "c": "D8D8E0", "d": "907880"}


def cracks(cv, pts, c="5"):
    for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
        cv.line(x0, y0, x1, y1, c)


def glow_eyes(cv, lx, ey):
    for ex in (lx, 31 - lx - 2):
        cv.rect(ex, ey, ex + 2, ey + 1, "7")
        cv.set(ex + 1, ey, "8")


def chibimagu():
    cv = Canvas()
    cv.ell(16, 21, 10, 8.5, "2", shade="3", light="4")
    cv.ell(16, 13.5, 6, 3, "2", light="4")
    cv.mirror()
    cv.outline()
    cracks(cv, ((9, 14), (11, 18), (9, 22), (12, 26)))
    cracks(cv, ((22, 14), (20, 19), (23, 24)))
    cv.ell(16, 11, 2, 1.5, "6")
    glow_eyes(cv, 10, 18)
    return entry("chibimagu", LAVA, "7=2 8=2", cv)


def iwahomura():
    cv = Canvas()
    cv.ell(16, 24, 14, 6, "a", shade="b", light="6")             # ながれる ようがん
    cv.ell(16, 16, 9, 9, "5", shade="a", light="6")
    cv.poly([(10, 9), (13, 4), (15, 9)], "5")
    cv.poly([(18, 8), (21, 3), (22, 9)], "5")
    for x, y, r in ((9, 20, 2.5), (23, 19, 2), (16, 25, 3), (5, 25, 2), (27, 25, 2)):
        cv.ell(x, y, r, r * 0.7, "2", light="4")                 # かたまった いわ
    cv.outline()
    glow_eyes(cv, 10, 14)
    cv.rect(14, 18, 17, 18, "b")
    return entry("iwahomura", LAVA, "7=5 8=5", cv)


def takeiwa():
    cv = Canvas()
    for x, y in ((14, 2), (17, 0), (12, 0)):                     # けむり
        cv.ell(x, y + 1, 2, 1.5, "d")
    cv.poly([(9, 10), (12, 4), (20, 4), (23, 10)], "2")          # かざんの あたま
    cv.ell(16, 4.5, 4, 1.2, "5")
    cv.ell(16, 18, 12, 10, "2", shade="3", light="4")
    cv.ell(4, 19, 3.5, 5, "2", shade="3")                        # うで
    cv.ell(28, 19, 3.5, 5, "2", shade="3")
    cv.rect(8, 27, 13, 31, "3"), cv.rect(19, 27, 24, 31, "3")
    cv.outline()
    cracks(cv, ((6, 6), (8, 9)), "5")
    cracks(cv, ((12, 22), (16, 25), (20, 22)), "5")
    cracks(cv, ((3, 17), (5, 21)), "6"), cracks(cv, ((29, 17), (27, 21)), "6")
    cv.line(9, 12, 13, 14, "1"), cv.line(23, 12, 19, 14, "1")
    glow_eyes(cv, 10, 15)
    return entry("takeiwa", LAVA, "7=2 8=2", cv)


FLINT = {"1": "202028", "2": "C8CCD8", "3": "9098A8", "4": "F0F4F8", "5": "F8D040", "6": "F87030", "7": "202028",
         "8": "FFFFFF", "9": "F8A0A0", "a": "B88858", "b": "8A6038", "c": "F8F8FF", "d": "88B8F8", "e": "5878D8"}


def spark(cv, x, y, r, c="5"):
    cv.line(x - r, y, x + r, y, c), cv.line(x, y - r, x, y + r, c)
    cv.set(x - 1, y - 1, c), cv.set(x + 1, y + 1, c), cv.set(x + 1, y - 1, c), cv.set(x - 1, y + 1, c)


def hiuchikko():
    cv = Canvas()
    cv.poly([(6, 18), (10, 9), (19, 7), (26, 12), (27, 22), (20, 28), (9, 27)], "2")
    cv.poly([(19, 7), (26, 12), (27, 22), (20, 28), (17, 20)], "3")
    cv.poly([(10, 9), (19, 7), (16, 13)], "4")
    cv.outline()
    spark(cv, 27, 5, 3)
    spark(cv, 5, 7, 2, "6")
    cv.face(10, 15, 0)
    return entry("hiuchikko", FLINT, "7=2 8=2 9=2", cv)


def hikirine():
    cv = Canvas()
    cv.ell(16, 28, 5, 3, "6")                                    # ほのお (した)
    cv.ell(16, 28, 3, 2, "5")
    cv.rect(3, 26, 28, 27, "b")                                  # だい
    cv.ell(16, 15, 7, 10, "a", shade="b")                        # きの ぼう (からだ)
    cv.rect(2, 9, 30, 9, "3")                                    # ゆみの いと
    cv.line(2, 9, 2, 11, "b"), cv.line(30, 9, 30, 11, "b")
    cv.ell(16, 4, 4, 2.5, "b")
    cv.outline()
    cv.face(11, 13, 0, mouth="smile")
    return entry("hikirine", FLINT, "7=a 8=a 9=a", cv)


def imibi():
    cv = Canvas()
    cv.poly([(16, 0), (23, 10), (27, 20), (22, 29), (10, 29), (5, 20), (9, 10)], "c")
    cv.poly([(16, 6), (21, 15), (21, 24), (16, 28), (11, 24), (11, 15)], "d")
    cv.poly([(16, 14), (19, 21), (16, 27), (13, 21)], "e")
    cv.poly([(5, 20), (2, 12), (8, 15)], "c"), cv.poly([(27, 20), (30, 12), (24, 15)], "c")
    cv.outline()
    cv.face(10, 16, 0, blush=False)
    return entry("imibi", FLINT, "7=d 8=d", cv)


ROCK = {"1": "201818", "2": "A8A0A0", "3": "807878", "4": "D0C8C8", "5": "E8D8A0", "6": "F8F8F8", "7": "201818",
        "8": "FFFFFF", "9": "F0A0A0", "a": "C8B078", "b": "302838", "c": "6A6068"}


def koroishi():
    cv = Canvas()
    cv.ell(16, 21, 11, 8.5, "2", shade="3", light="4")
    cv.outline()
    cv.ell(22, 16, 1.5, 1, "4"), cv.ell(9, 25, 1.2, 0.8, "3")
    cv.face(10, 18, 0)
    return entry("koroishi", ROCK, "7=2 8=2 9=2", cv)


def shimenawa(cv, y, x0, x1):
    for x in range(x0, x1 + 1):
        if cv.get(x, y) != "." or cv.get(x, y + 1) != ".":
            cv.set(x, y, "a" if x % 2 else "5")
            cv.set(x, y + 1, "5" if x % 2 else "a")


def shide(cv, x, y):
    pts = [(x, y), (x + 2, y), (x + 2, y + 2), (x, y + 2), (x, y + 4), (x + 2, y + 4)]
    for (a, b), (c, d) in zip(pts, pts[1:]):
        cv.line(a, b, c, d, "6")


def iwakura():
    cv = Canvas()
    cv.ell(16, 17, 14, 13, "2", shade="3", light="4")
    cv.outline()
    shimenawa(cv, 11, 2, 29)
    shide(cv, 9, 13), shide(cv, 21, 13)
    cv.face(10, 18, 0, blush=False)
    return entry("iwakura", ROCK, "7=2 8=2", cv)


def iwanagame():
    cv = Canvas()
    cv.poly([(7, 12), (3, 30), (10, 30), (10, 16)], "b")         # ながい かみ
    cv.ell(16, 24, 11, 7.5, "2", shade="3", light="4")           # いわの からだ
    cv.ell(16, 12, 7, 7, "4", shade="2")
    cv.ell(16, 7, 8, 4.5, "b")
    cv.mirror()
    cv.ell(16, 3, 2.5, 2, "5")
    cv.outline()
    shimenawa(cv, 18, 4, 27)
    cv.face(11, 11, 0, blush=True)
    return entry("iwanagame", ROCK, "7=4 8=4 9=4", cv)


BONFIRE = {"1": "201810", "2": "F8A030", "3": "E86020", "4": "FFE080", "5": "70A050", "6": "C8A860", "7": "201810",
           "8": "FFFFFF", "9": "F8A080", "a": "E84030", "b": "F8F0E0"}


def dondobi():
    cv = Canvas()
    cv.poly([(16, 0), (22, 8), (26, 18), (6, 18), (10, 8)], "2")  # ほのお
    cv.poly([(16, 5), (20, 12), (21, 18), (11, 18), (12, 12)], "4")
    cv.poly([(5, 30), (16, 14), (27, 30)], "6")                   # わら
    cv.line(9, 30, 14, 16, "5"), cv.line(23, 30, 18, 16, "5")     # たけ
    cv.line(10, 30, 15, 16, "5"), cv.line(22, 30, 17, 16, "5")
    cv.outline()
    cv.rect(8, 22, 23, 22, "a")
    shide_c = (11, 24)
    for x in (11, 19):
        cv.rect(x, 24, x + 1, 27, "b")
    cv.face(10, 10, 0, blush=False, mouth="o")
    return entry("dondobi", BONFIRE, "7=2 8=2", cv)


SMITH = {"1": "201818", "2": "A07050", "3": "7A5038", "4": "C89870", "5": "606878", "6": "9098A8", "7": "201818",
         "8": "FFFFFF", "9": "F0A090", "a": "F8F8F8", "b": "E04030", "c": "D8E0F0", "d": "F8B040"}


def fuigon():
    cv = Canvas()
    cv.ell(7, 6, 3, 2, "c"), cv.ell(3, 9, 2, 1.5, "c")           # かぜ
    cv.poly([(5, 14), (26, 10), (26, 28), (5, 26)], "2")
    cv.poly([(5, 20), (26, 18), (26, 28), (5, 26)], "3")
    cv.rect(26, 15, 30, 18, "5")                                  # とって
    cv.rect(1, 18, 5, 21, "5")                                    # ふきぐち
    cv.outline()
    cv.face(10, 16, 0)
    return entry("fuigon", SMITH, "7=2 8=2 9=2", cv)


def mahitotsu():
    cv = Canvas()
    cv.rect(25, 4, 30, 9, "5"), cv.rect(27, 9, 28, 20, "3")       # かなづち
    cv.ell(16, 21, 10, 9, "2", shade="3", light="4")
    cv.ell(16, 11, 8, 7.5, "4", shade="2")
    cv.ell(16, 5, 8.5, 3, "1")                                    # かみ
    cv.outline()
    cv.rect(8, 6, 24, 7, "b")                                     # はちまき
    cv.ell(16, 11, 4, 3.5, "a")                                   # ひとつめ
    cv.ell(16, 11.5, 2, 2.2, "7")
    cv.set(15, 10, "8")
    cv.rect(12, 18, 20, 27, "1"), cv.rect(13, 19, 19, 27, "6")     # まえかけ
    cv.rect(14, 15, 17, 15, "1")
    return entry("mahitotsu", SMITH, "a=4 7=4 8=4 6=2:17-28 1=1", cv)


ELEC = {"1": "302010", "2": "F8E040", "3": "D8B020", "4": "FFF8B0", "5": "6878A8", "6": "485880", "7": "302010",
        "8": "FFFFFF", "9": "F8A0A0", "a": "98A8D0", "b": "F8F8F8", "c": "C8C8D0", "d": "D85030", "e": "F0B040"}


def zig(cv, pts, c):
    for (a, b), (x, y) in zip(pts, pts[1:]):
        cv.line(a, b, x, y, c)


def biriko():
    cv = Canvas()
    for k in range(8):                                            # とげとげ
        a = k * math.pi / 4
        cv.poly([(16 + 8 * math.cos(a - 0.3), 19 + 8 * math.sin(a - 0.3)), (16 + 13 * math.cos(a), 19 + 13 * math.sin(a)),
                 (16 + 8 * math.cos(a + 0.3), 19 + 8 * math.sin(a + 0.3))], "3")
    cv.ell(16, 19, 9, 9, "2", shade="3", light="4")
    cv.outline()
    cv.face(10, 16, 0, mouth="smile")
    return entry("biriko", ELEC, "7=2 8=2 9=2", cv)


def inazuma():
    cv = Canvas()
    cv.poly([(19, 0), (8, 15), (15, 15), (9, 31), (25, 12), (17, 12), (24, 0)], "2")
    cv.poly([(19, 0), (13, 9), (17, 9), (22, 1)], "4")
    cv.outline()
    rice = [(25, 15), (26, 18), (27, 21)]
    for x, y in rice:
        cv.ell(x, y, 1.5, 1.2, "e")
    cv.rect(13, 12, 14, 13, "7"), cv.rect(18, 12, 19, 13, "7")
    cv.set(13, 12, "8"), cv.set(18, 12, "8")
    return entry("inazuma", ELEC, "7=2 8=2", cv)


def mikazuchi():
    cv = Canvas()
    cv.rect(15, 22, 16, 31, "c")                                  # つるぎ (した)
    cv.rect(11, 21, 20, 22, "e")
    cv.ell(16, 15, 9.5, 8, "5", shade="6", light="a")            # よろい
    cv.ell(16, 8, 6, 5.5, "2", shade="3", light="4")
    cv.poly([(8, 5), (5, 0), (11, 3)], "e")                       # かぶとの つの
    cv.poly([(24, 5), (27, 0), (21, 3)], "e")
    cv.ell(16, 3.5, 6, 2, "6")
    cv.outline()
    zig(cv, ((3, 10), (6, 14), (4, 15), (7, 20)), "2")
    zig(cv, ((29, 10), (26, 14), (28, 15), (25, 20)), "2")
    cv.line(11, 6, 14, 7, "1"), cv.line(21, 6, 18, 7, "1")
    cv.rect(12, 8, 13, 9, "7"), cv.rect(18, 8, 19, 9, "7")
    cv.rect(11, 15, 20, 15, "e")
    return entry("mikazuchi", ELEC, "7=2 8=2", cv)


def raiten():
    cv = Canvas()
    zig(cv, ((4, 28), (2, 22), (6, 22), (3, 14)), "2")            # しっぽ (いなずま)
    zig(cv, ((5, 28), (3, 22), (7, 22), (4, 14)), "2")
    cv.ell(17, 21, 10, 8, "a", shade="5", light="b")
    cv.poly([(10, 14), (11, 7), (15, 12)], "a"), cv.poly([(24, 14), (23, 7), (19, 12)], "a")
    cv.outline()
    cv.face(11, 18, 0)
    cv.rect(16, 23, 18, 23, "7")
    return entry("raiten", ELEC, "7=a 8=a 9=a", cv)


def raijuu():
    cv = Canvas()
    for k, y in enumerate((6, 11, 16)):                           # いなずまの たてがみ
        zig(cv, ((3, y + 2), (7, y), (6, y + 3), (10, y + 1)), "2")
        zig(cv, ((28, y + 2), (24, y), (25, y + 3), (21, y + 1)), "2")
    cv.ell(16, 22, 12, 7.5, "a", shade="5", light="b")
    cv.ell(16, 13, 8, 7, "a", shade="5", light="b")
    cv.poly([(9, 9), (9, 2), (13, 7)], "a"), cv.poly([(23, 9), (23, 2), (19, 7)], "a")
    cv.outline()
    cv.line(9, 10, 13, 11, "1"), cv.line(22, 10, 18, 11, "1")
    cv.face(10, 11, 0, blush=False)
    cv.rect(14, 16, 17, 16, "7")
    cv.rect(7, 29, 9, 30, "c"), cv.rect(22, 29, 24, 30, "c")
    return entry("raijuu", ELEC, "7=a 8=a 9=a", cv)


def kumobiri():
    cv = Canvas()
    for x, y, r in ((9, 17, 6), (16, 13, 7.5), (23, 17, 6), (16, 20, 8)):
        cv.ell(x, y, r, r * 0.85, "c", shade="6")
    cv.outline()
    zig(cv, ((13, 26), (11, 29), (14, 29), (12, 31)), "2")
    zig(cv, ((21, 26), (19, 28), (22, 28), (20, 31)), "2")
    cv.face(10, 14, 0)
    return entry("kumobiri", ELEC, "7=c 8=c 9=c", cv)


def hesotori():
    cv = Canvas()
    cv.poly([(13, 6), (14, 1), (16, 5)], "e")                     # つの
    cv.ell(16, 16, 9, 8.5, "d", shade="b", light="9")
    cv.ell(16, 8.5, 6, 2, "1")                                    # かみ
    cv.ell(5, 18, 2.5, 2.5, "d"), cv.ell(27, 18, 2.5, 2.5, "d")
    cv.rect(8, 23, 24, 28, "2")                                   # とらの パンツ
    cv.outline()
    for x in range(8, 25, 3):
        cv.line(x, 23, x + 1, 28, "1")
    cv.face(10, 13, 0, blush=False, mouth="smile")
    cv.rect(10, 29, 13, 30, "d"), cv.rect(19, 29, 22, 30, "d")
    return entry("hesotori", ELEC, "7=d 8=d 9=d", cv)


def shideppi():
    cv = Canvas()
    cv.rect(6, 2, 25, 4, "e")                                     # しめなわ
    pts = [(12, 5), (20, 5), (20, 12), (11, 12), (11, 19), (21, 19), (21, 27), (12, 27)]
    cv.poly([(10, 5), (22, 5), (22, 12), (13, 12), (13, 19), (23, 19), (23, 28), (10, 28), (10, 21),
             (19, 21), (19, 14), (10, 14)], "b")
    cv.outline()
    cv.rect(14, 7, 15, 8, "7"), cv.rect(18, 7, 19, 8, "7")
    cv.set(16, 10, "7"), cv.set(17, 10, "7")
    zig(cv, ((27, 12), (25, 15), (28, 16), (26, 20)), "2")
    return entry("shideppi", ELEC, "7=b", cv)


def oonusa():
    cv = Canvas()
    cv.rect(15, 14, 16, 31, "a")                                  # ぼう
    for k in range(7):                                            # たくさんの しで
        x = 4 + k * 4
        zig(cv, ((x, 6), (x + 2, 8), (x, 11), (x + 2, 14), (x, 17)), "b")
        zig(cv, ((x + 1, 6), (x + 3, 8), (x + 1, 11), (x + 3, 14), (x + 1, 17)), "b")
    cv.ell(16, 6, 8, 4, "e", shade="3")
    cv.outline()
    cv.rect(12, 5, 13, 6, "7"), cv.rect(18, 5, 19, 6, "7")
    return entry("oonusa", ELEC, "7=e", cv)


KITE = {"1": "302020", "2": "F8F0E0", "3": "D8C8B0", "4": "FFFFFF", "5": "E04030", "6": "3858A8", "7": "201818",
        "8": "FFFFFF", "9": "F8A0A0", "a": "A87848", "b": "F8C040", "c": "1A1A1A"}


def takoppi():
    cv = Canvas()
    cv.poly([(16, 2), (27, 13), (16, 24), (5, 13)], "2")
    cv.poly([(16, 2), (27, 13), (16, 13)], "5")
    cv.poly([(16, 24), (5, 13), (16, 13)], "6")
    cv.line(16, 2, 16, 24, "a"), cv.line(5, 13, 27, 13, "a")
    cv.outline()
    zig(cv, ((16, 25), (18, 27), (15, 29), (17, 31)), "5")
    cv.face(10, 10, 0)
    return entry("takoppi", KITE, "7=2 8=2 9=2", cv)


def yakkodako():
    cv = Canvas()
    cv.rect(1, 12, 30, 17, "6")                                   # ひろげた うで (そで)
    cv.rect(1, 12, 4, 17, "5"), cv.rect(27, 12, 30, 17, "5")
    cv.rect(9, 12, 22, 27, "6")
    cv.poly([(9, 27), (13, 31), (16, 27), (19, 31), (22, 27)], "6")
    cv.rect(13, 14, 18, 26, "2")
    cv.ell(16, 7, 6, 5.5, "2", shade="3")
    cv.rect(10, 1, 21, 3, "c")
    cv.outline()
    cv.face(11, 6, 0, mouth="smile")
    cv.ell(16, 20, 2, 2, "5")
    return entry("yakkodako", KITE, "7=2 8=2 9=2", cv)


BEKO = {"1": "301010", "2": "E03028", "3": "B02018", "4": "F87060", "5": "1A1A1A", "6": "F8D040", "7": "201010",
        "8": "FFFFFF", "9": "F8A0A0", "a": "F8F0E0", "b": "306830"}


def bekokko():
    cv = Canvas()
    cv.ell(17, 22, 10, 6.5, "2", shade="3", light="4")
    cv.rect(9, 27, 11, 30, "5"), cv.rect(22, 27, 24, 30, "5")
    cv.ell(11, 14, 7, 6, "2", shade="3", light="4")               # くび (ゆらゆら)
    cv.poly([(5, 9), (3, 5), (7, 8)], "a"), cv.poly([(16, 9), (18, 5), (14, 8)], "a")
    cv.outline()
    for x, y in ((18, 20), (22, 22), (25, 19)):
        cv.ell(x, y, 1.3, 1.3, "6")
    cv.rect(7, 13, 8, 14, "7"), cv.rect(14, 13, 15, 14, "7")
    cv.ell(11, 18, 3, 1.5, "a")
    return entry("bekokko", BEKO, "7=2 8=2 a=2:15-20", cv)


def akabeko():
    cv = Canvas()
    cv.ell(17, 21, 13, 8, "2", shade="3", light="4")
    cv.rect(6, 27, 9, 31, "5"), cv.rect(24, 27, 27, 31, "5")
    cv.ell(9, 12, 8, 7, "2", shade="3", light="4")
    cv.poly([(2, 7), (0, 1), (5, 6)], "a"), cv.poly([(16, 7), (18, 1), (13, 6)], "a")
    cv.outline()
    cv.rect(16, 14, 29, 15, "5")                                  # もよう
    for x, y in ((17, 20), (22, 23), (26, 19), (20, 26)):
        cv.ell(x, y, 1.6, 1.6, "6")
    cv.rect(5, 11, 6, 12, "7"), cv.rect(12, 11, 13, 12, "7")
    cv.ell(9, 16.5, 3.5, 1.8, "a")
    cv.ell(9, 7, 2, 1.2, "6")
    return entry("akabeko", BEKO, "7=2 8=2 a=2:14-19", cv)


def korodaruma():
    cv = Canvas()
    cv.ell(16, 19, 10.5, 11, "2", shade="3", light="4")
    cv.outline()
    cv.ell(16, 16, 6, 5, "a")                                     # かお
    cv.rect(11, 12, 13, 12, "5"), cv.rect(18, 12, 20, 12, "5")    # まゆ
    for ex in (12, 18):
        cv.rect(ex, 15, ex + 1, 16, "7")
    cv.ell(16, 26, 5, 2, "6")
    return entry("korodaruma", BEKO, "a=2 5=3 7=2", cv)


def oodaruma():
    cv = Canvas()
    cv.ell(16, 18, 13, 13, "2", shade="3", light="4")
    cv.outline()
    cv.ell(16, 15, 8, 6.5, "a")
    cv.poly([(8, 11), (13, 9), (13, 11)], "5"), cv.poly([(24, 11), (19, 9), (19, 11)], "5")
    cv.ell(12, 14, 2.2, 2.2, "8")
    cv.ell(12, 14, 1.2, 1.2, "7")                                 # かたほうだけ め
    cv.ell(20, 14, 2.2, 2.2, "8")
    cv.poly([(9, 18), (16, 21), (23, 18), (16, 19)], "5")         # ひげ
    cv.rect(10, 25, 22, 27, "6")
    cv.rect(13, 25, 19, 27, "b")
    return entry("oodaruma", BEKO, "a=2 5=3 7=2 8=2 b=6", cv)


# ================================================================ だい3しょう: くろがね こうざん・たたらの まち
STEEL = {"1": "202028", "2": "C0C8D8", "3": "8890A8", "4": "F0F4FF", "5": "6A3828", "6": "8A5038", "7": "202028",
         "8": "FFFFFF", "9": "F0A0A0", "a": "E8C050", "b": "B08828", "c": "F8F8F8", "d": "C03030", "e": "303848"}


def kogatana():
    cv = Canvas()
    cv.poly([(13, 16), (16, 1), (19, 16)], "2")                  # は
    cv.poly([(16, 1), (19, 16), (16, 16)], "3")
    cv.line(15, 4, 15, 14, "4")
    cv.rect(9, 16, 22, 18, "a")                                   # つば
    cv.ell(16, 24, 6, 6, "6", shade="5")                         # つか (からだ)
    cv.outline()
    cv.line(12, 28, 20, 29, "e")
    cv.face(11, 21, 0, blush=False)
    return entry("kogatana", STEEL, "7=6 8=6", cv)


def tachimaru():
    cv = Canvas()
    cv.poly([(24, 1), (27, 2), (14, 20), (11, 18)], "2")         # かたなを せおう
    cv.ell(16, 22, 9, 8, "e", shade="1", light="3")              # はかま
    cv.ell(16, 12, 7, 6.5, "c", shade="2")
    cv.ell(16, 7, 7.5, 3, "1")
    cv.rect(15, 2, 17, 5, "1")                                    # まげ
    cv.outline()
    cv.rect(5, 18, 27, 19, "d")                                   # おび
    cv.face(10, 11, 0, blush=False)
    cv.line(10, 9, 13, 10, "1"), cv.line(21, 9, 18, 10, "1")
    return entry("tachimaru", STEEL, "c=2 7=2 8=2", cv)


def futsunomitama():
    cv = Canvas()
    for k, (x, y) in enumerate(((4, 6), (28, 6), (3, 22), (29, 22))):
        cv.ell(x, y, 1.5, 1.5, "a")
    cv.poly([(14, 22), (16, 0), (18, 22)], "4")                   # ひかる つるぎ
    cv.poly([(16, 0), (18, 22), (16, 22)], "2")
    cv.ell(16, 21, 12, 5, "a", shade="b")                         # つば (わ)
    cv.ell(16, 21, 7, 2.5, "2", shade="3")
    cv.rect(13, 24, 19, 31, "5")
    cv.outline()
    cv.ell(16, 21, 3, 1.5, "c")
    cv.face(10, 18, 0, blush=False)
    return entry("futsunomitama", STEEL, "7=a 8=a", cv)


MIRROR = {"1": "202020", "2": "C89048", "3": "9A6830", "4": "E8C070", "5": "B8D8E8", "6": "E8F8FF", "7": "202020",
          "8": "FFFFFF", "9": "F0A0A0", "a": "60A898", "b": "407868", "c": "E04040", "d": "F8F0C0",
          "e": "9A5A30", "f": "6A3820"}


def kagamikko():
    cv = Canvas()
    cv.ell(16, 17, 13, 13, "2", shade="3", light="4")
    cv.ell(16, 17, 10, 10, "5", light="6")
    cv.outline()
    cv.line(9, 11, 12, 8, "6"), cv.line(10, 13, 14, 9, "6")
    cv.ell(16, 3, 3, 1.5, "c")
    cv.face(10, 15, 0)
    return entry("kagamikko", MIRROR, "5=3 6=3 7=3 8=3 9=3", cv)


def masokagami():
    cv = Canvas()
    for k in range(12):                                            # ふちの もよう
        a = k * math.pi / 6
        cv.ell(16 + 14 * math.cos(a), 15 + 14 * math.sin(a), 2, 2, "a", shade="b")
    cv.ell(16, 15, 13, 13, "2", shade="3", light="4")
    cv.ell(16, 15, 9.5, 9.5, "5", light="6")
    cv.rect(13, 27, 19, 31, "c")                                   # ふさ
    cv.outline()
    cv.line(9, 9, 13, 6, "6"), cv.line(10, 12, 15, 7, "6"), cv.line(19, 22, 22, 20, "6")
    cv.face(10, 13, 0, blush=False)
    return entry("masokagami", MIRROR, "5=3 6=3 7=3 8=3", cv)


def kobankko():
    cv = Canvas()
    cv.ell(16, 17, 9, 13, "4", shade="2", light="d")
    cv.outline()
    for y in (8, 25):
        cv.line(12, y, 20, y, "3")
    cv.rect(11, 20, 20, 22, "3")
    cv.face(11, 13, 0, mouth="smile")
    return entry("kobankko", MIRROR, "7=4 8=4 d=4", cv)


def senryou():
    cv = Canvas()
    for x, y in ((6, 6), (26, 5), (16, 1)):
        cv.ell(x, y, 3, 2, "4", shade="2")                         # こばんが あふれる
    cv.rect(3, 8, 28, 13, "3")                                     # ふた
    cv.rect(3, 13, 28, 29, "e")
    cv.rect(3, 13, 28, 15, "f")
    cv.outline()
    cv.rect(3, 21, 28, 22, "1")
    for x in (3, 15, 27):
        cv.rect(x, 13, x + 1, 29, "2")
    cv.rect(13, 22, 18, 26, "4")
    cv.face(9, 16, 0, blush=False, mouth="smile")
    return entry("senryou", MIRROR, "7=e 8=e", cv)


def kabutokko():
    cv = Canvas()
    cv.poly([(6, 12), (3, 0), (11, 9)], "a"), cv.poly([(26, 12), (29, 0), (21, 9)], "a")   # くわがた
    cv.ell(16, 13, 11, 8, "e", shade="1", light="3")
    cv.ell(16, 15, 15, 3, "e", shade="1")                          # しころ
    cv.ell(16, 22, 8, 7.5, "c", shade="2")
    cv.outline()
    cv.ell(16, 9, 2.5, 2.5, "a")
    cv.face(11, 20, 0, mouth="smile")
    return entry("kabutokko", STEEL, "c=3 7=3 8=3 9=3", cv)


HANIWA = {"1": "3A2010", "2": "D88A58", "3": "B06A40", "4": "F0B080", "5": "8A4A28", "6": "60B0E0", "7": "3A2010",
          "8": "3A2010", "9": "E87058", "a": "A08060"}


def haniwakko():
    cv = Canvas()
    cv.ell(16, 11, 8, 8.5, "2", shade="3", light="4")
    cv.rect(10, 17, 21, 31, "2"), cv.rect(18, 17, 21, 31, "3")
    cv.ell(5, 21, 2.5, 4, "2", shade="3"), cv.ell(27, 17, 2.5, 4, "2", shade="3")
    cv.outline()
    for ex in (11, 18):                                            # ぽっかり あいた め
        cv.rect(ex, 9, ex + 2, 10, "1")
    cv.ell(16, 15, 1.5, 2, "1")
    cv.rect(10, 24, 21, 24, "5")
    return entry("haniwakko", HANIWA, "1=1", cv)


def haniwahei():
    cv = Canvas()
    cv.ell(16, 6, 9, 3, "5")                                       # かぶと
    cv.rect(13, 1, 18, 4, "5")
    cv.ell(16, 11, 7, 6, "2", shade="3", light="4")
    cv.rect(7, 16, 24, 26, "2"), cv.rect(18, 16, 24, 26, "3")
    for y in (18, 21, 24):
        cv.rect(7, y, 24, y, "5")
    cv.rect(26, 6, 27, 28, "a")                                     # ほこ
    cv.poly([(25, 6), (26.5, 1), (28, 6)], "a")
    cv.rect(9, 26, 14, 31, "3"), cv.rect(17, 26, 22, 31, "3")
    cv.outline()
    for ex in (12, 18):
        cv.rect(ex, 10, ex + 1, 11, "1")
    cv.rect(15, 14, 16, 14, "1")
    return entry("haniwahei", HANIWA, "1=1", cv)


NAMAZU = {"1": "201818", "2": "707890", "3": "505870", "4": "9098B0", "5": "D8D0C0", "6": "A8A088", "7": "201818",
          "8": "FFFFFF", "9": "F0A0A0", "a": "C8A048"}


def namazun():
    cv = Canvas()
    cv.ell(16, 20, 13, 8, "2", shade="3", light="4")
    cv.ell(16, 24, 9, 3.5, "5")
    cv.poly([(26, 18), (31, 13), (31, 25)], "3")                    # しっぽ
    cv.outline()
    cv.line(3, 21, 0, 25, "1"), cv.line(29, 21, 31, 26, "1")
    cv.line(6, 22, 3, 28, "1")
    cv.face(9, 15, 0, blush=False, mouth="smile")
    return entry("namazun", NAMAZU, "5=2 7=2 8=2", cv)


def oonamazu():
    cv = Canvas()
    cv.ell(16, 4, 5, 3, "6", shade="a")                              # かなめいし
    cv.ell(16, 19, 15, 11, "2", shade="3", light="4")
    cv.ell(16, 24, 11, 5, "5")
    cv.outline()
    for k in (0, 1):
        sx = 2 + k * 2
        cv.line(sx, 20, 0, 28 + k, "1")
        cv.line(31 - sx, 20, 31, 28 + k, "1")
    cv.line(9, 11, 13, 13, "1"), cv.line(23, 11, 19, 13, "1")
    cv.face(9, 13, 0, blush=False)
    cv.rect(11, 21, 20, 21, "1")
    return entry("oonamazu", NAMAZU, "5=2 7=2 8=2", cv)


BAT = {"1": "181020", "2": "584870", "3": "403458", "4": "786890", "5": "A88CC8", "6": "F8F8F8", "7": "F8D040",
       "8": "FFFFFF", "9": "E890B0", "a": "302040", "b": "F8F0A0"}


def koumorin():
    cv = Canvas()
    cv.rect(15, 0, 16, 4, "1")                                     # ぶらさがる
    cv.poly([(16, 10), (2, 6), (4, 14), (1, 20), (8, 18), (13, 24)], "3")
    cv.ell(16, 15, 7, 8, "2", shade="3", light="4")
    cv.poly([(11, 22), (9, 26), (14, 24)], "2")
    cv.mirror()
    cv.outline()
    cv.rect(11, 15, 12, 16, "7"), cv.rect(19, 15, 20, 16, "7")
    cv.set(14, 19, "6"), cv.set(17, 19, "6")
    return entry("koumorin", BAT, "7=2 6=2", cv)


def yorunotobari():
    cv = Canvas()
    cv.poly([(16, 9), (0, 2), (1, 12), (0, 22), (5, 19), (8, 26), (12, 22), (16, 28)], "a")
    cv.poly([(16, 12), (3, 7), (3, 15), (8, 19), (12, 19)], "3")
    for x, y in ((4, 9), (8, 14), (5, 17)):
        cv.set(x, y, "b")
    cv.ell(16, 13, 6, 7, "2", shade="3", light="4")
    cv.poly([(11, 8), (11, 2), (14, 7)], "2")
    cv.mirror()
    cv.outline()
    cv.ell(16, 22, 3, 1.5, "5")
    cv.rect(12, 12, 13, 13, "7"), cv.rect(18, 12, 19, 13, "7")
    cv.set(15, 17, "6"), cv.set(16, 17, "6")
    return entry("yorunotobari", BAT, "7=2 6=2 b=a", cv)


KAMA = {"1": "201818", "2": "5A5868", "3": "403E4C", "4": "7C7A8C", "5": "B07838", "6": "D8A060", "7": "201818",
        "8": "FFFFFF", "9": "F0A0A0", "a": "F8F8F8", "b": "C8C0B8", "c": "6A4830"}


def chagamaru():
    cv = Canvas()
    for x, y in ((14, 2), (18, 1), (16, 4)):
        cv.ell(x, y, 1.8, 1.4, "a")                                 # ゆげ
    cv.rect(13, 6, 18, 8, "3")
    cv.ell(16, 19, 12, 10, "2", shade="3", light="4")
    cv.rect(2, 15, 29, 16, "3")                                     # はね
    cv.ell(16, 9, 6, 2, "3")
    cv.outline()
    cv.face(10, 18, 0)
    cv.ell(29, 27, 2, 2, "c")                                       # しっぽ ちょろっと
    return entry("chagamaru", KAMA, "7=2 8=2 9=2", cv)


def bunbuku():
    cv = Canvas()
    cv.rect(0, 1, 31, 1, "6")                                       # つな
    cv.poly([(5, 1), (2, 5), (8, 5)], "5"), cv.poly([(26, 1), (29, 5), (23, 5)], "5")   # かさ
    cv.ell(10, 9, 3, 3, "5", shade="c"), cv.ell(22, 9, 3, 3, "5", shade="c")             # みみ
    cv.ell(16, 13, 8, 6, "5", shade="c", light="6")                # たぬきの かお
    cv.ell(16, 23, 12, 8, "2", shade="3", light="4")                # ちゃがま
    cv.rect(3, 20, 28, 21, "3")
    cv.ell(28, 28, 3.5, 2.5, "c")                                   # しっぽ
    cv.outline()
    cv.ell(16, 15, 4, 2.5, "a")
    cv.face(10, 10, 0, blush=False)
    cv.set(15, 15, "1"), cv.set(16, 15, "1")
    return entry("bunbuku", KAMA, "a=5 7=5 8=5", cv)


BELL = {"1": "302010", "2": "F0C040", "3": "C89020", "4": "FFE890", "5": "E04030", "6": "3868C0", "7": "302010",
        "8": "FFFFFF", "9": "F8A0A0", "a": "48A858", "b": "F8F8F8", "c": "A87838"}


def suzurin():
    cv = Canvas()
    cv.rect(15, 1, 16, 4, "5"), cv.ell(16, 4, 3, 1.5, "5")
    cv.ell(16, 18, 11, 11, "2", shade="3", light="4")
    cv.outline()
    cv.rect(5, 18, 26, 18, "3")
    cv.rect(13, 23, 18, 24, "1")                                    # すずの くち
    cv.face(10, 12, 0, mouth="smile")
    return entry("suzurin", BELL, "7=2 8=2 9=2", cv)


def kagurasuzu():
    cv = Canvas()
    for i, c in enumerate("56a6b"):                                   # ごしきの ぬの
        x = 6 + i * 4
        cv.poly([(x, 24), (x + 3, 24), (x + 4 - (i % 2), 31), (x + 1, 31)], c)
    cv.rect(15, 15, 16, 24, "c")                                     # え
    for k in range(3):                                                # すずが みっつの だん
        y = 4 + k * 5
        w = 4 + k * 3
        cv.rect(16 - w, y + 2, 16 + w - 1, y + 2, "c")
        for x in range(16 - w, 16 + w + 1, 3):
            cv.ell(x, y, 2, 2, "2", shade="3", light="4")
    cv.ell(16, 18, 4, 3, "2", shade="3")
    cv.outline()
    cv.rect(14, 17, 15, 18, "7"), cv.rect(17, 17, 18, 18, "7")
    return entry("kagurasuzu", BELL, "7=2", cv)


BROOM = {"1": "302010", "2": "D8B868", "3": "B09040", "4": "F0D890", "5": "8A5A30", "6": "6A4020", "7": "302010",
         "8": "FFFFFF", "9": "F0A0A0", "a": "E04030", "b": "F8F0E0", "c": "305898", "d": "203060", "e": "201818",
         "f": "F8C8A0"}


def houkikko():
    cv = Canvas()
    cv.rect(15, 0, 17, 13, "5")
    cv.rect(12, 12, 19, 14, "a")
    cv.poly([(12, 14), (19, 14), (27, 30), (4, 30)], "2")
    cv.poly([(16, 14), (19, 14), (27, 30), (17, 30)], "3")
    cv.outline()
    for x in (6, 9, 23, 26):
        cv.line(16, 15, x, 29, "3")
    cv.face(10, 18, 0, mouth="smile")
    return entry("houkikko", BROOM, "7=2 8=2 9=2", cv)


def hahakigami():
    cv = Canvas()
    cv.poly([(22, 2), (25, 3), (17, 18), (15, 17)], "5")             # ほうき
    cv.poly([(12, 16), (17, 20), (10, 28), (5, 23)], "2")
    cv.ell(16, 23, 9, 8, "b", shade="3")                             # しろい きもの
    cv.ell(16, 12, 6.5, 6.5, "f", shade="4")
    cv.ell(16, 7, 7, 3.5, "e")
    cv.rect(9, 7, 11, 18, "e"), cv.rect(21, 7, 23, 18, "e")
    cv.outline()
    cv.rect(8, 20, 24, 21, "a")
    cv.face(11, 11, 0)
    return entry("hahakigami", BROOM, "f=e 7=e 8=e 9=e", cv)


def warashikko():
    cv = Canvas()
    cv.ell(16, 24, 8, 6.5, "a", shade="5")                           # あかい きもの
    cv.ell(16, 13, 8, 8, "f", shade="4")
    cv.ell(16, 8, 9, 4.5, "e")                                       # おかっぱ
    cv.rect(7, 8, 10, 17, "e"), cv.rect(21, 8, 24, 17, "e")
    cv.rect(10, 8, 21, 9, "e")
    cv.outline()
    cv.face(11, 12, 0)
    cv.ell(4, 25, 2.5, 2.5, "c", shade="d")                          # てまり
    return entry("warashikko", BROOM, "f=e 7=e 8=e 9=e", cv)


def zashikiwarashi():
    cv = Canvas()
    cv.ell(16, 23, 11, 8, "a", shade="5")
    for x, y in ((9, 22), (14, 26), (21, 21), (24, 27)):
        cv.ell(x, y, 1.5, 1.5, "4")                                   # はなの もよう
    cv.rect(7, 17, 24, 18, "c")
    cv.ell(16, 11, 7.5, 7.5, "f", shade="4")
    cv.ell(16, 6, 8.5, 4, "e")
    cv.rect(8, 6, 10, 15, "e"), cv.rect(21, 6, 23, 15, "e")
    cv.rect(10, 6, 21, 7, "e")
    cv.ell(24, 3, 2.5, 2, "a")                                        # かみかざり
    cv.outline()
    cv.face(11, 10, 0, mouth="smile")
    return entry("zashikiwarashi", BROOM, "f=e 7=e 8=e 9=e", cv)


# ================================================================ だい4しょう: かざはやの はら・つむじの さと
BREEZE = {"1": "203040", "2": "B8E8E0", "3": "88C8C8", "4": "E8FFF8", "5": "F8F8F8", "6": "70B0D0", "7": "203040",
          "8": "FFFFFF", "9": "F8A8B8", "a": "60A050", "b": "E890B0", "c": "F8E890"}


def swirl(cv, cx, cy, r, c, turns=1.6, step=0.15):
    t = 0.0
    while t < turns * 2 * math.pi:
        rr = r * t / (turns * 2 * math.pi)
        cv.set(round(cx + rr * math.cos(t)), round(cy + rr * math.sin(t)), c)
        t += step


def soyorin():
    cv = Canvas()
    cv.ell(16, 18, 10, 8, "2", shade="3", light="4")
    cv.poly([(24, 13), (31, 8), (28, 16)], "2")                     # かぜの しっぽ
    cv.poly([(8, 13), (3, 6), (11, 11)], "2")
    cv.outline()
    swirl(cv, 22, 21, 4, "6")
    cv.face(10, 16, 0, mouth="smile")
    return entry("soyorin", BREEZE, "7=2 8=2 9=2", cv)


def tsumuji():
    cv = Canvas()
    for k, (y, w) in enumerate(((27, 4), (23, 7), (18, 10), (12, 12), (6, 13))):
        cv.ell(16 + (k % 2) * 2 - 1, y, w, 3.2, "2", shade="3", light="4")
    cv.outline()
    for x, y in ((3, 4), (28, 9), (5, 18)):                           # おちば
        cv.ell(x, y, 1.6, 1.1, "a")
    cv.face(10, 10, 0, blush=True, mouth="o")
    return entry("tsumuji", BREEZE, "7=2 8=2 9=2", cv)


def shinatobe():
    cv = Canvas()
    cv.poly([(3, 10), (0, 26), (9, 20)], "4"), cv.poly([(29, 10), (31, 26), (23, 20)], "4")   # ひれ (ころもの すそ)
    cv.ell(16, 22, 10, 8, "5", shade="2")
    cv.ell(16, 12, 7, 7, "c", shade="9")
    cv.ell(16, 7, 8, 4.5, "6")
    cv.rect(8, 7, 10, 20, "6"), cv.rect(22, 7, 24, 20, "6")
    cv.outline()
    swirl(cv, 16, 24, 5, "3")
    cv.face(11, 11, 0)
    cv.ell(16, 3, 2, 1.5, "b")
    return entry("shinatobe", BREEZE, "c=6 7=6 8=6 9=6", cv)


PINWHEEL = {"1": "302020", "2": "E84040", "3": "F8C040", "4": "4088D8", "5": "48B058", "6": "A87848", "7": "302020",
            "8": "FFFFFF", "9": "F8A0A0", "a": "F8F0E0", "b": "D8C8B0"}


def kururin():
    cv = Canvas()
    cv.rect(15, 18, 16, 31, "6")
    for (pts, c) in (([(16, 11), (16, 1), (25, 5)], "2"), ([(16, 11), (26, 11), (22, 20)], "3"),
                     ([(16, 11), (16, 21), (7, 17)], "4"), ([(16, 11), (6, 11), (10, 2)], "5")):
        cv.poly(pts, c)
    cv.ell(16, 11, 4, 4, "a", shade="b")
    cv.outline()
    cv.set(14, 10, "7"), cv.set(18, 10, "7"), cv.set(16, 12, "7")
    return entry("kururin", PINWHEEL, "7=a", cv)


def kazaguruma():
    cv = Canvas()
    cv.poly([(10, 31), (13, 14), (19, 14), (22, 31)], "a")             # ふうしゃごや
    cv.poly([(10, 31), (13, 14), (16, 14), (14, 31)], "b")
    for k in range(4):
        a = k * math.pi / 2 + 0.4
        x1, y1 = 16 + 14 * math.cos(a), 11 + 14 * math.sin(a)
        x2, y2 = 16 + 12 * math.cos(a + 0.45), 11 + 12 * math.sin(a + 0.45)
        cv.poly([(16, 11), (x1, y1), (x2, y2)], "2345"[k])
    cv.ell(16, 11, 4, 4, "6")
    cv.outline()
    cv.rect(14, 22, 18, 26, "6")
    cv.rect(13, 9, 14, 10, "7"), cv.rect(18, 9, 19, 10, "7")
    return entry("kazaguruma", PINWHEEL, "7=6", cv)


CRANE = {"1": "202020", "2": "F8F8F8", "3": "D0D0D8", "4": "FFFFFF", "5": "202020", "6": "E03030", "7": "202020",
         "8": "FFFFFF", "9": "F8A0A0", "a": "F8C040", "b": "6A6A70"}


def tsurukko():
    cv = Canvas()
    cv.line(13, 25, 12, 31, "b"), cv.line(19, 25, 20, 31, "b")
    cv.ell(16, 19, 8, 7, "2", shade="3")
    cv.ell(16, 10, 6, 5.5, "2", shade="3")
    cv.poly([(22, 18), (28, 15), (24, 23)], "3")
    cv.outline()
    cv.ell(16, 5, 2.5, 1.5, "6")
    cv.poly([(15, 13), (17, 13), (16, 17)], "a")
    cv.face(10, 8, 0)
    return entry("tsurukko", CRANE, "7=2 8=2 9=2 a=2", cv)


def sennezuru():
    cv = Canvas()
    cv.poly([(16, 15), (0, 5), (2, 14), (8, 19)], "2")                  # つばさ
    cv.poly([(1, 10), (0, 5), (4, 8)], "5")
    cv.ell(16, 20, 7, 6, "2", shade="3")
    cv.rect(15, 6, 17, 15, "2")                                         # ながい くび
    cv.ell(16, 5, 4, 3.5, "2", shade="3")
    cv.mirror()
    cv.poly([(13, 25), (16, 30), (19, 25)], "5")                        # くろい おばね
    cv.outline()
    cv.ell(16, 2, 2, 1.2, "6")
    cv.poly([(15, 7), (17, 7), (16, 11)], "a")
    cv.rect(13, 4, 13, 5, "7"), cv.rect(18, 4, 18, 5, "7")
    return entry("sennezuru", CRANE, "a=2 7=2", cv)


SAKURA = {"1": "402028", "2": "F8B8C8", "3": "E890A8", "4": "FFE0E8", "5": "60A848", "6": "407830", "7": "402028",
          "8": "FFFFFF", "9": "F07090", "a": "C8A060", "b": "8A6038", "c": "F8F0F0", "d": "D8E0A0", "e": "302028"}


def petal(cv, cx, cy, ang, r, c):
    pts = []
    for t in (-0.45, 0.0, 0.45):
        pts.append((cx + r * math.cos(ang + t) * (0.75 if t else 1.0), cy + r * math.sin(ang + t) * (0.75 if t else 1.0)))
    cv.poly([(cx, cy)] + pts, c)


def tsubomin():
    cv = Canvas()
    cv.ell(16, 18, 9, 10, "2", shade="3", light="4")
    cv.poly([(16, 6), (13, 10), (19, 10)], "3")
    cv.poly([(7, 26), (16, 21), (25, 26), (16, 30)], "5")               # がく
    cv.outline()
    cv.rect(15, 1, 16, 6, "6")
    cv.poly([(16, 3), (22, 0), (20, 5)], "5")
    cv.face(10, 15, 0)
    return entry("tsubomin", SAKURA, "7=2 8=2 9=2", cv)


def hanabira():
    cv = Canvas()
    for k in range(5):
        petal(cv, 16, 16, -math.pi / 2 + k * 2 * math.pi / 5, 14, "2")
    cv.ell(16, 16, 6, 6, "4", shade="2")
    cv.outline()
    for k in range(5):
        a = -math.pi / 2 + k * 2 * math.pi / 5
        cv.set(round(16 + 13 * math.cos(a)), round(16 + 13 * math.sin(a)), "3")
    cv.face(11, 14, 0, blush=True)
    return entry("hanabira", SAKURA, "7=2 8=2 9=2", cv)


def sakuyahime():
    cv = Canvas()
    for x, y in ((3, 4), (28, 6), (4, 24), (27, 22), (7, 14)):
        petal(cv, x, y, 0.8, 3, "2")
    cv.ell(16, 24, 11, 7.5, "2", shade="3", light="4")                 # さくらの きもの
    cv.ell(16, 13, 7, 7, "c", shade="d")
    cv.ell(16, 7, 8, 4.5, "e")
    cv.rect(8, 7, 10, 22, "e"), cv.rect(22, 7, 24, 22, "e")
    cv.outline()
    for k in range(5):
        petal(cv, 16, 4, -math.pi / 2 + k * 2 * math.pi / 5, 3.5, "4")
    cv.rect(7, 19, 25, 20, "9")
    cv.face(11, 12, 0)
    return entry("sakuyahime", SAKURA, "c=e d=e 7=e 8=e", cv)


def takenokko():
    cv = Canvas()
    cv.poly([(16, 1), (25, 26), (7, 26)], "a")
    for k, y in enumerate((8, 14, 20)):
        cv.poly([(16 - (y // 3), y + 6), (16, y - 2), (16 + (y // 3), y + 6)], "b")
    cv.ell(16, 26, 10, 4, "a", shade="b")
    cv.outline()
    cv.face(10, 18, 0, mouth="smile")
    return entry("takenokko", SAKURA, "7=a 8=a 9=a", cv)


def takemiko():
    cv = Canvas()
    cv.rect(3, 0, 6, 31, "5"), cv.rect(25, 0, 28, 31, "5")              # たけ
    for y in (8, 18, 27):
        cv.rect(3, y, 6, y, "6"), cv.rect(25, y, 28, y, "6")
    cv.poly([(16, 31), (8, 17), (16, 2), (24, 17)], "d")                # ひかる たけの なか
    cv.ell(16, 21, 6, 6, "c", shade="d")
    cv.ell(16, 13, 5, 5, "c", shade="d")
    cv.ell(16, 9.5, 5.5, 2.5, "e")
    cv.outline()
    cv.face(11, 12, 0)
    cv.ell(16, 25, 2, 1.5, "9")
    return entry("takemiko", SAKURA, "c=e d=5 7=e 8=e", cv)


DANCE = {"1": "302028", "2": "F8E0C8", "3": "E0B898", "4": "FFF0E0", "5": "E04848", "6": "F8C040", "7": "302028",
         "8": "FFFFFF", "9": "F8A0A0", "a": "4878D0", "b": "F8F8F8", "c": "202028", "d": "88C058"}


def odorikko():
    cv = Canvas()
    cv.poly([(4, 4), (8, 2), (10, 16)], "a"), cv.poly([(28, 18), (31, 22), (21, 22)], "a")   # てぬぐい
    cv.ell(16, 23, 8, 7, "5", shade="1")
    cv.ell(16, 12, 7, 7, "2", shade="3", light="4")
    cv.ell(16, 7, 7.5, 3, "c")
    cv.outline()
    cv.face(10, 11, 0, mouth="smile")
    cv.rect(9, 22, 23, 22, "6")
    return entry("odorikko", DANCE, "2=c 3=c 4=c 7=c 8=c 9=c", cv)


def uzume():
    cv = Canvas()
    cv.ell(16, 23, 11, 8, "b", shade="3")                               # しろい ころも
    for x in (8, 16, 24):
        cv.rect(x - 1, 18, x, 30, "5")                                  # あかい ひも
    cv.poly([(2, 10), (5, 12), (10, 22)], "d"), cv.poly([(30, 10), (27, 12), (22, 22)], "d")   # ささ
    cv.ell(16, 12, 7, 7, "2", shade="3", light="4")
    cv.ell(16, 6, 8, 3.5, "c")
    cv.rect(8, 6, 10, 18, "c"), cv.rect(22, 6, 24, 18, "c")
    cv.outline()
    for x in (11, 16, 21):
        cv.ell(x, 2, 1.5, 1.5, "6")                                      # かんざし
    cv.face(11, 11, 0, mouth="smile")
    return entry("uzume", DANCE, "2=c 3=c 4=c 7=c 8=c 9=c", cv)


# ================================================================ だい5しょう: しらゆき やま・ゆきみの ゆ
SNOW = {"1": "283048", "2": "F0F8FF", "3": "C8D8F0", "4": "FFFFFF", "5": "88B8E8", "6": "5888C8", "7": "283048",
        "8": "FFFFFF", "9": "F8A8C0", "a": "E04040", "b": "F8C040", "c": "303040", "d": "A8D8F8", "e": "8A6038",
        "f": "F8D8C8"}


def snowflake(cv, x, y, r, c="4"):
    cv.line(x - r, y, x + r, y, c), cv.line(x, y - r, x, y + r, c)
    cv.line(x - r + 1, y - r + 1, x + r - 1, y + r - 1, c), cv.line(x - r + 1, y + r - 1, x + r - 1, y - r + 1, c)


def yukinko():
    cv = Canvas()
    cv.ell(16, 23, 9, 7, "5", shade="6")                               # みのの ような マント
    cv.ell(16, 13, 7, 7, "f", shade="3")
    cv.ell(16, 8, 8.5, 4, "2", shade="3")                              # ゆきの ずきん
    cv.rect(7, 8, 9, 18, "2"), cv.rect(23, 8, 25, 18, "2")
    cv.outline()
    snowflake(cv, 4, 4, 2), snowflake(cv, 27, 26, 2)
    cv.face(11, 12, 0)
    return entry("yukinko", SNOW, "f=2 7=2 8=2 9=2", cv)


def yukiwarashi():
    cv = Canvas()
    cv.ell(16, 24, 10, 7, "6", shade="1")
    cv.ell(16, 13, 7, 7, "f", shade="3")
    cv.ell(16, 7, 8, 4, "c")
    cv.rect(8, 7, 10, 14, "c"), cv.rect(22, 7, 24, 14, "c")
    cv.rect(6, 18, 26, 19, "2")                                         # ゆきの えりまき
    cv.ell(27, 23, 3.5, 3.5, "2", shade="3")                            # ゆきだま
    cv.outline()
    cv.face(11, 12, 0, mouth="smile")
    return entry("yukiwarashi", SNOW, "f=c 7=c 8=c 9=c", cv)


def shirayuki():
    cv = Canvas()
    for x, y in ((3, 6), (28, 4), (5, 24), (27, 21)):
        snowflake(cv, x, y, 2, "d")
    cv.ell(16, 23, 11, 8, "2", shade="3", light="4")
    cv.ell(16, 12, 7, 7, "4", shade="3")
    cv.ell(16, 7, 8.5, 4.5, "4", shade="3")
    cv.rect(7, 7, 9, 22, "4"), cv.rect(23, 7, 25, 22, "4")
    cv.outline()
    snowflake(cv, 16, 3, 2, "5")
    cv.face(11, 11, 0, blush=False)
    return entry("shirayuki", SNOW, "7=3 8=3", cv)


def tsuraran():
    cv = Canvas()
    cv.rect(4, 2, 27, 5, "2")                                           # のきの ゆき
    for x, l in ((7, 10), (12, 14), (17, 26), (22, 12), (25, 8)):
        cv.poly([(x - 2.5, 5), (x + 2.5, 5), (x, 5 + l)], "d")
    cv.outline()
    cv.rect(14, 10, 15, 11, "7"), cv.rect(18, 10, 19, 11, "7")
    cv.set(16, 14, "7")
    return entry("tsuraran", SNOW, "7=d", cv)


def hyouka():
    cv = Canvas()
    cv.rect(15, 22, 16, 31, "5")
    for k in range(6):
        a = k * math.pi / 3 - math.pi / 2
        cv.poly([(16, 13), (16 + 12 * math.cos(a - 0.3), 13 + 12 * math.sin(a - 0.3)),
                 (16 + 14 * math.cos(a), 13 + 14 * math.sin(a)), (16 + 12 * math.cos(a + 0.3), 13 + 12 * math.sin(a + 0.3))], "d")
    cv.ell(16, 13, 6, 6, "4", shade="3")
    cv.outline()
    for k in range(6):
        a = k * math.pi / 3 - math.pi / 2
        cv.line(16 + round(7 * math.cos(a)), 13 + round(7 * math.sin(a)), 16 + round(12 * math.cos(a)), 13 + round(12 * math.sin(a)), "5")
    cv.face(11, 11, 0)
    return entry("hyouka", SNOW, "7=3 8=3 9=3", cv)


def yukidarukko():
    cv = Canvas()
    cv.ell(16, 23, 10, 8, "2", shade="3", light="4")
    cv.ell(16, 11, 7, 6.5, "2", shade="3", light="4")
    cv.rect(10, 3, 21, 5, "a")                                          # バケツの ぼうし
    cv.rect(11, 0, 20, 3, "a")
    cv.outline()
    cv.rect(5, 17, 8, 18, "e"), cv.rect(23, 17, 26, 18, "e")            # えだの て
    cv.face(11, 10, 0)
    cv.set(16, 13, "b")
    return entry("yukidarukko", SNOW, "7=2 8=2 9=2", cv)


def kamakura():
    cv = Canvas()
    cv.ell(16, 20, 14, 12, "2", shade="3", light="4")
    cv.rect(2, 20, 30, 31, "2"), cv.rect(2, 26, 30, 31, "3")
    cv.ell(16, 25, 5.5, 6, "c")                                        # いりぐち
    cv.rect(10, 25, 21, 31, "c")
    cv.outline()
    cv.ell(16, 28, 2, 1.5, "b")                                         # なかの ともしび
    cv.rect(16, 3, 17, 7, "a")
    cv.face(9, 14, 0)
    return entry("kamakura", SNOW, "7=2 8=2 9=2", cv)


def yukiusa():
    cv = Canvas()
    cv.ell(16, 22, 11, 7, "2", shade="3", light="4")
    cv.poly([(10, 16), (8, 8), (14, 15)], "5"), cv.poly([(20, 16), (24, 8), (18, 15)], "5")   # はっぱの みみ
    cv.ell(16, 27, 12, 2.5, "e")                                        # おぼん
    cv.outline()
    cv.rect(10, 20, 11, 21, "a"), cv.rect(20, 20, 21, 21, "a")          # なんてんの め
    return entry("yukiusa", SNOW, "a=2", cv)


def shirousagi():
    cv = Canvas()
    cv.ell(16, 23, 9, 7.5, "2", shade="3", light="4")
    cv.ell(16, 14, 7, 6, "2", shade="3", light="4")
    cv.ell(12, 5, 2.5, 6, "2", shade="3"), cv.ell(20, 5, 2.5, 6, "2", shade="3")
    cv.ell(26, 27, 2.5, 2.5, "4")
    cv.outline()
    cv.ell(12, 5, 1, 4, "9"), cv.ell(20, 5, 1, 4, "9")
    cv.rect(11, 13, 12, 14, "a"), cv.rect(19, 13, 20, 14, "a")
    cv.set(15, 17, "9"), cv.set(16, 17, "9")
    return entry("shirousagi", SNOW, "a=3 9=3", cv)


def hakutogami():
    cv = Canvas()
    cv.ell(16, 24, 11, 7, "2", shade="3", light="4")
    cv.ell(16, 14, 8, 7, "2", shade="3", light="4")
    cv.ell(10, 4, 3, 7, "2", shade="3"), cv.ell(22, 4, 3, 7, "2", shade="3")
    cv.outline()
    cv.ell(10, 4, 1.2, 5, "9"), cv.ell(22, 4, 1.2, 5, "9")
    cv.rect(5, 19, 27, 20, "a")                                         # えんむすびの ひも
    cv.ell(16, 20, 2.5, 2, "b")
    cv.rect(11, 12, 12, 14, "a"), cv.rect(19, 12, 20, 14, "a")
    cv.set(15, 17, "9"), cv.set(16, 17, "9")
    return entry("hakutogami", SNOW, "a=3 9=3 b=2", cv)


def shimobashira():
    cv = Canvas()
    cv.ell(16, 28, 13, 3, "e")
    for x in range(5, 28, 3):
        h = 10 + ((x * 7) % 9)
        cv.rect(x, 27 - h, x + 1, 27, "d")
        cv.set(x, 27 - h, "4")
    cv.ell(16, 8, 7, 5, "2", shade="3")
    cv.outline()
    cv.face(11, 6, 0, mouth="o")
    return entry("shimobashira", SNOW, "7=2 8=2 9=2", cv)


def yukimushi():
    cv = Canvas()
    for x, y, r in ((5, 6, 2.5), (26, 8, 3), (6, 24, 3.5), (27, 25, 2.5), (16, 3, 2)):
        cv.ell(x, y, r, r, "4", shade="3")                              # わたの ような ふわふわ
    cv.ell(10, 15, 5, 6, "d", shade="5"), cv.ell(22, 15, 5, 6, "d", shade="5")   # はね
    cv.ell(16, 19, 4.5, 7, "c", shade="1")
    cv.ell(16, 11, 4, 3.5, "c")
    cv.outline()
    cv.rect(13, 10, 14, 11, "4"), cv.rect(17, 10, 18, 11, "4")
    return entry("yukimushi", SNOW, "4=3", cv)


SPRING = {"1": "203040", "2": "78B8D8", "3": "5090B8", "4": "B0E0F0", "5": "F8F8F8", "6": "306888", "7": "203040",
          "8": "FFFFFF", "9": "F8A0A0", "a": "F8C040", "b": "F89840", "c": "FFE890", "d": "48A070", "e": "306850"}


def chibimizuchi():
    cv = Canvas()
    pts = [(25, 27), (20, 29), (13, 27), (9, 22), (13, 18), (20, 17), (22, 12)]
    for x, y in pts:
        cv.ell(x, y, 4, 3.6, "2", shade="3", light="4")
    cv.ell(19, 9, 6, 5, "2", shade="3", light="4")
    cv.poly([(15, 5), (13, 1), (17, 4)], "4"), cv.poly([(23, 5), (25, 1), (21, 4)], "4")
    cv.outline()
    cv.rect(16, 8, 17, 9, "7"), cv.rect(21, 8, 22, 9, "7")
    cv.set(16, 8, "8"), cv.set(21, 8, "8")
    return entry("chibimizuchi", SPRING, "7=2 8=2", cv)


def mizuchi():
    cv = Canvas()
    pts = [(28, 29), (22, 30), (15, 29), (8, 26), (5, 20), (8, 14), (14, 12), (20, 13)]
    for x, y in pts:
        cv.ell(x, y, 4.6, 4.2, "2", shade="3", light="4")
    cv.ell(21, 8, 7.5, 6, "2", shade="3", light="4")
    cv.poly([(15, 4), (11, 0), (17, 3)], "a"), cv.poly([(26, 4), (29, 0), (24, 3)], "a")
    cv.outline()
    for x, y in ((6, 20), (8, 26), (15, 29), (22, 30)):
        cv.ell(x, y, 1.5, 1, "4")
    cv.line(27, 10, 31, 12, "1"), cv.line(15, 10, 11, 12, "1")
    cv.rect(17, 7, 18, 8, "7"), cv.rect(23, 7, 24, 8, "7")
    return entry("mizuchi", SPRING, "7=2", cv)


def pokapo():
    cv = Canvas()
    cv.ell(16, 21, 11, 8, "c", shade="a", light="5")
    cv.ell(16, 28, 13, 3, "d", shade="e")                               # ひなたの くさ
    cv.outline()
    for x, y in ((6, 8), (16, 5), (26, 8)):
        cv.line(x, y, x, y + 3, "b")
    cv.face(10, 19, 0, mouth="smile")
    cv.line(10, 20, 12, 20, "7"), cv.line(19, 20, 21, 20, "7")         # ねむそうな め
    return entry("pokapo", SPRING, "7=c 8=c 9=c", cv)


def hinatan():
    cv = Canvas()
    for k in range(8):
        a = k * math.pi / 4
        cv.poly([(16 + 9 * math.cos(a - 0.25), 17 + 9 * math.sin(a - 0.25)), (16 + 14 * math.cos(a), 17 + 14 * math.sin(a)),
                 (16 + 9 * math.cos(a + 0.25), 17 + 9 * math.sin(a + 0.25))], "b")
    cv.ell(16, 17, 10, 10, "c", shade="a", light="5")
    cv.outline()
    cv.face(10, 15, 0, mouth="smile")
    return entry("hinatan", SPRING, "7=c 8=c 9=c", cv)


def ohisamaru():
    cv = Canvas()
    for k in range(12):
        a = k * math.pi / 6
        r2 = 15 if k % 2 == 0 else 12
        cv.poly([(16 + 10 * math.cos(a - 0.2), 16 + 10 * math.sin(a - 0.2)), (16 + r2 * math.cos(a), 16 + r2 * math.sin(a)),
                 (16 + 10 * math.cos(a + 0.2), 16 + 10 * math.sin(a + 0.2))], "b" if k % 2 else "a")
    cv.ell(16, 16, 11, 11, "c", shade="a", light="5")
    cv.outline()
    cv.ell(16, 16, 7, 7, "5")
    cv.face(10, 13, 0, mouth="smile")
    return entry("ohisamaru", SPRING, "7=c 8=c 9=c 5=c", cv)


# ================================================================ だい6しょう: つきみの さと・つくよの みずうみ・よみの さか
MOON = {"1": "282038", "2": "F0F0F8", "3": "C8C8DC", "4": "FFFFFF", "5": "F8E070", "6": "C8A838", "7": "282038",
        "8": "FFFFFF", "9": "F8A0B8", "a": "8A5A38", "b": "E04048", "c": "5868B0", "d": "384080"}


def tsukiusa():
    cv = Canvas()
    cv.ell(16, 16, 15, 15, "5", shade="6")                              # まんげつ
    cv.ell(16, 22, 7, 6, "2", shade="3")
    cv.ell(16, 15, 5.5, 5, "2", shade="3")
    cv.ell(13, 7, 2, 5, "2", shade="3"), cv.ell(19, 7, 2, 5, "2", shade="3")
    cv.outline()
    cv.ell(13, 7, 0.8, 3.5, "9"), cv.ell(19, 7, 0.8, 3.5, "9")
    cv.rect(13, 14, 14, 15, "b"), cv.rect(18, 14, 19, 15, "b")
    return entry("tsukiusa", MOON, "b=3 9=3 5=6", cv)


def tsukinousagi():
    cv = Canvas()
    cv.rect(24, 2, 26, 24, "a")                                         # きね
    cv.rect(21, 1, 29, 5, "a")
    cv.ell(16, 28, 9, 3.5, "a", shade="1")                              # うす
    cv.ell(16, 27, 6, 2, "4")                                           # おもち
    cv.ell(13, 20, 7.5, 6, "2", shade="3", light="4")
    cv.ell(13, 12, 6, 5.5, "2", shade="3", light="4")
    cv.ell(10, 4, 2, 5, "2", shade="3"), cv.ell(16, 4, 2, 5, "2", shade="3")
    cv.outline()
    cv.ell(10, 4, 0.8, 3.5, "9"), cv.ell(16, 4, 0.8, 3.5, "9")
    cv.rect(10, 11, 11, 12, "b"), cv.rect(15, 11, 16, 12, "b")
    cv.rect(4, 17, 22, 18, "c")
    return entry("tsukinousagi", MOON, "b=3 9=3", cv)


def tsukimidan():
    cv = Canvas()
    cv.poly([(4, 26), (28, 26), (24, 31), (8, 31)], "a")                # さんぼう
    cv.rect(3, 24, 28, 26, "6")
    for x, y in ((8, 20), (16, 20), (24, 20), (12, 14), (20, 14), (16, 8)):
        cv.ell(x, y, 4.2, 4, "2", shade="3", light="4")
    cv.outline()
    cv.rect(14, 7, 14, 8, "7"), cv.rect(18, 7, 18, 8, "7")
    cv.set(16, 10, "7")
    return entry("tsukimidan", MOON, "7=2", cv)


BAKU = {"1": "201828", "2": "70608C", "3": "504468", "4": "9888B0", "5": "F0F0F8", "6": "282030", "7": "201828",
        "8": "FFFFFF", "9": "E890B0", "a": "F8D870", "b": "A8D0F8"}


def bakukko():
    cv = Canvas()
    cv.ell(17, 21, 11, 8, "2", shade="3", light="4")
    cv.ell(17, 24, 11, 4, "5")                                          # しろい おなか
    cv.ell(9, 15, 6.5, 6, "2", shade="3", light="4")
    cv.poly([(3, 15), (0, 20), (4, 21)], "2")                           # みじかい はな
    cv.rect(9, 27, 11, 30, "6"), cv.rect(22, 27, 24, 30, "6")
    cv.outline()
    cv.line(8, 14, 11, 14, "1")                                         # ねむい め
    cv.ell(25, 8, 3, 2, "b"), cv.ell(29, 4, 2, 1.5, "b")                # ゆめの あわ
    return entry("bakukko", BAKU, "b=2", cv)


def yumekui():
    cv = Canvas()
    for x, y, r in ((24, 6, 4), (29, 13, 2.5), (17, 3, 2)):
        cv.ell(x, y, r, r * 0.8, "b", light="5")
    cv.ell(17, 21, 13, 9, "2", shade="3", light="4")
    cv.ell(17, 25, 12, 4.5, "5")
    cv.ell(8, 14, 7, 6.5, "2", shade="3", light="4")
    cv.poly([(2, 14), (0, 23), (3, 24), (5, 17)], "2")
    cv.rect(8, 28, 11, 31, "6"), cv.rect(23, 28, 26, 31, "6")
    cv.outline()
    cv.rect(6, 12, 7, 13, "7"), cv.rect(10, 12, 11, 13, "7")
    cv.ell(24, 6, 1.5, 1.2, "a")
    return entry("yumekui", BAKU, "b=2 a=2", cv)


STAR = {"1": "201838", "2": "F8E070", "3": "D8B040", "4": "FFF8C0", "5": "384890", "6": "202860", "7": "201838",
        "8": "FFFFFF", "9": "F8A0A0", "a": "B8C8F8", "b": "F8F8FF"}


def star_pts(cx, cy, r1, r2, n=5, rot=-math.pi / 2):
    pts = []
    for k in range(n * 2):
        r = r1 if k % 2 == 0 else r2
        a = rot + k * math.pi / n
        pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return pts


def hoshikuzu():
    cv = Canvas()
    cv.poly(star_pts(16, 18, 12, 5.5), "2")
    cv.outline()
    for x, y in ((4, 5), (27, 6), (25, 28), (6, 27)):
        cv.set(x, y, "a"), cv.set(x + 1, y, "a"), cv.set(x, y + 1, "a")
    cv.rect(13, 16, 14, 17, "7"), cv.rect(18, 16, 19, 17, "7")
    cv.set(16, 20, "7")
    return entry("hoshikuzu", STAR, "7=2", cv)


def kiraboshi():
    cv = Canvas()
    cv.poly(star_pts(16, 17, 15, 6.5), "2")
    cv.poly(star_pts(16, 17, 9, 4), "4")
    cv.outline()
    for x, y in ((4, 26), (28, 3), (27, 27)):
        cv.set(x, y, "b")
    cv.face(11, 15, 0)
    return entry("kiraboshi", STAR, "7=2 8=2 9=2", cv)


def mikaboshi():
    cv = Canvas()
    cv.ell(16, 18, 14, 13, "5", shade="6")                              # よぞらの マント
    cv.poly(star_pts(16, 12, 11, 5), "2")
    for x, y in ((6, 20), (24, 24), (10, 27), (22, 19), (5, 13), (27, 13)):
        cv.set(x, y, "b"), cv.set(x + 1, y, "a")
    cv.outline()
    cv.line(11, 9, 14, 11, "7"), cv.line(21, 9, 18, 11, "7")
    cv.rect(12, 11, 13, 12, "7"), cv.rect(18, 11, 19, 12, "7")
    return entry("mikaboshi", STAR, "7=2", cv)


SPOOK = {"1": "201820", "2": "E04848", "3": "B03030", "4": "F87878", "5": "F8F0E0", "6": "D8C8B0", "7": "201820",
         "8": "FFFFFF", "9": "F8A0A0", "a": "8A5A38", "b": "F8C040", "c": "E8E8F0", "d": "B8B8C8", "e": "6888D8",
         "f": "F88830"}


def karakasakko():
    cv = Canvas()
    cv.poly([(2, 18), (16, 3), (30, 18)], "2")
    cv.poly([(16, 3), (30, 18), (16, 18)], "3")
    for x in range(4, 29, 4):
        cv.line(16, 4, x, 18, "4")
    cv.rect(15, 18, 16, 28, "a")
    cv.ell(16, 29, 3, 1.5, "5")                                        # いっぽんあし
    cv.outline()
    cv.ell(16, 11, 2.5, 2.5, "8")
    cv.ell(16, 11.5, 1.2, 1.4, "7")
    cv.poly([(15, 14), (17, 14), (16, 17)], "9")                        # べろ
    return entry("karakasakko", SPOOK, "8=3 9=3 7=3", cv)


def karakasamaru():
    cv = Canvas()
    cv.poly([(1, 20), (16, 2), (31, 20)], "e")
    cv.poly([(16, 2), (31, 20), (16, 20)], "d")
    for x in range(3, 30, 4):
        cv.line(16, 3, x, 20, "c")
    cv.rect(15, 20, 17, 28, "a")
    cv.ell(16, 29, 4, 2, "5")
    cv.outline()
    cv.ell(16, 11, 3.5, 3.5, "8")
    cv.ell(16, 11.5, 1.6, 1.8, "7")
    cv.poly([(14, 16), (18, 16), (16, 20)], "2")
    return entry("karakasamaru", SPOOK, "8=d 7=d 2=d", cv)


def hirahira():
    cv = Canvas()
    cv.poly([(6, 6), (26, 4), (28, 14), (24, 24), (27, 30), (18, 26), (10, 30), (8, 20), (4, 14)], "c")
    cv.poly([(26, 4), (28, 14), (24, 24), (27, 30), (18, 26)], "d")
    cv.outline()
    cv.rect(12, 11, 13, 12, "7"), cv.rect(18, 11, 19, 12, "7")
    return entry("hirahira", SPOOK, "7=c", cv)


def ittanmomen():
    cv = Canvas()
    pts = [(0, 8), (8, 4), (16, 7), (24, 4), (31, 7), (30, 11), (22, 9), (16, 12), (10, 10), (6, 16), (8, 24), (4, 31), (1, 26), (2, 16)]
    cv.poly(pts, "c")
    cv.poly([(6, 16), (8, 24), (4, 31), (1, 26), (2, 16)], "d")
    cv.outline()
    cv.rect(10, 6, 11, 7, "7"), cv.rect(15, 6, 16, 7, "7")
    cv.line(10, 9, 16, 9, "d")
    return entry("ittanmomen", SPOOK, "7=c", cv)


def bakezouri():
    cv = Canvas()
    cv.ell(16, 18, 10, 13, "6", shade="a", light="5")                   # わらの ぞうり
    for y in range(8, 30, 3):
        cv.line(8, y, 24, y, "a")
    cv.outline()
    cv.line(16, 6, 9, 16, "2"), cv.line(16, 6, 23, 16, "2")             # はなお
    cv.ell(16, 18, 3, 3, "8")
    cv.ell(16, 18.5, 1.5, 1.6, "7")
    cv.rect(13, 24, 19, 24, "7")
    return entry("bakezouri", SPOOK, "8=6 7=6", cv)


def nopperan():
    cv = Canvas()
    cv.ell(16, 25, 10, 7, "e", shade="d")                                # きもの
    cv.ell(16, 13, 8, 9, "5", shade="6", light="8")
    cv.ell(16, 6, 8.5, 4, "1")
    cv.rect(7, 6, 9, 13, "1"), cv.rect(23, 6, 25, 13, "1")
    cv.outline()
    cv.rect(10, 18, 22, 18, "e")                                          # のっぺらぼう (かおが ない)
    return entry("nopperan", SPOOK, "5=1 6=1 8=1", cv)


def mukaebi():
    cv = Canvas()
    cv.rect(6, 26, 25, 29, "a")                                          # おがら
    for x in range(7, 25, 3):
        cv.line(x, 26, x + 2, 29, "6")
    cv.poly([(16, 4), (23, 14), (24, 22), (16, 27), (8, 22), (9, 14)], "f")
    cv.poly([(16, 11), (20, 18), (16, 25), (12, 18)], "b")
    cv.outline()
    cv.face(10, 15, 0, blush=False)
    return entry("mukaebi", SPOOK, "7=f 8=f", cv)


def okuribi():
    cv = Canvas()
    cv.poly([(2, 31), (11, 18), (20, 31)], "a"), cv.poly([(12, 31), (22, 16), (31, 31)], "a")   # やま
    cv.line(9, 6, 16, 13, "f"), cv.line(23, 6, 16, 13, "f")              # だいの じ
    cv.line(4, 11, 28, 11, "f")
    cv.line(16, 2, 16, 13, "f"), cv.line(16, 13, 7, 25, "f"), cv.line(16, 13, 25, 25, "f")
    for x, y in ((16, 2), (4, 11), (28, 11), (7, 25), (25, 25)):
        cv.ell(x, y, 2.5, 2.5, "b")
    cv.ell(16, 13, 4.5, 4.5, "f", shade="2")
    cv.outline()
    cv.rect(14, 12, 14, 13, "7"), cv.rect(18, 12, 18, 13, "7")
    return entry("okuribi", SPOOK, "7=f", cv)


# ================================================================ だい7しょう: あさひの みや と、のこりの ちびがみ
SUN = {"1": "402010", "2": "F89040", "3": "E06020", "4": "FFC070", "5": "F8E060", "6": "FFF8D0", "7": "402010",
       "8": "FFFFFF", "9": "F8A0A0", "a": "7890B8", "b": "50688C", "c": "F8F8F0", "d": "E03030"}


def asahikko():
    cv = Canvas()
    cv.poly([(0, 31), (8, 18), (14, 24), (20, 16), (31, 31)], "a")       # やまの あいだ
    cv.poly([(20, 16), (31, 31), (20, 31)], "b")
    cv.ell(16, 18, 9, 9, "2", shade="3", light="4")
    for k in range(7):
        a = math.pi + k * math.pi / 6
        cv.line(16 + round(11 * math.cos(a)), 18 + round(11 * math.sin(a)), 16 + round(14 * math.cos(a)), 18 + round(14 * math.sin(a)), "5")
    cv.poly([(0, 31), (8, 22), (14, 27), (20, 21), (31, 31)], "a")
    cv.outline()
    cv.face(10, 14, 0, mouth="smile")
    return entry("asahikko", SUN, "7=2 8=2 9=2", cv)


def goraikou():
    cv = Canvas()
    for k in range(12):
        a = k * math.pi / 6
        cv.poly([(16, 14), (16 + 16 * math.cos(a - 0.12), 14 + 16 * math.sin(a - 0.12)), (16 + 16 * math.cos(a + 0.12), 14 + 16 * math.sin(a + 0.12))], "5")
    cv.ell(16, 14, 10, 10, "2", shade="3", light="4")
    cv.poly([(0, 31), (10, 21), (16, 25), (22, 20), (31, 31)], "a")
    cv.ell(16, 31, 16, 4, "c")                                            # うんかい
    cv.outline()
    cv.ell(16, 14, 6, 6, "5")
    cv.face(10, 11, 0, blush=False)
    return entry("goraikou", SUN, "7=2 8=2 5=2", cv)


def daikichi():
    cv = Canvas()
    cv.rect(10, 2, 21, 29, "c")
    cv.rect(10, 2, 21, 5, "d")
    cv.outline()
    cv.line(13, 8, 18, 8, "d"), cv.line(15, 8, 15, 12, "d"), cv.line(13, 11, 18, 13, "d")   # だい
    cv.rect(12, 21, 19, 21, "d")
    cv.face(10, 15, 0, mouth="smile")
    return entry("daikichi", SUN, "7=c 8=c 9=c d=c:6-14", cv)


RAIN = {"1": "203048", "2": "A8C8E8", "3": "7898C8", "4": "D8E8F8", "5": "5870A8", "6": "384878", "7": "203048",
        "8": "FFFFFF", "9": "F8A0B8", "a": "68B858", "b": "B88858", "c": "8A6038", "d": "C8D8E8", "e": "E8C040"}


def drops(cv, pts, c="5"):
    for x, y in pts:
        cv.line(x, y, x - 1, y + 2, c)


def shitoshito():
    cv = Canvas()
    for x, y, r in ((10, 12, 6), (18, 9, 7.5), (24, 13, 5.5), (16, 15, 7)):
        cv.ell(x, y, r, r * 0.8, "d", shade="3")
    cv.outline()
    drops(cv, ((8, 22), (14, 25), (20, 23), (25, 27), (11, 28)))
    cv.face(11, 11, 0)
    return entry("shitoshito", RAIN, "7=d 8=d 9=d", cv)


def zanza():
    cv = Canvas()
    for x, y, r in ((8, 10, 7), (17, 7, 8.5), (25, 10, 6.5), (16, 14, 9)):
        cv.ell(x, y, r, r * 0.8, "3", shade="6")
    cv.outline()
    drops(cv, ((5, 20), (9, 25), (13, 21), (17, 27), (21, 22), (25, 26), (28, 20), (11, 29)), "2")
    cv.line(20, 14, 17, 19, "e"), cv.line(17, 19, 21, 20, "e"), cv.line(21, 20, 18, 26, "e")
    cv.line(10, 9, 13, 11, "1"), cv.line(22, 9, 19, 11, "1")
    cv.rect(11, 11, 12, 12, "7"), cv.rect(19, 11, 20, 12, "7")
    return entry("zanza", RAIN, "7=3", cv)


def takaokami():
    cv = Canvas()
    for x, y, r in ((5, 28, 4), (12, 30, 4), (24, 29, 5)):
        cv.ell(x, y, r, r * 0.6, "d", shade="3")                          # くも
    pts = [(24, 26), (18, 27), (12, 24), (9, 19), (12, 14), (18, 13), (22, 9)]
    for x, y in pts:
        cv.ell(x, y, 4, 3.6, "3", shade="6", light="2")
    cv.ell(20, 7, 6.5, 5, "3", shade="6", light="2")
    cv.poly([(15, 3), (12, 0), (17, 2)], "e"), cv.poly([(24, 3), (27, 0), (22, 2)], "e")
    cv.outline()
    cv.line(26, 9, 31, 7, "4"), cv.line(14, 9, 9, 7, "4")                # ひげ
    cv.rect(17, 6, 18, 7, "7"), cv.rect(22, 6, 23, 7, "7")
    drops(cv, ((4, 16), (28, 18), (2, 22)), "2")
    return entry("takaokami", RAIN, "7=3", cv)


def kamekko():
    cv = Canvas()
    cv.ell(6, 22, 4, 3, "a", shade="c")                                   # ひれ
    cv.ell(26, 22, 4, 3, "a", shade="c")
    cv.ell(16, 21, 11, 8, "b", shade="c", light="e")
    cv.ell(16, 10, 5.5, 5, "a", shade="c")
    cv.outline()
    for x, y in ((12, 19), (20, 19), (16, 24)):
        cv.ell(x, y, 2.5, 2, "c")
    cv.face(11, 8, 0)
    return entry("kamekko", RAIN, "7=a 8=a 9=a", cv)


def shiotsuchi():
    cv = Canvas()
    cv.ell(16, 29, 15, 3, "3", shade="5")                                  # なみ
    cv.ell(16, 21, 13, 8, "b", shade="c", light="e")
    cv.ell(16, 11, 6, 5.5, "4", shade="d")                                # しろい ひげの かお
    cv.ell(16, 16, 5, 3, "4")
    cv.ell(16, 6, 6, 2.5, "6")                                            # ずきん
    cv.outline()
    for x, y in ((9, 20), (16, 18), (23, 20), (12, 25), (20, 25)):
        cv.ell(x, y, 2.5, 2, "c")
    cv.rect(12, 9, 13, 10, "7"), cv.rect(18, 9, 19, 10, "7")
    cv.rect(26, 2, 27, 22, "c")                                            # つえ
    return entry("shiotsuchi", RAIN, "7=4", cv)


def tsurubekko():
    cv = Canvas()
    cv.rect(15, 0, 16, 8, "b")                                             # なわ
    cv.poly([(7, 9), (25, 9), (23, 27), (9, 27)], "b")
    cv.poly([(16, 9), (25, 9), (23, 27), (16, 27)], "c")
    cv.outline()
    for y in (12, 24):
        cv.rect(8, y, 24, y + 1, "6")
    cv.face(10, 16, 0)
    return entry("tsurubekko", RAIN, "7=b 8=b 9=b", cv)


def idogami():
    cv = Canvas()
    cv.rect(3, 16, 28, 30, "d")                                             # いど の いしがき
    for y in (20, 25):
        cv.line(3, y, 28, y, "3")
    for x in (8, 15, 22):
        cv.line(x, 16, x, 20, "3"), cv.line(x + 3, 20, x + 3, 25, "3")
    cv.poly([(1, 7), (16, 1), (31, 7), (28, 9), (4, 9)], "c")               # やね
    cv.rect(5, 9, 6, 16, "c"), cv.rect(25, 9, 26, 16, "c")
    cv.ell(16, 15, 6, 5, "2", shade="3", light="4")
    cv.outline()
    cv.face(11, 12, 0, blush=False)
    return entry("idogami", RAIN, "7=2 8=2", cv)


PINE = {"1": "302018", "2": "A87040", "3": "7A4C28", "4": "C89060", "5": "3A7838", "6": "285828", "7": "302018",
        "8": "FFFFFF", "9": "F0A090", "a": "D8C8A0", "b": "E04040", "c": "F8F0E0", "d": "88A048", "e": "6A6060",
        "f": "8A8080"}


def matsubokkun():
    cv = Canvas()
    for y in range(6, 28, 4):
        w = 11 - abs(17 - y) * 0.45
        for x in range(int(16 - w), int(16 + w) + 1, 3):
            cv.ell(x, y, 2.2, 2.2, "2", shade="3", light="4")
    cv.outline()
    cv.face(10, 16, 0)
    return entry("matsubokkun", PINE, "7=2 8=2 9=2", cv)


def kadomatsu():
    cv = Canvas()
    for x, top in ((10, 3), (16, 0), (22, 5)):                              # たけ
        cv.poly([(x - 2, 20), (x - 2, top + 3), (x + 2, top), (x + 2, 20)], "d")
        cv.poly([(x, 20), (x, top + 1.5), (x + 2, top), (x + 2, 20)], "5")
    cv.ell(5, 18, 4, 3, "5", shade="6"), cv.ell(27, 18, 4, 3, "5", shade="6")  # まつ
    cv.poly([(5, 20), (27, 20), (25, 31), (7, 31)], "a")                     # わら
    cv.outline()
    cv.rect(5, 24, 26, 25, "1")                                              # なわ
    cv.ell(24, 16, 1.5, 1.5, "b"), cv.ell(8, 16, 1.5, 1.5, "b")
    cv.rect(12, 27, 13, 28, "7"), cv.rect(18, 27, 19, 28, "7")
    return entry("kadomatsu", PINE, "7=a", cv)


def tsuchikoro():
    cv = Canvas()
    cv.ell(16, 20, 11, 9.5, "3", shade="1", light="2")
    cv.outline()
    for x, y in ((9, 14), (22, 24), (12, 26), (24, 15)):
        cv.ell(x, y, 1.5, 1.2, "4")
    cv.ell(20, 9, 2, 1.5, "5")                                               # めばえ
    cv.face(10, 17, 0)
    return entry("tsuchikoro", PINE, "7=3 8=3 9=3", cv)


def michibata():
    cv = Canvas()
    cv.ell(16, 20, 10, 10, "f", shade="e", light="c")
    cv.ell(16, 29, 13, 3, "5", shade="6")
    cv.outline()
    cv.rect(12, 7, 20, 8, "b")                                                # あかい よだれかけ (まえかけ)
    cv.face(10, 16, 0, mouth="smile")
    cv.line(26, 2, 30, 6, "3"), cv.line(30, 6, 26, 10, "3")                   # みちしるべの や
    return entry("michibata", PINE, "7=f 8=f 9=f", cv)


def sainokami():
    cv = Canvas()
    cv.poly([(5, 31), (6, 6), (16, 1), (26, 6), (27, 31)], "f")
    cv.poly([(16, 1), (26, 6), (27, 31), (16, 31)], "e")
    cv.outline()
    cv.ell(11, 15, 4, 5, "c", shade="a"), cv.ell(21, 15, 4, 5, "c", shade="a")   # ふたりの かお (どうそじん)
    for x in (10, 20):
        cv.rect(x, 14, x + 1, 15, "7")
    cv.rect(5, 22, 27, 24, "b")
    cv.rect(9, 25, 10, 29, "c"), cv.rect(21, 25, 22, 29, "c")
    return entry("sainokami", PINE, "c=f a=e 7=e b=e", cv)


# ================================================================ でんせつの かみさま (177〜188)
LEG = {"1": "281828", "2": "F06030", "3": "C03820", "4": "FFB060", "5": "F8E060", "6": "FFFFF0", "7": "281828",
       "8": "FFFFFF", "9": "F8A0B8", "a": "4880D0", "b": "2850A0", "c": "90C8F8", "d": "48A048", "e": "2C7030",
       "f": "A0D870"}
LEG2 = {"1": "281828", "2": "B08048", "3": "7A5530", "4": "D8B080", "5": "E8E8F0", "6": "B8B8C8", "7": "281828",
        "8": "FFFFFF", "9": "F8A0B8", "a": "60C0A0", "b": "E0C040", "c": "8858C8", "d": "5838A0", "e": "C8A0F0",
        "f": "E03838"}


def kagutsuchi():
    cv = Canvas()
    for k, (x, y) in enumerate(((6, 6), (12, 1), (20, 0), (26, 5), (3, 14), (29, 13))):
        cv.poly([(x - 3, y + 10), (x, y), (x + 3, y + 10)], "2" if k % 2 else "5")
    cv.ell(16, 18, 12, 11, "2", shade="3", light="4")
    cv.poly([(4, 31), (16, 22), (28, 31)], "3")
    cv.outline()
    cv.ell(16, 18, 6, 5, "5")
    cv.line(9, 13, 13, 15, "1"), cv.line(23, 13, 19, 15, "1")
    cv.rect(11, 15, 13, 16, "7"), cv.rect(19, 15, 21, 16, "7")
    cv.rect(14, 21, 18, 22, "3")
    return entry("kagutsuchi", LEG, "7=2 5=2", cv)


def watatsumi():
    cv = Canvas()
    cv.ell(16, 30, 16, 3, "c")
    for x, y in ((25, 25), (28, 18), (26, 11)):
        cv.ell(x, y, 4, 4, "a", shade="b")
    cv.ell(14, 20, 10, 9, "a", shade="b", light="c")
    cv.ell(14, 9, 8, 7, "a", shade="b", light="c")
    cv.poly([(6, 4), (3, 0), (9, 3)], "5"), cv.poly([(22, 4), (25, 0), (19, 3)], "5")
    cv.outline()
    cv.ell(14, 22, 5, 5, "6")
    cv.line(4, 12, 0, 16, "6"), cv.line(24, 12, 28, 16, "6")
    cv.rect(10, 8, 11, 9, "7"), cv.rect(17, 8, 18, 9, "7")
    return entry("watatsumi", LEG, "7=a", cv)


def kukunochi():
    cv = Canvas()
    cv.rect(13, 18, 19, 31, "3")
    cv.poly([(13, 31), (8, 31), (13, 26)], "3"), cv.poly([(19, 31), (24, 31), (19, 26)], "3")
    for x, y, r in ((16, 9, 10), (6, 14, 6), (26, 14, 6), (16, 3, 6)):
        cv.ell(x, y, r, r * 0.85, "d", shade="e", light="f")
    cv.outline()
    cv.ell(16, 22, 4, 3, "4")
    cv.rect(14, 21, 14, 22, "7"), cv.rect(18, 21, 18, 22, "7")
    for x, y in ((9, 8), (22, 6), (14, 13)):
        cv.ell(x, y, 1.5, 1.5, "9")
    return entry("kukunochi", LEG, "7=3 4=3 9=d", cv)


def ooyamatsu():
    cv = Canvas()
    cv.poly([(0, 31), (11, 6), (16, 10), (21, 3), (31, 31)], "3")
    cv.poly([(21, 3), (31, 31), (21, 31)], "1")
    cv.poly([(8, 13), (11, 6), (14, 9), (16, 10), (19, 6), (21, 3), (24, 11), (19, 13), (13, 13)], "6")
    cv.outline()
    cv.face(11, 20, 0, blush=False)
    cv.line(9, 17, 13, 18, "7"), cv.line(22, 17, 18, 18, "7")
    cv.ell(6, 28, 3, 2, "d"), cv.ell(26, 27, 3, 2, "d")
    return entry("ooyamatsu", LEG, "7=3 8=3", cv)


def fuuji():
    cv = Canvas()
    cv.ell(16, 6, 15, 5, "6", shade="c")                                   # かぜの ふくろ
    cv.ell(16, 20, 9, 9, "a", shade="b", light="c")
    cv.poly([(10, 11), (8, 5), (13, 10)], "6")
    cv.ell(16, 30, 12, 3, "6")
    cv.outline()
    cv.line(24, 18, 31, 15, "c"), cv.line(25, 21, 31, 21, "c"), cv.line(24, 24, 30, 27, "c")
    cv.line(11, 15, 14, 17, "1"), cv.line(21, 15, 18, 17, "1")
    cv.rect(12, 17, 13, 18, "7"), cv.rect(19, 17, 20, 18, "7")
    cv.rect(14, 23, 18, 23, "1")
    return entry("fuuji", LEG, "7=a 6=a:0-12", cv)


def raiji():
    cv = Canvas()
    for k in range(6):
        a = math.pi + k * math.pi / 5
        cv.ell(16 + 14 * math.cos(a), 14 + 12 * math.sin(a), 3, 3, "3", shade="1", light="2")   # たいこの わ
    cv.ell(16, 20, 9, 9, "5", shade="b", light="6")
    cv.poly([(10, 11), (8, 5), (13, 10)], "6"), cv.poly([(22, 11), (24, 5), (19, 10)], "6")
    cv.ell(16, 30, 12, 3, "6")
    cv.outline()
    cv.line(11, 15, 14, 17, "1"), cv.line(21, 15, 18, 17, "1")
    cv.rect(12, 17, 13, 18, "7"), cv.rect(19, 17, 20, 18, "7")
    cv.rect(13, 22, 19, 24, "1"), cv.rect(14, 22, 18, 22, "8")
    return entry("raiji", LEG, "7=5 2=5 3=5", cv)


def shirahime():
    cv = Canvas()
    cv.poly([(6, 31), (12, 14), (20, 14), (26, 31)], "6")
    cv.poly([(16, 14), (20, 14), (26, 31), (16, 31)], "c")
    cv.ell(16, 10, 6, 6, "6")
    cv.ell(16, 7, 8, 5, "c")
    cv.rect(8, 7, 9, 22, "c"), cv.rect(22, 7, 23, 22, "c")
    cv.outline()
    cv.ell(16, 11, 4.5, 4.5, "8")
    cv.rect(13, 10, 14, 11, "7"), cv.rect(18, 10, 19, 11, "7")
    cv.ell(12, 13, 1, 0.6, "9"), cv.ell(20, 13, 1, 0.6, "9")
    for x, y in ((3, 6), (28, 4), (2, 20), (29, 24)):
        cv.set(x, y, "6"), cv.set(x - 1, y, "c"), cv.set(x + 1, y, "c"), cv.set(x, y - 1, "c"), cv.set(x, y + 1, "c")
    return entry("shirahime", LEG, "7=6 8=6 9=6", cv)


def kanayama():
    cv = Canvas()
    cv.poly([(4, 31), (6, 14), (16, 8), (26, 14), (28, 31)], "6")
    cv.poly([(16, 8), (26, 14), (28, 31), (16, 31)], "5")
    cv.poly([(9, 8), (16, 0), (23, 8)], "b")
    cv.outline()
    for x, y in ((8, 24), (24, 26), (12, 28)):
        cv.ell(x, y, 2, 1.5, "b")
    cv.ell(16, 16, 6, 4, "1")
    cv.rect(13, 15, 14, 16, "b"), cv.rect(18, 15, 19, 16, "b")
    return entry("kanayama", LEG2, "6=5 b=5", cv)


def amateru():
    cv = Canvas()
    for k in range(16):
        a = k * math.pi / 8
        r = 15 if k % 2 == 0 else 12
        cv.poly([(16, 13), (16 + r * math.cos(a - 0.15), 13 + r * math.sin(a - 0.15)), (16 + r * math.cos(a + 0.15), 13 + r * math.sin(a + 0.15))], "5")
    cv.poly([(7, 31), (11, 18), (21, 18), (25, 31)], "6")                  # ころも
    cv.poly([(16, 18), (21, 18), (25, 31), (16, 31)], "4")
    cv.ell(16, 12, 6.5, 6.5, "6")
    cv.ell(16, 8, 7.5, 4, "1")                                              # かみ
    cv.rect(9, 8, 10, 20, "1"), cv.rect(22, 8, 23, 20, "1")
    cv.outline()
    cv.ell(16, 3, 2, 2, "2")                                               # たま
    cv.rect(13, 12, 14, 13, "7"), cv.rect(18, 12, 19, 13, "7")
    cv.ell(12, 15, 1, 0.6, "9"), cv.ell(20, 15, 1, 0.6, "9")
    cv.rect(15, 16, 17, 16, "3")
    cv.rect(10, 23, 22, 24, "2")
    return entry("amateru", LEG, "7=6 5=6 9=6", cv)


def tsukuyo():
    cv = Canvas()
    cv.ell(16, 13, 15, 13, "5")
    cv.ell(22, 9, 13, 12, ".")                                               # みかづき
    cv.poly([(8, 31), (12, 19), (20, 19), (24, 31)], "d")
    cv.poly([(16, 19), (20, 19), (24, 31), (16, 31)], "c")
    cv.ell(16, 13, 6, 6, "5", shade="6")
    cv.ell(16, 9, 7, 4, "e")
    cv.rect(10, 9, 11, 20, "e"), cv.rect(21, 9, 22, 20, "e")
    cv.outline()
    cv.rect(13, 13, 14, 13, "7"), cv.rect(18, 13, 19, 13, "7")              # ねむそうな め
    cv.rect(15, 17, 17, 17, "d")
    return entry("tsukuyo", LEG2, "7=5 5=5", cv)


def yomotsu():
    cv = Canvas()
    cv.poly([(3, 31), (8, 8), (16, 2), (24, 8), (29, 31)], "d")
    cv.poly([(16, 2), (24, 8), (29, 31), (16, 31)], "1")
    cv.ell(16, 14, 6, 7, "5", shade="6")
    cv.outline()
    cv.rect(12, 13, 14, 14, "f"), cv.rect(18, 13, 20, 14, "f")
    cv.line(13, 19, 19, 19, "6")
    for x, y in ((5, 26), (27, 24), (8, 18), (25, 15)):
        cv.ell(x, y, 2, 2.5, "e")
    return entry("yomotsu", LEG2, "7=d 5=d f=d", cv)


def ookuni():
    cv = Canvas()
    cv.ell(6, 26, 4, 4, "5", shade="6")                                   # しろうさぎ
    cv.ell(4, 20, 1.2, 3.5, "5"), cv.ell(7, 20, 1.2, 3.5, "5")
    cv.poly([(10, 31), (13, 16), (21, 16), (26, 31)], "2")
    cv.ell(18, 26, 10, 5, "4")                                             # おおきな ふくろ
    cv.ell(18, 11, 6, 6, "4")
    cv.ell(18, 6, 7, 3, "1")
    cv.ell(12, 11, 2, 3, "1"), cv.ell(24, 11, 2, 3, "1")
    cv.outline()
    cv.rect(15, 11, 16, 12, "7"), cv.rect(20, 11, 21, 12, "7")
    cv.ell(14, 14, 1, 0.6, "9"), cv.ell(22, 14, 1, 0.6, "9")
    cv.rect(17, 15, 19, 15, "3")
    cv.set(5, 25, "7"), cv.set(8, 25, "7")
    return entry("ookuni", LEG2, "7=4 9=4", cv)

# じゅんばんが SpeciesId の じゅんばん (assets/chibigami.txt の あと)
ALL = [homurako, ukanobi, mikumaru, mizuhame, kodamaru, himorogi, kagamimochi, toshigami, fukurasuzu, kashiwamori,
       moguradon, haniyasu,
       uribo, inoshin, gooujishi, hotarukko, hikaribotaru, houhou, fukurouji, ponpoko, haratsuzumi,
       karasukko, karasuten, ootengu, hitodama, onibi, mitama,
       kawappa, kawanonushi, shijimin, hamagurime, gorosuke, raiko, narukami,
       inahokko, kuebiko, doronko, dorotabou, tsururin, kazurahime, kuruppo, yahatabato, hiyokko, nagonaki,
       teruteru, teruterusama, kamadon, hettsui, chouchibi, matsuribi, omenko, hyottoko, hannyamen,
       manekikko, manekineko, komakko, komainu, aunjishi,
       chibimagu, iwahomura, takeiwa, hiuchikko, hikirine, imibi, koroishi, iwakura, iwanagame, dondobi,
       fuigon, mahitotsu, biriko, inazuma, mikazuchi, raiten, raijuu, kumobiri, hesotori, shideppi, oonusa,
       takoppi, yakkodako, bekokko, akabeko, korodaruma, oodaruma,
       kogatana, tachimaru, futsunomitama, kagamikko, masokagami, kobankko, senryou, kabutokko,
       haniwakko, haniwahei, namazun, oonamazu, koumorin, yorunotobari, chagamaru, bunbuku,
       suzurin, kagurasuzu, houkikko, hahakigami, warashikko, zashikiwarashi,
       soyorin, tsumuji, shinatobe, kururin, kazaguruma, tsurukko, sennezuru, tsubomin, hanabira, sakuyahime,
       takenokko, takemiko, odorikko, uzume,
       yukinko, yukiwarashi, shirayuki, tsuraran, hyouka, yukidarukko, kamakura, yukiusa, shirousagi, hakutogami,
       shimobashira, yukimushi, chibimizuchi, mizuchi, pokapo, hinatan, ohisamaru,
       tsukiusa, tsukinousagi, tsukimidan, bakukko, yumekui, mukaebi, okuribi, hoshikuzu, kiraboshi, mikaboshi,
       karakasakko, karakasamaru, hirahira, ittanmomen, bakezouri, nopperan,
       asahikko, goraikou, daikichi, shitoshito, zanza, takaokami, kamekko, shiotsuchi, tsurubekko, idogami,
       matsubokkun, kadomatsu, tsuchikoro, michibata, sainokami,
       kagutsuchi, watatsumi, kukunochi, ooyamatsu, fuuji, raiji, shirahime, kanayama, amateru, tsukuyo, yomotsu,
       ookuni]

if __name__ == "__main__":
    head = "# shape_chibigami.py が つくった ファイル。手で なおしても いいが、つくりなおすと きえる。\n"
    OUT.write_text(head + "\n".join(f() for f in ALL) + "\n", encoding="utf-8")
    print(f"{len(ALL)} -> {OUT.relative_to(CART)}")
