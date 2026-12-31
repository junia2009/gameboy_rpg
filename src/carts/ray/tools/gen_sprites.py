#!/usr/bin/env python3
"""HOVER DODGE 2 の ドット絵を 3D モデル (HOVER DODGE の models/*.glb) から つくる。

    git clone https://github.com/junia2009/hover-dodge /どこか
    python3 src/carts/ray/tools/gen_sprites.py /どこか/models [みほん.png]

出力: src/carts/ray/sprites.inc   (レイの原案モデル: RYOHEI TAKAUCHI)
"""
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).parent))
from render import SS, Model, ball, box, cone, move, pixelize, raster, rot, scale  # noqa: E402

SRC = Path(sys.argv[1])
OUT = Path(__file__).resolve().parent.parent / 'sprites.inc'
R = rot
sheet = []  # (名前, [RGBA...])


def bounds(tris, V):
    p = np.concatenate([t[0].reshape(-1, 3) for t in tris]) @ V[:3, :3].T
    return p.min(0), p.max(0)


def bird(name, yaw=40, px=3.3 / 28, w=36, h=36, frames=(), hide=(), bias=None, colors=None):
    """レイと おなじ規格 (正面 +Z・足元が原点) の キャラ"""
    m = Model(SRC / f'{name}.glb')
    for i, n in enumerate(m.names):
        if colors and n in colors: m.colors[i] = np.array(colors[n]) / 255
    b = {i: k for i, n in enumerate(m.names) for q, k in (bias or {'eye_white': 1.35, 'pupil': 1.6, 'beak': 1.4, 'highlight': 1.5, 'ink': 1.3}).items() if q in n}
    out = []
    for f in frames:
        up = f.get('wing', 0)
        up2 = f.get('wing2', up)
        fwd = f.get('fwd', 0)
        pose = {'wingL': R('x', fwd) @ R('z', up), 'wingR': R('x', -fwd) @ R('z', -up2), 'leaf': R('z', f.get('leaf', 0)) @ R('x', f.get('leafx', 0))}
        sq = f.get('sq', 1.0)
        V = R('z', -f.get('tilt', 0)) @ R('x', f.get('pitch', 8)) @ R('y', f.get('yaw', yaw)) @ scale(1 / sq ** .5, sq, 1 / sq ** .5)
        t = m.tris(pose, hide)
        if 'pivot' in f:  # からだの まんなかを じくに まわす
            c = (V[:3, :3] @ np.array([0, 1.4, 0]))
            cx, cy = c[0], c[1]
            cy += (0 - f['pivot']) * px
        else:
            cx, cy = f.get('dx', 0) * px, h / 2 * px - 1.5 * px - f.get('dy', 0) * px
        out.append(pixelize(*raster(t, V, w, h, px, cx, cy), m.colors, m.glow, b))
    return out


