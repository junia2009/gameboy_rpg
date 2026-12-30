"""GLB (glTF) の 3D モデルを、小さな ドット絵に する レンダラー (numpy だけで うごく)。

大きめに Z バッファで描いて (1ドット = SS x SS)、マス目ごとに「いちばん多い色」を えらぶ。
なめらかな 縮小は しないので、色が にじまず ドット絵らしい くっきりした 絵に なる。
"""
import json
import struct

import numpy as np

SS = 8
CT = {5121: np.uint8, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}
NC = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}


def rot(ax, deg):
    a = np.radians(deg)
    c, s = np.cos(a), np.sin(a)
    m = np.eye(4)
    i, j = {'x': (1, 2), 'y': (2, 0), 'z': (0, 1)}[ax]
    m[i, i] = c; m[j, j] = c; m[i, j] = -s; m[j, i] = s
    return m


def scale(x, y, z):
    return np.diag([x, y, z, 1.0])


def move(x, y, z):
    m = np.eye(4)
    m[:3, 3] = x, y, z
    return m


class Model:
    def __init__(self, path):
        d = open(path, 'rb').read()
        n = struct.unpack('<I', d[12:16])[0]
        self.j = j = json.loads(d[20:20 + n])
        self.bin = d[28 + n:]
        self.colors, self.glow = [], []
        for m in j['materials']:
            base = np.array(m.get('pbrMetallicRoughness', {}).get('baseColorFactor', [1, 1, 1, 1])[:3], float)
            em = np.array(m.get('emissiveFactor', [0, 0, 0]), float)
            self.glow.append(em.max() > 0.25)
            self.colors.append(np.clip(np.maximum(base, em) if em.max() > 0.25 else base, 0, 1) ** (1 / 2.2))
        self.names = [m.get('name', '') for m in j['materials']]
        self.root = j['scenes'][j.get('scene', 0)]['nodes']

    def acc(self, i):
        a = self.j['accessors'][i]
        v = self.j['bufferViews'][a['bufferView']]
        t, c = CT[a['componentType']], NC[a['type']]
        off = v.get('byteOffset', 0) + a.get('byteOffset', 0)
        size = np.dtype(t).itemsize * c
        stride = v.get('byteStride', size)
        if stride == size:
            return np.frombuffer(self.bin, t, a['count'] * c, off).reshape(-1, c)
        raw = np.frombuffer(self.bin, np.uint8, stride * (a['count'] - 1) + size, off)
        idx = np.arange(a['count'])[:, None] * stride + np.arange(size)
        return raw[idx].copy().view(t).reshape(-1, c)

    def tris(self, pose=None, hide=()):
        """[(さんかくけいの 頂点, 法線, マテリアル番号)]。pose = {ノード名: 4x4 (じぶんの 座標で かける)}"""
        pose = pose or {}
        out = []

        def walk(i, m):
            n = self.j['nodes'][i]
            name = n.get('name', '')
            if any(name.startswith(h) for h in hide):
                return
            if 'matrix' in n:
                m = m @ np.array(n['matrix'], float).reshape(4, 4).T
            else:
                if 'translation' in n: m = m @ move(*n['translation'])
                if 'rotation' in n:
                    x, y, z, w = n['rotation']
                    r = np.eye(4)
                    r[:3, :3] = [[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                                 [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                                 [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]
                    m = m @ r
                if 'scale' in n: m = m @ scale(*n['scale'])
            if name in pose: m = m @ pose[name]
            if 'mesh' in n:
                for p in self.j['meshes'][n['mesh']]['primitives']:
                    if p.get('mode', 4) != 4: continue
                    v = self.acc(p['attributes']['POSITION']).astype(float)
                    v = (np.c_[v, np.ones(len(v))] @ m.T)[:, :3]
                    if 'NORMAL' in p['attributes']:
                        nm = self.acc(p['attributes']['NORMAL']).astype(float) @ np.linalg.inv(m[:3, :3] + np.eye(3) * 1e-9)
                    else:
                        nm = None
                    f = self.acc(p['indices']).reshape(-1, 3).astype(int) if 'indices' in p else np.arange(len(v)).reshape(-1, 3)
                    if nm is None:
                        fn = np.cross(v[f[:, 1]] - v[f[:, 0]], v[f[:, 2]] - v[f[:, 0]])
                        n3 = np.repeat(fn[:, None], 3, 1)
                    else:
                        n3 = nm[f]
                    n3 = n3 / (np.linalg.norm(n3, axis=2, keepdims=True) + 1e-9)
                    out.append((v[f], n3, p.get('material', 0)))
            for c in n.get('children', []): walk(c, m)

        for r in self.root: walk(r, np.eye(4))
        return out


def raster(tris, view, w, h, px, cx, cy):
    """view で まわして +Z から みた 絵 → (マテリアル番号, 明るさ, 奥行き)。px = 1ドットの 大きさ"""
    W, H = w * SS, h * SS
    zb = np.full((H, W), -1e9)
    mat = np.full((H, W), -1)
    lit = np.zeros((H, W))
    L = np.array([-0.35, 0.8, 0.55]); L /= np.linalg.norm(L)
    k = SS / px
    for v, n, mi in tris:
        v = v @ view[:3, :3].T + view[:3, 3]
        n = n @ view[:3, :3].T
        X = (v[..., 0] - cx) * k + W / 2
        Y = H / 2 - (v[..., 1] - cy) * k
        Z = v[..., 2]
        x0 = np.clip(np.floor(X.min(1)), 0, W).astype(int); x1 = np.clip(np.ceil(X.max(1)) + 1, 0, W).astype(int)
        y0 = np.clip(np.floor(Y.min(1)), 0, H).astype(int); y1 = np.clip(np.ceil(Y.max(1)) + 1, 0, H).astype(int)
        det = (X[:, 1] - X[:, 0]) * (Y[:, 2] - Y[:, 0]) - (X[:, 2] - X[:, 0]) * (Y[:, 1] - Y[:, 0])
        for t in np.nonzero((x1 > x0) & (y1 > y0) & (np.abs(det) > 1e-9))[0]:
            gx = np.arange(x0[t], x1[t]) + .5
            gy = (np.arange(y0[t], y1[t]) + .5)[:, None]
            a, b, c = 0, 1, 2
            u = ((gx - X[t, a]) * (Y[t, c] - Y[t, a]) - (X[t, c] - X[t, a]) * (gy - Y[t, a])) / det[t]
            q = ((X[t, b] - X[t, a]) * (gy - Y[t, a]) - (gx - X[t, a]) * (Y[t, b] - Y[t, a])) / det[t]
            s = 1 - u - q
            ins = (u >= -1e-6) & (q >= -1e-6) & (s >= -1e-6)
            if not ins.any(): continue
            z = s * Z[t, 0] + u * Z[t, 1] + q * Z[t, 2]
            sl = (slice(y0[t], y1[t]), slice(x0[t], x1[t]))
            ok = ins & (z > zb[sl])
            if not ok.any(): continue
            nn = s[..., None] * n[t, 0] + u[..., None] * n[t, 1] + q[..., None] * n[t, 2]
            nn /= np.linalg.norm(nn, axis=-1, keepdims=True) + 1e-9
            nn = np.where(nn[..., 2:3] < 0, -nn, nn)  # うらがえった 面も 手前むきに
            zb[sl] = np.where(ok, z, zb[sl])
            mat[sl] = np.where(ok, mi, mat[sl])
            lit[sl] = np.where(ok, nn @ L, lit[sl])
    return mat, lit, zb


def shade(c, tone):
    """tone 0=かげ 1=ふつう 2=ひかり。あざやかな色の かげは 色相を ずらし、白っぽい色の かげは 青みに"""
    c = np.array(c, float)
    if tone == 1: return c
    hi, lo = c.max(), c.min()
    sat = (hi - lo) / (hi + 1e-6)
    if tone == 0:
        vivid = c * [.84, .60, .70] if c[0] > c[2] else c * [.62, .60, .72]
        return np.clip(vivid * sat + c * [.74, .77, .90] * (1 - sat), 0, 1)
    k = 1.45 if hi < .5 else 1.12
    return np.clip(c * k + .10 * hi + (.10 if hi > .7 else 0), 0, 1)


def pixelize(mat, lit, zb, colors, glow, bias=None, outline=(0.06, 0.06, 0.16), cover=0.42, lo=0.30, hi=0.86):
    """マス目ごとに 色を えらんで RGBA (0..255) に。bias = {マテリアル: おもさ} で 目などを のこす"""
    H, W = mat.shape
    h, w = H // SS, W // SS
    tone = np.where(lit < lo, 0, np.where(lit > hi, 2, 1))
    g = np.array(list(glow) + [False])
    tone = np.where(g[mat], 1, tone)
    key = np.where(mat >= 0, mat * 3 + tone, -1)
    k = key.reshape(h, SS, w, SS).transpose(0, 2, 1, 3).reshape(h, w, -1)
    out = np.zeros((h, w, 4), np.uint8)
    bias = bias or {}
    for y in range(h):
        for x in range(w):
            c = k[y, x]; f = c[c >= 0]
            if len(f) < cover * SS * SS: continue
            ids, cnt = np.unique(f, return_counts=True)
            ms = {}
            for i, n in zip(ids, cnt): ms[i // 3] = ms.get(i // 3, 0) + n * bias.get(i // 3, 1)
            m = max(ms, key=ms.get)
            best = max((n, i) for i, n in zip(ids, cnt) if i // 3 == m)[1]
            out[y, x, :3] = np.round(shade(colors[m], best % 3) * 255)
            out[y, x, 3] = 255
    if outline is not None:
        a = out[..., 3] > 0
        p = np.pad(a, 1)
        near = p[:-2, 1:-1] | p[2:, 1:-1] | p[1:-1, :-2] | p[1:-1, 2:]
        e = near & ~a
        out[e] = [*(np.array(outline) * 255).astype(int), 255]
    return out


# ---- 小さな てき用: まる・はこ・とんがり を ならべて つくる モデル
def ball(c, r, m, n=14):
    r = np.array([r] * 3 if np.isscalar(r) else r, float)
    a = np.linspace(0, np.pi, n + 1); b = np.linspace(0, 2 * np.pi, 2 * n + 1)
    p = lambda i, j: np.array([np.sin(a[i]) * np.cos(b[j]), np.cos(a[i]), np.sin(a[i]) * np.sin(b[j])])
    T = []
    for i in range(n):
        for j in range(2 * n):
            q = [p(i, j), p(i + 1, j), p(i + 1, j + 1), p(i, j + 1)]
            T += [[q[0], q[1], q[2]], [q[0], q[2], q[3]]]
    T = np.array(T); N = T / r
    return T * r + np.array(c, float), N / (np.linalg.norm(N, axis=2, keepdims=True) + 1e-9), m


def cone(a, b, r0, r1, m, n=14):
    """a から b へ、ふとさ r0 → r1 の つつ"""
    a, b = np.array(a, float), np.array(b, float)
    d = b - a; d /= np.linalg.norm(d)
    u = np.cross(d, [0, 0, 1] if abs(d[2]) < .9 else [1, 0, 0]); u /= np.linalg.norm(u); v = np.cross(d, u)
    T, N = [], []
    for i in range(n):
        t0, t1 = 2 * np.pi * i / n, 2 * np.pi * (i + 1) / n
        e0, e1 = u * np.cos(t0) + v * np.sin(t0), u * np.cos(t1) + v * np.sin(t1)
        T += [[a + e0 * r0, b + e0 * r1, b + e1 * r1], [a + e0 * r0, b + e1 * r1, a + e1 * r0], [a, a + e0 * r0, a + e1 * r0], [b, b + e0 * r1, b + e1 * r1]]
        N += [[e0, e0, e1], [e0, e1, e1], [-d] * 3, [d] * 3]
    return np.array(T), np.array(N), m


def box(c, s, m):
    c, s = np.array(c, float), np.array(s, float)
    T, N = [], []
    for ax in range(3):
        for sg in (-1, 1):
            n = np.zeros(3); n[ax] = sg
            u = np.zeros(3); u[(ax + 1) % 3] = 1; v = np.zeros(3); v[(ax + 2) % 3] = 1
            q = [c + s * (n + a * u + b * v) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
            T += [[q[0], q[1], q[2]], [q[0], q[2], q[3]]]; N += [[n] * 3] * 2
    return np.array(T), np.array(N), m
