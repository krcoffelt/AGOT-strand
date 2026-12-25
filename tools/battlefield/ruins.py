"""What fire and heavy blows leave of Tumbleton: a burnt, a wrecked and a razed model of each thing that can be damaged, and loose pieces of debris.

  python ruins.py <out dir> [name ...]          needs numpy and the finished models in unreal/Strand/Art/Town
  python ruins.py --check <dir> [name ...]      reads finished ruins back and looks for faults

Each ruin is made out of the thing itself. Its .sprop is read back and taken apart into its stones, timbers and sheets, so that what still stands is
the same house in the same place. Fire takes the roof, the floors and the cloth, chars the timber and blackens the walls above each window. A blow
from +X breaks it down to a slope and heaps what fell on that side. A razed one has had both. Core/StrandDamage.cpp decides when each is shown.

Metres, y up, on the same origin as the model it replaces. Written as <name>_burnt, <name>_wrecked and <name>_razed, and debris_<kind>.
"""
import os, struct, sys, zlib
import numpy as np
from pieces import A, CLOTH, GLOW, GRASS, IRON, PLASTER, STONE, THATCH, TILE, WOOD, Piece, fbm3, heading, noise3, sat, step, turn, unit

TOWN = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'unreal', 'Strand', 'Art', 'Town')
UP = A(0, 1, 0); COAL = A(.085, .078, .074); ASH = A(.34, .33, .32); CLAY = A(.95, .5, .32)
HOMES = [f'home{k}{v}' for k in range(6) for v in 'ab']; TRULLI = ('home1a', 'home5a')
TENTS = ['tent_a', 'tent_b', 'tent_c']; GOODS = ['wagon', 'cart', 'stall_a', 'stall_b', 'heap_a', 'heap_b', 'logs', 'hoarding', 'stakes', 'rick']
HEDGES = ['hedge_a', 'hedge_b', 'hawthorn']; TREES = ['olive_a', 'olive_b']
ALL = HOMES + ['barn'] + TENTS + GOODS + HEDGES + TREES; STATES = ('burnt', 'wrecked', 'razed')
def face(a, along, high, tone, cell=.22):
    """A rough upright face from a, fine enough to be torn and stained."""
    L = np.linalg.norm(along); n, m = int(L / cell) + 2, int(high / cell) + 2; u, v = np.meshgrid(np.linspace(0, 1, n), np.linspace(0, 1, m), indexing='ij'); u, v = u.ravel(), v.ravel(); N = unit(np.cross(along, UP)); P = a + along * u[:, None] + UP * (high * v)[:, None]; P = P + N * (.05 * fbm3(P * 1.7, 3))[:, None]
    i = (np.arange(n - 1)[:, None] * m + np.arange(m - 1)).ravel(); return Bit(P, np.broadcast_to(N, P.shape), np.c_[u * L, v * high] / TILE[STONE], np.broadcast_to(tone, P.shape) * (1 + .3 * fbm3(P * 1.1 + 5, 3))[:, None], np.r_[np.c_[i, i + m, i + 1], np.c_[i + 1, i + m, i + m + 1]], STONE)

# ---------------------------------------------------------------- reading a model back and taking it apart
def read(name, folder=TOWN):
    """The reverse of Piece.save."""
    with open(os.path.join(folder, name + '.sprop'), 'rb') as f: d = f.read()
    if d[:4] != b'SPRP': raise ValueError(f'{name}: not a .sprop file')
    v, t, s, plain, packed = struct.unpack('<5I', d[4:24]); lo, hi = np.frombuffer(d, '<f4', 6, 24).reshape(2, 3).astype(float); b = zlib.decompress(d[48:48 + packed]); at = 0
    def column(kind, n, width):
        nonlocal at
        a = np.frombuffer(b, kind, n * width, at).reshape(width, n).T; at += a.nbytes; return a
    P = lo + np.cumsum(column('<u2', v, 3), 0, dtype=np.uint16) / 65535 * (hi - lo); N = unit(column('i1', v, 3) / 127); UV = np.cumsum(column('<i4', v, 2), 0) / 2048; C = column('u1', v, 3) / 127.5; F = np.cumsum(column('<i4', t, 3), 0)
    slots = np.frombuffer(b, '<u4', s * 2, at).reshape(-1, 2); return P, N, UV, C, F, np.repeat(slots[:, 0], slots[:, 1]).astype(int)
def labels(n, a, b):
    """Which of n things hang together, given pairs that touch."""
    L = np.arange(n)
    while True:
        was = L.copy(); m = np.minimum(L[a], L[b]); np.minimum.at(L, a, m); np.minimum.at(L, b, m); L = L[L]
        if (L == was).all(): return np.unique(L, return_inverse=True)[1]
def apart(name, folder=TOWN):
    """Every stone, timber and sheet of a model as a part of its own."""
    return split(*read(name, folder))