def craft(name, w, h, view, hide=(), pose=None, pad=2, bias=None, center=None):
    """機体。がめんに ちょうど はいるように おく"""
    m = Model(SRC / f'{name}.glb')
    t = m.tris(pose, hide)
    lo, hi = bounds(t, view)
    px = max((hi[0] - lo[0]) / (w - pad), (hi[1] - lo[1]) / (h - pad))
    b = {i: (bias or {}).get(n, 1.5 if g else 1) for i, (n, g) in enumerate(zip(m.names, m.glow))}
    return pixelize(*raster(t, view, w, h, px, (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2), m.colors, m.glow, b)


def toy(parts, cols, w=20, h=20, yaw=40, px=.13, pitch=8, tilt=0, cy=None, bias=None, glow=()):
    cols = [np.array(c) / 255 for c in cols]
    V = R('z', -tilt) @ R('x', pitch) @ R('y', yaw)
    return pixelize(*raster(parts, V, w, h, px, 0, h / 2 * px - 1.4 * px if cy is None else cy), cols, [i in glow for i in range(len(cols))], bias or {1: 1.4, 2: 1.8})


RAY = {'navy': (40, 50, 118), 'blue': (72, 140, 255), 'eye_white': (250, 250, 255), 'pupil': (22, 40, 150), 'beak': (255, 196, 40), 'leaf': (60, 190, 84)}
F = [
    dict(), dict(sq=.96, leaf=6),                                                        # 0,1 たち
    dict(dy=1, wing=24, wing2=-6, fwd=22, tilt=3), dict(sq=.95, wing=4, tilt=0),               # 2,3 あるき
    dict(dy=1, wing=24, wing2=-6, fwd=-26, tilt=-3), dict(sq=.95, wing=4, leaf=-8),            # 4,5
    dict(sq=1.08, wing=60, tilt=-6, leafx=20, pivot=-2),                                   # 6 ジャンプ
    dict(wing=135, tilt=-4, sq=1.04, leafx=20, pivot=-2), dict(wing=20, tilt=2, sq=.96, leafx=-20, pivot=-2),  # 7,8 はばたき
    dict(wing=95, tilt=6, leafx=-30, pivot=-2),                                            # 9 おちる
    dict(wing=88, yaw=22, sq=1.05, leafx=10, pivot=-2),                                    # 10 パルス
    dict(wing=110, tilt=-28, leaf=25, pivot=-2),                                           # 11 やられ
    dict(sq=.72, wing=20, leaf=15),                                                      # 12 しゃがみ
    dict(wing=20, tilt=52, leafx=-25, pivot=-2), dict(wing=105, tilt=52, leafx=-10, pivot=-2),   # 13,14 およぎ
    dict(yaw=0, wing=130, sq=1.05, dy=2), dict(yaw=0, wing=100, sq=.95),                    # 15,16 ばんざい
    dict(wing=70, tilt=68, fwd=-30, leafx=-45, pivot=-2),                                  # 17 ほのおダッシュ
]
sheet.append(('ray', bird('ray', frames=F, colors=RAY)))
sheet.append(('rayBig', bird('ray', yaw=28, px=3.4 / 84, w=104, h=92, frames=[dict(wing=20, pitch=4)], colors=RAY)))


def face(name, zoom=1.0, colors=None):
    """かおの アップ。あたまの てっぺんが そろうように おく"""
    m = Model(SRC / f'{name}.glb')
    lo, hi = bounds(m.tris(), R('x', 4) @ R('y', 24))
    px = 3.3 / 58 * zoom
    dy = (44 - 3) - (hi[1] / px + 1.5)
    return bird(name, yaw=24, px=px, w=44, h=44, frames=[dict(dy=dy, pitch=4)], colors=colors)[0]


faces = [face('ray', colors=RAY)]
pv = R('x', 6) @ R('y', 25)
faces.append(craft('paulo', 44, 44, pv, pad=6))
for n, z in (('mimosa', 1.05), ('sol', 1.4), ('hades', 1.5), ('lethebird', .85), ('nyxbird', 1.75)): faces.append(face(n, z))
faces.append(craft('pallas', 44, 44, pv, hide=('orbit',), pad=8))
side = R('x', -90)
faces.append(craft('hypnos', 44, 44, R('x', -40) @ R('z', 90), pad=2))
sheet.append(('faces', faces))
for n in ('mimosa', 'sol', 'hades', 'lethebird', 'nyxbird'): sheet.append((n, bird(n, yaw=-32, w=40, h=38, frames=[dict(), dict(sq=.96)])))
sheet.append(('paulo', [craft('paulo', 20, 20, R('x', 6) @ R('y', 40), pose={'armL': R('z', a), 'armR': R('z', -a)}, bias={'paulo_eye': 1.6, 'eye_highlight': 1.4, 'paulo_rec': 1.5}) for a in (0, 25)]))
sheet.append(('pallas', [craft('pallas', 28, 28, R('x', 6) @ R('y', 20))]))
# レイの きたい: おおきさ 9だん × はなさきの かくど 6だん。がめんで まわしたり ちぢめたり せず、1まいずつ モデルから かく
# (まんなかと しゅくしゃくを そろえてあるので、いれかえても ガタつかない。ほのおは プログラムで かく)
SHIP_SIZES, SHIP_ANGLES = (104, 90, 78, 66, 56, 48, 36, 26, 18), (-20, -10, 0, 10, 20, 35)


def ship():
    m = Model(SRC / 'ship.glb')
    t = m.tris(None, ('flame',))
    base = R('x', 12) @ R('y', 18) @ side
    lo, hi = bounds(t, base)
    b = {i: 1.5 if g else 1 for i, g in enumerate(m.glow)}
    out = []
    for size in SHIP_SIZES:
        px, w, h = (hi[0] - lo[0]) / (size - 2), size + 4, size * 7 // 8
        frames = []
        for a in SHIP_ANGLES:
            r = R('z', a)
            c = r @ np.array([(lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, 0, 1])
            frames.append(pixelize(*raster(t, r @ base, w, h, px, c[0], c[1]), m.colors, m.glow, b))
        out.append((f'ship{size}', frames))
    return out


sheet += ship()

tilt3 = R('x', 16) @ R('y', -22) @ side
sheet.append(('styx', [craft('styx', 92, 58, tilt3)]))
sheet.append(('charon', [craft('charon', 108, 66, tilt3)]))
sheet.append(('orthros', [craft('orthros', 84, 54, R('x', 24) @ R('y', -30) @ side)]))
sheet.append(('cerberus', [craft('cerberus', 116, 92, R('x', 30) @ R('y', -28) @ side)]))
sheet.append(('nyx', [craft('nyx', 104, 92, R('x', 34) @ R('y', -34) @ side)]))

# ---- てき。0=からだ 1=白目 2=黒目 3=さしいろ 4=さしいろ2 5=くろがね
WHITE, INK = (250, 250, 255), (30, 24, 60)
IRON = (96, 100, 134)


def eyes(y=1.25, z=.85, dx=.34, r=.27, look=0):
    return [ball((-dx, y, z), (r, r * 1.25, .15), 1), ball((dx, y, z), (r, r * 1.25, .15), 1),
            ball((-dx + .07 + look, y - .02, z + .13), (r * .5, r * .8, .1), 2), ball((dx + .07 + look, y - .02, z + .13), (r * .5, r * .8, .1), 2)]


def porun(s):
    return [ball((0, 1.15, 0), (.95, .88, .9), 0), *eyes(1.2, .78), cone((-.5, 1.8, 0), (-.72, 2.55, 0), .2, .02, 3), cone((.5, 1.8, 0), (.72, 2.55, 0), .2, .02, 3),
            ball((-.45, .2, .1 + s), (.32, .22, .42), 3), ball((.45, .2, .1 - s), (.32, .22, .42), 3)]


def pyonta(j):
    y = .15 if j else 0
    return [ball((0, .85 + y, 0), (1.05, .72 + y, .95), 0), ball((-.5, 1.55 + y * 2, .4), .4, 0), ball((.5, 1.55 + y * 2, .4), .4, 0),
            ball((-.5, 1.6 + y * 2, .72), (.27, .3, .15), 1), ball((.5, 1.6 + y * 2, .72), (.27, .3, .15), 1), ball((-.42, 1.6 + y * 2, .86), (.13, .2, .08), 2), ball((.58, 1.6 + y * 2, .86), (.13, .2, .08), 2),
            ball((0, .7 + y, .5), (.75, .4, .55), 4), ball((-.95, .2 - y, .2), (.35, .2 + y, .5), 3), ball((.95, .2 - y, .2), (.35, .2 + y, .5), 3)]


def hanemushi(u):
    a = .9 if u else -.35
    return [ball((0, 1.1, 0), (.72, .7, .85), 0), ball((0, 1.05, -.55), (.6, .58, .3), 3), *eyes(1.2, .66, .28, .24), ball((-1.1, 1.4 + a * .5, -.2), (.62, .22 + abs(a) * .35, .3), 1), ball((1.1, 1.4 + a * .5, -.2), (.62, .22 + abs(a) * .35, .3), 1),
            cone((-.2, 1.7, .4), (-.45, 2.2, .7), .07, .05, 2), cone((.2, 1.7, .4), (.45, 2.2, .7), .07, .05, 2)]


def togeuni(a):
    P = [ball((0, 1.05, 0), .72, 0), *eyes(1.05, .62, .26, .22)]
    for i in range(9):
        t = np.radians(i * 40 + a)
        d = np.array([np.cos(t), np.sin(t), 0])
        P.append(cone(d * .6 + [0, 1.05, 0], d * 1.25 + [0, 1.05, 0], .22, .01, 3))
    for x, y in ((-.5, .5), (.5, .5), (0, .75)): P.append(cone((x * .7, 1.05 + y * .7, .5), (x * 1.1, 1.05 + y * 1.2, 1.0), .16, .01, 3))
    return P


def houdai(k):
    return [ball((0, .75, 0), (.95, .8, .9), 0), box((0, .18, 0), (.95, .18, .8), 5), cone((0, 1.05, .3), (0, 1.55 - k * .1, 1.5 - k * .3), .42, .5, 3), ball((0, 1.55 - k * .1, 1.52 - k * .3), (.36, .3, .06), 2), *eyes(.75, .85, .5, .2)]


def tobiuo(k):
    return [ball((0, 1.05, 0), (.5, .62, 1.05), 0), ball((0, .85, .1), (.45, .42, .9), 4), cone((0, 1.05, -.9), (0, 1.25 + k * .5, -1.6), .15, .5, 3), ball((-.55, 1.3 + k * .3, 0), (.5, .1 + k * .2, .4), 3), ball((.55, 1.3 + k * .3, 0), (.5, .1 + k * .2, .4), 3),
            ball((-.38, 1.22, .72), (.2, .24, .2), 1), ball((.38, 1.22, .72), (.2, .24, .2), 1), ball((-.4, 1.22, .88), (.1, .15, .1), 2), ball((.42, 1.22, .88), (.1, .15, .1), 2)]


def kodama(k):
    return [ball((0, 1.35, 0), (.85, .85, .8), 0), cone((0, 1.2, 0), (-.3 + k * .3, .25, -.3), .8, .12, 0), ball((-.28, 1.4, .72), (.16, .26, .1), 2), ball((.34, 1.4, .72), (.16, .26, .1), 2), ball((.03, 1.0, .74), (.14, .1, .08), 2), ball((-.9, 1.1 + k * .2, .2), .22, 0), ball((.9, 1.3 - k * .2, .2), .22, 0), ball((0, 2.25, 0), (.16, .3, .1), 3)]


def tatemushi(s):
    return [ball((0, 1.05, -.2), (.85, .85, .8), 0), *eyes(1.5, .4, .3, .22), ball((-.4, .2, s - .2), (.3, .22, .4), 5), ball((.4, .2, -s - .2), (.3, .22, .4), 5), box((0, .95, .95), (.85, .85, .1), 3), box((0, .95, 1.07), (.14, .6, .04), 4), box((0, 1.05, 1.07), (.5, .14, .04), 4)]


def hidane(k):
    return [ball((0, .95, 0), (.85, .82, .8), 0), cone((0, 1.3, 0), (.25 - k * .5, 2.5, 0), .7, .03, 0), cone((-.5, 1.1, 0), (-.8, 2.0 - k * .3, 0), .4, .03, 0), cone((.5, 1.1, 0), (.75, 1.8 + k * .3, 0), .4, .03, 0), ball((0, .8, .35), (.55, .5, .5), 3), ball((-.28, .95, .85), (.13, .22, .08), 2), ball((.3, .95, .85), (.13, .22, .08), 2)]


def koumori(u):
    a = .8 if u else -.5
    P = [ball((0, 1.1, 0), (.65, .65, .6), 0), *eyes(1.15, .55, .25, .2), cone((-.35, 1.6, 0), (-.5, 2.2, 0), .2, .02, 0), cone((.35, 1.6, 0), (.5, 2.2, 0), .2, .02, 0)]
    for s in (-1, 1): P += [cone((s * .5, 1.1, 0), (s * 1.35, 1.2 + a * .8, 0), .3, .22, 3), cone((s * 1.3, 1.2 + a * .8, 0), (s * 1.6, .8 + a * .3, 0), .22, .03, 3)]
    return P


E = [
    ('porun', porun, (.25, -.25), [(150, 84, 214), WHITE, INK, (255, 176, 40)], {}),
    ('pyonta', pyonta, (0, 1), [(76, 196, 96), WHITE, INK, (40, 140, 90), (220, 246, 170)], {}),
    ('hanemushi', hanemushi, (1, 0), [(255, 206, 60), WHITE, INK, (120, 80, 60)], dict(w=22)),
    ('togeuni', togeuni, (0, 20), [(224, 70, 100), WHITE, INK, (255, 220, 200)], dict(w=22, h=22, yaw=20, px=.125)),
    ('houdai', houdai, (0, 1), [(74, 150, 170), WHITE, INK, (120, 200, 210), INK, IRON], dict(w=22, yaw=50)),
    ('tobiuo', tobiuo, (0, 1), [(60, 170, 230), WHITE, INK, (255, 130, 110), (230, 246, 255)], dict(w=24, yaw=62)),
    ('kodama', kodama, (0, 1), [(226, 236, 255), WHITE, (70, 80, 130), (150, 220, 190)], {}),
    ('tatemushi', tatemushi, (.25, -.25), [(236, 120, 70), WHITE, INK, (170, 180, 210), (255, 220, 90), IRON], dict(w=22, yaw=55)),
    ('hidane', hidane, (0, 1), [(255, 110, 40), WHITE, INK, (255, 224, 90)], dict(glow=(3,))),
    ('koumori', koumori, (1, 0), [(110, 80, 190), WHITE, INK, (170, 120, 240)], dict(w=26, yaw=20, h=18)),
]
for n, fn, fr, col, k in E: sheet.append((n, [toy(fn(f), col, **k) for f in fr]))

# ---- アイテム
heart = [ball((-.42, 1.35, 0), .52, 0), ball((.42, 1.35, 0), .52, 0), cone((0, 1.2, 0), (0, .35, 0), .82, .02, 0)]
sheet.append(('items', [
    toy([ball((0, .95, 0), (.5, .85, .3), 0), ball((-.2, .95, .22), (.09, .6, .12), 1), ball((.2, .95, .22), (.09, .6, .12), 1)], [(110, 84, 74), (255, 246, 220)], 18, 19, 10, tilt=20, bias={1: 1.3}),
    toy(heart, [(255, 84, 120)], 18, 19, 0),
    toy([ball((0, 1, 0), .72, 0), ball((0, 1, .5), (.36, .36, .4), 1)], [(60, 200, 255), WHITE], 18, 19, 0),
    *[toy([ball((0, 1.1, 0), (.95 * s, .95, .16), 0), ball((0, 1.1, .1), (.68 * s, .68, .16), 1), ball((0, 1.1, .22), (.3 * s, .3, .12), 2)], [(255, 196, 50), (255, 236, 150), (240, 60, 70)], 18, 19, 0) for s in (1, .7, .22)],
]))

# ---- 銃火器 (ギリシャ神話の 武器)。じゅうしんは +Z。0=じゅうしん 1=かざり 2=にぎり 3=ひかり
GRIP = [box((0, -.4, -.75), (.16, .42, .24), 2), box((0, -.2, -.2), (.08, .08, .3), 2)]


def blade(pts, r, m):  # まがった 刃
    return [cone(a, b, r * (1 - i / len(pts)) + .03, r * (1 - (i + 1) / len(pts)) + .03, m) for i, (a, b) in enumerate(zip(pts, pts[1:]))]


def snake(x, y, z):
    return [cone((x * .4, y * .3, -.2), (x, y, z - .3), .19, .17, 0), ball((x, y, z), (.27, .24, .42), 0), ball((x + .16, y + .14, z + .12), .09, 3), cone((x, y - .05, z + .3), (x, y - .1, z + .62), .06, .02, 1)]


GUNS = [
    # ハルペー: ペルセウスの かま → ハンドガン
    ([box((0, .1, -.1), (.2, .26, .85), 0), cone((0, .16, .6), (0, .16, 1.35), .17, .15, 0), *GRIP, *blade([(0, -.1, .35), (0, -.45, .95), (0, -.5, 1.5), (0, -.1, 1.95), (0, .35, 1.8)], .17, 1)], [(96, 116, 170), (255, 214, 90), (110, 70, 50), WHITE]),
    # トリアイナ: ポセイドンの みつまた → ショットガン
    ([box((0, .05, -.55), (.3, .3, .55), 0), *GRIP, *[cone((0, .05 + d * .32, -.05), (0, .05 + d * .42, 1.35), .15, .13, 0) for d in (-1, 0, 1)], *[cone((0, .05 + d * .42, 1.3), (0, .05 + d * .46, 2.0), .22, .02, 1) for d in (-1, 0, 1)], cone((0, .05, -1.1), (0, -.25, -1.8), .22, .3, 2)], [(40, 130, 190), (150, 240, 240), (60, 70, 110), WHITE]),
    # ペリオン: アキレウスの やり → スナイパー
    ([cone((0, .05, -1.0), (0, .05, 1.45), .15, .13, 0), cone((0, .05, 1.35), (0, .05, 1.55), .22, .24, 1), cone((0, .05, 1.5), (0, .05, 2.15), .24, .02, 1), box((0, 0, -.6), (.2, .24, .5), 2), *GRIP, cone((0, 0, -1.0), (0, -.3, -1.9), .2, .28, 0), cone((0, .5, -.7), (0, .5, .15), .13, .15, 2), ball((0, .5, .18), .13, 3)], [(176, 112, 60), (255, 206, 110), (70, 60, 80), (120, 230, 255)]),
    # ロパロン: ヘラクレスの こんぼう → グレネード
    ([cone((0, .1, -.8), (0, .1, 1.2), .26, .62, 0), cone((0, .1, 1.1), (0, .1, 1.3), .66, .6, 1), ball((0, .1, 1.3), (.42, .42, .1), 2), *GRIP, *[ball((x, y, z), .15, 1) for x, y, z in ((.3, .5, .2), (.45, .2, .75), (.2, .62, .85), (.4, -.15, .3), (.25, .05, -.3))], cone((0, .1, -.8), (0, -.1, -1.5), .24, .16, 2)], [(150, 94, 52), (232, 190, 110), (62, 44, 48), WHITE]),
    # ヒュドラ: ヘラクレスの どくや → ミサイル
    ([box((0, .05, -.7), (.34, .36, .6), 0), *GRIP, *snake(.05, .62, .95), *snake(.1, .05, 1.35), *snake(.05, -.5, .95), cone((0, .05, -1.2), (0, .35, -1.85), .22, .04, 0)], [(70, 168, 90), (230, 70, 110), (50, 74, 70), (255, 224, 70)]),
    # ケラウノス: ゼウスの いかずち → レールガン
    ([box((0, .1, -.6), (.28, .3, .65), 2), *GRIP, box((0, .42, .7), (.1, .1, 1.1), 0), box((0, -.2, .7), (.1, .1, 1.1), 0), *[cone(a, b, .13, .13, 1) for a, b in zip([(0, .1, -.1), (0, .3, .35), (0, -.08, .7), (0, .3, 1.1), (0, -.08, 1.45), (0, .12, 2.1)], [(0, .3, .35), (0, -.08, .7), (0, .3, 1.1), (0, -.08, 1.45), (0, .12, 2.1)])], cone((0, .1, -1.2), (0, .1, -1.75), .3, .2, 0)], [(240, 196, 70), (190, 250, 255), (74, 84, 160), WHITE]),
]
sheet.append(('guns', [toy(p, c, 24, 14, 74, .172, 6, cy=0, bias={1: 1.5, 3: 1.4}, glow=(3,)) for p, c in GUNS]))
sheet.append(('gunsBig', [toy(p, c, 64, 30, 74, .066, 6, cy=0, bias={1: 1.2}, glow=(3,)) for p, c in GUNS]))


# ================================================================ 第2部
# なかま・であう ひと (かおは faces の つづきに ならべる)
CHLORIS = {'Lethe_a': (255, 172, 204), 'Lethe_b': (255, 240, 236), 'pupil': (40, 150, 90), 'ribbon': (90, 200, 110), 'drop': (255, 216, 90), 'beak': (255, 180, 70)}
DAIDALOS = {'Sol_a': (150, 164, 160), 'Sol_b': (70, 96, 116), 'Sol_lid': (130, 144, 142), 'pupil': (60, 90, 130), 'scarf': (196, 120, 60), 'brass': (224, 170, 80), 'lens': (150, 255, 220)}
faces.append(face('lethebird', .85, CHLORIS))
faces.append(face('sol', 1.4, DAIDALOS))
faces.append(craft('thanatos', 44, 44, R('x', 34) @ R('y', -34) @ side, pad=2))
faces.append(craft('acheron', 44, 44, R('x', 34) @ R('y', -34) @ side, pad=2))
faces.append(craft('erebus', 44, 44, R('x', 34) @ R('y', -34) @ side, pad=2))
sheet.append(('chloris', bird('lethebird', yaw=-32, w=40, h=38, frames=[dict(), dict(sq=.96)], colors=CHLORIS)))
sheet.append(('daidalos', bird('sol', yaw=-32, w=40, h=38, frames=[dict(), dict(sq=.96)], colors=DAIDALOS)))
sheet.append(('mini', bird('ray', px=3.3 / 17, w=22, h=22, frames=[dict(), dict(sq=.95, leaf=8)], colors=RAY)))

# ボス
sheet.append(('acheron', [craft('acheron', 108, 62, R('x', 34) @ R('y', -30) @ side)]))
sheet.append(('thanatos', [craft('thanatos', 104, 72, R('x', 34) @ R('y', -30) @ side)]))
sheet.append(('erebus', [craft('erebus', 44, 118, R('x', 5) @ R('y', -20))]))
sheet.append(('gate', [craft('gate', 84, 124, R('x', 10) @ R('y', -20))]))


def talos(f):  # せいどうの きょじん。f: 0=たち 1=あるき 2=うでを あげる 3=ひざを つく
    y = -.55 if f == 3 else 0
    st = {1: .45}.get(f, 0)
    P = [box((0, 2.5 + y, 0), (.95, .8, .62), 0), box((0, 1.72 + y, 0), (.7, .25, .5), 4), ball((0, 2.65 + y, .55), (.42, .42, .22), 3),
         box((0, 3.62 + y, .05), (.55, .42, .5), 0), box((0, 3.62 + y, .5), (.4, .13, .1), 2), ball((.02, 3.62 + y, .6), (.15, .12, .08), 3), cone((0, 3.95 + y, 0), (0, 4.5 + y, -.25), .3, .05, 1), box((0, 3.98 + y, 0), (.6, .08, .55), 1)]
    for d in (-1, 1):
        P += [ball((d * 1.12, 3.05 + y, 0), .42, 1)]
        if f == 2: P += [cone((d * 1.2, 3.1, 0), (d * 1.45, 4.1, .1), .25, .28, 4), ball((d * 1.5, 4.45, .1), .45, 0)]
        else: P += [cone((d * 1.2, 2.9 + y, 0), (d * 1.38, 1.9 + y, .15 + d * st), .25, .28, 4), ball((d * 1.4, 1.55 + y, .2 + d * st), .45, 0)]
        P += [cone((d * .5, 1.6 + y, 0), (d * .55, .7, (.35 if f == 3 else 0) - d * st), .28, .3, 4), box((d * .55, .32, .12 - d * st), (.38, .32, .55), 0), ball((d * .55, .3, -.45 - d * st), .13, 3)]
    return P


BRONZE = [(196, 128, 62), (244, 196, 96), INK, (120, 244, 255), (128, 82, 60)]
sheet.append(('talos', [toy(talos(f), BRONZE, 72, 78, -34, .066, 6, bias={2: 1.3, 3: 1.6}, glow=(3,)) for f in range(4)]))


def hanahoki(k):  # たねを ふく はな
    P = [cone((0, 0, 0), (0, .9, 0), .16, .13, 3), ball((-.45, .25, .1), (.5, .14, .3), 3), ball((.45, .25, .1), (.5, .14, .3), 3), ball((0, 1.45, .1), (.62, .62, .5), 4), *eyes(1.6, .52, .24, .2), ball((0, 1.22, .55), (.16 + k * .12, .1 + k * .16, .12), 2)]
    for i in range(7):
        t = np.radians(i * 360 / 7 + 90); P.append(ball((np.cos(t) * .85, 1.45 + np.sin(t) * .85, -.1), (.4, .4, .2), 0))
    return P


def kaminari(k):  # かみなりぐも
    return [ball((0, 1.3, 0), (.85, .62, .7), 0), ball((-.75, 1.1, 0), (.52, .42, .5), 0), ball((.75, 1.1, 0), (.52, .42, .5), 0), ball((.2, 1.75, -.1), (.5, .4, .4), 0), *eyes(1.25, .62, .3, .22),
            cone((-.15, .7, .2), (.12, .4, .2), .14, .1, 3), cone((.12, .45, .2), (-.12 + k * .3, .0, .2), .13, .02, 3)]


def tsumuji(a):  # こま
    P = [cone((0, 0, 0), (0, .85, 0), .05, .95, 0), cone((0, .85, 0), (0, 1.2, 0), .97, .9, 1), cone((0, 1.2, 0), (0, 1.6, 0), .88, .3, 0), cone((0, 1.6, 0), (0, 2.1, 0), .13, .13, 5), ball((-.3, 1.0, .85), (.2, .24, .12), 1), ball((.3, 1.0, .85), (.2, .24, .12), 1), ball((-.27, 1.0, .95), (.1, .15, .08), 2), ball((.33, 1.0, .95), (.1, .15, .08), 2)]
    for i in range(4):
        t = np.radians(i * 90 + a); P.append(ball((np.cos(t) * .75, 1.28, np.sin(t) * .75), (.2, .12, .2), 3))
    return P


def kagebozu(k):  # よるの かげ
    return [ball((0, 1.3, 0), (.8, .85, .7), 0), *[cone((x, .9, 0), (x * 1.25 + k * .14, .1 + abs(x) * .3, 0), .32, .03, 0) for x in (-.55, 0, .55)], cone((-.4, 1.9, 0), (-.7, 2.6, 0), .24, .02, 0), cone((.4, 1.9, 0), (.7, 2.6, 0), .24, .02, 0),
            ball((-.3, 1.35, .62), (.2, .26, .12), 3), ball((.32, 1.35, .62), (.2, .26, .12), 3), ball((-.27, 1.33, .73), (.07, .16, .06), 1), ball((.35, 1.33, .73), (.07, .16, .06), 1)]


for n, fn, fr, col, k in [
    ('hanahoki', hanahoki, (0, 1), [(255, 130, 176), WHITE, INK, (74, 176, 96), (255, 220, 110)], dict(w=24, h=24, yaw=26)),
    ('kaminari', kaminari, (0, 1), [(112, 122, 164), WHITE, INK, (255, 230, 80)], dict(w=26, yaw=20, glow=(3,))),
    ('tsumuji', tsumuji, (0, 45), [(224, 76, 72), WHITE, INK, (255, 210, 80), (255, 255, 255), IRON], dict(w=20, yaw=14)),
    ('kagebozu', kagebozu, (0, 1), [(58, 40, 104), WHITE, INK, (190, 130, 255)], dict(w=22, h=22, yaw=26, glow=(3,)))]: sheet.append((n, [toy(fn(f), col, **k) for f in fr]))


def encode(name, frames):
    h, w = frames[0].shape[:2]
    q = lambda c: tuple(int(v) >> 3 << 3 for v in c[:3])
    rows, count = [], {}
    for f in frames:
        for p in f.reshape(-1, 4):
            if p[3]: count[q(p)] = count.get(q(p), 0) + 1
    # よく つかう 色から ばんごうを つけ、あふれた 色は いちばん ちかい色に まとめる
    order = sorted(count, key=count.get, reverse=True)
    cols = {c: i for i, c in enumerate(order[:len(CH)])}
    pal = list(cols)
    for c in order[len(CH):]: cols[c] = min(range(len(pal)), key=lambda i: sum((a - b) ** 2 for a, b in zip(pal[i], c)))
    for f in frames:
        assert f.shape[:2] == (h, w), (name, f.shape)
        s = ''
        for p in f.reshape(-1, 4):
            if not p[3]: s += '.'; continue
            c = q(p)
            s += CH[cols[c]]
        rows.append(s)
    pal = ''.join('%02x%02x%02x' % c for c in pal)
    # つづく おなじ もじは 「~ + 個数 (48から)」に ちぢめる
    out = []
    for s in rows:
        t, i = '', 0
        while i < len(s):
            j = i
            while j < len(s) and s[j] == s[i] and j - i < 70: j += 1
            t += s[i] + ('~' + chr(48 + j - i) if j - i > 3 else s[i] * (j - i - 1)); i = j
        out.append(t)
    body = '\n'.join('     "' + s[k:k + 110].replace(chr(92), chr(92) * 2).replace('?', chr(92) + '?') + '"' for s in out for k in range(0, len(s), 110))
    return f'{{"{name}", {w}, {h}, {len(frames)}, "{pal}",\n{body}}},\n'


CH = [chr(c) for c in range(33, 126) if chr(c) not in '."?~' and c != 92]
txt = '// 自動生成: tools/gen_sprites.py で つくる。手で なおさない。\n' + ''.join(encode(n, f) for n, f in sheet)
OUT.write_text(txt)
print(len(txt), 'bytes')
if len(sys.argv) > 2:
    from PIL import Image
    W, x, y, rh = 520, 0, 0, 0
    im = Image.new('RGBA', (W, 1600), (150, 200, 240, 255))
    for n, fs in sheet:
        for f in fs:
            i = Image.fromarray(f)
            if x + i.width > W: x, y, rh = 0, y + rh, 0
            im.alpha_composite(i, (x, y)); x += i.width; rh = max(rh, i.height)
    im = im.crop((0, 0, W, y + rh))
    im.resize((im.width * 3, im.height * 3), 0).save(sys.argv[2])
