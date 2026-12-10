"""Drive the game interactively for menu work (Windows): start it, press pad
buttons through the framework's live pad script (RECOMP_PAD_LIVE), capture
the window, stop it. State lives in the evidence directory.

    python tools/menu_probe/drive.py start <private/test_evidence/DIR> [--fixture] [-- extra launcher args]
    python tools/menu_probe/drive.py press <DIR> a [down:150 ...]   (RECOMP_PAD_LIVE syntax)
    python tools/menu_probe/drive.py shot <DIR> <name>               -> DIR/<name>.png
    python tools/menu_probe/drive.py log <DIR> [pattern]
    python tools/menu_probe/drive.py stop <DIR>

Saves start from the checkpoint fixture copy (--fixture) or empty; the window
is scale 1 (never fullscreen). Settings come from play_native.py --check.
"""
from pathlib import Path
import json, os, re, shutil, subprocess, sys, time

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools/uncensor_candidate')]


def start(ev, args):
    import runtime_check
    fixture = '--fixture' in args
    extra = args[args.index('--') + 1:] if '--' in args else []
    ev.mkdir(parents=True, exist_ok=True)
    settings = json.loads(subprocess.run([sys.executable, 'scripts/play_native.py', '--check', *extra], cwd=ROOT,
                                         capture_output=True, text=True, check=True).stdout)['settings']
    env = {k: v for k, v in os.environ.items() if not k.startswith(('RECOMP_', 'PUNISHER_'))}
    env.update(settings)
    saves = ev / 'saves'
    if saves.exists():
        shutil.rmtree(saves)
    if fixture:
        shutil.copytree(runtime_check.FIXTURE, saves)
    else:
        saves.mkdir()
    (ev / 'pad.txt').write_text('')
    if not (ev / 'settings.ini').exists():
        # The launcher's own choice, so the run and its settings file agree.
        (ev / 'settings.ini').write_text(f"render_scale={settings.get('PUNISHER_RENDER_SCALE', '1')}\n")
    env.update(PUNISHER_SAVE_DIR=str(saves), RECOMP_FB_WINDOW_SCALE='1', RECOMP_WINDOW_SCALE='1',
               RECOMP_PAD_LIVE=str(ev / 'pad.txt'), PUNISHER_SETTINGS=str(ev / 'settings.ini'),
               PUNISHER_CRASH_DUMP=str(ev / 'crash.dmp'))
    env.update(json.loads(os.environ.get('DRIVE_ENV', '{}')))
    exe = Path(os.environ.get('DRIVE_EXE', ROOT / 'build/native/RelWithDebInfo/punisher_probe.exe'))
    log = (ev / 'game.log').open('w')
    p = subprocess.Popen([str(exe)], cwd=ROOT, env=env, stdout=log, stderr=subprocess.STDOUT,
                         creationflags=0x00000008 | 0x00000200)  # DETACHED_PROCESS | NEW_PROCESS_GROUP
    (ev / 'pid').write_text(str(p.pid))
    print('started', p.pid)


def press(ev, steps):
    with (ev / 'pad.txt').open('a') as f:
        for s in steps:
            f.write(s + '\n')
    hold = sum(int(s.split(':')[1]) if ':' in s else 100 for s in steps)
    time.sleep(hold / 1000 + 0.35 * len(steps) + 0.3)


def shot(ev, name):
    import fresh_boot_check as fb
    from PIL import Image
    h = fb.find_window(int((ev / 'pid').read_text()))
    if not h:
        sys.exit('no window')
    bmp = ev / f'{name}.bmp'
    fb.capture(h, bmp)
    Image.open(bmp).save(ev / f'{name}.png')
    bmp.unlink()
    print(ev / f'{name}.png')


class Guest:
    """Read the running game's guest memory (identity-mapped at its Xbox addresses)."""
    def __init__(self, pid):
        import ctypes
        self.k = ctypes.WinDLL('kernel32', use_last_error=True)
        self.k.OpenProcess.restype = ctypes.c_void_p
        self.h = self.k.OpenProcess(0x0010 | 0x0400 | 0x0020 | 0x0008, False, pid)
        self.ct = ctypes
        for self.off in (0, 0x10000):   # the log's "offset +N from Xbox base"
            if self.read(0x10000, 4) == b'XBEH':
                break
        else:
            raise SystemExit('guest memory not found')

    def read(self, addr, n):
        buf = self.ct.create_string_buffer(n)
        got = self.ct.c_size_t()
        ok = self.k.ReadProcessMemory(self.ct.c_void_p(self.h), self.ct.c_void_p(addr + self.off), buf, n, self.ct.byref(got))
        return buf.raw[:got.value] if ok else b''

    def write(self, addr, data):
        got = self.ct.c_size_t()
        return self.k.WriteProcessMemory(self.ct.c_void_p(self.h), self.ct.c_void_p(addr + self.off), data, len(data),
                                         self.ct.byref(got))

    def u32(self, addr):
        b = self.read(addr, 4)
        return int.from_bytes(b, 'little') if len(b) == 4 else 0

    def text(self, addr):
        if not 0x10000 <= addr < 0x4000000:
            return None
        b = self.read(addr, 80).split(b'\0')[0]
        return b.decode('latin1') if b and all(32 <= c < 127 or c > 159 for c in b) else None


def main():
    cmd, ev = sys.argv[1], Path(sys.argv[2]).resolve()
    assert ev.is_relative_to(ROOT / 'private/test_evidence'), ev
    rest = sys.argv[3:]
    if cmd == 'start':
        start(ev, rest)
    elif cmd == 'press':
        press(ev, rest)
    elif cmd == 'shot':
        shot(ev, rest[0])
    elif cmd == 'log':
        text = (ev / 'game.log').read_text(errors='replace').splitlines()
        pat = re.compile(rest[0]) if rest else None
        print('\n'.join([l for l in text if not pat or pat.search(l)][-40:]))
    elif cmd == 'mem':
        g = Guest(int((ev / 'pid').read_text()))
        addr, n = int(rest[0], 16), int(rest[1], 0) if len(rest) > 1 else 64
        data = g.read(addr, n)
        for i in range(0, n, 16):
            row = data[i:i + 16]
            print(f'{addr + i:08x}  {row.hex(" ")}  {"".join(chr(c) if 32 <= c < 127 else "." for c in row)}')
    elif cmd == 'str':   # follow char** / char*: str DIR addr [count] (u32 pointers at addr)
        g = Guest(int((ev / 'pid').read_text()))
        addr, n = int(rest[0], 16), int(rest[1], 0) if len(rest) > 1 else 1
        for i in range(n):
            p = g.u32(addr + 4 * i)
            print(f'{addr + 4 * i:08x} -> {p:08x} {g.text(p)!r}  -> {g.text(g.u32(p)) if 0x10000 <= p < 0x4000000 else ""!r}')
    elif cmd == 'poke':   # poke DIR addr value: one u32 (experiments only)
        g = Guest(int((ev / 'pid').read_text()))
        g.write(int(rest[0], 16), int(rest[1], 0).to_bytes(4, 'little'))
    elif cmd == 'stop':
        pid = int((ev / 'pid').read_text())
        subprocess.run(['taskkill', '/PID', str(pid), '/T', '/F'], capture_output=True)
        print('stopped', pid)


if __name__ == '__main__':
    main()
