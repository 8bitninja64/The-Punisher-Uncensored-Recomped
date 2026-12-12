"""Windows and Linux launchers must set the same game and renderer settings
(user rule: the two builds are identical). Runs on Windows, where the Windows
launcher's --check needs the built executable; the Linux launcher's settings
come from its own functions (scripts/play_native_linux.py).

Only the keys listed in PLATFORM_ONLY may differ: window plumbing, audio and
controller plumbing, and paths. Presentation (GPU presenter, frame hand-off,
render scale) is the same on both (docs/LINUX_DXVK.md)."""
import argparse
import json
import subprocess
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))

PLATFORM_ONLY = {
    # Window plumbing: the Windows presenter's adapter choice and repaint mode,
    # and each window's own scale variable.
    'RECOMP_PRESENT_ON_CHANGE', 'RECOMP_PRESENT_ADAPTER', 'RECOMP_FB_WINDOW_SCALE', 'RECOMP_WINDOW_SCALE',
    # Audio and controllers: same features, platform plumbing.
    'PUNISHER_GP_DLL', 'PUNISHER_GP_DSP', 'PUNISHER_CONTROLLER_DIR', 'PUNISHER_SDL_CONTROLLERS',
    'SDL_GAMECONTROLLERCONFIG_FILE',
    # Paths.
    'PUNISHER_SAVE_DIR', 'PUNISHER_ASSET_OVERLAY', 'PUNISHER_SHADER_CACHE', 'PUNISHER_CRASH_DUMP',
    'PUNISHER_SETTINGS',
}


@unittest.skipUnless(sys.platform == 'win32', 'compares against the Windows launcher')
class LauncherParity(unittest.TestCase):
    def test_same_settings(self):
        check = subprocess.run([sys.executable, str(ROOT / 'scripts/play_native.py'), '--check'],
                               cwd=ROOT, capture_output=True, text=True)
        if check.returncode:
            self.skipTest('Windows launcher --check unavailable: ' + check.stderr.strip()[-200:])
        windows = json.loads(check.stdout)['settings']
        import play_native_linux as lin
        from play_native import saved_aspect, saved_fps_cap, saved_render_scale, saved_switch, surround_environment, uncensor_environment
        profile = ROOT / 'private/play/raw_candidate_1097'
        if not (profile / 'saves').is_dir():
            profile = ROOT / 'private/play'
        ini = profile / 'settings.ini'   # both launchers read the saved Recomp Options / F1 choices
        flags = argparse.Namespace(**{name: False for name in (
            'software', 'gl', 'scalar_registers', 'cpu_fixed', 'clear_fixed_indices', 'unbatched_programs',
            'no_raw_program', 'sync_semaphore', 'sync_fence', 'single_submit', 'cpu_fog', 'no_upload_ring',
            'eager_swizzled_readback', 'general_pixel_shader', 'no_render_worker', 'no_vertex_cache', 'word_dispatch', 'no_shader_cache', 'decode_level1',
            'guest_vsync', 'guest_vsync_off', 'no_runpb_guard', 'no_draw_merge',
            'decode_reference', 'serial_pfb', 'gdi_present', 'cpu_present')}, render_scale=saved_render_scale(ini),
            aspect_4x3=False, aspect=saved_aspect(ini) or '16:9', fps_cap=saved_fps_cap(ini))
        saved, lin.DXVK_D3D11 = lin.DXVK_D3D11, Path(__file__)  # as on a Linux build with DXVK
        try:
            linux = lin.play_environment({}, ROOT / 'private/play/saves', 1, False)
            linux.update(lin.renderer_defaults(flags, ROOT / 'private/play'))
            linux.update(lin.game_defaults(flags))
            linux.update(uncensor_environment(saved_switch(ini, 'uncensored') is False))
            linux.update(surround_environment(argparse.Namespace(), ini))
        finally:
            lin.DXVK_D3D11 = saved
        keys = (set(windows) | set(linux)) - PLATFORM_ONLY
        differences = {k: (windows.get(k), linux.get(k)) for k in sorted(keys) if windows.get(k) != linux.get(k)}
        self.assertEqual(differences, {}, 'Windows/Linux launcher settings differ')


if __name__ == '__main__':
    unittest.main()