def split(P, N, UV, C, F, S):
    _, w = np.unique(np.round(P * 2000).astype(np.int64), axis=0, return_inverse=True); G = w.ravel()[F]
    part = labels(G.max() + 1, np.r_[G[:, 0], G[:, 1]], np.r_[G[:, 1], G[:, 2]])[G[:, 0]] * 8 + S; order = np.argsort(part, kind='stable'); out = []
    for f in np.split(order, np.nonzero(np.diff(part[order]))[0] + 1):
        used, g = np.unique(F[f], return_inverse=True); out.append(Bit(P[used], N[used], UV[used], C[used], g.reshape(-1, 3), int(S[f[0]])))
    return out
class Bit:
    """One part. size: along its own three axes, longest first; axes: those directions."""
    def __init__(s, P, N, UV, C, F, slot):
        s.P, s.N, s.UV, s.C, s.F, s.slot = P.copy(), N.copy(), UV, C.copy(), F, slot; s.lo, s.hi = P.min(0), P.max(0); s.mid = (s.lo + s.hi) / 2
        Q = P - P.mean(0); _, V = np.linalg.eigh(Q.T @ Q + np.eye(3) * 1e-9); s.axes = V[:, ::-1].T; T = Q @ V[:, ::-1]; s.size = np.ptp(T, axis=0)
    @property
    def sheet(s): return s.size[1] > 1.1 and len(s.F) != 0
    @property
    def bar(s): return s.size[0] > 3 * s.size[1]
    def keep(s, mask):
        """Only these triangles."""
        F = s.F[mask]
        if not len(F): return None
        used, g = np.unique(F, return_inverse=True); return Bit(s.P[used], s.N[used], s.UV[used], s.C[used], g.reshape(-1, 3), s.slot)
    def fine(s, most):
        """Its long triangles halved until no side is longer than this, so that it can be torn along a ragged line."""
        P, N, UV, C, F = s.P, s.N, s.UV, s.C, s.F
        for _ in range(16):
            E = np.stack([np.linalg.norm(P[F[:, k]] - P[F[:, (k + 1) % 3]], axis=1) for k in range(3)], 1); long = E.max(1) > most
            if not long.any(): break
            k = E.argmax(1); r = np.arange(len(F)); a, b, c = F[r, k], F[r, (k + 1) % 3], F[r, (k + 2) % 3]; i = np.nonzero(long)[0]; m = len(P) + np.arange(len(i)); half = lambda X: np.r_[X, (X[a[i]] + X[b[i]]) / 2]
            P, UV, C = half(P), half(UV), half(C); N = unit(half(N)); F = np.r_[F[~long], np.c_[a[i], m, c[i]], np.c_[m, b[i], c[i]]]
        return Bit(P, N, UV, C, F, s.slot)
    def move(s, R=np.eye(3), about=None, to=None):
        about = s.mid if about is None else about; to = about if to is None else to; return Bit((s.P - about) @ R.T + to, s.N @ R.T, s.UV, s.C, s.F, s.slot)
    def crop(s, r, axis, at, thin=.6):
        """Broken off where the way along this axis passes `at`, with a ragged end."""
        axis = unit(axis); t = s.P @ axis; over = t > at
        if not over.any(): return s
        P = s.P.copy(); jag = .16 * (noise3(s.P * 9 + r.random(3) * 50) + .2) * min(1, s.size[0]); P -= axis * (np.maximum(0, t - at) - np.where(over, jag, 0))[:, None]
        mid = P[over].mean(0); Q = P - mid; along = (Q @ axis)[:, None] * axis; k = 1 - (1 - thin) * step(at - .35, at, t)[:, None]; P = mid + along + (Q - along) * k; return Bit(P, s.N, s.UV, s.C, s.F, s.slot)

def char(b, r, much=1.):
    """Charred timber: black, cracked across, with ash where it has lain bare."""
    n = noise3(b.P * 7 + 3); C = COAL * (1 + .45 * n)[:, None] * r.uniform(.7, 1.35); C = C + (ASH - C) * (step(.35, .75, fbm3(b.P * 2.3 + 11, 3)) * .55)[:, None]; b.C = b.C + (C - b.C) * much; return b
def soot(b, k): b.C = b.C * (1 - k)[:, None] + b.C * A(.105, .1, .095) * k[:, None]; return b

def build(bits, extra=None, seed=1):
    s = Piece(seed); [s.parts.append((b.P, b.N, b.UV, b.C, b.F, b.slot)) for b in bits if b is not None]
    if extra is not None: s.parts += extra.parts
    s.n = sum(len(p[4]) for p in s.parts); return s
def parted(s):
    """The same, with every sheet that was torn into islands taken as so many parts."""
    first = np.cumsum([0] + [len(p[0]) for p in s.parts]); return build(split(*(np.concatenate([p[k] for p in s.parts]) for k in range(4)), np.concatenate([p[4] + o for p, o in zip(s.parts, first)]), np.concatenate([np.full(len(p[4]), p[5]) for p in s.parts])))
