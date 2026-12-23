"""Builds the tails: one version 256 M2 (1.12 client) per shape, and the fur patterns. Everything is generated, no
game art.

  python tools/make_tail.py [outdir]        default build/assets

Model space: root at the origin, pointing backwards (-x), z up, about 1 yard along the curve at size 1.
Bone 0 is the root; bones 1..10 form one chain. The idle sway runs on a global sequence, so it loops whatever
animation the client asks for. The texture slot is type 2 (object skin); the DLL fills it.

patterns.bin: for each pattern 128 x 256 pixels of 3 bytes: how much second colour, how much marking colour, and
light or dark (128 = as is). The DLL mixes them with the owner's three colours.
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

def mesh():
    V = []; F = []
    # rings are closer together at the tip, where the outline is round
    S = [i / (RINGS - 1) for i in range(RINGS)]; S = [s if s < .8 else .8 + .2 * math.sin((s - .8) / .2 * math.pi / 2) for s in S]
    for ri, s in enumerate(S):
        p, t = at(s); side = np.array([0, 1., 0]); up = np.cross(t, side); up /= np.linalg.norm(up)     # stays the same side of the tail however it curls
        r = radius(s); ds = 1e-3; slope = (radius(min(1, s + ds)) - radius(max(0, s - ds))) / (2 * ds) / SHAPE[1]
        for k in range(SIDES + 1):
            a = 2 * math.pi * k / SIDES - math.pi / 2      # k = 0 is the underside (the texture seam)
            j = k % SIDES
            fluff = 1 + (.05 * math.sin(j * 2.4 + ri * 1.7) + .04 * math.sin(j * 4.1 - ri * 2.3)) * min(1, s * 6) * SHAPE[4]
            d = side * math.cos(a) + up * math.sin(a)
            n = d - t * slope; n /= np.linalg.norm(n)
            V.append((p + d * r * fluff, n, (k / SIDES, s), s))
    W = SIDES + 1
    for ri in range(RINGS - 1):
        for k in range(SIDES):
            a, b, c, d = ri * W + k, ri * W + k + 1, (ri + 1) * W + k, (ri + 1) * W + k + 1
            F += [(a, c, b), (b, c, d)]
    # make every face point outwards
    out = []
    for f in F:
        q = [V[i][0] for i in f]; n = np.cross(q[1] - q[0], q[2] - q[0])
        out.append(f if np.dot(n, sum(V[i][1] for i in f)) > 0 else (f[0], f[2], f[1]))
    return V, out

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
    V, F = mesh(); o = Out(); nb = BONES + 1
    pos = np.array([v[0] for v in V]); lo, hi = pos.min(0) - .5, pos.max(0) + .5   # room for the sway
    o.b[0:4] = b'MD20'; struct.pack_into('<I', o.b, 4, 256)
    o.ref(0x08, len(name) + 1, name.encode() + b'\0')
    o.ref(0x14, 1, struct.pack('<I', SWAY_MS))
    o.ref(0x1C, 1, struct.pack('<HHIIfIHHIIII7fhH', 0, 0, 0, 333333, 0., 0, 32767, 0, 0, 0, 150, 0, *lo, *hi, 1.5, -1, 0))
    o.ref(0x24, 1, struct.pack('<h', 0))
    o.ref(0x2C, 203, b''.join(struct.pack('<hh', 0, 0) for _ in range(203)))
    # tracks first, then the bone records that point at them
    K = 17; times = [round(SWAY_MS * i / (K - 1)) for i in range(K)]; tofs = o.add(struct.pack('<%dI' % K, *times))
    none = struct.pack('<Hh6I', 0, -1, 0, 0, 0, 0, 0, 0); bones = b''
    for i in range(nb):
        rot = none
        if i:
            f = i / BONES; q = b''
            for t in times:
                w = 2 * math.pi * t / SWAY_MS
                yaw = math.radians(1.2 + 3.0 * f) * math.sin(w - 2.6 * f); tilt = math.radians(.5 + 1.3 * f) * math.sin(2 * w - 2.0 * f)
                cz, sz, cy, sy = math.cos(yaw / 2), math.sin(yaw / 2), math.cos(tilt / 2), math.sin(tilt / 2)
                q += struct.pack('<4f', -sz * sy, cz * sy, sz * cy, cz * cy)
            rot = struct.pack('<Hh6I', 1, 0, 0, 0, K, tofs, K, o.add(q))
        pv = at((i - 1) / BONES)[0] if i else np.zeros(3)
        bones += struct.pack('<iIhH', -1, 0x200 if i else 0, i - 1, 0) + none + rot + none + struct.pack('<3f', *pv)
    o.ref(0x34, nb, bones)
    o.ref(0x3C, 1, struct.pack('<h', -1))
    vb = b''; props = b''
    for p, n, uv, s in V:
        w, b = weights(s); vb += struct.pack('<3f4B4B3f2f2f', *p, *w, *b, *n, *uv, 0, 0); props += struct.pack('<4B', *b)
    o.ref(0x44, len(V), vb)
    vl = o.add(struct.pack('<%dH' % len(V), *range(len(V)))); tr = o.add(struct.pack('<%dH' % (3 * len(F)), *[i for f in F for i in f]))
    pr = o.add(props); views = b''; c = pos.mean(0)
    for v, lod in enumerate((256, 75, 53, 21)):
        sm = o.add(struct.pack('<10H3f', 0, 0, 0, len(V), 0, 3 * len(F), nb, v * nb, 2, 0, *c))
        tu = o.add(struct.pack('<BbHHHhHHHHHH', 16, 0, 0, 0, 0, -1, 0, 0, 1, 0, 0, 0))
        views += struct.pack('<11I', len(V), vl, 3 * len(F), tr, len(V), pr, 1, sm, 1, tu, lod)
    o.ref(0x4C, 4, views)
    o.ref(0x5C, 1, struct.pack('<4I', 2, 0, 1, o.add(b'\0')))
    o.ref(0x64, 1, struct.pack('<Hh6I', 0, -1, 0, 0, 1, o.add(struct.pack('<I', 0)), 1, o.add(struct.pack('<h', 32767))))
    o.ref(0x7C, 3, struct.pack('<3h', -1, -1, 0))
    o.ref(0x84, 1, struct.pack('<HH', 0, 0))
    o.ref(0x8C, 4 * nb, struct.pack('<%dH' % nb, *range(nb)) * 4)
    for h, val in ((0x94, 0), (0x9C, 0), (0xA4, 0), (0xAC, -1)): o.ref(h, 1, struct.pack('<h', val))
    struct.pack_into('<7f', o.b, 0xB4, *lo, *hi, 1.5)
    open(path, 'wb').write(o.b)
    return V, F

# ------------------------------------------------------------------------------------------------ fur
def noise(rng, h, w, cy, cx):
    """Smooth noise that wraps sideways."""
    g = rng.random((cy + 1, cx)); g = np.hstack([g, g[:, :1]])
    y = np.linspace(0, cy, h, endpoint=False); x = np.linspace(0, cx, w, endpoint=False)
    yi, xi = y.astype(int), x.astype(int); fy, fx = (y - yi)[:, None], (x - xi)[None]; fy, fx = fy * fy * (3 - 2 * fy), fx * fx * (3 - 2 * fx)
    return (g[yi][:, xi] * (1 - fy) + g[yi + 1][:, xi] * fy) * (1 - fx) + (g[yi][:, xi + 1] * (1 - fy) + g[yi + 1][:, xi + 1] * fy) * fx

W, H = 128, 256
PATTERNS = ['Plain', 'Belly', 'Tipped', 'Striped', 'Rosettes', 'Ringed', 'BackStripe', 'Patches']   # order = number in a code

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
        ink = np.maximum(ink, step(S + warp - .945, .02))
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
        ink = np.maximum(ink, step(S + warp - .935, .02))
    if name == 'Ringed':
        band = np.sin(2 * np.pi * (S * 6.5 + warp * 5) - .6); ink = step(band - .1, .25) * step(S - .06, .02); ink = np.maximum(ink, step(S + warp - .93, .02)); second = .5 * belly
    if name == 'BackStripe': second = step(-c - .55 + rag * 3, .35)
    if name == 'Patches':
        a = noise(rng, h, w, 7, 3); b = noise(rng, h, w, 6, 3); second = step(a - .56 + rag * .4, .05); ink = step(b - .62 + rag * .4, .05)
    hair = (noise(rng, h, w, 60, 128) - .5) * .17 + (noise(rng, h, w, 26, 64) - .5) * .12 + (noise(rng, h, w, 9, 5) - .5) * .07
    return np.clip(second, 0, 1), np.clip(ink, 0, 1) * .95, np.clip(shade + hair, 0, 1.99)

def pattern_bytes(name):
    m = np.stack([np.round(x * k) for x, k in zip(pattern(name), (255, 255, 128))], -1)
    return m.reshape(H, 2, W, 2, 3).mean((1, 3)).round().astype(np.uint8)

def colour(m, main, second, mark):
    """The same mix as the DLL's."""
    m = m.astype(float); a, k, sh = m[..., :1] / 255, m[..., 1:2] / 255, m[..., 2:] / 128; f = lambda x: np.array([x >> 16, x >> 8 & 255, x & 255], float)
    c = (f(main) * (1 - a) + f(second) * a) * (1 - k) + f(mark) * k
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
]
DEFAULTS = {'Lunyssa': 'Loona', 'Alori': 'Red fox'}    # until they choose something themselves

