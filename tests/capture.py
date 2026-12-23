"""Pictures and clips of the test client's window, also while other windows cover it (it must not be minimized).
  python tests/capture.py <out.png>                              one picture
  python tests/capture.py <out.mp4|out.gif> [seconds] [fps] [x,y,w,h] [width]   a clip, cropped to client pixels, scaled to width
"""
import ctypes, os, re, subprocess, sys, time
from ctypes import wintypes as wt
U, G = ctypes.windll.user32, ctypes.windll.gdi32
for f in (U.GetDC, G.CreateCompatibleDC, G.CreateCompatibleBitmap, G.SelectObject): f.restype = ctypes.c_void_p
G.CreateCompatibleBitmap.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int]; G.CreateCompatibleDC.argtypes = [ctypes.c_void_p]
G.SelectObject.argtypes = [ctypes.c_void_p] * 2; U.PrintWindow.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint]
G.GetDIBits.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint, ctypes.c_uint, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint]
U.SetProcessDPIAware()

class Window:
    def __init__(s, pid=None):
        if pid is None:
            pids = [int(p) for p in re.findall(r'(?im)^wow\.exe\s+(\d+)', subprocess.run(['tasklist'], capture_output=True, text=True).stdout)]
            t = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '.scratch', 'testpid')
            if os.path.exists(t): pids = [p for p in pids if p == int(open(t).read())]   # other clients are not ours
            if len(pids) != 1: sys.exit(f'need exactly one client, found {pids}')
            pid = pids[0]
        found = []
        @ctypes.WINFUNCTYPE(ctypes.c_bool, ctypes.c_void_p, ctypes.c_void_p)
        def each(h, _):
            p = wt.DWORD(); U.GetWindowThreadProcessId(ctypes.c_void_p(h), ctypes.byref(p))
            if p.value == pid and U.IsWindowVisible(ctypes.c_void_p(h)):
                r = wt.RECT(); U.GetClientRect(ctypes.c_void_p(h), ctypes.byref(r)); found.append((r.right * r.bottom, h, r.right, r.bottom))
            return True
        U.EnumWindows(each, None)
        if not found: sys.exit('no window')
        _, s.h, s.w, s.ht = max(found)
        dc = U.GetDC(None); s.mem = G.CreateCompatibleDC(dc); s.bmp = G.CreateCompatibleBitmap(dc, s.w, s.ht); G.SelectObject(s.mem, s.bmp)
        s.head = (ctypes.c_uint32 * 10)(40, s.w, (-s.ht) & 0xFFFFFFFF, 1 | 32 << 16); s.buf = ctypes.create_string_buffer(s.w * s.ht * 4)
    def grab(s):
        """BGRA bytes of the client area."""
        if not U.PrintWindow(s.h, s.mem, 3): raise OSError('PrintWindow failed')   # client area, as composed by Windows
        G.GetDIBits(s.mem, s.bmp, 0, s.ht, s.buf, s.head, 0); return s.buf.raw
    def still(s, path):
        from PIL import Image
        Image.frombuffer('RGB', (s.w, s.ht), s.grab(), 'raw', 'BGRX', 0, 1).save(path)
    def clip(s, path, sec=3, fps=20, crop=None, width=None):
        vf = ([f'crop={crop[2]}:{crop[3]}:{crop[0]}:{crop[1]}'] if crop else []) + ([f'scale={width}:-2:flags=lanczos'] if width else [])
        gif = path.endswith('.gif'); out = ['-c:v', 'libx264', '-crf', '20', '-pix_fmt', 'yuv420p']
        if gif: vf.append('split[a][b];[a]palettegen[p];[b][p]paletteuse=dither=bayer'); out = []
        p = subprocess.Popen(['ffmpeg', '-y', '-loglevel', 'error', '-f', 'rawvideo', '-pix_fmt', 'bgr0', '-s', f'{s.w}x{s.ht}', '-r', str(fps), '-i', '-'] + (['-vf', ','.join(vf)] if vf else []) + out + [path], stdin=subprocess.PIPE)
        t0 = time.perf_counter(); n = int(sec * fps); late = 0
        for i in range(n):
            wait = t0 + i / fps - time.perf_counter()
            if wait > 0: time.sleep(wait)
            if wait < -1 / fps and i: late += 1        # behind: repeat the last frame, so the clip keeps real time
            else: last = s.grab()
            p.stdin.write(last)
        p.stdin.close(); p.wait(); return late

if __name__ == '__main__':
    a = sys.argv[1:]; w = Window()
    if a[0].endswith('.png'): w.still(a[0]); print('ok', w.w, w.ht)
    else:
        crop = [int(x) for x in a[3].split(',')] if len(a) > 3 and a[3] != '-' else None
        print('ok, late frames:', w.clip(a[0], float(a[1]) if len(a) > 1 else 3, int(a[2]) if len(a) > 2 else 20, crop, int(a[4]) if len(a) > 4 else None))
