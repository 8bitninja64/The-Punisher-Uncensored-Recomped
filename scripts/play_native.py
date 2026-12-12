"""Launch the native development build with the validated local play settings."""
import argparse
from contextlib import contextmanager
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import shutil
import sys
import subprocess
import tempfile

from benchmark_checkpoint import ROOT, FIXTURE, EXPECTED_XBE, digest, inventory, register_span_capability
from fixed_batches import indexed_fixed_capability, fixed_index_capability, indexed_program_capability
from pfb_service import pfb_service_capability
from presentation import event_presenter_capability


def play_environment(source, saves, scale, gp_dsp=False, gp_jit=None, register_spans=False, indexed_fixed=False, fixed_index_epochs=False, indexed_programs=False, pfb_service=False, d3d_present=False):
    if gp_dsp and gp_jit is not None:
        raise ValueError('Select one GP backend')
    env = {k: v for k, v in source.items() if not k.startswith(('RECOMP_', 'PUNISHER_'))}
    env.update(PUNISHER_RENDERER='d3d11', PUNISHER_RESIDENT_PROGRAMS='1',
               PUNISHER_COMPACT_INPUTS='1',
               PUNISHER_DEFERRED_READBACK='1', PUNISHER_TEXTURE_WRITE_TRACKING='1',
               PUNISHER_PROTECTION_LEASES='1', PUNISHER_SAVE_DIR=str(saves),
               RECOMP_FB_WINDOW='1', RECOMP_FB_WINDOW_SCALE=str(scale),
               RECOMP_D3D_PRESENT='1' if d3d_present else '0', RECOMP_PRESENT_VSYNC='1',
               RECOMP_KEYBOARD='1', RECOMP_KEY_TAP_MS='50', RECOMP_UNIMPL_TRAP='1')
    if d3d_present:env['RECOMP_PRESENT_ON_CHANGE']='1'
    if pfb_service:env['PUNISHER_PFB_SERVICE']='1'
    if register_spans:env['PUNISHER_REGISTER_SPANS']='1'
    if indexed_programs:env['PUNISHER_PROGRAM_BATCH']='1'
    if indexed_fixed:
        env.update(PUNISHER_RESIDENT_FIXED='1', PUNISHER_FIXED_STATE_BATCHES='1')
        if fixed_index_epochs:env['PUNISHER_FIXED_INDEX_EPOCH']='1'
    if gp_jit is not None:
        from gp_backend import gp_backend_settings
        env.update(gp_backend_settings(gp_jit))
    elif gp_dsp:
        env['PUNISHER_GP_DSP'] = '1'
    return env


def seed_saves(fixture, expected, saves):
    if saves.exists():
        if not saves.is_dir():
            raise ValueError('Play save path is not a directory')
        return False
    if inventory(fixture) != expected:
        raise ValueError('Checkpoint fixture hashes changed')
    saves.parent.mkdir(parents=True, exist_ok=True)
    staging = Path(tempfile.mkdtemp(prefix='saves-staging-', dir=saves.parent)).resolve()
    # Keep a failed partial copy for inspection. Only a complete verified copy
    # can become the persistent play directory; existing progress is not replaced.
    shutil.copytree(fixture, staging, dirs_exist_ok=True)
    if inventory(staging) != expected or inventory(fixture) != expected:
        raise ValueError('Checkpoint copy verification failed: ' + str(staging))
    if staging.parent != saves.parent.resolve() or saves.resolve().parent != saves.parent.resolve():
        raise ValueError('Save directory leaves the selected profile')
    staging.rename(saves)
    return True


def preserve_failed_build(exe, expected_hash, expected_pdb_hash, destination):
    """Keep the exact executable and available symbols beside a failed run."""
    if digest(exe) != expected_hash:
        raise ValueError('Executable changed since launch; refusing to label it as the failed build')
    destination.mkdir(exist_ok=False)
    files = {}
    for source in (exe, exe.with_suffix('.pdb'), exe.with_suffix('.exe.build.json')):
        if source.exists():
            target = destination / source.name
            shutil.copy2(source, target)
            files[source.name] = digest(target)
    if files.get(exe.name) != expected_hash:
        raise ValueError('Executable changed while preserving the failed build')
    pdb_hash = files.get(exe.with_suffix('.pdb').name)
    result = dict(directory=str(destination), files=files,
                  executable_matches_launch=True,
                  pdb_matches_receipt=(pdb_hash == expected_pdb_hash)
                  if expected_pdb_hash is not None else None)
    (destination / 'manifest.json').write_text(json.dumps(result, indent=2) + '\n')
    return result


@contextmanager
def exclusive_session(path):
    import msvcrt
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open('a+b') as lock:
        if not path.stat().st_size:
            lock.write(b'\0')
            lock.flush()
        lock.seek(0)
        try:
            msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
        except OSError as error:
            raise RuntimeError('Another play session is using these saves') from error
        try:
            yield
        finally:
            lock.seek(0)
            msvcrt.locking(lock.fileno(), msvcrt.LK_UNLCK, 1)