def spread(P, F, cell):
    """Points all over these triangles, never farther apart than a cell. And which triangle each lies on."""
    T = P[F]; n = np.ceil(np.linalg.norm(T - np.roll(T, 1, 1), axis=2).max(1) / cell).astype(int).clip(1, 90); out, at = [], []
    for m in np.unique(n): i, j = np.indices((m + 1, m + 1)).reshape(2, -1); k = i + j <= m; w = np.c_[i, j, m - i - j][k] / m; t = np.nonzero(n == m)[0]; out.append(np.einsum('wc,tcx->twx', w, T[t]).reshape(-1, 3)); at.append(np.repeat(t, len(w)))
    return np.concatenate(out), np.concatenate(at)
def held(s, cell=.1, wall=None):
    """Which parts are carried: those that reach the ground, or the wall behind z = wall, through parts that touch. Nothing may hang in the air."""
    first = np.cumsum([0] + [len(p[0]) for p in s.parts]); F = np.concatenate([p[4] + o for p, o in zip(s.parts, first)]); P, at = spread(np.concatenate([p[0] for p in s.parts]), F, cell); ids = np.repeat(np.arange(len(s.parts)), [len(p[4]) for p in s.parts])[at]; q = np.floor(P / cell).astype(np.int64) + 2000
    key = (q[:, 0] << 40) | (q[:, 1] << 20) | q[:, 2]; pair = np.unique(np.c_[key, ids], axis=0); key, ids = pair[:, 0], pair[:, 1]; cells, first = np.unique(key, return_index=True); a, b = [ids], [ids[first][np.searchsorted(cells, key)]]
    for dx in (0, 1):
        for dy in (-1, 0, 1):
            for dz in (-1, 0, 1):
                if (dx, dy, dz) <= (0, 0, 0): continue
                other = key + (dx << 40) + (dy << 20) + dz; i = np.minimum(np.searchsorted(cells, other), len(cells) - 1); hit = cells[i] == other; a.append(ids[hit]); b.append(ids[first][i[hit]])
    L = labels(len(s.parts), np.concatenate(a), np.concatenate(b)); low = np.array([p[0][:, 1].min() < .06 if wall is None else p[0][:, 2].max() > wall and np.ptp(p[0], axis=0).max() > .9 for p in s.parts]); return np.isin(L, np.unique(L[low]))

# ---------------------------------------------------------------- what lies about
def mound(s, wide, deep, high, tone, at=(0, 0), seed=0, slot=CLOTH, n=30):
    """A low heap of ash and earth that dips under the ground at its edge. Its surface is given back, for what lies on it."""
    cx, cz = at; edge = lambda x, z: 1 - ((x - cx) / wide) ** 2 - ((z - cz) / deep) ** 2 + .35 * noise3(np.stack([x * .9, x * 0 + seed, z * .9], -1))
    top = lambda x, z: high * step(0, .8, edge(x, z)) * (.72 + .5 * fbm3(np.stack([x * 1.3, x * 0 + seed + 4., z * 1.3], -1), 3))
    x, z = np.meshgrid(np.linspace(-1.2, 1.2, n) * wide + cx, np.linspace(-1.2, 1.2, n) * deep + cz, indexing='ij'); x, z = x.ravel(), z.ravel(); y = top(x, z); on = edge(x, z) > 0
    P = np.c_[x, y + .05 * np.clip(edge(x, z) * 5, -1, 1), z]; i = (np.arange(n - 1)[:, None] * n + np.arange(n - 1)).ravel(); F = np.r_[np.c_[i, i + 1, i + n], np.c_[i + 1, i + n + 1, i + n]]; F = F[on[F].any(1)]; used, g = np.unique(F, return_inverse=True); P = P[used]
    s.add(P, np.full((len(P), 2), .37), g.reshape(-1, 3), slot, tone * (1 + .4 * fbm3(P * 2.1 + seed, 3))[:, None]); return top
def flat(r, tilt=.25): return turn((0, 1, 0), r.random() * 6.283) @ turn((r.normal(), .01, r.normal()), r.normal(0, tilt))
def litter(s, r, count, where, top, kinds, burnt):
    """Tiles, stones, laths and beams on a heap. where(): a place; top(x, z): how high the heap is there."""
    for _ in range(count):
        x, z = where(); y = float(top(A(x), A(z))[0]); k = kinds[int(r.random() * len(kinds))]; dark = r.uniform(.2, .75) if burnt else 1.
        if k == 'tile': s.block((x, y + .035, z), (.16, .016, .12), flat(r, .35), .012, 4, CLAY * r.uniform(.65, 1.15) * dark)
        elif k == 'stone': q = .09 + .24 * r.random() ** 1.6; s.block((x, y + q * .3, z), (q * r.uniform(1, 1.5), q * .7, q), flat(r, .5), .03, 4, r.uniform(.7, 1.05) * A(1, .98, .93) * dark)
        elif k == 'lime': q = r.uniform(.07, .2); s.block((x, y + .02, z), (q, .025, q * .8), flat(r, .3), .012, 4, A(1., .94, .82) * r.uniform(.8, 1.05) * dark, PLASTER)
        else:
            l = r.uniform(.5, 1.5) if k == 'lath' else r.uniform(1.3, 2.9); w = .045 if k == 'lath' else r.uniform(.13, .19); a = r.random() * 6.283; d = A(np.cos(a), 0, np.sin(a)) * l / 2; e = [A(x, 0, z) + d * q for q in (-1, 1)]; h = [float(top(A(p[0]), A(p[2]))[0]) + w * .35 + r.random() * (.05 if k == 'lath' else .22) for p in e]
            s.bar([e[0] + UP * h[0], e[1] + UP * h[1]], w, w * (.4 if k == 'lath' else 1.15), jag=(.1, .16), rough=.02 if burnt else .01, sides=6, seg=.4, tone=COAL * r.uniform(.8, 1.7) if burnt else r.uniform(.5, .85))

