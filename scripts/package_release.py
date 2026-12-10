"""Make the Windows release package: dist/Punisher-windows-x64.zip.

Tenchu Z / Blitz release model (docs/RELEASE_MODEL_TENCHU.md). The package is the runtime
plus everything its first start needs to build the game module from the player's own disc,
and nothing derived from the game:
  - the project files of the committed HEAD (git archive: never private/ or uncommitted files);
  - the pinned generator, external/xboxrecomp, with the reviewed patch stack applied;
  - the built runtime (build/native: punisher_probe.exe with its receipt and symbols, SDL2,
    the controller database) and the GP-JIT audio DLL -- but never punisher_game.dll;
  - Python 3.12 (the official embeddable build) with capstone 5.0.7;
  - Zig 0.17.0, the compiler the first start uses;
  - Punisher.cmd, which starts the launcher with the bundled Python.
It refuses to package a disc image, an XBE, a game archive, generated code or a game module.

    python scripts/package_release.py [--tools ../_Tools] [--no-zip]

Build the runtime first (python scripts/setup_from_iso.py, or cmake --build build/native).
The package is self-contained: unzip anywhere writable and run Punisher.cmd.
"""
import argparse
import hashlib
import io
import os
import re
import json
import shutil
import subprocess
import sys
import tarfile
import time
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
from fetch_pinned import fetch, zig_executable  # noqa: E402

DIST = ROOT / 'dist'
NAME = 'Punisher'
BUILD = ROOT / 'build/native/RelWithDebInfo'
RUNTIME_FILES = ['punisher_probe.exe', 'punisher_probe.exe.build.json', 'punisher_probe.pdb',
                 'SDL2.dll', 'gamecontrollerdb.txt', 'controllers.json', 'SDL-LICENSE.txt', 'DB-LICENSE.txt']
AUDIO_FILES = ['punisher_gp_jit.dll', 'punisher_gp_jit.dll.build.json']
# Never in a package: disc images and executables, game archives, translated code, modules.
FORBIDDEN_SUFFIXES = {'.iso', '.xbe', '.xbx', '.vpp', '.xiso'}
FORBIDDEN_NAMES = {'punisher_game.dll', 'punisher_game.pdb', 'punisher_game.dll.build.json',
                   'punisher_game.so', 'recomp_dispatch.c', 'recomp_funcs.h', 'recomp_stubs_unresolved.c'}
# Translated code is written as numbered units (recomp_0000.c ...), never under the project's own
# source folders; a hand-written recomp_*.c there (src/ui/recomp_settings.c) is project code.
GENERATED_C = re.compile(r'recomp_\d+\.c')
SOURCE_DIRS = {'external', 'src', 'tests'}

LAUNCHER_CMD = r'''@echo off
rem The Punisher: start the game. The first start builds the game code from your disc.
setlocal
set PYTHONHOME=
set PYTHONPATH=
"%~dp0python\python.exe" "%~dp0scripts\play_native.py" %*
set code=%errorlevel%
rem Under RecompLauncher nothing may wait for a key (its setup step runs without a window),
rem and the exit code must be Python's, so a failed setup step is seen as failed.
if not "%code%"=="0" if not defined RECOMPLAUNCHER pause
exit /b %code%
'''


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def copy_tree(src, dst, skip=('.git', '__pycache__', 'tests')):
    for path in src.rglob('*'):
        rel = path.relative_to(src)
        if any(part in skip for part in rel.parts) or not path.is_file():
            continue
        (dst / rel).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(path, dst / rel)


def guard(stage):
    problems = []
    for path in stage.rglob('*'):
        if not path.is_file():
            continue
        rel = path.relative_to(stage)
        if rel.parts[0] == 'private' or path.suffix.lower() in FORBIDDEN_SUFFIXES or path.name in FORBIDDEN_NAMES \
                or GENERATED_C.fullmatch(path.name) \
                or (path.name.startswith('recomp_') and path.suffix == '.c' and rel.parts[0] not in SOURCE_DIRS):
            problems.append(str(rel))
            continue
        with path.open('rb') as f:
            if f.read(4) == b'XBEH':                       # an Xbox executable, whatever its name
                problems.append(str(rel) + ' (XBE header)')
    if problems:
        raise SystemExit('Refusing to package game-derived files:\n  ' + '\n  '.join(problems[:20]))