def raw_program_capability(receipt):
    """Raw programmable inputs (the playable build's speed path) only for an
    executable whose receipt records the raw-program framework patch and the
    current renderer source; an older build keeps the CPU-expanded inputs."""
    patches = list((ROOT / 'patches/xboxrecomp').glob('*-raw-program-inputs.patch'))
    if len(patches) != 1 or receipt.get('framework_patch_hashes', {}).get(patches[0].name) != digest(patches[0]):
        return False
    sources = {k.replace('\\', '/'): v for k, v in receipt.get('source_sha256', {}).items()}
    return sources.get('src/renderer/d3d11_renderer.cpp') == digest(ROOT / 'src/renderer/d3d11_renderer.cpp')


def async_semaphore_capability(receipt):
    """Asynchronous guest semaphore releases (patch 53z): releases publish after
    their real GPU completion ticket instead of draining the GPU. Only for an
    executable whose receipt records that patch and the current renderer and
    graphics-hook sources; an older build keeps synchronous releases."""
    patches = list((ROOT / 'patches/xboxrecomp').glob('*-async-semaphore-release.patch'))
    if len(patches) != 1 or receipt.get('framework_patch_hashes', {}).get(patches[0].name) != digest(patches[0]):
        return False
    sources = {k.replace('\\', '/'): v for k, v in receipt.get('source_sha256', {}).items()}
    return all(sources.get(name) == digest(ROOT / name)
               for name in ('src/renderer/d3d11_renderer.cpp', 'src/probe_graphics.c'))


def guest_vsync_off_capability(receipt):
    """The game's own vsync switch held off (src/patches/frame_sync): no
    per-frame wait for the GPU after present. Only for an executable whose
    receipt records the current hook sources."""
    sources = {k.replace('\\', '/'): v for k, v in receipt.get('source_sha256', {}).items()}
    return all((ROOT / name).is_file() and sources.get(name) == digest(ROOT / name)
               for name in ('src/patches/frame_sync/frame_sync.c', 'src/probe_graphics.c'))


# The XDK D3D device pointer in the hash-gated retail XBE (docs/GUEST_VSYNC.md).
RUNPB_RETURN_ENV = {'RECOMP_PB_RING_DEVICE': '0x32E928', 'RECOMP_PB_RING_ANCHOR': '0',
                    'RECOMP_PB_RUNPB_RETURN': '1',
                    # Wait at a kick while more than 40 RunPushBuffer fixup records
                    # are pending, so none is reused (src/probe_graphics.c).
                    'PUNISHER_FIXUP_THROTTLE': '40'}


def runpb_return_capability(receipt):
    """The pushbuffer walk returns from XDK RunPushBuffer's static buffers to
    the ring word RunPushBuffer's own code returns to (framework patch
    runpb-return), not to a return jump already re-patched for a later run.
    Required for the game's vsync switch off: without the per-frame wait the
    walk can be far enough behind for that re-patch (docs/BLOCKERS.md). Only
    for an executable whose receipt records the patch."""
    patches = list((ROOT / 'patches/xboxrecomp').glob('*-runpb-return.patch'))
    return len(patches) == 1 and receipt.get('framework_patch_hashes', {}).get(patches[0].name) == digest(patches[0])


def decode_fast_capability(receipt):
    """Exact cheaper executor/renderer per-draw forms (framework patch
    decode-hot-paths, PUNISHER_DECODE_FAST). Only for an executable whose receipt
    records that patch and the current renderer source."""
    patches = list((ROOT / 'patches/xboxrecomp').glob('*-decode-hot-paths.patch'))
    if len(patches) != 1 or receipt.get('framework_patch_hashes', {}).get(patches[0].name) != digest(patches[0]):
        return False
    sources = {k.replace('\\', '/'): v for k, v in receipt.get('source_sha256', {}).items()}
    return sources.get('src/renderer/d3d11_renderer.cpp') == digest(ROOT / 'src/renderer/d3d11_renderer.cpp')


def decode_fast2_capability(receipt):
    """Second set of exact decode forms (framework patch decode-hot-paths-2,
    PUNISHER_DECODE_FAST=2): lazy depth clear and per-batch attribute readers.
    Needs the first set's capability and the receipt's record of that patch."""
    patches = list((ROOT / 'patches/xboxrecomp').glob('*-decode-hot-paths-2.patch'))
    return (decode_fast_capability(receipt) and len(patches) == 1
            and receipt.get('framework_patch_hashes', {}).get(patches[0].name) == digest(patches[0]))


def shader_cache_capability(receipt):
    """Persistent HLSL bytecode cache (src/renderer/shader_cache.h): the
    compiler's exact output is stored and reused, so startup and the first use
    of a vertex program no longer compile under the renderer lock. Only for an
    executable whose receipt records the current renderer and cache sources."""
    sources = {k.replace('\\', '/'): v for k, v in receipt.get('source_sha256', {}).items()}
    return all((ROOT / name).is_file() and sources.get(name) == digest(ROOT / name)
               for name in ('src/renderer/shader_cache.h', 'src/renderer/d3d11_renderer.cpp'))