# ---------------------------------------------------------------- houses
def house(name, fire, blow):
    bits = apart(name); seed = 40 + ALL.index(name) * 3 + fire + 2 * blow; r = np.random.default_rng(seed); round_ = name in TRULLI; barn = name == 'barn'
    roofs = [b for b in bits if b.slot in (WOOD, THATCH) and b.sheet and b.hi[1] - b.lo[1] > 1.2 and b.size[1] > 5]
    eaves, peak = (3.0, max(b.hi[1] for b in bits)) if round_ else (roofs[0].lo[1] + .2, roofs[0].hi[1]); roof_low = eaves - .42
    body = np.concatenate([b.P[(b.P[:, 1] > min(1.4, eaves * .4)) & (b.P[:, 1] < eaves - .5)] for b in bits if b.slot in (STONE, PLASTER, WOOD) and b.lo[1] < eaves]); W, D = (np.percentile(np.abs(body[:, k]), 90 if not barn else 97) for k in (0, 2))
    strips = [b for b in bits if b.slot == STONE and b.bar and b.size[0] > 7 and b.lo[1] > eaves - .3]; ridge = 2 if barn or not strips else int(np.argmax(np.abs(strips[0].axes[0])))      # the way the ridge runs
    ends = [D, W][ridge == 0]; half = [W, D][ridge == 0]
    def crest(P):
        """How high the walls still stand at each place."""
        x, z = P[..., 0], P[..., 2]; along, across = (z, x) if ridge == 2 else (x, z); q = np.stack([x * .55, x * 0 + seed, z * .55], -1); ragged = .28 * noise3(q * 4.1) + .16 * noise3(q * 9.7)
        gable = 0 if round_ else (peak - eaves) * .8 * sat(1 - np.abs(across) / half) * step(ends - .9, ends - .4, np.abs(along))
        if not blow: return eaves - .25 + gable * step(-.5, .3, noise3(q * .8 + 7)) - 1.5 * step(.0, .55, noise3(q * 1.3)) + ragged
        s = (x / W * .8 + z / D * .45 * (1 if seed % 2 else -1)) + .3 * noise3(q * 1.2); h = .55 + (peak + .8 - .55) * step(.55, -.75, s) + ragged; return np.minimum(h, eaves - .3 + gable - .8 * step(0, .5, noise3(q * 1.3))) if fire else h
    def wall(P):
        """The same for the walls alone, which stop at the eaves and follow the roof up at each gable."""
        x, z = P[..., 0], P[..., 2]; along, across = (z, x) if ridge == 2 else (x, z); return np.minimum(crest(P), eaves - .12 + (0 if round_ else (peak - eaves) * sat(1 - np.abs(across) / half) * (np.abs(along) > ends - .55)))
    openings = [b.mid for b in bits if b.slot in (WOOD, GLOW) and len(b.F) < 40 and .3 < b.size[0] < 1.8 and b.size[2] < .03 and b.C.mean() < .06 or b.slot == GLOW]
    def smoked(P):
        """How black: under the broken top, and in a tongue above each opening."""
        k = step(2.3, .2, crest(P) - P[:, 1] + .5 * noise3(P * 1.1)) * .9
        for o in openings:
            up = P[:, 1] - o[1]; off = np.hypot(P[:, 0] - o[0], P[:, 2] - o[2]); k = np.maximum(k, np.exp(-(off / (.7 + .22 * np.maximum(up, 0))) ** 2) * step(-.55, .1, up) * np.exp(-np.maximum(up, 0) / 1.9))
        return sat(k * (1.05 + .3 * noise3(P * 3.3)) + .2 + .28 * fbm3(P * .7 + seed, 3))
    left = []; fell = 0
    for b in bits:
        roof = b.lo[1] > roof_low and not (b.slot == PLASTER) or b.slot == THATCH or (round_ and b.lo[1] > 3.02)
        if b.slot == GLOW: continue
        if fire:
            if b.slot in (CLOTH, GRASS, THATCH) or (barn and b.slot == PLASTER) or (round_ and roof and b.size[1] > 5): continue
            if roof and (b.slot == WOOD or not round_ or b.mid[1] > eaves + .75 + .5 * noise3(b.mid * .8)): continue      # a stone cone keeps its lowest courses
            if b.slot == WOOD and b.sheet:      # floors: only the ends of the boards are left, in the walls
                if np.ptp(b.P[:, 1]) > .3 or barn: continue
                f = b.fine(.2); m = f.P[f.F].mean(1); far = (b.hi - b.lo) / 2 - np.abs(m - b.mid); b = f.keep(np.minimum(far[:, 0], far[:, 2]) < .62 + .3 * noise3(m * 2.1 + seed))
                if b is None: continue
            if b.slot == WOOD and b.mid[1] < eaves and b.size[0] < 1.9 and r.random() < .55 and not barn and b.mid[1] > .5: continue      # shutters and frames
        if b.sheet or (b.slot == STONE and b.bar and b.size[0] > 5) or b.slot == PLASTER:
            f = b.fine((.24 if not round_ else .45) if (b.sheet and len(b.F) < 4000) or (round_ and b.size[0] > 5) else 9.); m = f.P[f.F].mean(1); q = np.round(m / .21) * .21 if roof else m; on = m[:, 1] < crest(q) if not (roof and round_ and b.size[0] < 1) else np.ones(len(m), bool)
            if blow and roof: on = q[:, 1] < crest(q) - .25
            b = f.keep(on)
            if b is None: fell += 1; continue
        else:
            h = float(crest(b.mid[None])[0]); upright = b.bar and abs(b.axes[0][1]) > .8
            if upright and b.hi[1] > h > b.lo[1] + .25: b = b.crop(r, UP, h + r.uniform(-.2, .35))
            elif b.mid[1] > h: fell += 1; continue
            elif b.bar and b.slot in (WOOD, STONE) and b.size[0] > 2.4:      # a long beam ends where the wall under it does
                t = np.linspace(-.5, .5, 25)[:, None] * b.axes[0] * b.size[0] + b.mid; stands = crest(t) > b.mid[1]
                if not stands.all():
                    run = np.flatnonzero(np.diff(np.r_[0, stands, 0])); i, j = max(zip(run[::2], run[1::2]), key=lambda e: e[1] - e[0])
                    if (j - i) < 4: continue
                    b = b.crop(r, b.axes[0], float(t[j - 1] @ b.axes[0])); b = b.crop(r, -b.axes[0], float(-(t[i] @ b.axes[0])))
        if fire: b = char(b, r, 1. if b.mid[1] > 1 or r.random() < .7 else .75) if b.slot == WOOD else b if b.slot == IRON else soot(b, smoked(b.P))
        left.append(b)
    s = Piece(seed)
    if not barn:
        # the inside of the walls, and the rubble core that shows along their broken tops
        t = .3; w, d = W - t, D - t
        for a, e, u in ((A(-w, 0, -d), A(2 * w, 0, 0), 1), (A(w, 0, d), A(-2 * w, 0, 0), 1), (A(-w, 0, d), A(0, 0, -2 * d), 1), (A(w, 0, -d), A(0, 0, 2 * d), 1)):
            b = face(a, e, peak if not round_ else eaves, A(.62, .57, .5)); b = b.keep(b.P[b.F][:, :, 1].mean(1) < wall(b.P[b.F].mean(1)))
            if b is None: continue
            if np.mean(b.N @ A(-b.mid[0], 0, -b.mid[2])) < 0: b.F = b.F[:, ::-1]; b.N = -b.N
            if fire: soot(b, sat(.55 + .5 * noise3(b.P * 1.3) + .3 * step(1, 3, b.P[:, 1])))
            left.append(b); L = np.linalg.norm(e); n = int(L / .36); out = -unit(A(-b.mid[0], 0, -b.mid[2]))
            for i in range(n):
                p = a + e * (i + .5) / n + out * .15; h = float(wall(p[None])[0])
                if h > .25: [s.block(p + UP * (h - .1 - .24 * k) + r.normal(0, .03, 3), (.2, .14, .19), turn(r.normal(size=3), r.normal(0, .22)), .035, 4, r.uniform(.55, .95) * A(1, .97, .9) * (r.uniform(.2, .55) if fire else 1)) for k in range(2)]
        # stones in the corners, so that no daylight shows between two walls
        for x in (-1, 1):
            for z in (-1, 1):
                p = A(x * (W - .37), 0, z * (D - .37)); h = float(wall(p[None])[0])
                for y in np.arange(.2, h - .1, .4): s.block(p + UP * y, (.16, .205, .16), heading(r.normal(0, .05)), .03, 4, r.uniform(.5, .8) * A(1, .97, .9) * (r.uniform(.25, .5) if fire else 1))
    # what fell in, and what fell out on the side that was struck
    dust = ASH * .24 if fire else A(.27, .225, .17); kinds = ['tile'] * 9 + ['stone'] * 5 + ['lime'] * 3 + ['lath'] * 6 + ['beam'] * 2 if not barn else ['lath'] * 8 + ['beam'] * 3
    if fire: kinds = [k for k in kinds if k != 'lime']
    top = mound(s, W * .98, D * .98, .75 if not blow else 1.1, dust, seed=seed, n=34); inside = lambda: (r.uniform(-.8, .8) * W, r.uniform(-.8, .8) * D); litter(s, r, 150 if not barn else 60, inside, top, kinds, fire)
    if blow:
        side = mound(s, 2.6, D * .95, 1.25, dust, at=(W + .5, 0), seed=seed + 9, n=34); both = lambda x, z: np.maximum(side(x, z), top(x, z)); litter(s, r, 240 if not barn else 90, lambda: (W + abs(r.normal(0, 1.35)) - .7, r.uniform(-1, 1) * D * .95), both, kinds, fire)
    elif not barn: litter(s, r, 34, lambda: ((W + .15 + abs(r.normal(0, .35))) * r.choice([-1, 1]), r.uniform(-1, 1) * D), lambda x, z: x * 0, ['tile'] * 4 + ['stone', 'lath'], True)
    ground = top if not blow else both
    # a few roof timbers: burnt ones lean from the floor to the wall head, struck ones have slid down
    for _ in range(5 if not barn else 7):
        across = r.choice([-1, 1]); a = A(across * (W - .35), 0, r.uniform(-.8, .8) * D); h = min(eaves, float(crest(a[None])[0])) - .1; b = A(-across * W * r.uniform(-.1, .6), 0, np.clip(a[2] + r.normal(0, .8), -.8 * D, .8 * D)); low = float(ground(A(b[0]), A(b[2]))[0])
        if h > 1.2 and not barn: s.bar([b + UP * (low - .05), a + UP * min(h, low + 3.6)], .15, .18, jag=(0, .3), rough=.03, sides=8, seg=.3, tone=COAL * r.uniform(.8, 1.6) if fire else r.uniform(.5, .75))
    if barn and fire: [s.bar([(x, -.1, z), (x + r.normal(0, .12), r.uniform(1.2, 3.9), z + r.normal(0, .12))], .22, .24, jag=(0, .35), rough=.035, sides=8, seg=.3, tone=COAL * r.uniform(.8, 1.5), taper=(1, .7)) for x in (-W + .2, W - .2) for z in np.linspace(-D + .3, D - .3, 5)]
    return build(left, s)

