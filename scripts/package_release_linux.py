"""Make the Linux release package: dist/Punisher-linux-x64.tar.xz.

The counterpart of scripts/package_release.py (Windows). The runtime comes from the Ubuntu
22.04 container build (platform/linux/tools/build_linux_release.sh), so it runs on glibc 2.35
and newer: Ubuntu 22.04+, Debian 12, Mint 21, Fedora, Arch, SteamOS. The package holds:
  - the project files of the committed HEAD (git archive: never private/ or uncommitted files);
  - the pinned generator, external/xboxrecomp, with the reviewed patch stack applied;
  - build/linux/punisher_linux and, in build/linux/lib (its RUNPATH), every library it needs
    beyond glibc, libstdc++ and the system's Vulkan loader, X11, Wayland and sound libraries;
  - the GP-JIT audio library (build/linux/audio);
  - capstone 5.0.7 (official manylinux wheel) for the system python3;
  - Zig 0.17.0 for the first-start compile;
  - Punisher.sh, the launcher.
It refuses game-derived files and a runtime that needs a glibc newer than 2.35.

    python3 scripts/package_release_linux.py --build ~/punisher_release_build [--zig ~/zig/zig-x86_64-linux-0.17.0]
"""
import argparse
import hashlib
import io
import json
import os
import re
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
from package_release import guard, copy_tree, sha, manifest  # noqa: E402

DIST = ROOT / 'dist'
NAME = 'Punisher'
MAX_GLIBC = (2, 35)
# Provided by every desktop and SteamOS install; the rest ship in lib/.
SYSTEM_LIBS = re.compile(r'^(libc|libm|libdl|libpthread|librt|libstdc\+\+|libgcc_s|ld-linux-x86-64|libvulkan|'
                         r'libX11|libX11-xcb|libXext|libXrandr|libXcursor|libXi|libXss|libXfixes|libXinerama|libXrender|'
                         r'libXau|libXdmcp|libxcb.*|libwayland-.*|libxkbcommon|libdecor-0|libasound|libpulse.*|libdbus-1|'
                         r'libudev|libsystemd|libGL.*|libEGL|libdrm|libgbm|libmvec)\.so')

LAUNCHER_SH = '''#!/bin/sh
# The Punisher: start the game. The first start builds the game code from your disc.
# Needs python3 (3.10 or newer); everything else comes with the package.
here=$(cd "$(dirname "$0")" && pwd)
command -v python3 >/dev/null 2>&1 || { echo "The Punisher needs python3 (3.10 or newer)" >&2; exit 1; }
unset PYTHONHOME
PYTHONPATH="$here/python-libs" exec python3 "$here/scripts/play_native_linux.py" "$@"
'''


def needed(path):
    out = subprocess.run(['objdump', '-p', str(path)], capture_output=True, text=True, check=True).stdout
    return re.findall(r'NEEDED\s+(\S+)', out)


