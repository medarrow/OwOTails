"""Writes src/auto_table.h: the hair and skin colours of every race and sex, averaged from the game's own textures
(CharSections.dbc says which), and the presets an automatic tail can be. Run after make_tail.py changes PRESETS.
  python -I tools/make_auto.py [swatch.png]"""
import collections, functools, os, re, struct, sys
VS = 'F:/Games/RavenCraft/Interface/AddOns/.scratchpad/virtual-screenshot'
sys.path.insert(0, VS)
import vshot
from PIL import Image, ImageDraw
here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
files = vshot.Files()
RACES = {1: 'Human', 2: 'Orc', 3: 'Dwarf', 4: 'NightElf', 5: 'Scourge', 6: 'Tauren', 7: 'Gnome', 8: 'Troll', 9: 'Goblin', 10: 'BloodElf'}
SPECIES = {   # a draft for the guild to edit (D3 in the plan)
  'Human': ['Grey wolf', 'Red fox', 'House cat'], 'Dwarf': ['Raccoon', 'Skunk', 'Squirrel'],
  'NightElf': ['Black panther', 'Snow leopard', 'Deer'], 'Gnome': ['Squirrel', 'Rat', 'House cat'],
  'BloodElf': ['Red fox', 'House cat', 'Snow leopard'], 'Orc': ['Grey wolf', 'Husky', 'Snow leopard'],
  'Scourge': ['Rat', 'Grey wolf', 'House cat'], 'Troll': ['Raptor', 'Tiger', 'Snow leopard'],
  'Goblin': ['Rat', 'Red fox', 'Raccoon'], 'Tauren': ['Tauren']}

b = open(files.find('DBFilesClient\\CharSections.dbc'), 'rb').read()
_, rows, cols, size, _ = struct.unpack_from('<4s4I', b); st = b[20 + rows * size:]
name = lambda o: st[o:st.index(b'\0', o)].decode('latin1')
sect = collections.defaultdict(list)
for i in range(rows):
    v = struct.unpack_from('<10I', b, 20 + i * size)
    if v[3] in (0, 3): sect[v[1], v[2], v[3], v[5]].append((v[4], [name(x) for x in v[6:9]]))

@functools.lru_cache(None)
def colour(path):
    """The colour people see: the middle of the texture's brightness, without its dark gaps and highlights."""
    im = files.find(path)
    if im is None: return None
    im = Image.open(im).convert("RGBA")
    if im.getextrema()[3][1] == 0: im.putalpha(255)   # no alpha at all: it isn't used
    im.thumbnail((64, 64))
    px = sorted((p[:3] for p in im.get_flattened_data() if p[3] > 128 and max(p[:3]) > 12), key=sum)
    if len(px) < 40: return None
    px = px[len(px) * 45 // 100:len(px) * 90 // 100]
    return tuple(round(sum(p[k] for p in px) / len(px)) for k in range(3))

def table(race, sex, kind):
    out, missing = [], []
    n = 1 + max(c for r, s, k, c in sect if (r, s, k) == (race, sex, kind))
    for c in range(n):
        got = None
        for _, tex in sorted(sect.get((race, sex, kind, c), [])):
            for t in ([x for x in tex if '\\hair' in x.lower()] or [x for x in tex if 'scalp' in x.lower()]) if kind == 3 else tex[:1]:
                got = got or colour(t)
            if got: break
        if not got: missing.append(c)
        out.append(got)
    if missing: print('no texture:', RACES[race], 'mf'[sex], 'hair' if kind else 'skin', missing)
    return out

lua = open(here + '/src/ui/presets.lua', encoding='utf8').read()
code = dict(re.findall(r'name = "([^"]+)", (?:owner = "[^"]+", )?code = "([^"]+)"', lua))
h = ['// Made by tools/make_auto.py from the game\'s textures. Do not edit.', '#pragma once', '#include <cstdint>', 'namespace look {',
     'struct AutoBody { const char* model; int hairs, skins; uint32_t hair[24], skin[24]; const char* species[4]; };   // 0xFFFFFFFF: unknown',
     'constexpr AutoBody kAuto[] = {']
swatch = []
for r, race in RACES.items():
    for sex, s in enumerate(('Male', 'Female')):
        hair, skin = table(r, sex, 3), table(r, sex, 0)
        assert len(hair) <= 24 and len(skin) <= 24
        hx = lambda l: '{' + ', '.join('0x%02X%02X%02X' % c if c else '0xFFFFFFFF' for c in l) + '}'
        h.append('  {"%s%s", %d, %d, %s, %s, {%s}},' % (race, s, len(hair), len(skin), hx(hair), hx(skin), ', '.join('"%s"' % code[p] for p in SPECIES[race])))
        swatch.append((race + s, hair, skin))
h += ['};', '}  // namespace look', '']
open(here + '/src/auto_table.h', 'w', newline='\n').write('\n'.join(h))
if len(sys.argv) > 1:

    im = Image.new('RGB', (1160, len(swatch) * 24 + 4), (60, 60, 60)); d = ImageDraw.Draw(im)
    for y, (n, hair, skin) in enumerate(swatch):
        d.text((4, y * 24 + 8), n, fill='white')
        for x, l in ((120, hair), (600, skin)):
            for i, c in enumerate(l): d.rectangle((x + i * 22, y * 24 + 4, x + i * 22 + 19, y * 24 + 23), fill=c or (255, 0, 255))
    im.save(sys.argv[1])
print(len(swatch), 'bodies')