# ---------------------------------------------------------------- everything smaller
def laid(b, r, at=None, sink=.4):
    """A part that has come down: flat on the ground."""
    R = np.stack([b.axes[0], b.axes[2], np.cross(b.axes[0], b.axes[2])]); b = b.move(flat(r, .06) @ R if b.size[0] < 1.2 else heading(r.normal(0, .15)) @ turn(np.cross(b.axes[0], UP) + 1e-6, -np.arcsin(np.clip(b.axes[0][1], -1, 1)))); return b.move(to=A(*(b.mid[[0, 2]] if at is None else at), 0)[[0, 2, 1]] + UP * (np.ptp(b.P[:, 1]) / 2 - b.size[2] * sink * .3))
def goods(name, fire, blow):
    bits = apart(name); seed = 40 + ALL.index(name) * 3 + fire + 2 * blow; r = np.random.default_rng(seed); s = Piece(seed); P = np.concatenate([b.P for b in bits]); (W, _, D), (cx, _, cz), H = np.ptp(P, axis=0) / 2, (P.max(0) + P.min(0)) / 2, P[:, 1].max(); left = []; long = name in ('stakes', 'hoarding')
    tent = name in TENTS; count = {}; rick = name == 'rick'
    for b in bits:
        k = b.slot; count[k] = count.get(k, 0) + 1
        if k == GLOW: continue
        if tent and k == CLOTH:
            if fire:      # the hem that lay on the damp ground
                f = b.fine(.2); m = f.P[f.F].mean(1); b = f.keep(m[:, 1] < .22 + .5 * np.maximum(0, noise3(m * 1.3 + seed)) + (.5 if blow else 0) * 0)
                if b is None: continue
                soot(b, sat(.35 + step(.05, .5, b.P[:, 1]) + .4 * noise3(b.P * 4)))
            if blow:      # the canvas lies over whatever is under it, in folds
                q = b.P * A(1, 0, 1); y = .05 + (b.P[:, 1] / H) * .16 + .42 * sat(fbm3(q * 1.5 + seed, 3) + .25) * step(1.15, .7, np.hypot((q[:, 0] - cx) / W, (q[:, 2] - cz) / D)) + .035 * np.sin((q @ A(5.1, 0, 3.2)) + 2 * noise3(q)); b.P = np.c_[b.P[:, 0] * 1.04 + .5 * b.P[:, 1] / H, y, b.P[:, 2]]
                n = np.cross(b.P[b.F[:, 1]] - b.P[b.F[:, 0]], b.P[b.F[:, 2]] - b.P[b.F[:, 0]]); N = np.zeros_like(b.P); [np.add.at(N, b.F[:, i], n) for i in range(3)]; b = Bit(b.P, unit(N + 1e-9 * b.N), b.UV, b.C, b.F, b.slot)
            left.append(b); continue
        if fire and k in (CLOTH, GRASS, THATCH, PLASTER) and not (rick and k == THATCH):
            if k == CLOTH and not b.sheet and r.random() < .3 and b.lo[1] < .5: left.append(soot(b.move(to=b.mid * A(1, .6, 1)), np.full(len(b.P), .9)))
            continue
        if rick:
            if k == GRASS and fire: continue
            if k == THATCH:
                h = (.3 if fire else .55) * (1 - .25 * noise3(b.P * .9 + seed)); b.P = b.P * np.c_[1 + .12 * noise3(b.P), h, 1 + .12 * noise3(b.P + 9)]; b.P[:, 0] += .7 * blow * sat(b.P[:, 1]); b = Bit(b.P, b.N, b.UV, b.C, b.F, b.slot); left.append(char(b, r, .93) if fire else b); continue
            if blow: b = b.move(to=b.mid * A(1.25, .55, 1.15) + A(.5, 0, 0)) if b.mid[1] > .2 else b; left.append(b); continue
        if name == 'hoarding' and b.mid[1] > 1.6 and b.size[0] < 2.5:      # its roof is gone along part of the way
            if noise3(A(b.mid[0] * .55 + .5, seed, 0)) < (.1 if not fire else -.15): left.append(char(b, r) if fire and k == WOOD else b)
            continue
        if blow and (b.sheet or r.random() < (.5 if not long else .6) or (tent and b.size[0] > 1.2)) and b.hi[1] > .35:
            x, z = b.mid[0] + abs(r.normal(.25, .45)) * (1 + b.mid[1] * .4), b.mid[2] + r.normal(0, .25)
            if b.slot in (WOOD, IRON) and b.bar and r.random() < .5 and b.size[0] > .8: b = b.crop(r, b.axes[0], float(b.mid @ b.axes[0]) + b.size[0] * r.uniform(-.1, .3))
            b = laid(b, r, (x, z)) if name != 'hoarding' else b.move(turn((r.normal(), 0, 1), r.normal(0, .5)), to=b.mid + A(r.normal(.1, .15), -abs(r.normal(.1, .3)), r.normal(0, .2)))
        if fire and k == WOOD:
            if r.random() < .22 and b.hi[1] > .3: continue
            if b.bar and r.random() < .6 and b.size[0] > .5: g = b.axes[0] * (1 if b.axes[0][1] >= 0 else -1); b = b.crop(r, g, float(b.mid @ g) + b.size[0] * r.uniform(-.25, .42))
            elif b.sheet: f = b.fine(.16); m = f.P[f.F].mean(1); b = f.keep(noise3(m * 2.7 + seed) < .12)
            if b is None: continue
            char(b, r)
        elif fire and k == IRON: b.C = b.C * .45
        left.append(b)
    if name == 'hoarding': pass      # it hangs high on the wall, so nothing lies under it
    elif fire: top = mound(s, W * .95, D * .95, .1 if not rick else .22, ASH * .24, at=(cx, cz), seed=seed, n=30); litter(s, r, int(10 + 5 * W * D ** .5), lambda: (cx + r.uniform(-.75, .75) * W, cz + r.uniform(-.75, .75) * D), top, ['lath'] * 3 + (['beam'] if W * D > 6 and not tent else []), True)
    elif not tent and not rick: litter(s, r, int(6 + 3 * W), lambda: (cx + r.uniform(-.6, 1.1) * W, cz + r.uniform(-.9, .9) * D), lambda x, z: x * 0, ['lath'], False)
    p = build(left, s)
    if name == 'hoarding': ok = held(p, .05, .2); p.parts = [q for q, k in zip(p.parts, ok) if k]; return p      # it hangs on the wall
    # what nothing carries any more has come down as well
    for _ in range(2):
        ok = held(p, .05); parts = []
        for k, q in enumerate(p.parts):
            if not ok[k]: b = laid(Bit(*q), r); q = (b.P, b.N, b.UV, b.C, b.F, b.slot)
            parts.append(q)
        p.parts = parts
    return p
