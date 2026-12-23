"""Runs the in-game tester on the test character: every race and gender with a tail through every animation, with a
clip, a still per animation and a pass/fail table. The client must be running, logged in as Testhum.
  python tests/ingame.py [presets | <look code> | 1]        about a minute; writes build/ingame/report.txt all.mp4 and *.png
"""
import os, re, subprocess, sys, time
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); out = os.path.join(root, 'build', 'ingame'); os.makedirs(out, exist_ok=True)
SEND = 'F:/Games/RavenCraft/Interface/AddOns/!TestHarness/tools/Send-Command.ps1'
pids = re.findall(r'(?im)^wow\.exe\s+(\d+)', subprocess.run(['tasklist'], capture_output=True, text=True).stdout); T = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '.scratch', 'testpid')
if os.path.exists(T): pids = [p for p in pids if p == open(T).read().strip()]   # other clients are not ours
if len(pids) != 1: sys.exit(f'need exactly one client, found {pids}')
def ev(lua):
    r = subprocess.run(['powershell', '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', SEND, 'eval', '-Character', 'Testhum', '-ProcessId', pids[0], '-Body', lua], capture_output=True, text=True).stdout
    m = re.search(r'=> (.*?)\r?\nEND', r, re.S); return m.group(1).strip('"') if m else r
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from capture import Window
want = open(os.path.join(root, 'build', 'build_id.txt')).read().strip(); have = ev('return OwOTailBuild and OwOTailBuild()')
if have != want: sys.exit(f'the client runs build {have}, not {want}: deploy and restart it first')
print('build', have)
code = sys.argv[1] if len(sys.argv) > 1 else '1'
# limits, in yards on a body of normal size: tail through the body, tip jumps, root off the body, below the ground
# clip: how deep the body (not the arms) reaches into the tail (0 = its surface, 1 = its middle), counted when it
# happens in 4 of 10 measurements
LIMIT = {'clip': .75, 'jerk': .35, 'gap': .12, 'ground': -.03}
FILES = {'HighElf': 'BloodElf', 'Undead': 'Scourge'}
ev(f"OwOTailTest.still = nil OwOTailTest.Open('{code}') return 1"); time.sleep(11)
for _ in range(20):
    if ev("return OwOTailTest.ready and 'yes' or 'no'") == 'yes': break
    time.sleep(1)
win = Window(int(pids[0])); n = int(ev('return table.getn(OwOTailTest.anims)'))
ev('OwOTailTest.Auto() return 1'); win.clip(os.path.join(out, 'all.mp4'), n * 2.5 + .5, 15, None, 1920)
stats = ev("return (string.gsub(OwOTailTest.log or '', '%c', ' ## '))"); rows, bad, missing = [], 0, []
for line in filter(None, stats.split(' ## ')):
    who, anim, rest = [x.strip() for x in line.split(' | ')]; v = {k: float(x) for k, x in re.findall(r'(\w+)=(-?[\d.]+)', rest)}
    why = ['no tail'] if 'clip' not in v else [k for k in LIMIT if (v[k] < LIMIT[k] if k == 'ground' else v[k] > LIMIT[k])]
    sex = 'Female' if who.endswith('Female') else 'Male'; race = who[:-len(sex)]
    if not re.search(re.escape(FILES.get(race, race) + sex) + r'\b', rest): why.append('wrong body')
    if v.get('checks') and v['clipped'] / v['checks'] < .4 and 'clip' in why: why.remove('clip')     # a moment's touch
    if v.get('missing'): why = []; missing.append(f'{anim}: {who}')
    if v and v.get('frames', 0) < 10: why.append('not animated')
    bad += bool(why); rows.append((anim, who, v, why))
if len(rows) != n * 20: bad += 1; print(f'expected {n * 20} results')
for i in range(n):   # a still of each animation
    subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-ss', f'{i * 2.5 + 2.2:.1f}', '-i', os.path.join(out, 'all.mp4'), '-frames:v', '1', os.path.join(out, f'anim{i + 1:02d}.png')])
info = ev('return OwOTailInfo()'); ev('OwOTailsTester:Hide() return 1')
with open(os.path.join(out, 'report.txt'), 'w') as f:
    for a, w, v, why in rows: f.write(f"{'FAIL' if why else 'ok  '} {a:15} {w:15} " + ' '.join(f'{k}={x:g}' for k, x in v.items()) + ('  <- ' + ', '.join(why) if why else '') + '\n')
    f.write(info + '\n')
print(f'{len(rows)} checks, {bad} failed; {info}')
if missing: print('  not in the model (skipped):', ', '.join(missing))
for a, w, v, why in rows:
    if why: print(f'  {a}: {w}: ' + ', '.join(f'{k}={v.get(k, "")}' for k in why))
sys.exit(bool(bad))