def upload_ring_capability(receipt):
    """Dynamic vertex/index uploads append with NO_OVERWRITE and DISCARD only
    when a ring wraps (PUNISHER_VERTEX_UPLOAD_RING), instead of a DISCARD per
    draw that the driver throttles. Only for an executable whose receipt records
    the current renderer source (docs/UPLOAD_RING.md)."""
    sources = {k.replace('\\', '/'): v for k, v in receipt.get('source_sha256', {}).items()}
    renderer = ROOT / 'src/renderer/d3d11_renderer.cpp'
    return renderer.is_file() and sources.get('src/renderer/d3d11_renderer.cpp') == digest(renderer)


def saved_render_scale(path):
    """render_scale=N from the F1 menu's settings file (1 when absent or invalid)."""
    try:
        for line in Path(path).read_text(encoding='utf-8', errors='replace').splitlines():
            key, _, value = line.partition('=')
            if key.strip() == 'render_scale' and value.strip() in ('1', '2', '3', '4'):
                return int(value.strip())
    except OSError:
        pass
    return 1


def saved_switch(path, key):
    """uncensored=0|1 / widescreen=0|1 from the settings file (Recomp Options or the F1
    menu); None when absent or invalid, so the launcher's own default applies."""
    try:
        for line in Path(path).read_text(encoding='utf-8', errors='replace').splitlines():
            name, _, value = line.partition('=')
            if name.strip() == key and value.strip() in ('0', '1'):
                return value.strip() == '1'
    except OSError:
        pass
    return None


ASPECTS = ('4:3', '16:9', '21:9', '32:9')   # settings.ini widescreen=0..3


def saved_aspect(path):
    """The aspect ratio saved by Recomp Options / the F1 menu (widescreen=0..3);
    None when absent or invalid, so the launcher's default (16:9) applies."""
    try:
        for line in Path(path).read_text(encoding='utf-8', errors='replace').splitlines():
            name, _, value = line.partition('=')
            if name.strip() == 'widescreen' and value.strip() in ('0', '1', '2', '3'):
                return ASPECTS[int(value.strip())]
    except OSError:
        pass
    return None


def aspect_environment(aspect):
    """The game's projection (src/patches/widescreen) and the presenter's display
    shape for an aspect ratio; nothing for the original 4:3. 21:9 is shown at
    64:27 (2560x1080, about 3440x1440)."""
    return {'4:3': {},
            '16:9': {'PUNISHER_WIDESCREEN': '1', 'RECOMP_DISPLAY_ASPECT': '16:9'},
            '21:9': {'PUNISHER_WIDESCREEN': '21:9', 'RECOMP_DISPLAY_ASPECT': '64:27'},
            '32:9': {'PUNISHER_WIDESCREEN': '32:9', 'RECOMP_DISPLAY_ASPECT': '32:9'}}[aspect]


def surround_environment(args, settings_file):
    """5.1 sound (docs/SURROUND.md): the game is told the console is set to Dolby
    Digital surround and its six channels go to the speakers. --surround/--stereo,
    else surround=1 in the settings file. Needs the audio DSP (not --legacy-audio)."""
    wanted = getattr(args, 'surround', None)
    if wanted is None:
        wanted = saved_switch(settings_file, 'surround') is True
    if not wanted or getattr(args, 'legacy_audio', False):
        return {}
    return {'RECOMP_AUDIO_SURROUND': '1'}


def texture_pack_environment(dump=False):
    """HD texture packs (docs/TEXTURE_PACKS.md): replacements are read from
    mods/textures in the game folder; --dump-textures writes the game's
    textures to mods/texture_dump to make one. Same on both platforms."""
    env = {'PUNISHER_TEXTURE_PACK': str(ROOT / 'mods' / 'textures')}
    if dump:
        env['PUNISHER_TEXTURE_DUMP'] = str(ROOT / 'mods' / 'texture_dump')
    return env


def saved_fps_cap(path):
    """fps_cap=N from the F1 menu's settings file (60 when absent or invalid; 0 = uncapped)."""
    try:
        for line in Path(path).read_text(encoding='utf-8', errors='replace').splitlines():
            key, _, value = line.partition('=')
            if key.strip() == 'fps_cap' and value.strip().isdigit():
                fps = int(value.strip())
                if fps == 0 or 10 <= fps <= 1000:
                    return fps
    except OSError:
        pass
    return 60


def ps_spec_capability(receipt):
    """Specialised combiner pixel shaders (PUNISHER_PS_SPEC, src/renderer/ps_spec.h):
    each combiner state gets ps_main compiled with its control words as
    constants, on a worker thread; the general shader draws until a variant is
    ready. Only for an executable whose receipt records the current renderer,
    shader and specialiser sources (docs/PS_SPEC.md)."""
    sources = {k.replace('\\', '/'): v for k, v in receipt.get('source_sha256', {}).items()}
    return all((ROOT / name).is_file() and sources.get(name) == digest(ROOT / name)
               for name in ('src/renderer/ps_spec.h', 'src/renderer/nv2a.hlsl', 'src/renderer/d3d11_renderer.cpp'))