def plant(name, fire, blow):
    bits = apart(name); seed = 40 + ALL.index(name) * 3 + fire + 2 * blow; r = np.random.default_rng(seed); s = Piece(seed); tree = name in TREES; left = []; P = np.concatenate([b.P for b in bits]); W, D, H = np.abs(P[:, 0]).max(), np.abs(P[:, 2]).max(), P[:, 1].max(); snap = .75; T = turn((0, 0, 1), -1.42)
    for b in bits:
        if b.slot == GRASS and fire:
            if r.random() > .03 or b.mid[1] > H * .6: continue
            b.C = b.C * A(.9, .5, .3) * r.uniform(.2, .6)
        elif fire and b.slot == WOOD:
            if b.hi[1] > H * .8 and r.random() < .6: continue
            if b.bar and b.size[0] > .3 and r.random() < .7: g = b.axes[0] * (1 if b.axes[0][1] >= 0 else -1); b = b.crop(r, g, float(b.mid @ g) + b.size[0] * r.uniform(-.1, .4), .35)
            char(b, r)
        if blow and tree:      # snapped near the foot and thrown over
            if b.lo[1] < snap - .15 and b.slot == WOOD:
                left.append(b.crop(r, UP, snap, .85)); g = b.crop(r, -UP, -snap, .85); b = g if g.hi[1] > snap + .2 else None
                if b is None: continue
            b = b.move(T, about=A(0, snap, 0), to=A(.35, .42, 0)); low = b.P[:, 1] < .04; b.P[:, 1] = np.where(low, .04 + .05 * np.abs(noise3(b.P * 3)), b.P[:, 1])
        elif blow:      # trodden down in the middle, less towards its ends
            k = 1 - .78 * np.exp(-((b.P[:, 2] + .15 * D) / (.42 * D)) ** 2) * (1 + .25 * noise3(b.P * .7 + seed)); y = np.maximum(b.P[:, 1], -.1); b.P = np.c_[b.P[:, 0] + (1 - k) * y * .75, np.where(b.P[:, 1] > 0, y * k, b.P[:, 1]), b.P[:, 2] + (1 - k) * y * .3 * r.normal()]
        left.append(b)
    if fire: top = mound(s, W * .85, D * .9, .05, ASH * .22, seed=seed, n=34); litter(s, r, 14 if tree else 26, lambda: (r.uniform(-.7, .7) * W, r.uniform(-.85, .85) * D), top, ['lath'], True)
    return build(left, s)

