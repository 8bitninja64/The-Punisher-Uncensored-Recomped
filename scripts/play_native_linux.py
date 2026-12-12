"""Launch the native Linux build with the same play settings as Windows.

    python3 scripts/play_native_linux.py [--retail] [--fresh] [--scale 1|2|3]

The Linux counterpart of scripts/play_native.py (which stays Windows-only).
Same behaviour where the platforms allow it:
- uncensored by default (env-kill colour + the ISO-built blood-table overlay,
  hash-checked against make_overlay.PATCHED_TABLES_VPP); --retail restores
  the censored game; the in-game F1 menu toggles it live;
- keyboard on, saves and logs under private/play, one session at a time;
- the developer checkpoint fixture seeds the saves when present, --fresh
  starts an empty profile;
- GPU rendering (the OpenGL back end); --software selects the CPU executor;
- GP audio: the staged dsp56300 JIT shared object when present
  (build/linux/audio/punisher_gp_jit.so with its receipt), otherwise the xemu
  C interpreter, as Windows --gp-dsp; --legacy-audio is the diagnostic bypass;
- SDL game controllers with the same pinned gamecontrollerdb.txt;
- the same game-side defaults and rollback flags as Windows: widescreen 16:9,
  the game's vsync switch off with the RunPushBuffer return guard and fixup
  throttle, the PFB service, fast decode and draw merging (game_defaults).
"""
import argparse
from contextlib import contextmanager
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import subprocess
import sys

from benchmark_checkpoint import ROOT, FIXTURE, EXPECTED_XBE, digest, inventory
from play_native import (ASPECTS, RUNPB_RETURN_ENV, aspect_environment, saved_aspect, saved_fps_cap,
                         saved_render_scale, saved_switch, seed_saves, surround_environment, texture_pack_environment,
                         uncensor_environment)

EXE = ROOT / 'build/linux/punisher_linux'
GP_JIT = ROOT / 'build/linux/audio/punisher_gp_jit.so'


def controller_environment():
    pins = json.loads((ROOT / 'third_party/controllers/provenance.json').read_text())
    database = ROOT / 'third_party/controllers/gamecontrollerdb.txt'
    if not database.is_file() or digest(database) != pins['database']['sha256']:
        raise ValueError(f'{database} is missing or changed')
    # The system SDL2 reads the same mapping database Windows stages.
    return {'SDL_GAMECONTROLLERCONFIG_FILE': str(database)}


def audio_environment(legacy):
    if legacy:
        return {}, 'legacy-bypass'
    receipt = GP_JIT.with_suffix('.so.build.json')
    if GP_JIT.is_file() and receipt.is_file():
        data = json.loads(receipt.read_text())
        if data.get('exit_code') != 0 or data.get('so_sha256') != digest(GP_JIT):
            raise ValueError('GP JIT shared object does not match its build receipt')
        return {'PUNISHER_GP_DSP': '1', 'PUNISHER_GP_DLL': str(GP_JIT)}, 'verified-gp-jit'
    return {'PUNISHER_GP_DSP': '1'}, 'xemu-c'


# DXVK-native: built by setup_dxvk_deps.sh in a source checkout, shipped in build/linux/lib
# (the runtime's RUNPATH) in a release package.
DXVK_D3D11 = next((p for p in (ROOT / 'build/linux/lib/libdxvk_d3d11.so.0',
                               ROOT / 'build/linux-deps/dxvk/lib/libdxvk_d3d11.so.0') if p.is_file()),
                  ROOT / 'build/linux-deps/dxvk/lib/libdxvk_d3d11.so.0')


