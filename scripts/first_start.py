"""First start: build the game module from the player's disc when it is missing.

Shared by scripts/play_native.py and scripts/play_native_linux.py (Tenchu Z / Blitz model,
docs/RELEASE_MODEL_TENCHU.md). The runtime contains no game code; when the module or the
extracted disc is missing, the launcher asks for the disc image once and runs
scripts/make_module.py, which translates and compiles it with the bundled-or-downloaded Zig.

The disc image is found, in order: --iso, the path remembered from last time
(private/disc.json), the ISO in the project folder, then a file chooser (Windows dialog;
Linux zenity or kdialog) when a display is available.
"""
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REMEMBERED = ROOT / 'private/disc.json'
DEFAULT_ISO = ROOT / 'Punisher, The (USA).iso'


def _choose_file():
    title = 'Choose your The Punisher (USA) Xbox disc image (.iso)'
    if sys.platform == 'win32':
        # The Windows file dialog through PowerShell: the bundled Python has no tkinter.
        script = ('Add-Type -AssemblyName System.Windows.Forms;'
                  '$d = New-Object System.Windows.Forms.OpenFileDialog;'
                  f"$d.Title = '{title}';"
                  "$d.Filter = 'Disc image (*.iso)|*.iso|All files (*.*)|*.*';"
                  "if ($d.ShowDialog() -eq 'OK') { $d.FileName }")
        try:
            r = subprocess.run(['powershell.exe', '-NoProfile', '-STA', '-Command', script],
                               capture_output=True, text=True, timeout=3600)
        except (OSError, subprocess.TimeoutExpired):
            return None
        return Path(r.stdout.strip()) if r.stdout.strip() else None
    if not (os.environ.get('DISPLAY') or os.environ.get('WAYLAND_DISPLAY')):
        return None
    for cmd in (['zenity', '--file-selection', f'--title={title}', '--file-filter=*.iso'],
                ['kdialog', '--getopenfilename', str(Path.home()), '*.iso']):
        if shutil.which(cmd[0]):
            r = subprocess.run(cmd, capture_output=True, text=True)
            return Path(r.stdout.strip()) if r.returncode == 0 and r.stdout.strip() else None
    return None


def find_iso(given=None):
    if given:
        return Path(given).resolve()
    if REMEMBERED.is_file():
        p = Path(json.loads(REMEMBERED.read_text()).get('iso', ''))
        if p.is_file():
            return p
    if DEFAULT_ISO.is_file():
        return DEFAULT_ISO
    return _choose_file()


def ensure_game_module(module, iso_arg=None, check_only=False):
    """Make sure `module` and the extracted disc exist; build them if not.
    Returns True when the module was (re)built now."""
    extracted = ROOT / 'private/extracted/default.xbe'
    if module.is_file() and extracted.is_file():
        return False
    if check_only:
        raise SystemExit('The game module is not built yet: start the launcher without --check, '
                         'or run scripts/make_module.py --iso YOUR.iso')
    iso = find_iso(iso_arg)
    if not iso or not iso.is_file():
        raise SystemExit('First start: pass your disc image with --iso "PATH/Punisher, The (USA).iso"')
    REMEMBERED.parent.mkdir(parents=True, exist_ok=True)
    REMEMBERED.write_text(json.dumps({'iso': str(iso)}, indent=1))
    print(f'First start: building the game from {iso.name}. This takes a few minutes, once.', flush=True)
    r = subprocess.run([sys.executable, str(ROOT / 'scripts/make_module.py'), '--iso', str(iso),
                        '--out', str(module)], cwd=ROOT)
    if r.returncode:
        raise SystemExit('Building the game module failed; the log is in private/test_evidence/setup/module_build.log')
    return True


# --- RecompLauncher setup step (--prepare; recomplauncher.json) -------------------------
# A windowless run of the same build: progress lines on stdout, never a dialog or a prompt.
# Only used when a launcher passes --prepare; the normal first start above is unchanged.
MARKER = ROOT / 'private/prepare.done'       # written last, removed first (recomplauncher.json "done")
RUNNING = ROOT / 'private/prepare.running'   # left behind only by a run that was cut short
BUILD_LOG = ROOT / 'private/test_evidence/setup/module_build.log'
STAGES = {  # a finished step's line from make_module.py -> what comes next
    '[setup] ISO:': (0.05, 'Unpacking your disc and checking every file'),
    '[setup] extract + verify:': (0.35, 'Translating the game code'),
    '[setup] game code:': (0.50, 'Compiling the game code'),
    '[setup] game module:': (0.93, 'Making the uncensored blood tables from your disc'),
    '[setup] uncensor overlay:': (0.98, 'Finishing'),
}


def _progress(fraction, text):
    print(f'progress {fraction:.2f} {text}', flush=True)


def _sha(path):
    import hashlib
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for block in iter(lambda: f.read(1 << 20), b''):
            h.update(block)
    return h.hexdigest()


def _build_id():
    """What a module must have been built from: this release's commit and generator patches."""
    packaged = ROOT / 'PACKAGED.json'
    if packaged.is_file():
        commit = json.loads(packaged.read_text())['commit']
    else:
        commit = subprocess.run(['git', '-C', str(ROOT), 'rev-parse', 'HEAD'],
                                capture_output=True, text=True).stdout.strip()
    patches = {p.name: _sha(p) for p in sorted((ROOT / 'patches/xboxrecomp').glob('*.patch'))}
    return commit, patches


def _overlay_ok():
    sys.path.insert(0, str(ROOT / 'tools/uncensor_candidate'))
    from make_overlay import PATCHED_TABLES_VPP
    tables = ROOT / 'private/uncensor_assets/overlay/tables.vpp'
    return tables.is_file() and _sha(tables) == PATCHED_TABLES_VPP