def make(name, state):
    fire, blow = state != 'wrecked', state != 'burnt'; p = house(name, fire, blow) if name in HOMES or name == 'barn' else plant(name, fire, blow) if name in HEDGES + TREES else goods(name, fire, blow); p = parted(p)
    if name != 'hoarding': ok = held(p, .05 if name in TENTS + GOODS else .1); p.parts = [q for q, k in zip(p.parts, ok) if k]
    return p
def debris(kind):
    """The loose pieces, sized as BitMakes in StrandDamage.cpp, long side along X."""
    s = Piece(700 + sum(map(ord, kind)))
    if kind == 'beam': s.bar([(-.9, 0, 0), (.9, 0, 0)], .2, .18, jag=(.12, .2), tone=.6)
    elif kind == 'char': s.bar([(-.7, 0, 0), (.7, 0, 0)], .16, .14, jag=(.1, .16), rough=.025, tone=COAL * 1.2)
    elif kind == 'stone': s.block((0, 0, 0), (.24, .16, .19), wear=.045, fine=5, tone=A(.9, .87, .8))
    elif kind == 'slate': s.block((0, 0, 0), (.17, .015, .13), wear=.01, fine=4, tone=CLAY)
    elif kind == 'plank': s.bar([(-.6, 0, 0), (.6, 0, 0)], .22, .04, jag=(.08, .14), rough=.006, tone=.68)
    return s