def render_worker_capability(receipt):
    """The render worker with early releases (PUNISHER_RENDER_WORKER, docs/RENDER_WORKER.md):
    renderer calls run on their own thread. Only for an executable whose receipt records
    the framework patch decode-texture-detached (without it the worker deadlocked loading
    two missions, docs/LOCKED_60.md) and the current renderer source."""
    patches = receipt.get('framework_patch_hashes', {})
    fix = [n for n in patches if n.endswith('-decode-texture-detached.patch')]
    if len(fix) != 1 or patches[fix[0]] != digest(ROOT / 'patches/xboxrecomp' / fix[0]):
        return False
    sources = {k.replace('\\', '/'): v for k, v in receipt.get('source_sha256', {}).items()}
    renderer = ROOT / 'src/renderer/d3d11_renderer.cpp'
    return sources.get('src/renderer/d3d11_renderer.cpp') == digest(renderer)


def vertex_cache_capability(receipt):
    """The vertex cache (PUNISHER_FIXED_VERTEX_CACHE, docs/VERTEX_CACHE.md): repeated fixed and
    programmable batches reuse their fetched vertices, proven equal by memcmp, and hand them to
    the renderer by reference. Only for an executable whose receipt records both framework
    patches, fixed-vertex-cache and vertex-cache-shared."""
    patches = receipt.get('framework_patch_hashes', {})
    for suffix in ('-fixed-vertex-cache.patch', '-vertex-cache-shared.patch'):
        names = [n for n in patches if n.endswith(suffix)]
        if len(names) != 1 or patches[names[0]] != digest(ROOT / 'patches/xboxrecomp' / names[0]):
            return False
    return True


def pb_runs_capability(receipt):
    """Batched command runs (PUNISHER_PB_RUNS, docs/LOCKED_60.md): index, NOP, matrix,
    program, constant and array-format runs of the GPU command stream in one call, with
    exactly the word-by-word effect (PUNISHER_PB_RUNS_VERIFY). Only for an executable whose
    receipt records the framework patch pb-runs."""
    patches = receipt.get('framework_patch_hashes', {})
    names = [n for n in patches if n.endswith('-pb-runs.patch')]
    return len(names) == 1 and patches[names[0]] == digest(ROOT / 'patches/xboxrecomp' / names[0])


def gpu_fog_capability(receipt):
    """Fogged batches on the resident (GPU) paths (framework patch gpu-fog):
    the renderer's geometry shader applies the executor's fog factor instead of
    the whole batch going through the CPU transform (fogged levels such as The
    Chop Shop). Only for an executable whose receipt records the patch and the
    current renderer and shader sources."""
    patches = list((ROOT / 'patches/xboxrecomp').glob('*-gpu-fog.patch'))
    if len(patches) != 1 or receipt.get('framework_patch_hashes', {}).get(patches[0].name) != digest(patches[0]):
        return False
    sources = {k.replace('\\', '/'): v for k, v in receipt.get('source_sha256', {}).items()}
    return all(sources.get(name) == digest(ROOT / name)
               for name in ('src/renderer/d3d11_renderer.cpp', 'src/renderer/resident_geometry.hlsl',
                            'src/renderer/fixed_function.hlsl', 'src/renderer/resident_program.cpp'))


def draw_merge_capability(receipt):
    """Draw merging (framework patch draw-merge, RECOMP_DRAW_MERGE): consecutive
    draws with no state change between them are drawn as one batch; a batch the
    GPU paths refuse is replayed draw by draw. Only for an executable whose
    receipt records the patch."""
    patches = list((ROOT / 'patches/xboxrecomp').glob('*-draw-merge.patch'))
    return len(patches) == 1 and receipt.get('framework_patch_hashes', {}).get(patches[0].name) == digest(patches[0])


def gpu_present_capability(receipt):
    """GPU frame hand-off (framework patch gpu-frame-handoff): GPU-owned front
    buffers reach the D3D11 window as shared textures instead of a CPU
    readback and copy; the window uses the renderer's adapter. Only for an
    executable whose receipt records the patch and the current sources."""
    patches = list((ROOT / 'patches/xboxrecomp').glob('*-gpu-frame-handoff.patch'))
    if len(patches) != 1 or receipt.get('framework_patch_hashes', {}).get(patches[0].name) != digest(patches[0]):
        return False
    sources = {k.replace('\\', '/'): v for k, v in receipt.get('source_sha256', {}).items()}
    return all(sources.get(name) == digest(ROOT / name)
               for name in ('src/renderer/d3d11_renderer.cpp', 'src/probe_graphics.c'))


def widescreen_capability(receipt):
    """Native 16:9: the game's own anamorphic widescreen projection
    (src/patches/widescreen) shown at 16:9 by the presenter (framework patch
    display-aspect). Only for an executable whose receipt records that patch
    and the current hook sources; an older build stays 4:3."""
    patches = list((ROOT / 'patches/xboxrecomp').glob('*-display-aspect.patch'))
    if len(patches) != 1 or receipt.get('framework_patch_hashes', {}).get(patches[0].name) != digest(patches[0]):
        return False
    sources = {k.replace('\\', '/'): v for k, v in receipt.get('source_sha256', {}).items()}
    return all(sources.get(name) == digest(ROOT / name)
               for name in ('src/patches/widescreen/widescreen.c', 'src/probe_graphics.c'))