def manifest(stage):
    """recomplauncher.json (committed at the repo root, so git archive brings it) must sit at the
    top of the package, next to the launcher it names (docs/RECOMPLAUNCHER.md)."""
    path = stage / 'recomplauncher.json'
    if not path.is_file():
        raise SystemExit('recomplauncher.json missing from the package: commit it at the repo root')
    programs = json.loads(path.read_text(encoding='utf-8'))['start']['program']
    if not any((stage / p).is_file() for p in programs):
        raise SystemExit(f'recomplauncher.json names none of the programs in the package: {programs}')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--tools', type=Path, default=ROOT.parent / '_Tools')
    ap.add_argument('--no-zip', action='store_true')
    a = ap.parse_args()
    if sys.platform != 'win32':
        raise SystemExit('This makes the Windows package; run it on Windows')
    for name in RUNTIME_FILES[:3]:
        if not (BUILD / name).is_file():
            raise SystemExit(f'{BUILD / name} missing: build the runtime first')
    receipt = json.loads((BUILD / 'punisher_probe.exe.build.json').read_text())
    if receipt.get('sha256') != sha(BUILD / 'punisher_probe.exe') or 'game_module' not in receipt:
        raise SystemExit('The runtime is not a recorded game-module build (PUNISHER_GAME_MODULE)')
    commit = subprocess.check_output(['git', '-C', str(ROOT), 'rev-parse', 'HEAD'], text=True).strip()
    stage = DIST / NAME
    if stage.exists():
        shutil.rmtree(stage)
    stage.mkdir(parents=True)

    # Project files: the committed HEAD only.
    archive = subprocess.run(['git', '-C', str(ROOT), 'archive', '--format=tar', 'HEAD'],
                             capture_output=True, check=True).stdout
    with tarfile.open(fileobj=io.BytesIO(archive)) as tar:
        tar.extractall(stage, filter='data')
    print('project files: HEAD', commit[:12])

    # The generator with the patch stack applied (its tests are not needed).
    copy_tree(ROOT / 'external/xboxrecomp', stage / 'external/xboxrecomp',
              skip=('.git', '__pycache__', 'tests', 'conformance'))   # conformance: test XBEs
    print('generator: external/xboxrecomp (patched)')

    # The runtime and audio, without any game module.
    out = stage / 'build/native/RelWithDebInfo'
    out.mkdir(parents=True)
    for name in RUNTIME_FILES:
        if (BUILD / name).is_file():
            shutil.copy2(BUILD / name, out / name)
    audio = ROOT / 'build/native/audio'
    if all((audio / n).is_file() for n in AUDIO_FILES):
        (stage / 'build/native/audio').mkdir(parents=True)
        for n in AUDIO_FILES:
            shutil.copy2(audio / n, stage / 'build/native/audio' / n)
        print('audio: GP-JIT')
    else:
        print('audio: no GP-JIT build; the package plays with the xemu C interpreter')

    # Python 3.12 (embeddable) with capstone. Without its ._pth file it behaves like a normal
    # install: the script's folder and the working directory are on sys.path.
    py = stage / 'python'
    with zipfile.ZipFile(fetch('python-embed-windows')) as z:
        z.extractall(py)
    (py / 'python312._pth').unlink()
    with zipfile.ZipFile(fetch('capstone-wheel-windows')) as z:
        z.extractall(py / 'Lib/site-packages')
    print('python: 3.12.10 embeddable + capstone 5.0.7')

    # Zig 0.17.0 for the first-start compile.
    zig = zig_executable(a.tools if a.tools.is_dir() else None)
    copy_tree(zig.parent, stage / 'tools' / zig.parent.name, skip=('doc',))
    print('compiler: Zig', zig.parent.name)

    (stage / 'Punisher.cmd').write_text(LAUNCHER_CMD, newline='\r\n')
    (stage / 'PACKAGED.json').write_text(json.dumps(dict(
        version=os.environ.get('PUNISHER_VERSION', 'dev'),
        commit=commit, created=time.strftime('%Y-%m-%dT%H:%M:%S'), platform='windows-x64',
        runtime_sha256=receipt['sha256'], python='3.12.10', capstone='5.0.7', zig='0.17.0'), indent=1) + '\n')
    guard(stage)
    manifest(stage)
    size = sum(p.stat().st_size for p in stage.rglob('*') if p.is_file())
    print(f'staged {stage} ({size / 2**20:.0f} MB); no game-derived files')
    if not a.no_zip:
        target = DIST / 'Punisher-windows-x64.zip'
        if target.exists():
            target.unlink()
        shutil.make_archive(str(target.with_suffix('')), 'zip', DIST, NAME)
        print(f'package {target} ({target.stat().st_size / 2**20:.0f} MB) sha256 {sha(target)}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