def code(p):
    return 'T1:%X%X%06X%06X%06X' % p[2:7] + '%02X%02X%02X%02X%02X%02X' % (p[7] or (116, 116, 128, 128, 128, 128)) + '1'

def icon(p, path):
    use(SHAPES[p[2]]); V, F = mesh(); tex = colour(pattern_bytes(PATTERNS[p[3]]), *p[4:7]); f = 1 + ((p[7] or [116] * 2)[1] - 116) / 255
    c = np.array([v[0] for v in V]); size = max(np.ptp(c[:, 0]), np.ptp(c[:, 2])) + .04; mid = (c.min(0) + c.max(0)) / 2
    V = [((v[0] - mid) / size, *v[1:]) for v in V]; tmp = os.path.join(os.path.dirname(path), '_icon.png'); preview(tmp, V, F, tex, 256)
    im = np.asarray(Image.open(tmp).convert('RGB').crop((0, 0, 256, 256))).astype(float); bg = (im == 92).all(-1); os.remove(tmp)
    y, x = np.mgrid[0:256, 0:256]; d = np.hypot(x - 128, y - 128) / 181; back = np.stack([70 - 52 * d, 58 - 42 * d, 84 - 56 * d], -1); im[bg] = back[bg]
    im[:8] = im[-8:] = 18; im[:, :8] = im[:, -8:] = 18
    img = np.asarray(Image.fromarray(im.astype(np.uint8)).resize((64, 64), Image.Resampling.LANCZOS)); write_blp(path, img); return img

