"""Builds the tails: one version 256 M2 (1.12 client) per shape, and the fur patterns. Everything is generated, no
game art. Each shape comes twice: Tail_LP_X.m2, with as few triangles as the models of 2004, and Tail_HD_X.m2.
The furry low ones are built like the tail of the game's own coyote: a plain core, and around it a few collars of fur
that flare outwards, whose edge the texture cuts into pointed locks (see collars() and coat()).

  python tools/make_tail.py [outdir] [--fast]     default build/data; --fast: no pictures, icons or presets.lua

Model space: root at the origin, pointing backwards (-x), z up, about 1 yard along the curve at size 1.
Bone 0 is the root; bones 1..10 form one chain. The low furry ones have 11..20 as well, see standing(). The idle sway runs on a global sequence, so it loops whatever
animation the client asks for. The texture slot is type 2 (object skin); the DLL fills it.

coats.bin: for each pattern 128 x 256 pixels of 3 bytes: how much second colour, how much marking colour, and
light or dark (128 = as is). The DLL mixes them with the owner's three colours. After the patterns come Arcs (lightning)
and Coat: where the collars' fur is solid, the painted locks' light and dark, and the plainer skin of bare tails.
"""
import math, struct, sys, os
import numpy as np
from PIL import Image

BONES = 10          # chain bones, after the root
RINGS = 28
SIDES = 14
SWAY_MS = 4600

# ------------------------------------------------------------------------------------------------ shapes
# name: length, pitch along the tail (degrees below horizontal; -90 is up, -180 forward), radius along it, tufts.
# The order is the shape number in a tail code: only ever add at the end. Radii are repeated in OwOTails.cpp.
SHAPES = [
    ('BigCat',   1.00, ([0, .12, .35, .6, .8, 1], [25, 48, 66, 48, 8, -38]), ([0, .08, .3, .6, .85, .94, .985, 1], [.055, .065, .079, .088, .084, .067, .034, .002]), 1),
    ('Cat',      0.95, ([0, .15, .4, .65, .85, 1], [10, 35, 50, 15, -50, -100]), ([0, .1, .5, .85, .95, .985, 1], [.036, .042, .040, .036, .030, .018, .002]), .7),
    ('Fox',      1.00, ([0, .15, .4, .7, 1], [30, 45, 45, 25, 5]), ([0, .1, .3, .55, .75, .9, 1], [.036, .050, .092, .115, .098, .052, .003]), 1.6),
    ('Wolf',     0.85, ([0, .15, .4, .7, 1], [35, 60, 74, 68, 45]), ([0, .1, .3, .55, .8, .93, 1], [.045, .058, .080, .090, .072, .038, .003]), 1.8),
    ('Curl',     0.95, ([0, .12, .3, .5, .7, .85, 1], [-35, -65, -105, -165, -225, -270, -310]), ([0, .1, .3, .6, .85, .95, 1], [.045, .058, .078, .080, .062, .036, .003]), 1.6),
    ('Squirrel', 1.10, ([0, .12, .35, .6, .78, .9, 1], [-20, -62, -96, -88, -40, 20, 60]), ([0, .1, .3, .55, .8, .93, 1], [.040, .070, .115, .125, .112, .070, .004]), 1.8),
    ('Rat',      1.15, ([0, .15, .4, .7, 1], [30, 50, 40, 10, -15]), ([0, .1, .5, .9, 1], [.026, .025, .019, .010, .002]), 0),
    ('Lizard',   1.15, ([0, .15, .4, .7, 1], [30, 42, 42, 15, -10]), ([0, .06, .3, .6, .9, 1], [.085, .088, .064, .038, .014, .002]), 0),
    ('Bunny',    0.15, ([0, 1], [-10, 10]), ([0, .15, .4, .7, .9, 1], [.035, .062, .078, .066, .036, .002]), 2),
    ('Deer',     0.30, ([0, .4, 1], [10, 35, 20]), ([0, .2, .5, .8, .95, 1], [.030, .042, .048, .036, .018, .002]), 1.6),
    # bone, see scorpion(): eight stiff segments, one per chain bone, then the stinger
    ('Scorpion', 1.30, ([0, .12, .38, .58, .72, .84, .91, 1], [8, -28, -48, -18, 22, 58, 74, -12]), ([0, .4, .8, .812, .825, .84, .855, .87, .885, .90, .915, .94, .97, 1], [.088, .072, .046, .058, .076, .087, .088, .078, .058, .036, .025, .018, .011, .001]), 0),
]
SHAPE = SHAPES[0]
def pitch(s): return float(np.interp(s, *SHAPE[2]))
def radius(s): return float(np.interp(s, *SHAPE[3]))

def curve(n=400):
    pts = [np.zeros(3)]; tan = []
    for i in range(n):
        a = math.radians(pitch((i + .5) / n))
        d = np.array([-math.cos(a), 0, -math.sin(a)]); tan.append(d); pts.append(pts[-1] + d * SHAPE[1] / n)
    return np.array(pts), np.array(tan + [tan[-1]])
P, T = curve()
def use(shape):
    global SHAPE, P, T
    SHAPE = shape; P, T = curve()
def at(s):
    i = min(int(round(s * 400)), 400); return P[i], T[i]

LOW = False         # which of the two is being made
def low_rings(n, sides):
    """Where a low-poly tail needs its rings: always the place where the outline is furthest from the real one."""
    S = np.linspace(0, 1, 201); O = np.array([[p + up * radius(s) * k for k in (-1, 1)] for s, (p, _, _, up) in ((s, frame(s)) for s in S)]); pick = [0, 200]
    while len(pick) < n:
        worst = (0, 0)
        for a, b in zip(pick, pick[1:]):
            f = ((S[a:b + 1] - S[a]) / (S[b] - S[a]))[:, None, None]; e = np.linalg.norm(O[a:b + 1] - (O[a] * (1 - f) + O[b] * f), axis=2).max(1); i = int(e.argmax()); worst = max(worst, (e[i], a + i))
        pick = sorted(pick + [worst[1]])
    return [float(S[i]) for i in pick]

def frame(s):
    """Where the tail is at s, its direction, right and the side its spikes are on (up while it points backwards)."""
    p, t = at(s); side = np.array([0, 1., 0]); return p, t, side, np.cross(side, t) / np.linalg.norm(np.cross(side, t))

def outward(V, F):
    out = []
    for f in F:
        q = [V[i][0] for i in f]; n = np.cross(q[1] - q[0], q[2] - q[0])
        if np.linalg.norm(n) > 1e-12: out.append(f if np.dot(n, sum(V[i][1] for i in f)) > 0 else (f[0], f[2], f[1]))
    return out