def uncensor_environment(retail):
    """Uncensored by default (user decision 2026-11-26); --retail restores the censored game.

    Colour: the game's own env-kill black-and-white flag is cleared by the host
    hook. Tables: the overlay built from the user's ISO by setup_from_iso.py
    (make_overlay.py) restores the gore-patch and historical Xbox-patch blood;
    it is hash-checked here and size-checked again by the game.
    """
    if retail:
        return {'PUNISHER_ENV_KILL_COLOR': '0', 'PUNISHER_ASSET_OVERLAY': '0'}
    env = {'PUNISHER_ENV_KILL_COLOR': '1'}
    overlay = ROOT / 'private/uncensor_assets/overlay'
    if (overlay / 'tables.vpp').is_file():
        sys.path.insert(0, str(ROOT / 'tools/uncensor_candidate'))
        from make_overlay import PATCHED_TABLES_VPP
        if digest(overlay / 'tables.vpp') != PATCHED_TABLES_VPP:
            raise ValueError('Uncensor overlay tables.vpp hash mismatch; rebuild it with tools/uncensor_candidate/make_overlay.py')
        env['PUNISHER_ASSET_OVERLAY'] = str(overlay)
    else:
        print('Note: no uncensor overlay built yet (run scripts/setup_from_iso.py); blood tables stay retail.')
        env['PUNISHER_ASSET_OVERLAY'] = '0'
    return env


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true', help='Validate inputs/settings without creating saves or launching')
    parser.add_argument('--iso', type=Path, help='Your disc image, for the first start (the game module is built from it once)')
    parser.add_argument('--prepare', action='store_true', help='Setup step for RecompLauncher: build the game from --iso without a window, print progress lines, then exit')
    parser.add_argument('--scale', type=int, choices=(1, 2, 3), default=1)
    parser.add_argument('--retail', action='store_true', help='Play the censored retail presentation: black-and-white env kills and retail tables (uncensored is the default)')
    parser.add_argument('--fresh', action='store_true', help='Start a new profile from an empty save directory even when the developer checkpoint fixture exists')
    parser.add_argument('--xinput-only', action='store_true', help='Use native Windows XInput without the broader SDL controller backend')
    parser.add_argument('--gdi-present', action='store_true', help='Use the previous timer-driven GDI window presenter for comparison')
    parser.add_argument('--scalar-registers', action='store_true', help='Disable qualified matrix-register batching for comparison')
    parser.add_argument('--cpu-fixed', action='store_true', help='Use CPU fixed-function transforms instead of qualified indexed GPU batches')
    parser.add_argument('--clear-fixed-indices', action='store_true', help='Use per-draw index-table clearing as a reference')
    parser.add_argument('--unbatched-programs', action='store_true', help='Use the original programmable constant batching reference')
    parser.add_argument('--serial-pfb', action='store_true', help='Disable the qualified event-driven PFB service for comparison')
    parser.add_argument('--decode-level1', action='store_true', help='Rollback: only the first set of exact decode forms (no lazy depth clear or batch attribute readers)')
    parser.add_argument('--decode-reference', action='store_true', help='Rollback: the original per-draw decode forms instead of the exact faster ones')
    parser.add_argument('--no-runpb-guard', action='store_true', help='Rollback: no RunPushBuffer return guard or fixup throttle (a heavy level can hang)')
    parser.add_argument('--cpu-fog', action='store_true', help='Rollback: fogged batches through the CPU transform instead of the GPU paths')
    parser.add_argument('--no-draw-merge', action='store_true', help='Rollback: every draw submitted on its own instead of merging unchanged-state runs')
    parser.add_argument('--eager-swizzled-readback', action='store_true', help='Rollback: read every swizzled render-to-texture target back at each sync instead of on CPU access')
    parser.add_argument('--no-vertex-cache', action='store_true', help='Rollback: fetch and copy the vertices of every batch again (no vertex cache)')
    parser.add_argument('--word-dispatch', action='store_true', help='Rollback: dispatch every GPU command word on its own (no batched runs)')
    parser.add_argument('--no-render-worker', action='store_true', help='Rollback: run renderer calls on the command-walk thread (no render worker, no early releases)')
    parser.add_argument('--general-pixel-shader', action='store_true', help='Rollback: draw every state with the general combiner pixel shader instead of specialised variants')
    parser.add_argument('--no-upload-ring', action='store_true', help='Rollback: a DISCARD map for every geometry upload instead of appending to rings')
    parser.add_argument('--dump-textures', action='store_true', help='Write each game texture once to mods/texture_dump, to make an HD texture pack (docs/TEXTURE_PACKS.md)')
    parser.add_argument('--no-shader-cache', action='store_true', help='Rollback: compile every shader at each start instead of reusing the cached bytecode')
    parser.add_argument('--fps-cap', type=int, default=None, help='Frame-rate limit on the game thread (default: the F1 menu choice, else 60, a locked 60 fps); 0 runs uncapped')
    parser.add_argument('--guest-vsync', action='store_true', help="Rollback: keep the game's own vsync switch on (its per-frame GPU wait); off is the default since the 2026-11-29 freeze-route playtest")
    parser.add_argument('--guest-vsync-off', action='store_true', help="The default (kept for compatibility): hold the game's own vsync switch off, with the RunPushBuffer return guard; see docs/GUEST_VSYNC.md")
    parser.add_argument('--single-submit', action='store_true', help='Rollback: D3D11 submission on the decode thread instead of its own thread')
    parser.add_argument('--render-scale', type=int, choices=(1, 2, 3, 4), default=None, help='Internal resolution multiple (2 = 1280x960, 3 = 1920x1440, 4 = 2560x1920); needs the GPU frame hand-off. Default: the F1 menu choice saved in the profile, else 1')
    parser.add_argument('--cpu-present', action='store_true', help='Rollback: copy each frame through guest memory instead of the GPU frame hand-off')
    parser.add_argument('--surround', action='store_true', default=None, help='5.1 surround sound (default: the saved Recomp Options choice, else stereo)')
    parser.add_argument('--stereo', dest='surround', action='store_false', help='Stereo sound')
    parser.add_argument('--aspect-4x3', action='store_true', help='Original 4:3 picture instead of the default native 16:9 widescreen')
    parser.add_argument('--aspect', choices=ASPECTS, help='Aspect ratio (default: the saved choice, else 16:9); 21:9 and 32:9 are ultrawide')
    parser.add_argument('--sync-fence', action='store_true', help='Rollback: drain at every software method and signal the method-5 fence immediately (async releases stay on)')
    parser.add_argument('--sync-semaphore', action='store_true', help='Rollback: synchronous guest semaphore releases (drain the GPU at every release)')
    parser.add_argument('--no-raw-program', action='store_true', help='Diagnostic: expand programmable vertex inputs on the CPU instead of the raw GPU path')
    audio = parser.add_mutually_exclusive_group()
    audio.add_argument('--gp-dsp', action='store_true', help='Use the original GP audio C interpreter instead of the default verified JIT')
    audio.add_argument('--gp-jit', type=Path, help='Override the default staged GP JIT with a receipt-verified local DLL')
    audio.add_argument('--legacy-audio', action='store_true', help='Explicit diagnostic control: use the older audio bypass')
    args = parser.parse_args()
    if os.name != 'nt':
        raise RuntimeError('This development launcher currently requires Windows')
    exe = ROOT / 'build/native/RelWithDebInfo/punisher_probe.exe'
    if args.prepare:
        from first_start import prepare
        return prepare(exe.parent / 'punisher_game.dll', args.iso)
    # First start (module builds): translate and compile the game module from the disc.
    receipt_path = exe.with_suffix('.exe.build.json')
    if receipt_path.exists() and json.loads(receipt_path.read_text()).get('game_module'):
        from first_start import ensure_game_module
        ensure_game_module(exe.parent / 'punisher_game.dll', args.iso, check_only=args.check)
    if digest(ROOT / 'private/extracted/default.xbe') != EXPECTED_XBE:
        raise ValueError('Unsupported or modified XBE')
    exe_hash = digest(exe)
    receipt_path = exe.with_suffix('.exe.build.json')
    receipt = json.loads(receipt_path.read_text()) if receipt_path.exists() else {}
    if receipt_path.exists() and receipt.get('sha256') != exe_hash:
        raise ValueError('Executable does not match its build receipt')
    # The translated code as a separate module (PUNISHER_GAME_MODULE builds): the one this
    # build recorded, or one scripts/make_module.py compiled from this disc (its own receipt).
    if receipt.get('game_module'):
        module = exe.parent / receipt['game_module']['file']
        module_hash = digest(module) if module.is_file() else None
        own = module.with_name(module.name + '.build.json')
        own = json.loads(own.read_text()) if own.is_file() else {}
        if module_hash is None:
            raise ValueError('Game module missing: run python scripts/make_module.py --iso YOUR.iso')
        if module_hash != receipt['game_module']['sha256'] and not (
                own.get('sha256') == module_hash and own.get('xbe_sha256') == EXPECTED_XBE):
            raise ValueError('Game module is not the one this build or make_module.py recorded: ' + str(module))
    # One build, one launcher: play from the profile that holds the player's
    # progress (earlier sessions used private/play/raw_candidate_1097 through
    # the archived playable launcher); otherwise the default profile.
    profile = (ROOT / 'private/play').resolve()
    if (profile / 'raw_candidate_1097' / 'saves').is_dir():
        profile = (profile / 'raw_candidate_1097').resolve()
    saves = (profile / 'saves').resolve()
    if not profile.is_relative_to((ROOT / 'private').resolve()) or not saves.is_relative_to(profile):
        raise ValueError('Play profile must remain inside private/play')
    # The checkpoint fixture is developer data made by earlier runs. A player
    # has only the ISO: without the fixture (or with --fresh) the profile
    # starts empty and the game builds its own cache and saves.
    use_fixture = not args.fresh and FIXTURE.with_suffix('.json').exists()
    expected = json.loads(FIXTURE.with_suffix('.json').read_text()) if use_fixture else None
    if use_fixture and inventory(FIXTURE) != expected:
        raise ValueError('Checkpoint fixture hashes changed')
    gp_jit=args.gp_jit
    if gp_jit is None and not args.gp_dsp and not args.legacy_audio:
        from gp_backend import default_gp_backend
        try:
            gp_jit=default_gp_backend(ROOT)
        except FileNotFoundError:
            # Not built (setup needs MSYS2 gcc for it): play with the xemu C
            # interpreter, as Linux does, and say so. A staged DLL that fails
            # its receipt still stops (ValueError).
            print('Note: GP-JIT audio is not built (setup needs MSYS2 gcc); using the slower '
                  'xemu C audio interpreter (--gp-dsp).', file=sys.stderr)
            args.gp_dsp=True
    env = play_environment(os.environ, saves, args.scale, args.gp_dsp, gp_jit,
                           register_spans=not args.scalar_registers and register_span_capability(receipt,ROOT),
                           indexed_fixed=not args.cpu_fixed and indexed_fixed_capability(receipt,ROOT),
                           fixed_index_epochs=not args.clear_fixed_indices and fixed_index_capability(receipt,ROOT),
                           indexed_programs=not args.unbatched_programs and indexed_program_capability(receipt,ROOT),
                           pfb_service=not args.serial_pfb and pfb_service_capability(receipt,ROOT),
                           d3d_present=not args.gdi_present and event_presenter_capability(receipt,ROOT))
    if not args.xinput_only:
        from controller_support import controller_environment
        env.update(controller_environment(receipt, ROOT, exe))
    # The saved choices of Options > Recomp Options / the F1 menu; --retail and
    # --aspect-4x3 still win.
    settings_file = profile / 'settings.ini'
    if saved_switch(settings_file, 'uncensored') is False:
        args.retail = True
    if args.aspect_4x3:
        args.aspect = '4:3'
    elif args.aspect is None:
        args.aspect = saved_aspect(settings_file) or '16:9'
    env.update(uncensor_environment(args.retail))
    env.update(surround_environment(args, settings_file))
    if not args.no_raw_program and raw_program_capability(receipt):
        env['PUNISHER_RAW_PROGRAM'] = '1'
    if not args.sync_semaphore and async_semaphore_capability(receipt):
        env['PUNISHER_ASYNC_SEMAPHORE'] = '1'
        if not args.sync_fence:
            env['PUNISHER_ASYNC_FENCE'] = '1'
        # The submit thread's tickets need these async releases (same receipt).
        if not args.single_submit:
            env['PUNISHER_SUBMIT_THREAD'] = '1'
    # The F1 menu's Graphics choice (written to the profile, applied at the next start).
    env['PUNISHER_SETTINGS'] = str(settings_file)
    explicit_scale = args.render_scale is not None
    if not explicit_scale:
        args.render_scale = saved_render_scale(settings_file)
    if (not args.cpu_present and env.get('RECOMP_D3D_PRESENT') == '1'
            and gpu_present_capability(receipt)):
        env['PUNISHER_GPU_PRESENT'] = '1'
        env['RECOMP_PRESENT_ADAPTER'] = 'performance'
        if args.render_scale > 1:
            env['PUNISHER_RENDER_SCALE'] = str(args.render_scale)
    elif args.render_scale > 1 and explicit_scale:
        raise ValueError('--render-scale needs the GPU frame hand-off (D3D11 presenter, current build)')
    if not args.decode_reference and decode_fast_capability(receipt):
        env['PUNISHER_DECODE_FAST'] = '1' if args.decode_level1 or not decode_fast2_capability(receipt) else '2'
    if not args.cpu_fog and gpu_fog_capability(receipt):
        env['PUNISHER_GPU_FOG'] = '1'
    if not args.no_draw_merge and draw_merge_capability(receipt):
        env['RECOMP_DRAW_MERGE'] = '1'
    if not args.no_upload_ring and upload_ring_capability(receipt):
        env['PUNISHER_VERTEX_UPLOAD_RING'] = '1'
    # Same renderer-source receipt check: swizzled render-to-texture targets get
    # deferred, page-protected readback (docs/UPLOAD_RING.md, swizzled tracking).
    if not args.eager_swizzled_readback and upload_ring_capability(receipt):
        env['PUNISHER_TRACK_SWIZZLED'] = '1'
    if not args.general_pixel_shader and ps_spec_capability(receipt):
        env['PUNISHER_PS_SPEC'] = '1'
    # Renderer calls on their own thread, releases published once earlier work is consumed
    # (docs/RENDER_WORKER.md, docs/LOCKED_60.md; worker_ab_01).
    if not args.no_render_worker and render_worker_capability(receipt):
        env['PUNISHER_RENDER_WORKER'] = '1'
        env['PUNISHER_EARLY_RELEASE'] = '1'
    # Repeated batches reuse their fetched vertices (docs/VERTEX_CACHE.md; gate fvc_ab_02).
    if not args.no_vertex_cache and vertex_cache_capability(receipt):
        env['PUNISHER_FIXED_VERTEX_CACHE'] = '1'
    # Long command runs are dispatched in one call (docs/LOCKED_60.md; gate pbr_ab_01).
    if not args.word_dispatch and pb_runs_capability(receipt):
        env['PUNISHER_PB_RUNS'] = '1'
    if not args.no_shader_cache and shader_cache_capability(receipt):
        env['PUNISHER_SHADER_CACHE'] = str(profile / 'shader_cache')
    env.update(texture_pack_environment(args.dump_textures))
    # Opt-in since a playtest froze with it on (playtest_freeze_01); only with
    # the RunPushBuffer return guard that fixes that freeze.
    # The RunPushBuffer return guard and fixup throttle, in every mode: a heavy
    # level (The Chop Shop) can put the walk more than 64 deferred runs behind
    # even with the game's vsync wait (a hang, gpu_fog_01 gfab_2_new).
    if not args.no_runpb_guard and runpb_return_capability(receipt):
        env.update(RUNPB_RETURN_ENV)
    # Default since the 2026-11-29 freeze-route playtest: the game's vsync switch
    # off, which needs the runpb-return guard. --guest-vsync keeps the switch.
    guarded = not args.no_runpb_guard and runpb_return_capability(receipt)
    if args.guest_vsync_off and not guarded:
        raise ValueError('--guest-vsync-off needs the runpb-return guard (framework patch, not --no-runpb-guard)')
    if not args.guest_vsync and guarded and guest_vsync_off_capability(receipt):
        env['PUNISHER_GUEST_VSYNC'] = '0'
    # Locked frame rate: the game thread's frame limiter (src/patches/shared_hooks.inc,
    # docs/LOCKED_60.md). --fps-cap 0 runs uncapped; without it, the F1 menu's
    # saved choice (settings.ini), else 60.
    if args.fps_cap is None:
        args.fps_cap = saved_fps_cap(settings_file)
    if args.fps_cap:
        env['PUNISHER_FRAME_CAP'] = str(args.fps_cap)
    if args.aspect != '4:3' and widescreen_capability(receipt):
        env.update(aspect_environment(args.aspect))
    report = dict(audio_backend='legacy-bypass' if args.legacy_audio else ('xemu-c' if args.gp_dsp else 'verified-gp-jit'),
                  gp_backend_sha256=digest(gp_jit) if gp_jit is not None else None,
                  executable=str(exe), executable_sha256=exe_hash, game_module=(receipt.get('game_module') or {}).get('sha256'), saves=str(saves),
                  seed_needed=not saves.exists(), fixture=str(FIXTURE) if use_fixture else None, scale=args.scale,
                  settings={k: v for k, v in env.items() if k.startswith(('RECOMP_', 'PUNISHER_'))})
    if args.check:
        print(json.dumps(report, indent=2))
        return 0
    with exclusive_session(profile / 'session.lock'):
        if use_fixture:
            report['seeded'] = seed_saves(FIXTURE, expected, saves)
        else:
            report['seeded'] = False
            saves.mkdir(parents=True, exist_ok=True)
        logs = profile / 'logs'
        logs.mkdir(exist_ok=True)
        stamp = datetime.now(timezone.utc).strftime('%Y%m%d_%H%M%S_%f')
        path = logs / (stamp + '.log')
        dump_path = path.with_suffix('.dmp')
        env['PUNISHER_CRASH_DUMP'] = str(dump_path)
        report['settings']['PUNISHER_CRASH_DUMP'] = str(dump_path)
        print('Native development build. Close the game window to end the session.')
        print('Saves:', saves)
        print('Log:', path)
        with path.open('w') as log:
            process = subprocess.Popen([str(exe)], cwd=ROOT, env=env, stdout=log,
                                       stderr=subprocess.STDOUT, creationflags=subprocess.CREATE_NO_WINDOW)
            try:
                report['exit_code'] = process.wait()
            except KeyboardInterrupt:
                process.terminate()
                report['exit_code'] = process.wait(timeout=5)
                report['interrupted'] = True
            finally:
                if use_fixture:
                    report['fixture_unchanged'] = inventory(FIXTURE) == expected
                report['crash_dump_written'] = dump_path.exists() and dump_path.stat().st_size > 0
                if report['crash_dump_written']:
                    report['crash_dump_sha256'] = digest(dump_path)
                if report.get('exit_code', 0) and not report.get('interrupted'):
                    try:
                        report['failed_build'] = preserve_failed_build(
                            exe, exe_hash, receipt.get('pdb_sha256'), logs / (stamp + '.build'))
                    except (OSError, ValueError) as error:
                        report['failed_build_error'] = str(error)
                path.with_suffix('.json').write_text(json.dumps(report, indent=2) + '\n')
        return report['exit_code']


if __name__ == '__main__':
    raise SystemExit(main())