def renderer_defaults(args, profile):
    """The Windows renderer and its default settings (scripts/play_native.py
    play_environment and its options), on DXVK-native (docs/LINUX_DXVK.md),
    with the same rollback flags. --gl keeps the OpenGL back end, --software
    the CPU executor. The GPU frame hand-off (presenter) is not ported yet."""
    if args.software:
        return {'PUNISHER_RENDERER': 'software'}
    if args.gl or not DXVK_D3D11.is_file():
        return {'PUNISHER_RENDERER': 'gl'}
    env = {'PUNISHER_RENDERER': 'd3d11', 'PUNISHER_RESIDENT_PROGRAMS': '1', 'PUNISHER_COMPACT_INPUTS': '1',
           'PUNISHER_DEFERRED_READBACK': '1', 'PUNISHER_TEXTURE_WRITE_TRACKING': '1',
           'PUNISHER_PROTECTION_LEASES': '1'}
    if not args.scalar_registers:
        env['PUNISHER_REGISTER_SPANS'] = '1'
    if not args.unbatched_programs:
        env['PUNISHER_PROGRAM_BATCH'] = '1'
    if not args.cpu_fixed:
        env.update(PUNISHER_RESIDENT_FIXED='1', PUNISHER_FIXED_STATE_BATCHES='1')
        if not args.clear_fixed_indices:
            env['PUNISHER_FIXED_INDEX_EPOCH'] = '1'
    if not args.no_raw_program:
        env['PUNISHER_RAW_PROGRAM'] = '1'
    if not args.sync_semaphore:
        env['PUNISHER_ASYNC_SEMAPHORE'] = '1'
        if not args.sync_fence:
            env['PUNISHER_ASYNC_FENCE'] = '1'
        if not args.single_submit:
            env['PUNISHER_SUBMIT_THREAD'] = '1'
    if not args.cpu_fog:
        env['PUNISHER_GPU_FOG'] = '1'
    if not args.no_upload_ring:
        env['PUNISHER_VERTEX_UPLOAD_RING'] = '1'
    if not args.eager_swizzled_readback:
        env['PUNISHER_TRACK_SWIZZLED'] = '1'
    if not args.general_pixel_shader:
        env['PUNISHER_PS_SPEC'] = '1'
    if not args.no_render_worker:   # as Windows (docs/RENDER_WORKER.md)
        env['PUNISHER_RENDER_WORKER'] = '1'
        env['PUNISHER_EARLY_RELEASE'] = '1'
    if not args.no_vertex_cache:   # as Windows (docs/VERTEX_CACHE.md)
        env['PUNISHER_FIXED_VERTEX_CACHE'] = '1'
    if not args.word_dispatch:   # as Windows (docs/LOCKED_60.md)
        env['PUNISHER_PB_RUNS'] = '1'
    if not args.no_shader_cache:
        env['PUNISHER_SHADER_CACHE'] = str(profile / 'shader_cache')
    env.update(texture_pack_environment(getattr(args, 'dump_textures', False)))
    # Presentation, as Windows: the renderer presents to the window on the GPU
    # (src/renderer/window_present_linux.inc), and the F1 menu's render scale
    # (settings.ini in the profile) applies; --gdi-present keeps the window's
    # own presenter, --cpu-present the CPU frame copy.
    settings_file = profile / 'settings.ini'
    env['PUNISHER_SETTINGS'] = str(settings_file)
    explicit = getattr(args, 'render_scale', None) is not None
    scale = args.render_scale if explicit else saved_render_scale(settings_file)
    if not getattr(args, 'gdi_present', False):
        env['RECOMP_D3D_PRESENT'] = '1'
        if not getattr(args, 'cpu_present', False):
            env['PUNISHER_GPU_PRESENT'] = '1'
            if scale > 1:
                env['PUNISHER_RENDER_SCALE'] = str(scale)
        elif scale > 1 and explicit:
            raise ValueError('--render-scale needs the GPU frame hand-off (not --cpu-present)')
    elif scale > 1 and explicit:
        raise ValueError('--render-scale needs the GPU presenter (not --gdi-present)')
    return env


def game_defaults(args):
    """The same game-side defaults as scripts/play_native.py, with the same
    rollback flags: the code behind them is shared by both builds (framework
    pushbuffer walk, src/patches, src/probe_graphics_core.inc)."""
    env = {}
    if not args.serial_pfb:
        env['PUNISHER_PFB_SERVICE'] = '1'
    if not args.decode_reference:
        env['PUNISHER_DECODE_FAST'] = '1' if getattr(args, 'decode_level1', False) else '2'
    if not args.no_draw_merge:
        env['RECOMP_DRAW_MERGE'] = '1'
    # The RunPushBuffer return guard and fixup throttle, in every mode, and the
    # game's own vsync switch off, which needs that guard (docs/GUEST_VSYNC.md).
    if not args.no_runpb_guard:
        env.update(RUNPB_RETURN_ENV)
        if not args.guest_vsync:
            env['PUNISHER_GUEST_VSYNC'] = '0'
    elif args.guest_vsync_off:
        raise ValueError('--guest-vsync-off needs the runpb-return guard (not --no-runpb-guard)')
    env.update(aspect_environment('4:3' if args.aspect_4x3 else (getattr(args, 'aspect', None) or '16:9')))
    fps_cap = getattr(args, 'fps_cap', None)
    fps_cap = 60 if fps_cap is None else fps_cap
    if fps_cap:   # as Windows: the game thread's frame limiter (docs/LOCKED_60.md)
        env['PUNISHER_FRAME_CAP'] = str(fps_cap)
    return env


def play_environment(source, saves, scale, software):
    env = {k: v for k, v in source.items() if not k.startswith(('RECOMP_', 'PUNISHER_'))}
    env.update(PUNISHER_SAVE_DIR=str(saves), PUNISHER_RENDERER='software' if software else 'gl',
               RECOMP_FB_WINDOW='1', RECOMP_WINDOW_SCALE=str(scale), RECOMP_PRESENT_VSYNC='1',
               RECOMP_KEYBOARD='1', RECOMP_KEY_TAP_MS='50', RECOMP_UNIMPL_TRAP='1')
    return env