SEGMENTS = 8
def scorpion():
    """Ivy's tail: vertebrae with raw red joints, a spike on each and a stinger, breaking out of the scar on her back.
    A thread of Maexxna's silk, wound around her spine by the headmaster of Scholomance, winds around it. Returns the solid part and the bone surface alone, which the lightning glows through."""
    V = []; F = []; bone = []
    def lathe(rows, sides, weight, uv=None, squash=1., lump=0., shell=False):
        """rows: (s, radius); every pair of rows gets its own vertices, so edges stay hard."""
        for (s0, r0), (s1, r1) in zip(rows, rows[1:]):
            base = len(V); ps = [frame(s0), frame(s1)]; d = max(1e-4, abs(s1 - s0) * SHAPE[1]); slope = (r1 - r0) / d
            for (p, t, side, up), s, r in ((ps[0], s0, r0), (ps[1], s1, r1)):
                for k in range(sides + 1):
                    a = 2 * math.pi * k / sides + math.pi / 2; j = k % sides; c = side * math.cos(a) + up * math.sin(a) * squash
                    n = c - t * slope; n = n / np.linalg.norm(n); rr = r * (1 + lump * math.sin(j * 2.7 + s * 31))
                    V.append((p + c * rr, n, (k / sides, s if uv is None else uv), s, weight(s)))
            f = [q for k in range(sides) for q in ((base + k, base + sides + 1 + k, base + k + 1), (base + k + 1, base + sides + 1 + k, base + sides + 2 + k))]
            F.extend(f); bone.extend(f if shell else [])
    N = lambda hd, low: low if LOW else hd
    one = lambda b: lambda s: ((255, 0, 0, 0), (b, 0, 0, 0))
    for i in range(SEGMENTS):
        a, b = i / BONES, (i + 1) / BONES; m = (a + b) / 2; r = radius(m); w = one(i + 1)
        # flared towards the tip like the drawing, with bevelled ends
        if LOW: lathe([(a + .015, r * .86), (b - .022, r * 1.12), (b - .020, r * .72)], 6, w, shell=True)
        else: lathe([(a + .012, r * .55), (a + .012, r * .80), (a + .020, r * .92), (m, r * .94), (b - .030, r * 1.10), (b - .020, r * 1.02), (b - .020, r * .55)], 12, w, lump=.025, shell=True)
        # the red joint to the next one: blended between the two bones
        if LOW: lathe([(b - .024, r * .74), (b + .015, radius(min(1, m + .1)) * (.86 if i < SEGMENTS - 1 else .5))], 6, weights, uv=b - .004)
        else: lathe([(b - .035, r * .70), (b - .004, r * .74), (b + .025, r * .66)], 10, weights, uv=b - .004, lump=.06)
        # the spike: rooted in the bone, leaning back a little, longest in the middle of the tail
        p, t, side, up = frame(m + .004); h = r * (.95 + .75 * math.sin(math.pi * (i + .8) / (SEGMENTS + .6))); base = len(V); steps = [(0, .42), (1, .0)] if LOW else [(0, .40), (.35, .31), (.7, .17), (1, .0)]; K = N(6, 3)
        for q, (f, wd) in enumerate(steps):
            c = p + up * (r * .78 + h * f) - t * h * (.10 * f - .28 * f * f)
            for k in range(K + 1):
                g = 2 * math.pi * k / K; o = t * math.cos(g) + side * math.sin(g) * .8; V.append((c + o * r * wd, o * .9 + up * .35, (.5 + .06 * math.sin(g), a + .03 + .035 * f), m, w(m)))
        f = [x for q in range(len(steps) - 1) for k in range(K) for j in [base + q * (K + 1) + k] for x in ((j, j + K + 1, j + 1), (j + 1, j + K + 1, j + K + 2))]
        F.extend(f); bone.extend(f)
    lathe([(s, radius(s)) for s in N((.808, .812, .825, .833, .84, .848, .855, .863, .87, .878, .885, .893, .90, .915, .94, .97, 1), (.810, .842, .872, .904, .95, 1))], N(14, 6), weights, lump=N(.02, 0), shell=True)
    # the silk thread, taut from flange to flange; its colour is the strip at the top of the bone texture
    turns, end, n = 3.5, .58, 22 if LOW else 72; tube = 1 if LOW else 4; base = len(V)
    for i in range(n + 1):
        s = end * i / n; p, t, side, up = frame(s); a = 2 * math.pi * turns * i / n - .6; c = side * math.cos(a) + up * math.sin(a); o = p + c * (radius(s) * (1.24 if LOW else 1.13) + .004)
        for k in range(tube + 1):
            if LOW: q, m = o + t * (.010 * (2 * k - 1)), c
            else: g = 2 * math.pi * k / tube; m = c * math.cos(g) + t * math.sin(g); q = o + m * .0075
            V.append((q, m, (.1 + i * .05, .006), s, weights(s)))
    F += [x for i in range(n) for k in range(tube) for j in [base + i * (tube + 1) + k] for x in ((j, j + tube + 1, j + 1), (j + 1, j + tube + 1, j + tube + 2))]
    # the scar: torn collars of flesh around the first bone
    for s0, s1, r0, r1, teeth, turn_ in N(((-.004, .062, 1.08, 1.04, 9, 0), (-.004, .036, 1.20, 1.12, 11, .4)), ((-.004, .055, 1.16, 1.10, 5, 0),)):
        base = len(V); r = radius(0); n = teeth * 2
        for row in range(2):
            for k in range(n + 1):
                a = 2 * math.pi * k / n + turn_; ragged = (k % 2) * (.6 + .4 * math.sin(k * 5.3 + teeth)); s = s0 if row == 0 else s0 + (s1 - s0) * (.35 + .65 * ragged)
                p, t, side, up = frame(max(0, s)); c = side * math.cos(a) + up * math.sin(a); V.append((p + c * r * (r0 if row == 0 else r1), c, (k / n, .096), 0, ((255, 0, 0, 0), (0 if row == 0 else 1, 0, 0, 0))))
        F += [q for k in range(n) for q in ((base + k, base + n + 1 + k, base + k + 1), (base + k + 1, base + n + 1 + k, base + n + 2 + k))]
    return V, outward(V, F), outward(V, bone)