if __name__ == '__main__':
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(root, 'build', 'data'); os.makedirs(out, exist_ok=True)
    masks = [pattern_bytes(n) for n in PATTERNS]; open(os.path.join(out, 'patterns.bin'), 'wb').write(b''.join(m.tobytes() for m in masks))
    demo = [(4, 0xCEC8BE, 0xEEEBE4, 0x343032), (3, 0xC87A33, 0xF0E0C8, 0x2A1C14), (2, 0xC8602A, 0xF4EEE4, 0x2A1C14), (1, 0x77736C, 0xC9C2B6, 0x2E2C2A), (2, 0x4A4642, 0xEDE8E0, 0x222222),
            (0, 0x9A5A32, 0xE6CDB0, 0x3A2418), (0, 0xD9A39A, 0xE8BDB4, 0x8A5A54), (3, 0x4E7A46, 0xC9C98A, 0x26381F), (7, 0xF2EEE8, 0xB98A60, 0x3A3230), (6, 0x242226, 0xF0EEEA, 0x000000)]
    tiles = []
    for sh, (pt, *cols) in zip(SHAPES, demo):
        use(sh); V, F = write_m2(os.path.join(out, 'Tail_%s.m2' % sh[0]), 'OwOTail' + sh[0])
        tmp = os.path.join(root, 'build', 'shape.png'); preview(tmp, V, F, colour(masks[pt], *cols), 300); tiles.append(Image.open(tmp).convert('RGB').crop((0, 0, 300, 300)))
    sheet = Image.new('RGB', (1500, 600 + 256))
    for i, t in enumerate(tiles): sheet.paste(t, (i % 5 * 300, i // 5 * 300))
    for i, m in enumerate(masks): sheet.paste(Image.fromarray(colour(m, 0xC87A33, 0xF4EEE4, 0x2A1C14)), (i * 150, 600))
    sheet.save(os.path.join(root, 'build', 'preview.png')); print(len(SHAPES), 'shapes', len(PATTERNS), 'patterns')
    os.makedirs(os.path.join(out, 'icons'), exist_ok=True); strip = Image.new('RGB', (64 * 10, 128)); lua = []
    for i, p in enumerate(PRESETS):
        name = p[1].replace(' ', ''); strip.paste(Image.fromarray(icon(p, os.path.join(out, 'icons', name + '.blp'))), (i % 10 * 64, i // 10 * 64))
        lua.append('  {group = "%s", name = "%s", code = "%s", icon = "Interface\\\\AddOns\\\\OwOTails\\\\icons\\\\%s", text = "%s"},' % (p[0], p[1], code(p), name, p[8]))
    strip.save(os.path.join(root, 'build', 'icons.png')); by = {p[1]: code(p) for p in PRESETS}
    with open(os.path.join(root, 'src', 'ui', 'presets.lua'), 'w', newline='\n') as f:
        f.write('-- Made by tools/make_tail.py: edit PRESETS there.\nOwOTailsPresets = {\n' + '\n'.join(lua) + '\n}\nOwOTailsDefaults = {%s}\n' % ', '.join('%s = "%s"' % (k, by[v]) for k, v in DEFAULTS.items()))