def glibc_needed(path):
    out = subprocess.run(['objdump', '-T', str(path)], capture_output=True, text=True).stdout
    versions = {tuple(int(x) for x in v.split('.')) for v in re.findall(r'GLIBC_([0-9][0-9.]*)', out)}
    return max(versions) if versions else (0,)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--build', type=Path, required=True, help='the container build directory (runtime/, deps/)')
    ap.add_argument('--zig', type=Path, help='an unpacked Zig 0.17.0 for Linux (default: downloaded)')
    a = ap.parse_args()
    if not sys.platform.startswith('linux'):
        raise SystemExit('This makes the Linux package; run it on Linux')
    build = a.build.resolve()
    exe = build / 'runtime/punisher_linux'
    if not exe.is_file():
        raise SystemExit(f'{exe} missing: run platform/linux/tools/build_linux_release.sh in the container first')
    commit = subprocess.check_output(['git', '-C', str(ROOT), 'rev-parse', 'HEAD'], text=True).strip()
    stage = DIST / NAME
    if stage.exists():
        shutil.rmtree(stage)
    stage.mkdir(parents=True)

    archive = subprocess.run(['git', '-C', str(ROOT), 'archive', '--format=tar', 'HEAD'],
                             capture_output=True, check=True).stdout
    with tarfile.open(fileobj=io.BytesIO(archive)) as tar:
        tar.extractall(stage, filter='data')
    copy_tree(ROOT / 'external/xboxrecomp', stage / 'external/xboxrecomp',
              skip=('.git', '__pycache__', 'tests', 'conformance'))
    print('project files: HEAD', commit[:12], '+ generator')

    # The runtime and the libraries it loads that a system may not have (by soname).
    out = stage / 'build/linux'
    (out / 'lib').mkdir(parents=True)
    shutil.copy2(exe, out / 'punisher_linux')
    # Only what the container resolved (glibc 2.35 builds), never this machine's libraries.
    search = [build / 'runtime/lib']
    queue, shipped = list(needed(exe)), set()
    while queue:
        lib = queue.pop()
        if lib in shipped or SYSTEM_LIBS.match(lib):
            continue
        src = next((d / lib for d in search if (d / lib).exists()), None)
        if src is None:
            raise SystemExit(f'cannot find {lib} for the package')
        shutil.copy2(src.resolve(), out / 'lib' / lib)
        shipped.add(lib)
        queue += needed(out / 'lib' / lib)
    worst = max([glibc_needed(out / 'punisher_linux')] + [glibc_needed(p) for p in (out / 'lib').iterdir()])
    if worst > MAX_GLIBC:
        raise SystemExit(f'the runtime needs glibc {".".join(map(str, worst))}, more than 2.35: build it in the container')
    print('runtime: glibc', '.'.join(map(str, worst)), '| lib/:', ', '.join(sorted(shipped)))
    exe_sha = sha(out / 'punisher_linux')
    (out / 'punisher_linux.build.json').write_text(json.dumps(dict(
        sha256=exe_sha, platform='linux', built_in='ubuntu:22.04 container', project_commit=commit,
        game_module=dict(file='punisher_game.so', sha256=None)), indent=2) + '\n')
    audio = build / 'runtime/audio'
    if (audio / 'punisher_gp_jit.so').is_file():
        (out / 'audio').mkdir()
        for n in ('punisher_gp_jit.so', 'punisher_gp_jit.so.build.json'):
            shutil.copy2(audio / n, out / 'audio' / n)
        print('audio: GP-JIT')

    with zipfile.ZipFile(fetch('capstone-wheel-linux')) as z:
        z.extractall(stage / 'python-libs')
    print('python: capstone 5.0.7 for the system python3')
    zig = zig_executable(a.zig.parent if a.zig else None) if not a.zig else a.zig / 'zig'
    copy_tree(zig.parent, stage / 'tools' / zig.parent.name, skip=('doc',))
    os.chmod(stage / 'tools' / zig.parent.name / 'zig', 0o755)
    print('compiler: Zig', zig.parent.name)

    (stage / 'Punisher.sh').write_text(LAUNCHER_SH)
    os.chmod(stage / 'Punisher.sh', 0o755)
    for f in (out / 'punisher_linux',):
        os.chmod(f, 0o755)
    (stage / 'PACKAGED.json').write_text(json.dumps(dict(
        version=os.environ.get('PUNISHER_VERSION', 'dev'),
        commit=commit, created=time.strftime('%Y-%m-%dT%H:%M:%S'), platform='linux-x64',
        runtime_sha256=exe_sha, glibc='.'.join(map(str, worst)), capstone='5.0.7', zig='0.17.0'), indent=1) + '\n')
    guard(stage)
    manifest(stage)
    target = DIST / 'Punisher-linux-x64.tar.xz'
    subprocess.run(['tar', '-C', str(DIST), '-cJf', str(target), NAME], check=True,
                   env=dict(os.environ, XZ_OPT='-6 -T0'))
    print(f'package {target} ({target.stat().st_size / 2**20:.0f} MB) sha256 {sha(target)}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