BOLT_SETS = 4
def bolts(which):
    """One set of lightning bolts around the tail: thin jagged ribbons, crossed so they show from every side."""
    rng = np.random.default_rng(40 + which); V = []; F = []
    def bolt(path, width):
        if LOW: path = path[::2] if len(path) % 2 else path[::2] + path[-1:]; width *= 1.25
        for turned in (0,) if LOW else (0, 1):
            base = len(V)
            for i, (p, s, rad) in enumerate(path):
                d = path[min(i + 1, len(path) - 1)][0] - path[max(i - 1, 0)][0]; d = d / max(1e-9, np.linalg.norm(d)); o = np.cross(d, rad); o = o / max(1e-9, np.linalg.norm(o))
                if turned: o = np.cross(d, o)
                w = width * (.35 + .65 * math.sin(math.pi * (i + .5) / len(path)))
                for e in (-1, 1): V.append((p + o * w * e, rad, ((e + 1) / 2, i / 4), s, weights(min(1, max(0, s)))))
            for i in range(len(path) - 1): a = base + i * 2; F.extend([(a, a + 1, a + 2), (a + 1, a + 3, a + 2)])
    def around(s, a, lift):
        p, t, side, up = frame(min(1, max(0, s))); c = side * math.cos(a) + up * math.sin(a); return p + c * (radius(min(1, max(0, s))) * lift + .012), s, c
    # winding along the tail; the first starts at the graft
    for n in range(3 if LOW else 5):
        s = .01 if n == 0 else rng.uniform(.05, .85); a = rng.uniform(0, 2 * math.pi); turn_ = rng.choice((-1, 1)) * rng.uniform(.25, .6); path = []; steps = int(rng.integers(8, 14))
        for i in range(steps):
            path.append(around(s, a, rng.uniform(1.05, 1.45) + .5 * math.sin(math.pi * i / (steps - 1)) * rng.random())); s += rng.uniform(.012, .035); a += turn_ + rng.uniform(-.45, .45)
            if s > .97: break
        if len(path) > 3: bolt(path, .017)
        if len(path) > 7:      # a branch that shoots away from the tail
            p, s, c = path[len(path) // 2]; b = [(p, s, c)]
            for i in range(4): p = p + (c * rng.uniform(.02, .04) + rng.normal(0, .016, 3)); b.append((p, s, c))
            bolt(b, .010)
    # from spike to spike
    for i in rng.choice(SEGMENTS - 1, 1 if LOW else 3, replace=False):
        ends = [];
        for j in (i, i + 1): m = (j + .5) / BONES; p, t, side, up = frame(m); r = radius(m); ends.append((p + up * r * (.78 + .95 + .75 * math.sin(math.pi * (j + .8) / (SEGMENTS + .6))), m, up))
        path = []
        for q in range(7): f = q / 6; j = 0 if q in (0, 6) else 1; path.append((ends[0][0] * (1 - f) + ends[1][0] * f + j * (rng.normal(0, .014, 3) + ends[0][2] * .035 * math.sin(math.pi * f)), ends[0][1] * (1 - f) + ends[1][1] * f, ends[0][2]))
        bolt(path, .013)
    return V, F

def mesh():
    if SHAPE[0] == 'Scorpion': return scorpion()[:2]
    V = []; F = []
    # rings are closer together at the tip, where the outline is round
    S = [i / (RINGS - 1) for i in range(RINGS)]; S = [s if s < .8 else .8 + .2 * math.sin((s - .8) / .2 * math.pi / 2) for s in S]
    SIDES = 6 if LOW else globals()['SIDES']
    if LOW: S = low_rings({'Bunny': 5, 'Deer': 5, 'Rat': 7, 'Curl': 9, 'Squirrel': 9, 'Cat': 7}.get(SHAPE[0], 7 if SHAPE[0] in COLLARS else 8), SIDES)
    for ri, s in enumerate(S):
        p, t = at(s); side = np.array([0, 1., 0]); up = np.cross(side, t); up /= np.linalg.norm(up)     # the back of the tail, however it curls
        if SHAPE[0] in ('Curl', 'Squirrel'): up = -up      # carried upright: the back's markings go on the side you see
        r = core(s); ds = 1e-3; slope = (radius(min(1, s + ds)) - radius(max(0, s - ds))) / (2 * ds) / SHAPE[1]
        for k in range(SIDES + 1):
            a = 2 * math.pi * k / SIDES - math.pi / 2      # k = 0 is the underside (the texture seam)
            j = k % SIDES
            fluff = 1 + (.05 * math.sin(j * 2.4 + ri * 1.7) + .04 * math.sin(j * 4.1 - ri * 2.3)) * min(1, s * 6) * SHAPE[4] * (.6 if LOW else 1)
            d = side * math.cos(a) + up * math.sin(a)
            n = d - t * slope; n /= np.linalg.norm(n)
            V.append((p + d * r * fluff, n, (k / SIDES, s), s))
    W = SIDES + 1
    for ri in range(len(S) - 1):
        for k in range(SIDES):
            a, b, c, d = ri * W + k, ri * W + k + 1, (ri + 1) * W + k, (ri + 1) * W + k + 1
            F += [(a, c, b), (b, c, d)]
    # make every face point outwards
    out = []
    for f in F:
        q = [V[i][0] for i in f]; n = np.cross(q[1] - q[0], q[2] - q[0])
        out.append(f if np.dot(n, sum(V[i][1] for i in f)) > 0 else (f[0], f[2], f[1]))
    return V, out

# Where the collars start along the tail, how far they reach past their stretch of texture, and how far they stand out.
# Each one shows one of the BANDS stretches of the coat, the last one runs out past the tip.
BANDS = 6
COLLARS = {'BigCat': (6, 1.30, .020), 'Cat': (6, 1.25, .012), 'Fox': (5, 1.50, .046), 'Wolf': (5, 1.55, .044), 'Curl': (6, 1.35, .034),
           'Squirrel': (6, 1.35, .044), 'Bunny': (4, 1.20, .015), 'Deer': (3, 1.40, .018)}
def collars():
    n, reach, lift = COLLARS[SHAPE[0]]; V = []; F = []; K = 6; flip = -1 if SHAPE[0] in ('Curl', 'Squirrel') else 1
    for i in range(n):
        band = round(i * (BANDS - 1) / (n - 1)); s0 = i / n + (.02 if i else 0); base = len(V); last = i == n - 1; far = 1.18 if last and SHAPE[0] in ('BigCat', 'Cat') else reach
        # where the tail bends a lot, a ring in the middle lets the collar follow it
        bend = abs(pitch(s0) - pitch(min(1, s0 + far / n))); rows = (0, .5, 1) if bend > 32 or last else (0, 1)
        for row in rows:
            for k in range(K + 1):
                a = 2 * math.pi * k / K - math.pi / 2; j = k % K; under = max(0, -math.sin(a)); over = max(0, math.sin(a))
                # longest underneath, standing up most along the back, and never two alike
                s = s0 + row * far / n * (1 + (.22 * under + .10 * math.sin(j * 2.6 + i * 1.9)) * (SHAPE[0] != 'Bunny')); e = min(s, 1.); p, t, side, up = frame(e); up = up * flip
                out = lift * (1 + .35 * over + .25 * under + .25 * math.sin(j * 4.1 + i * 2.3)); d = side * math.cos(a) + up * math.sin(a)
                r = core(s0) * 1.02 if row == 0 else core(min(e, .93)) + out * (1 if row == 1 else .55)
                if last and row: r = max(core(e), core(s0) * .8) + out * .4 if row < 1 else max(core(s0) * .45, .35 * lift) if SHAPE[0] != 'Bunny' else .03       # the brush at the tip closes again
                V.append((p + t * (s - e) * SHAPE[1] + d * r, d * (1 - .1 * row) + t * (.15 + .3 * row), (k / K, (band + .01 + .98 * row) / BANDS), min(s, 1), standing(min(s, 1), row)))
        F += [q for m in range(len(rows) - 1) for k in range(K) for g in [base + m * (K + 1) + k] for q in ((g, g + K + 1, g + 1), (g + 1, g + K + 1, g + K + 2))]
    return V, outward(V, F)
SLIM = {'BigCat': .96, 'Cat': .96}
def standing(s, row):
    """Weights of a collar: the root on the chain, the edge on the second set of bones, which the DLL moves in and out."""
    w, b = weights(s); b2 = [i + BONES if i else 0 for i in b[:2]]; far = [int(round(x * row)) for x in w[:2]]
    return (w[0] - far[0], w[1] - far[1], *far), (*b[:2], *b2)
def core(s): return radius(s) * (SLIM.get(SHAPE[0], 1) if LOW and SHAPE[0] in COLLARS else 1.06 if LOW else 1)

def weights(s):
    x = s * BONES - .5                     # each bone is strongest in the middle of its own stretch
    i = math.floor(x); f = x - i
    a, b = min(max(i, -1), BONES - 1) + 1, min(max(i + 1, 0), BONES - 1) + 1
    f = f * f * (3 - 2 * f); wb = int(round(255 * f)); wa = 255 - wb
    if a == b: return (255, 0, 0, 0), (a, 0, 0, 0)
    return ((wa, wb, 0, 0), (a, b, 0, 0)) if wa >= wb else ((wb, wa, 0, 0), (b, a, 0, 0))

# ------------------------------------------------------------------------------------------------ M2
class Out:
    def __init__(s): s.b = bytearray(0x144)
    def add(s, data):
        while len(s.b) % 16: s.b.append(0)
        o = len(s.b); s.b += data; return o
    def ref(s, hdr, n, data): struct.pack_into('<II', s.b, hdr, n, s.add(data) if n else 0)

def write_m2(path, name):
    V, F = mesh(); o = Out(); tufts = LOW and SHAPE[0] in COLLARS; nb = BONES + 1 + (BONES if tufts else 0)
    # parts: vertices, triangles, texture, render flags, transparency
    parts = [(V, F, 0, 0, 0)]; storm = SHAPE[0] == 'Scorpion'
    if tufts: parts.append((*collars(), 0, 1, 0))      # the same texture, but cut out and seen from both sides
    if storm:
        S, _, shell = scorpion(); used = sorted({i for f in shell for i in f}); no = {v: i for i, v in enumerate(used)}
        parts.append(([(S[i][0] + S[i][1] / np.linalg.norm(S[i][1]) * .0025, *S[i][1:]) for i in used], [tuple(no[i] for i in f) for f in shell], 2, 1, 1))
        parts += [(*bolts(i), 1, 1, 2 + i) for i in range(BOLT_SETS)]
        parts.append(([(S[i][0] + S[i][1] / np.linalg.norm(S[i][1]) * .006, *S[i][1:]) for i in used], parts[1][1], 3, 1, 2 + BOLT_SETS))   # surges running to the stinger
    solid, starts, V, F = V, [], [], []
    for v, f, *_ in parts: starts.append((len(V), len(v), len(F) * 3, len(f) * 3)); F = F + [tuple(i + len(V) for i in t) for t in f]; V = V + v
    pos = np.array([v[0] for v in V]); lo, hi = pos.min(0) - .5, pos.max(0) + .5   # room for the sway
    o.b[0:4] = b'MD20'; struct.pack_into('<I', o.b, 4, 256)
    o.ref(0x08, len(name) + 1, name.encode() + b'\0')
    loops = [SWAY_MS] + ([2300] + [1100 + 370 * i for i in range(BOLT_SETS)] + [1500] if storm else [])
    o.ref(0x14, len(loops), struct.pack('<%dI' % len(loops), *loops))
    o.ref(0x1C, 1, struct.pack('<HHIIfIHHIIII7fhH', 0, 0, 0, 333333, 0., 0, 32767, 0, 0, 0, 150, 0, *lo, *hi, 1.5, -1, 0))
    o.ref(0x24, 1, struct.pack('<h', 0))
    o.ref(0x2C, 203, b''.join(struct.pack('<hh', 0, 0) for _ in range(203)))
    # tracks first, then the bone records that point at them
    K = 17; times = [round(SWAY_MS * i / (K - 1)) for i in range(K)]; tofs = o.add(struct.pack('<%dI' % K, *times))
    none = struct.pack('<Hh6I', 0, -1, 0, 0, 0, 0, 0, 0); bones = b''
    for i in range(nb):
        rot = none; twin = i > BONES      # bones 11-20 lie on 1-10 and carry the edges of the collars
        if i and not twin:
            f = i / BONES; q = b''
            for t in times:
                w = 2 * math.pi * t / SWAY_MS
                yaw = math.radians(1.2 + 3.0 * f) * math.sin(w - 2.6 * f); tilt = math.radians(.5 + 1.3 * f) * math.sin(2 * w - 2.0 * f)
                cz, sz, cy, sy = math.cos(yaw / 2), math.sin(yaw / 2), math.cos(tilt / 2), math.sin(tilt / 2)
                q += struct.pack('<4f', -sz * sy, cz * sy, sz * cy, cz * cy)
            rot = struct.pack('<Hh6I', 1, 0, 0, 0, K, tofs, K, o.add(q))
        pv = at(((i - 1) % BONES) / BONES)[0] if i else np.zeros(3)
        bones += struct.pack('<iIhH', -1, 0x200 if i else 0, i - BONES if twin else i - 1, 0) + none + rot + none + struct.pack('<3f', *pv)
    o.ref(0x34, nb, bones)
    o.ref(0x3C, 1, struct.pack('<h', -1))
    vb = b''; props = b''
    for p, n, uv, s, *own in V:
        w, b = own[0] if own else weights(s); n = n / np.linalg.norm(n); vb += struct.pack('<3f4B4B3f2f2f', *p, *w, *b, *n, *uv, 0, 0); props += struct.pack('<4B', *b)
    o.ref(0x44, len(V), vb)
    vl = o.add(struct.pack('<%dH' % len(V), *range(len(V)))); tr = o.add(struct.pack('<%dH' % (3 * len(F)), *[i for f in F for i in f]))
    pr = o.add(props); views = b''; c = pos.mean(0)
    for v, lod in enumerate((256, 75, 53, 21)):
        sm = o.add(b''.join(struct.pack('<10H3f', i, 0, *q, nb, v * nb, 4 if tufts and i else 2, 0, *c) for i, q in enumerate(starts)))     # how many bones a vertex uses: the client drops the rest
        tu = o.add(b''.join(struct.pack('<BbHHHhHHHHHHH', 0 if q[2] == 3 else 16, 0, 0, i, i, -1, q[3], 0, 1, q[2], 0, q[4], int(q[2] == 3)) for i, q in enumerate(parts)))
        views += struct.pack('<11I', len(V), vl, 3 * len(F), tr, len(V), pr, len(parts), sm, len(parts), tu, lod)
    o.ref(0x4C, 4, views)
    # textures the DLL fills: 2 the fur or bone, 11 a bolt, 12 the glowing cracks, 13 the surges. The sparks are the game's own
    kinds = [2, 11, 12, 13, 0] if storm else [2]; empty = o.add(b'\0'); spark = b'Spells\\CyanStarFlash.blp\0'; sp = o.add(spark)
    o.ref(0x5C, len(kinds), b''.join(struct.pack('<4I', k, 3 if k == 13 else 0, 1 if k else len(spark), empty if k else sp) for k in kinds))
    def track(loop, keys): return struct.pack('<Hh6I', 1 if loop >= 0 else 0, loop, 0, 0, len(keys), o.add(struct.pack('<%dI' % len(keys), *[k for k, _ in keys])), len(keys), o.add(struct.pack('<%dh' % len(keys), *[int(32767 * a) for _, a in keys])))
    fades = track(-1, [(0, 1)]) * (2 if tufts else 1); bursts = []     # one for each part, or the client rejects the file
    if storm:
        rng = np.random.default_rng(9)
        fades += track(1, [(t, float(a)) for t, a in zip(range(0, 2301, 115), [.35] + list(rng.choice([.1, .2, .35, .55, .85], 19)) + [.35])])
        for i in range(BOLT_SETS):      # each set flashes twice in its loop, flickering, and is dark in between
            n = loops[2 + i]; keys = [(0, 0)]
            for at_ in (rng.uniform(.03, .2), rng.uniform(.5, .68)):
                t = int(at_ * n)
                for dt, a in ((0, 0), (20, 1), (70, .35), (95, .95), (160, .25), (185, .8), (290, 0)): keys.append((t + dt, a))
            fades += track(2 + i, keys + [(n, 0)]); bursts.append([(t, 70. if a else 3.) for t, a in keys] + [(n, 3.)])
        fades += track(-1, [(0, .75)])
    o.ref(0x64, len(parts), fades)
    o.ref(0x7C, 14 if storm else 3, struct.pack('<14h', 4, -1, 0, *[-1] * 8, 1, 2, 3) if storm else struct.pack('<3h', -1, -1, 0))
    o.ref(0x84, 2 if storm or tufts else 1, struct.pack('<4H', 0, 0, 0x17, 4) if storm else struct.pack('<4H', 0, 0, 4, 1) if tufts else struct.pack('<HH', 0, 0))   # lightning: unlit, no fog, two-sided, no depth, additive
    o.ref(0x8C, 4 * nb, struct.pack('<%dH' % nb, *range(nb)) * 4)
    for h, vals in ((0x94, range(len(kinds))), (0x9C, [0]), (0xA4, range(len(parts))), (0xAC, [-1, 0] if storm else [-1])): o.ref(h, len(vals), struct.pack('<%dh' % len(vals), *vals))
    def ftrack(loop, keys, fmt='f', kind=0):
        t = o.add(struct.pack('<%dI' % len(keys), *[k for k, *_ in keys])); return struct.pack('<Hh6I', kind, loop, 0, 0, len(keys), t, len(keys), o.add(b''.join(struct.pack('<%d%s' % (len(v), fmt), *v) for _, *v in keys)))
    if storm:
        scroll = ftrack(2 + BOLT_SETS, [(0, 0, 0, 0), (1500, 0, -1, 0)], kind=1); o.ref(0x74, 1, scroll + none + none)
        # sparks: emitters along the tail that spray when a set of bolts fires. Laid out like the game's Spells\\LightningStreak_Missile
        E = b''; spots = [(2, .10), (5, .42), (9, .86)] if LOW else [(1, .05), (3, .25), (5, .45), (7, .65), (9, .86)]
        for i, (bone, s) in enumerate(spots):
            p, t, side, up = frame(s); one_ = o.add(b'\0')
            E += struct.pack('<iI3fHH4I6H', -1, 9, *p, bone, 4, 1, one_, 1, one_, 4, 1, 0, 0, 1, 1)
            for name_, v in (('speed', .55), ('speed varies', .6), ('up-down', 3.142), ('around', 6.283), ('gravity', .9), ('life', .38)): E += ftrack(-1, [(0, v)])
            E += ftrack(2 + i % BOLT_SETS, bursts[i % BOLT_SETS])                # how many per second
            E += ftrack(-1, [(0, .09)]) + ftrack(-1, [(0, .07)]) + ftrack(-1, [(0, 0.)])   # born this far from the bone
            E += struct.pack('<f3I3f', .4, 0xFFFFFFFF, 0xE08FC4FF, 0x004060FF, .062, .040, .008) + struct.pack('<5I', 0, 1, 0x10000, 0, 0)
            E += struct.pack('<6f', .1, 10, 1, 1, 1, 1) + bytes(32) + struct.pack('<I3I4f2I', 0x80000000, 0, 0, 0, 2.5, .7, 7, .9, 0, 0)
            E += ftrack(-1, [(0, 1)], 'B')
        assert len(E) == 0x1F8 * len(spots), len(E); o.ref(0x13C, len(spots), E)
    struct.pack_into('<7f', o.b, 0xB4, *lo, *hi, 1.5)
    open(path, 'wb').write(o.b)
    return solid, parts[0][1], parts[1][:2] if tufts else None

# ------------------------------------------------------------------------------------------------ fur
def noise(rng, h, w, cy, cx):
    """Smooth noise that wraps sideways."""
    g = rng.random((cy + 1, cx)); g = np.hstack([g, g[:, :1]])
    y = np.linspace(0, cy, h, endpoint=False); x = np.linspace(0, cx, w, endpoint=False)
    yi, xi = y.astype(int), x.astype(int); fy, fx = (y - yi)[:, None], (x - xi)[None]; fy, fx = fy * fy * (3 - 2 * fy), fx * fx * (3 - 2 * fx)
    return (g[yi][:, xi] * (1 - fy) + g[yi + 1][:, xi] * fy) * (1 - fx) + (g[yi][:, xi + 1] * (1 - fy) + g[yi + 1][:, xi + 1] * fy) * fx

W, H = 128, 256
PATTERNS = ['Plain', 'Belly', 'Tipped', 'Striped', 'Rosettes', 'Ringed', 'BackStripe', 'Patches', 'Bone']   # order = number in a code

def pattern(name, w=W * 2, h=H * 2, seed=5):
    """second, marking (0..1) and shade (1 = as is); made at double size."""
    rng = np.random.default_rng(seed); u = (np.arange(w) + .5) / w; s = (np.arange(h) + .5) / h; U, S = np.meshgrid(u, s)
    c = np.cos(2 * np.pi * U)                      # 1 underneath, -1 along the back
    step = lambda x, soft: np.clip(x / soft + .5, 0, 1)
    warp = (noise(rng, h, w, 24, 6) - .5) * .030 + (noise(rng, h, w, 70, 18) - .5) * .016
    rag = (noise(rng, h, w, 14, 40) - .5) * .10 + (noise(rng, h, w, 30, 90) - .5) * .06    # hair-like edge
    belly = np.clip(.5 + .62 * c, 0, 1); second = np.zeros((h, w)); ink = np.zeros((h, w)); shade = np.ones((h, w))
    if name == 'Belly': second = step(c - .15 + rag * 3, .5)
    if name == 'Tipped': second = np.maximum(step(S - .74 + rag, .04), .45 * belly)
    if name == 'Striped':
        second = .8 * belly
        for i, cs in enumerate(np.linspace(.07, .87, 11)):
            d = np.abs(S - cs + warp * 1.6 + .02 * np.cos(4 * np.pi * U)); th = (.018 + .004 * (i % 2)) * np.clip(.55 - .75 * c, 0, 1)
            ink = np.maximum(ink, np.clip((th * 1.3 - d) / .008, 0, 1) * (th > .003))
        ink = np.maximum(ink, step(S + warp - .905, .02))
    if name == 'Rosettes':
        second = belly
        for row in range(5):
            cs = .035 + row * .062; n = 5
            for k in range(n):
                cu = (k + .5 * (row % 2)) / n + rng.uniform(-.02, .02); du = (U - cu + .5) % 1 - .5
                r = np.hypot(du * .441, (S - cs + warp)) / (.024 + rng.uniform(-.003, .003))
                gap = .35 * np.sin(3 * np.arctan2(S - cs, du * .42) + rng.uniform(0, 6))
                ink = np.maximum(ink, np.clip(1.5 - np.abs(r - .95) / .30 - np.clip(gap, 0, 1), 0, 1)); shade = np.minimum(shade, 1 - .14 * np.clip((.9 - r) * 3, 0, 1))
        for i, cs in enumerate(np.linspace(.37, .87, 7)):
            th = .011 + .0017 * i; ink = np.maximum(ink, np.clip((th * 1.5 - np.abs(S - cs + warp * 1.2)) / (th * .5), 0, 1) * (.35 + .65 * np.clip((1 - belly) * 1.5, 0, 1)))
        ink = np.maximum(ink, step(S + warp - .90, .02))
    if name == 'Ringed':
        band = np.sin(2 * np.pi * (S * 6.5 + warp * 5) - .6); ink = step(band - .1, .25) * step(S - .06, .02); ink = np.maximum(ink, step(S + warp - .90, .02)); second = .5 * belly
    if name == 'BackStripe': second = step(-c - .55 + rag * 3, .35)
    if name == 'Patches':
        a = noise(rng, h, w, 7, 3); b = noise(rng, h, w, 6, 3); second = step(a - .56 + rag * .4, .05); ink = step(b - .62 + rag * .4, .05)
    if name == 'Bone':       # second colour: the raw joints between eight segments; markings: branching cracks
        for i in range(SEGMENTS): second = np.maximum(second, step(.013 - np.abs(S - (i + 1) / BONES + .004) , .004))
        pts = np.column_stack([rng.random(90), rng.random(90)]); d1 = np.full((h, w), 9.); d2 = d1.copy(); wu = U + (noise(rng, h, w, 40, 14) - .5) * .09; ws = S + (noise(rng, h, w, 44, 12) - .5) * .035
        for pu, ps in pts:
            d = np.hypot(((wu - pu + .5) % 1 - .5) * .55, ws - ps); near = d < d1; d2 = np.where(near, d1, np.minimum(d2, d)); d1 = np.where(near, d, d1)
        slope = np.maximum(.35, np.hypot(np.gradient(d2 - d1, axis=1) * w / .441 * .441, np.gradient(d2 - d1, axis=0) * h)); thin = (.0022 + .0022 * noise(rng, h, w, 20, 8)) * slope; ink = np.clip(1.5 - (d2 - d1) / thin, 0, 1) * step(noise(rng, h, w, 16, 6) - .30, .12) * (1 - second)
        ink = np.where(S < 4 / 256, 1, ink); second = np.where(S < 4 / 256, 0, second)     # the silk's colour
        pore = noise(rng, h, w, 90, 40); shade = 1.02 - .14 * np.clip(noise(rng, h, w, 12, 4) * 2 - 1, 0, 1) - .10 * (pore > .8) - .22 * second * noise(rng, h, w, 80, 50)
        return np.clip(second, 0, 1), ink, np.clip(shade, 0, 1.99)
    if name == 'Arcs':       # not for fur: crackling lines in two surges, repeating both ways, that the DLL's light textures use
        wave = lambda a, b, p: np.sin(2 * np.pi * (a * U + b * S) + p); wu = U + .018 * wave(2, 9, 0) + .012 * wave(-3, 17, 2) + .008 * wave(5, 31, 1); ws = S + .008 * wave(7, 3, 1) + .006 * wave(-11, 13, 4)
        d1 = np.full((h, w), 9.); d2 = d1.copy()
        for pu, ps in [((i + .15 + .7 * rng.random()) / 7, (j + .15 + .7 * rng.random()) / 11) for i in range(7) for j in range(11)]:
            d = np.hypot(((wu - pu + .5) % 1 - .5) * .5, (ws - ps + .5) % 1 - .5); near = d < d1; d2 = np.where(near, d1, np.minimum(d2, d)); d1 = np.where(near, d, d1)
        e = d2 - d1; surge = np.clip(.5 + .75 * np.cos(4 * np.pi * S), .06, 1); ink = (np.clip(1.3 - e / .004, 0, 1) + .35 * np.clip(1 - e / .016, 0, 1)) * surge
        return second, np.clip(ink, 0, 1), shade
    return np.clip(second, 0, 1), np.clip(ink, 0, 1) * .95, shade

def coat(w=W * 2, h=H * 2, seed=11):
    """The hair itself: where it is solid (the rest is cut out of the collars), painted locks, and bare skin."""
    rng = np.random.default_rng(seed); streak = noise(rng, h, w, 14, 150) - .5; fine = noise(rng, h, w, 40, 128) - .5
    paint = np.full((h, w), .84); solid = np.zeros((h, w)); y = (np.arange(h) + .5) / h; x = (np.arange(w) + .5) / w
    def lock(u, s, half, long, bend, tone, cut=False):
        """One pointed lock of hair: dark where it comes out, light at the tip, with an edge."""
        rows = np.where((y >= s) & (y < s + long))[0]
        if not len(rows): return
        t = ((y[rows] - s) / long)[:, None]; d = (x[None] - u - bend * t ** 1.6 + .5) % 1 - .5; wide = half * np.minimum(1, .6 + 1.6 * t) * (1 - t ** 1.7)
        q = np.abs(d) / np.maximum(wide, 1e-6); inside = q < 1; val = (.80 + .36 * t + .30 * streak[rows]) * tone - .22 * np.clip(q - .62, 0, 1) / .38 * (.4 + .6 * t)
        val = val + .07 * np.clip(-d / np.maximum(wide, 1e-6), -1, 1)                     # lit from one side
        block = paint[rows]; block[inside] = val[inside] if val.shape == block.shape else np.broadcast_to(val, block.shape)[inside]; paint[rows] = block
        if cut: block = solid[rows]; block[inside] = 1; solid[rows] = block
    # like roof tiles: from the tip to the root, so that each lock lies over the ones behind it
    for row in range(27, -2, -1):
        n = 11
        for k in rng.permutation(n): lock((k + .5 * (row % 2) + rng.uniform(-.25, .25)) / n, row / 27 + rng.uniform(-.012, .012), rng.uniform(.045, .07), rng.uniform(.075, .115), rng.uniform(-.03, .03), rng.uniform(.93, 1.07))
    # the edges of the collars, which also lie on top of the core's fur
    for b in range(BANDS - 1, -1, -1):
        top = b / BANDS; one = 1 / BANDS; solid[(y >= top) & (y < top + .42 * one)] = 1; n = 10; turn_ = rng.random()
        for k in range(n): lock((k + turn_ + .5 + rng.uniform(-.2, .2)) / n, top + .28 * one, rng.uniform(.022, .035), one * rng.uniform(.38, .58), rng.uniform(-.02, .02), .90, True)
        for k in rng.permutation(n): lock((k + turn_ + rng.uniform(-.15, .15)) / n, top + rng.uniform(.10, .2) * one, rng.uniform(.052, .072), one * rng.uniform(.60, .78), rng.uniform(-.035, .035), rng.uniform(.95, 1.08), True)
        paint *= 1 - (.20 * np.exp(-((y - top) % 1) / (.16 * one)) * (b > 0))[:, None]     # shadow under the collar before it
    skin = 1 + (noise(rng, h, w, 60, 128) - .5) * .17 + (noise(rng, h, w, 26, 64) - .5) * .12 + (noise(rng, h, w, 9, 5) - .5) * .07
    return solid, np.clip(paint + fine * .10 + (noise(rng, h, w, 9, 5) - .5) * .10, 0, 1.99), np.clip(skin, 0, 1.99)

def pattern_bytes(name):
    if name == 'Coat': m = np.stack([np.round(np.clip(a * k, 0, 255)) for a, k in zip(coat(), (255, 128, 128))], -1); return m.reshape(H, 2, W, 2, 3).mean((1, 3)).round().astype(np.uint8)
    m = np.stack([np.round(x * k) for x, k in zip(pattern(name), (255, 255, 128))], -1)
    return m.reshape(H, 2, W, 2, 3).mean((1, 3)).round().astype(np.uint8)

def colour(m, main, second, mark, hair=None):
    """The same mix as the DLL's. hair: the light and dark of the coat, one of Coat's layers."""
    m = m.astype(float); a, k, sh = m[..., :1] / 255, m[..., 1:2] / 255, m[..., 2:] / 128; f = lambda x: np.array([x >> 16, x >> 8 & 255, x & 255], float)
    c = (f(main) * (1 - a) + f(second) * a) * (1 - k) + f(mark) * k
    if hair is not None: sh = sh * hair[..., None] / 128
    return np.clip(c * sh, 0, 255).astype(np.uint8)

# ------------------------------------------------------------------------------------------------ preview
def preview(path, V, F, tex, size=460):
    views = [((0, 1, 0), (1, 0, 0)), ((-1, 0, .15), (0, -1, 0)), ((-.7, .7, .35), (.7, .7, 0))]; sheet = []
    P3 = np.array([v[0] for v in V]); N = np.array([v[1] for v in V]); UV = np.array([v[2] for v in V]); c = (P3.min(0) + P3.max(0)) / 2
    for eye, right in views:
        e = np.array(eye, float); e /= np.linalg.norm(e); r = np.array(right, float); r -= e * r.dot(e); r /= np.linalg.norm(r); up = np.cross(e, r); up *= np.sign(up[2])
        img = np.full((size, size, 3), 92, np.uint8); z = np.full((size, size), -1e9)
        X = (P3 - c) @ r * size * .95 + size / 2; Y = size / 2 - (P3 - c) @ up * size * .95; Z = (P3 - c) @ e; L = np.array([-.4, .5, .76])
        for f in F:
            if np.cross(P3[f[1]] - P3[f[0]], P3[f[2]] - P3[f[0]]) @ e <= 0: continue
            x, y = X[list(f)], Y[list(f)]; den = (y[1] - y[2]) * (x[0] - x[2]) + (x[2] - x[1]) * (y[0] - y[2])
            if abs(den) < 1e-6: continue
            gx, gy = np.meshgrid(np.arange(int(x.min()), int(x.max()) + 2), np.arange(int(y.min()), int(y.max()) + 2))
            a = ((y[1] - y[2]) * (gx - x[2]) + (x[2] - x[1]) * (gy - y[2])) / den; b = ((y[2] - y[0]) * (gx - x[2]) + (x[0] - x[2]) * (gy - y[2])) / den; g = 1 - a - b
            ok = (a >= -1e-3) & (b >= -1e-3) & (g >= -1e-3) & (gx >= 0) & (gy >= 0) & (gx < size) & (gy < size)
            B = np.stack([a[ok], b[ok], g[ok]], 1); px, py = gx[ok], gy[ok]; d = B @ Z[list(f)]; m = d > z[py, px]; B, px, py = B[m], px[m], py[m]; z[py, px] = d[m]
            uv = B @ UV[list(f)]; n = B @ N[list(f)]; l = .5 + .5 * np.clip(n @ L, -.3, 1)
            t = tex[np.clip((uv[:, 1] * tex.shape[0]).astype(int), 0, tex.shape[0] - 1), (uv[:, 0] * tex.shape[1]).astype(int) % tex.shape[1]]
            img[py, px] = np.clip(t * l[:, None], 0, 255)
        sheet.append(img)
    strip = np.asarray(Image.fromarray(np.rot90(tex)).resize((size * 3, 200))); Image.fromarray(np.vstack([np.hstack(sheet), strip])).save(path)

# ------------------------------------------------------------------------------------------------ species
def write_blp(path, img):
    """A palettised BLP with mipmaps."""
    pal = Image.fromarray(img).convert('RGB').quantize(256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    p = (pal.getpalette() + [0] * 768)[:768]; cur = Image.fromarray(img).convert('RGB'); w, h = cur.size; mips = []
    while True:
        mips.append(np.asarray(cur.quantize(palette=pal, dither=Image.Dither.NONE), np.uint8).tobytes())
        if cur.size == (1, 1): break
        cur = cur.resize((max(1, cur.size[0] // 2), max(1, cur.size[1] // 2)), Image.Resampling.BOX)
    ofs = 148 + 1024; O = []; Z = []
    for m in mips: O.append(ofs); Z.append(len(m)); ofs += len(m)
    O += [0] * (16 - len(O)); Z += [0] * (16 - len(Z))
    with open(path, 'wb') as f:
        f.write(struct.pack('<4sIBBBBII', b'BLP2', 1, 1, 0, 8, 1, w, h) + struct.pack('<16I16I', *O, *Z))
        f.write(b''.join(struct.pack('4B', p[i * 3 + 2], p[i * 3 + 1], p[i * 3], 255) for i in range(256)) + b''.join(mips))

# group, name, shape, pattern, main, second, markings, (length, thickness, height, depth, tilt, floppiness: 0-255), text
PRESETS = [
    ('Cats', 'Snow leopard', 0, 4, 0xCEC8BE, 0xEEEBE4, 0x343032, None, 'Long, thick and warm enough to use as a blanket. Smoky rosettes turn into rings towards a dark tip.'),
    ('Cats', 'Black panther', 0, 0, 0x26242A, 0x3A3740, 0x101014, (124, 96, 128, 128, 128, 128), 'Sleek and black as a moonless night in Stranglethorn.'),
    ('Cats', 'Tiger', 0, 3, 0xD0782A, 0xF2E2C8, 0x1E1612, (124, 100, 128, 128, 128, 128), 'Bold stripes and a slow, confident swing.'),
    ('Cats', 'House cat', 1, 3, 0x8E7F6C, 0xCFC3AE, 0x3A3028, None, 'Curls up at the tip whenever dinner is near.'),
    ('Cats', 'Calico', 1, 7, 0xF2EEE8, 0xC8783A, 0x2E2826, None, 'No two are ever quite the same.'),
    ('Dogs', 'Red fox', 2, 2, 0xC8602A, 0xF4EEE4, 0x2A1C14, None, 'A full, soft brush with a white tip. Popular with the clever and the mischievous.'),
    ('Dogs', 'Arctic fox', 2, 0, 0xF0F0F4, 0xFFFFFF, 0xB8BCC8, (108, 138, 128, 128, 128, 128), 'A cloud of white fur, made for Winterspring.'),
    ('Dogs', 'Grey wolf', 3, 1, 0x77736C, 0xC9C2B6, 0x2E2C2A, None, 'Thick and straight, carried low until the hunt begins.'),
    ('Dogs', 'Loona', 3, 2, 0xB4B2BE, 0xF6F5FA, 0x55535F, (160, 178, 128, 128, 140, 160), 'Big, bushy, silver and white. Will pretend not to be wagging it.'),
    ('Dogs', 'Husky', 4, 1, 0x4A4C54, 0xF2F0EC, 0x222226, None, 'Curls proudly over the back. Comes with opinions.'),
    ('Critters', 'Squirrel', 5, 1, 0x9A5A32, 0xE6CDB0, 0x3A2418, None, 'Nearly as big as the rest of the squirrel, and twice as fluffy.'),
    ('Critters', 'Red panda', 2, 5, 0xB4532A, 0xE0A060, 0x6E2E1A, (128, 108, 128, 128, 128, 128), 'Soft rust and amber rings.'),
    ('Critters', 'Raccoon', 3, 5, 0x8C8880, 0xB8B2A6, 0x2A2828, (134, 112, 128, 128, 128, 128), 'The mark of someone who has been in your bags.'),
    ('Critters', 'Skunk', 5, 6, 0x1C1A1E, 0xF4F2EE, 0x000000, (108, 120, 128, 128, 128, 128), 'One bold white stripe. People tend to give you space.'),
    ('Critters', 'Rat', 6, 0, 0xD9A39A, 0xE8BDB4, 0x8A5A54, None, 'Long, bare and surprisingly expressive.'),
    ('Others', 'Raptor', 7, 3, 0x4E7A46, 0xC9C98A, 0x26381F, None, 'Heavy at the hip and quick at the tip.'),
    ('Others', 'Lava lizard', 7, 5, 0x8E2A18, 0xF0A030, 0x2A0E0A, None, 'Banded in ember colours. Warm to the touch.'),
    ('Others', 'Bunny', 8, 0, 0xF2EEE8, 0xFFFFFF, 0xC8C0B8, None, 'A perfect little puff.'),
    ('Others', 'Deer', 9, 1, 0x9C6A40, 0xF6F0E6, 0x4A3020, None, 'Short, neat, and white underneath.'),
    ('Others', 'Tauren', 6, 2, 0x7A5638, 0x2E2018, 0x2E2018, (128, 190, 128, 128, 128, 128), 'A rope with a dark tuft, for those who were not born with one.'),
    # (then: 1 = only in combat, and the only character who can have it)
    ('Others', 'Chimera', 10, 8, 0xEBDDAA, 0xA8323A, 0xF2F6FF, (128, 128, 128, 128, 128, 70), 'It grew from the thread of Maexxna wound around her spine in Scholomance. It only comes out to fight.', 1, 'Notivy'),
]
DEFAULTS = {'Lunyssa': 'Loona', 'Alori': 'Red fox', 'Notivy': 'Chimera'}    # until they choose something themselves

def code(p):
    return 'T1:%X%X%06X%06X%06X' % p[2:7] + '%02X%02X%02X%02X%02X%02X' % (p[7] or (116, 116, 128, 128, 128, 128)) + '1' + '%d' % (p[9] if len(p) > 9 else 0)

_coat = []
def COAT():
    if not _coat: _coat.append(pattern_bytes('Coat'))
    return _coat[0]

def icon(p, path):
    use(SHAPES[p[2]]); V, F = mesh(); tex = colour(pattern_bytes(PATTERNS[p[3]]), *p[4:7], None if p[3] == 8 else COAT()[..., 2 if p[2] in (6, 7) else 1]); f = 1 + ((p[7] or [116] * 2)[1] - 116) / 255
    c = np.array([v[0] for v in V]); size = max(np.ptp(c[:, 0]), np.ptp(c[:, 2])) + .04; mid = (c.min(0) + c.max(0)) / 2
    V = [((v[0] - mid) / size, *v[1:]) for v in V]; tmp = os.path.join(os.path.dirname(path), '_icon.png'); preview(tmp, V, F, tex, 256)
    im = np.asarray(Image.open(tmp).convert('RGB').crop((0, 0, 256, 256))).astype(float); bg = (im == 92).all(-1); os.remove(tmp)
    y, x = np.mgrid[0:256, 0:256]; d = np.hypot(x - 128, y - 128) / 181; back = np.stack([70 - 52 * d, 58 - 42 * d, 84 - 56 * d], -1); im[bg] = back[bg]
    im[:8] = im[-8:] = 18; im[:, :8] = im[:, -8:] = 18
    img = np.asarray(Image.fromarray(im.astype(np.uint8)).resize((64, 64), Image.Resampling.LANCZOS)); write_blp(path, img); return img

if __name__ == '__main__':
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    fast = '--fast' in sys.argv; args = [a for a in sys.argv[1:] if a != '--fast']; out = args[0] if args else os.path.join(root, 'build', 'data'); os.makedirs(out, exist_ok=True)
    masks = [pattern_bytes(n) for n in PATTERNS + ['Arcs', 'Coat']]; open(os.path.join(out, 'coats.bin'), 'wb').write(b''.join(m.tobytes() for m in masks))
    demo = [(4, 0xCEC8BE, 0xEEEBE4, 0x343032), (3, 0xC87A33, 0xF0E0C8, 0x2A1C14), (2, 0xC8602A, 0xF4EEE4, 0x2A1C14), (1, 0x77736C, 0xC9C2B6, 0x2E2C2A), (2, 0x4A4642, 0xEDE8E0, 0x222222),
            (0, 0x9A5A32, 0xE6CDB0, 0x3A2418), (0, 0xD9A39A, 0xE8BDB4, 0x8A5A54), (3, 0x4E7A46, 0xC9C98A, 0x26381F), (7, 0xF2EEE8, 0xB98A60, 0x3A3230), (6, 0x242226, 0xF0EEEA, 0x000000), (8, 0xEBDDAA, 0xA8323A, 0xF2F6FF)]
    tiles = []; hair = lambda sh, pt: None if pt == 8 else masks[-1][..., 2 if sh in ('Rat', 'Lizard') else 1]
    for sh, (pt, *cols) in zip(SHAPES, demo):
        use(sh); tmp = os.path.join(root, 'build', 'shape.png'); counts = []
        for LOW in (False, True):
            V, F, extra = write_m2(os.path.join(out, 'Tail_%s%s.m2' % ('LP_' if LOW else 'HD_', sh[0])), 'OwOTail' + sh[0]); counts.append(len(F) + (len(extra[1]) if extra else 0))
            if fast: continue
            preview(tmp, V, F, colour(masks[pt], *cols, hair(sh[0], pt)), 300); tiles.append(Image.open(tmp).convert('RGB').crop((0, 0, 300, 300)))
        print('%-9s %4d triangles, HD %d' % (sh[0], counts[1], counts[0]))
    if fast: sys.exit()
    LOW = False     # the icons are small pictures: they use the smooth ones
    sheet = Image.new('RGB', (1800, 1200 + 256))
    for i, t in enumerate(tiles): sheet.paste(t, (i % 6 * 300, i // 6 * 300))
    for i, m in enumerate(masks[:-2]): sheet.paste(Image.fromarray(colour(m, 0xC87A33, 0xF4EEE4, 0x2A1C14)), (i * 150, 1200))
    sheet.save(os.path.join(root, 'build', 'preview.png')); print(len(SHAPES), 'shapes', len(PATTERNS), 'patterns')
    os.makedirs(os.path.join(out, 'icons'), exist_ok=True); strip = Image.new('RGB', (64 * 10, 192)); lua = []
    for i, p in enumerate(PRESETS):
        name = p[1].replace(' ', ''); strip.paste(Image.fromarray(icon(p, os.path.join(out, 'icons', name + '.blp'))), (i % 10 * 64, i // 10 * 64))
        lua.append('  {group = "%s", name = "%s", %scode = "%s", icon = "Interface\\\\AddOns\\\\OwOTails\\\\icons\\\\%s", text = "%s"},' % (p[0], p[1], 'owner = "%s", ' % p[10] if len(p) > 10 else '', code(p), name, p[8]))
    strip.save(os.path.join(root, 'build', 'icons.png')); by = {p[1]: code(p) for p in PRESETS}
    with open(os.path.join(root, 'src', 'ui', 'presets.lua'), 'w', newline='\n') as f:
        f.write('-- Made by tools/make_tail.py: edit PRESETS there.\nOwOTailsPresets = {\n' + '\n'.join(lua) + '\n}\nOwOTailsDefaults = {%s}\n' % ', '.join('%s = "%s"' % (k, by[v]) for k, v in DEFAULTS.items()))