def module_current(module):
    """True when `module` was built by make_module.py for this release from the supported disc."""
    sys.path.insert(0, str(ROOT / 'scripts'))
    from setup_from_iso import EXPECTED_XBE
    receipt = module.with_name(module.name + '.build.json')
    extracted = ROOT / 'private/extracted/default.xbe'
    if not (module.is_file() and receipt.is_file() and extracted.is_file()):
        return False
    r = json.loads(receipt.read_text())
    commit, patches = _build_id()
    return (r.get('sha256') == _sha(module) and r.get('xbe_sha256') == EXPECTED_XBE == _sha(extracted)
            and r.get('project_commit') == commit and r.get('generator_patches') == patches and _overlay_ok())


def _remove(path):
    if path.is_dir():
        shutil.rmtree(path)
    elif path.exists():
        path.unlink()


def prepare(module, iso_arg):
    """Build the game module for RecompLauncher's setup step. Returns the exit code."""
    import threading
    import time
    from collections import deque
    sys.path.insert(0, str(ROOT / 'scripts'))
    import setup_from_iso as setup
    for stream in (sys.stdout, sys.stderr):
        stream.reconfigure(encoding='utf-8', errors='replace')
    receipt = module.with_name(module.name + '.build.json')
    if RUNNING.exists():
        # A run that was cut short (the launcher ends the whole process tree): drop whatever it
        # may have left half written, so this run starts clean. Saves are never touched.
        _progress(0.0, 'Cleaning up an unfinished setup')
        for path in (ROOT / 'private/extracted', setup.GEN, setup.OVERLAY, ROOT / 'build/module_obj', module, receipt, MARKER):
            _remove(path)
    _progress(0.0, 'Checking the game build')
    if module_current(module):
        MARKER.parent.mkdir(parents=True, exist_ok=True)
        MARKER.write_text(json.dumps({'module_sha256': _sha(module)}, indent=1) + '\n')
        _progress(1, 'Already built')
        return 0
    _remove(MARKER)
    iso = Path(iso_arg).resolve() if iso_arg else None
    if not iso or not iso.is_file():
        print('wrong-input game No disc image was given. Choose your The Punisher (USA) Xbox disc image (.iso).', flush=True)
        return 2
    try:
        setup.check_iso(iso)
    except SystemExit as error:
        print(f'wrong-input game This is not The Punisher (USA) Xbox disc image. {error}', flush=True)
        return 2
    except Exception as error:   # not an Xbox disc image at all
        print(f'wrong-input game This file is not an Xbox disc image ({error}). Choose your The Punisher (USA) .iso.', flush=True)
        return 2
    RUNNING.parent.mkdir(parents=True, exist_ok=True)
    RUNNING.write_text('')
    # Built for another release (or not at all): translate again with this release's generator.
    if module.exists() or receipt.exists():
        for path in (setup.GEN, module, receipt):
            _remove(path)
    if setup.OVERLAY.exists() and not _overlay_ok():
        _remove(setup.OVERLAY)
    _progress(0.02, 'Checking your disc')
    tail, last = deque(maxlen=20), {'at': time.time(), 'line': 'progress 0.02 Checking your disc'}
    lock, finished = threading.Lock(), threading.Event()

    def say(fraction, text):
        with lock:
            last['line'] = f'progress {fraction:.2f} {text}'
            last['at'] = time.time()
            print(last['line'], flush=True)

    def watch():
        # The compile writes "[n/N] unit" to its log; long quiet steps get a line every 5 min.
        shown = None
        while not finished.wait(5):
            try:
                lines = [l for l in BUILD_LOG.read_text(encoding='utf-8', errors='replace').splitlines() if l.startswith('[')]
            except OSError:
                lines = []
            started_compile = last['line'].endswith('Compiling the game code') or 'Compiling the game code (' in last['line']
            if lines and started_compile and BUILD_LOG.stat().st_mtime >= started_at:
                count = lines[-1][1:].split(']')[0]
                if count != shown and '/' in count:
                    done, total = (int(x) for x in count.split('/'))
                    shown = count
                    say(0.50 + 0.42 * done / max(total, 1), f'Compiling the game code ({done} of {total})')
                    continue
            if time.time() - last['at'] > 300:
                with lock:
                    last['at'] = time.time()
                    print(last['line'], flush=True)

    started_at = time.time()
    watcher = threading.Thread(target=watch, daemon=True)
    watcher.start()
    child = subprocess.Popen([sys.executable, str(ROOT / 'scripts/make_module.py'), '--iso', str(iso), '--out', str(module)],
                             cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                             text=True, encoding='utf-8', errors='replace')
    for line in child.stdout:
        line = line.rstrip()
        if not line:
            continue
        tail.append(line)
        with lock:
            print(line, flush=True)
        for prefix, (fraction, text) in STAGES.items():
            if line.startswith(prefix):
                say(fraction, text)
    code = child.wait()
    finished.set()
    watcher.join()
    if code or not module_current(module):
        reason = next((l for l in reversed(tail) if not l.startswith(('[', 'progress'))), None) or (tail[-1] if tail else '')
        print('Details: private/test_evidence/setup/ (extract.log, generate.log, module_build.log)', flush=True)
        print(f'Building the game from your disc failed (code {code}). {reason}', flush=True)
        return code or 1
    REMEMBERED.write_text(json.dumps({'iso': str(iso)}, indent=1))
    MARKER.write_text(json.dumps({'module_sha256': _sha(module)}, indent=1) + '\n')
    _remove(RUNNING)
    _progress(1, 'Ready to play')
    return 0