DEBRIS = ('beam', 'char', 'stone', 'slate', 'plank')

def check(folder, names):
    """Reads finished models back. Every number must be sound, every part carried, and none may reach far outside the thing it replaces."""
    bad = 0
    for n in names:
        P, N, UV, C, F, S = read(n, folder); base, state = n.rsplit('_', 1) if not n.startswith('debris') else (None, None); wrong = []
        if not all(np.isfinite(a).all() for a in (P, N, UV, C)): wrong.append('numbers that are not finite')
        if F.min() < 0 or F.max() >= len(P): wrong.append('an index out of range')
        if (np.abs(np.linalg.norm(N, axis=1) - 1) > .02).any(): wrong.append('normals that are not of length 1')
        T = P[F]; flat_ = np.linalg.norm(np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]), axis=1) < 1e-10
        if flat_.mean() > .02: wrong.append(f'{flat_.sum()} flat triangles')
        if base:
            W = read(base); over = np.maximum(W[0].min(0) - P.min(0), P.max(0) - W[0].max(0))
            if over[1] > 1.6 or over[[0, 2]].max() > (6 if state != 'burnt' else 1.5): wrong.append(f'reaches {over.round(1)} m outside {base}')
            if len(F) > 1.8 * len(W[4]) + 9000: wrong.append(f'{len(F):,} triangles against {len(W[4]):,}')
            if base != 'hoarding':
                bits = apart(n, folder); s = build(bits); lost = ~held(s, .1)
                if lost.any(): wrong.append(f'{lost.sum()} parts hang in the air')
        print(f"{'FAIL' if wrong else 'ok  '}  {n:18} {len(F):8,} triangles  {'; '.join(wrong)}", flush=True); bad += bool(wrong)
    return bad

if __name__ == '__main__':
    if len(sys.argv) < 2: sys.exit(__doc__)
    test = sys.argv[1] == '--check'; out, *only = sys.argv[1 + test:]; names = {**{f'debris_{k}': (debris, k) for k in DEBRIS}, **{f'{n}_{t}': (make, n, t) for n in ALL for t in STATES}}; os.makedirs(out, exist_ok=True)
    lost = [n for n in only if n not in names and n not in ALL]
    if lost: sys.exit('No such ruin: ' + ', '.join(lost))
    if test: sys.exit(check(out, [n for n, (f, *how) in names.items() if not only or n in only or how[0] in only]))
    for n, (f, *how) in names.items():
        if not only or n in only or how[0] in only: f(*how).save(out, n)