@contextmanager
def exclusive_session(path):
    import fcntl  # Linux only; the module itself imports anywhere (tests)
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open('a+b') as lock:
        try:
            fcntl.flock(lock.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError as error:
            raise RuntimeError('Another play session is using these saves') from error
        try:
            yield
        finally:
            fcntl.flock(lock.fileno(), fcntl.LOCK_UN)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--check', action='store_true', help='Validate inputs/settings without creating saves or launching')
    parser.add_argument('--iso', type=Path, help='Your disc image, for the first start (the game module is built from it once)')
    parser.add_argument('--prepare', action='store_true', help='Setup step for RecompLauncher: build the game from --iso without a window, print progress lines, then exit')
    parser.add_argument('--scale', type=int, choices=(1, 2, 3), default=1)
    parser.add_argument('--surround', action='store_true', default=None, help='5.1 surround sound (default: the saved Recomp Options choice, else stereo)')
    parser.add_argument('--stereo', dest='surround', action='store_false', help='Stereo sound')
    parser.add_argument('--retail', action='store_true', help='Play the censored retail presentation (uncensored is the default)')
    parser.add_argument('--fresh', action='store_true', help='Start a new profile from an empty save directory')
    parser.add_argument('--software', action='store_true', help='Render with the CPU NV2A executor')
    parser.add_argument('--gl', action='store_true', help='Rollback: the OpenGL back end instead of the Windows D3D11 renderer on DXVK')
    # Renderer rollbacks, named as in scripts/play_native.py.
    for flag, text in (('--scalar-registers', 'per-register state writes'), ('--cpu-fixed', 'fixed function on the CPU'),
                       ('--clear-fixed-indices', 'no fixed index epochs'), ('--unbatched-programs', 'no program batches'),
                       ('--no-raw-program', 'decoded program inputs'), ('--sync-semaphore', 'synchronous releases'),
                       ('--sync-fence', 'synchronous method-5 fences'), ('--single-submit', 'no submit thread'),
                       ('--cpu-fog', 'fog on the CPU path'), ('--no-upload-ring', 'a DISCARD map per upload'),
                       ('--eager-swizzled-readback', 'eager readback of swizzled targets'),
                       ('--general-pixel-shader', 'the general combiner pixel shader'), ('--no-render-worker', 'renderer calls on the command-walk thread'),
                       ('--no-vertex-cache', 'no vertex cache'), ('--word-dispatch', 'every GPU command word on its own'),
                       ('--no-shader-cache', 'compile shaders every start'), ('--decode-level1', 'decode fast level 1'),
                       ('--gdi-present', "the window's own presenter (SDL renderer)"),
                       ('--cpu-present', 'CPU frame copies instead of the GPU frame hand-off')):
        parser.add_argument(flag, action='store_true', help='Rollback: ' + text)
    parser.add_argument('--render-scale', type=int, choices=(1, 2, 3, 4), default=None,
                        help='Internal resolution multiple; default: the F1 menu choice saved in the profile, else 1')
    parser.add_argument('--legacy-audio', action='store_true', help='Explicit diagnostic control: the older audio bypass')
    # Rollbacks, named as in scripts/play_native.py.
    parser.add_argument('--aspect-4x3', action='store_true', help='Rollback: the original 4:3 projection and display')
    parser.add_argument('--dump-textures', action='store_true', help='Write each game texture once to mods/texture_dump, to make an HD texture pack (docs/TEXTURE_PACKS.md)')
    parser.add_argument('--aspect', choices=ASPECTS, help='Aspect ratio (default: the saved choice, else 16:9); 21:9 and 32:9 are ultrawide')
    parser.add_argument('--fps-cap', type=int, default=None, help='Frame-rate limit on the game thread (default: the F1 menu choice, else 60); 0 runs uncapped')
    parser.add_argument('--guest-vsync', action='store_true', help="Rollback: keep the game's own per-frame vsync wait")
    parser.add_argument('--guest-vsync-off', action='store_true', help='Compatibility: the default already turns the switch off')
    parser.add_argument('--no-runpb-guard', action='store_true', help='Rollback: no RunPushBuffer return guard/fixup throttle (also keeps the vsync wait)')
    parser.add_argument('--no-draw-merge', action='store_true', help='Rollback: submit every draw separately')
    parser.add_argument('--decode-reference', action='store_true', help='Rollback: the reference pushbuffer decode forms')
    parser.add_argument('--serial-pfb', action='store_true', help='Rollback: no PFB service thread')
    args = parser.parse_args()
    if not sys.platform.startswith('linux'):
        raise RuntimeError('This launcher is for the native Linux build; use scripts/play_native.py on Windows')
    if args.prepare:
        from first_start import prepare
        return prepare(EXE.parent / 'punisher_game.so', args.iso)
    # First start (module builds): translate and compile the game module from the disc.
    early = EXE.with_name(EXE.name + '.build.json')
    if early.is_file() and json.loads(early.read_text()).get('game_module'):
        from first_start import ensure_game_module
        ensure_game_module(EXE.parent / 'punisher_game.so', args.iso, check_only=args.check)
    if digest(ROOT / 'private/extracted/default.xbe') != EXPECTED_XBE:
        raise ValueError('Unsupported or modified XBE')
    if not EXE.is_file():
        raise FileNotFoundError(f'{EXE} not built; run python3 scripts/setup_from_iso.py')
    exe_hash = digest(EXE)
    receipt_path = EXE.with_name(EXE.name + '.build.json')
    receipt = json.loads(receipt_path.read_text()) if receipt_path.is_file() else {}
    if receipt and receipt.get('sha256') != exe_hash:
        raise ValueError('Executable does not match its build receipt')
    # The translated code as a separate module (PUNISHER_GAME_MODULE builds): the one this
    # build recorded, or one scripts/make_module.py compiled from this disc (its own receipt).
    if receipt.get('game_module'):
        module = EXE.parent / receipt['game_module']['file']
        module_hash = digest(module) if module.is_file() else None
        own = module.with_name(module.name + '.build.json')
        own = json.loads(own.read_text()) if own.is_file() else {}
        if module_hash is None:
            raise ValueError('Game module missing: run python3 scripts/make_module.py --iso YOUR.iso')
        if module_hash != receipt['game_module']['sha256'] and not (
                own.get('sha256') == module_hash and own.get('xbe_sha256') == EXPECTED_XBE):
            raise ValueError('Game module is not the one this build or make_module.py recorded: ' + str(module))
    profile = (ROOT / 'private/play').resolve()
    saves = (profile / 'saves').resolve()
    if not profile.is_relative_to((ROOT / 'private').resolve()) or not saves.is_relative_to(profile):
        raise ValueError('Play profile must remain inside private/play')
    use_fixture = not args.fresh and FIXTURE.with_suffix('.json').exists()
    expected = json.loads(FIXTURE.with_suffix('.json').read_text()) if use_fixture else None
    if use_fixture and inventory(FIXTURE) != expected:
        raise ValueError('Checkpoint fixture hashes changed')
    env = play_environment(os.environ, saves, args.scale, args.software)
    env.update(renderer_defaults(args, profile))
    audio, audio_name = audio_environment(args.legacy_audio)
    env.update(audio)
    env.update(controller_environment())
    # As Windows: the saved Recomp Options / F1 choices; --retail and --aspect-4x3 still win.
    if saved_switch(profile / 'settings.ini', 'uncensored') is False:
        args.retail = True
    if not args.aspect_4x3 and args.aspect is None:
        args.aspect = saved_aspect(profile / 'settings.ini') or '16:9'
    env.update(uncensor_environment(args.retail))
    env.update(surround_environment(args, profile / 'settings.ini'))
    if getattr(args, 'fps_cap', None) is None:   # as Windows: the F1 menu's saved choice, else 60
        args.fps_cap = saved_fps_cap(profile / 'settings.ini')
    env.update(game_defaults(args))
    report = dict(platform='linux', renderer=env['PUNISHER_RENDERER'], audio_backend=audio_name,
                  executable=str(EXE), executable_sha256=exe_hash, saves=str(saves),
                  seed_needed=not saves.exists(), fixture=str(FIXTURE) if use_fixture else None, scale=args.scale,
                  settings={k: v for k, v in env.items() if k.startswith(('RECOMP_', 'PUNISHER_', 'SDL_'))})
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
        path = logs / (datetime.now(timezone.utc).strftime('%Y%m%d_%H%M%S_%f') + '.log')
        print('Native Linux build. F1: menu. Close the game window to end the session.')
        print('Saves:', saves)
        print('Log:', path)
        with path.open('w') as log:
            process = subprocess.Popen([str(EXE)], cwd=ROOT, env=env, stdout=log, stderr=subprocess.STDOUT)
            try:
                report['exit_code'] = process.wait()
            except KeyboardInterrupt:
                process.terminate()
                report['exit_code'] = process.wait(timeout=5)
                report['interrupted'] = True
            finally:
                if use_fixture:
                    report['fixture_unchanged'] = inventory(FIXTURE) == expected
                path.with_suffix('.json').write_text(json.dumps(report, indent=2) + '\n')
        return report['exit_code']


if __name__ == '__main__':
    raise SystemExit(main())
