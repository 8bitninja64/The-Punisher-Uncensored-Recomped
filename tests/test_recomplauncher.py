"""recomplauncher.json and the --prepare setup step it names (docs/RECOMPLAUNCHER.md).

No game data: the build itself is exercised by a packaged run, not here.
"""
import contextlib
import io
import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
import first_start  # noqa: E402
import package_release  # noqa: E402


class Manifest(unittest.TestCase):
    def setUp(self):
        self.m = json.loads((ROOT / 'recomplauncher.json').read_text(encoding='utf-8'))

    def test_programs_are_the_package_launchers(self):
        # package_release.py writes Punisher.cmd, package_release_linux.py Punisher.sh.
        self.assertEqual(self.m['start']['program'], ['Punisher.cmd', 'Punisher.sh'])
        self.assertEqual(self.m['prepare']['program'], self.m['start']['program'])
        self.assertIn('Punisher.cmd', package_release.__doc__)

    def test_paths_match_the_launchers(self):
        def local(path):
            return ROOT / path.replace('{install}/', '')
        self.assertEqual(local(self.m['prepare']['done'][0]), first_start.MARKER)
        self.assertEqual(local(self.m['config'][0]['file'][0]['path']), ROOT / 'private/play/settings.ini')
        self.assertEqual([local(p) for p in self.m['saves']],
                         [ROOT / 'private/play/saves', ROOT / 'private/play/settings.ini'])

    def test_flags_exist_in_both_launchers(self):
        flags = {'--prepare', '--iso'} | {a for s in self.m['settings'] for c in s.get('choices', []) for a in c.get('args', [])}
        for launcher in ('scripts/play_native.py', 'scripts/play_native_linux.py'):
            text = (ROOT / launcher).read_text(encoding='utf-8')
            for flag in flags:
                self.assertIn(f"'{flag}'", text, f'{flag} in {launcher}')

    def test_settings_keys_are_the_f1_menu_keys(self):
        # The keys the settings shared by the F1 menu and Options > Recomp Options write.
        menu = (ROOT / 'src/ui/recomp_settings.c').read_text(encoding='utf-8')
        for key in ('render_scale', 'fps_cap', 'uncensored', 'widescreen', 'surround'):
            self.assertIn(f'{key}=%d', menu)


class Prepare(unittest.TestCase):
    def run_prepare(self, iso):
        with tempfile.TemporaryDirectory() as tmp, \
                mock.patch.object(first_start, 'MARKER', Path(tmp) / 'prepare.done'), \
                mock.patch.object(first_start, 'RUNNING', Path(tmp) / 'prepare.running'):
            out = io.StringIO()
            with contextlib.redirect_stdout(out), mock.patch.object(sys.stdout, 'reconfigure', create=True), \
                    mock.patch.object(sys.stderr, 'reconfigure', create=True):
                code = first_start.prepare(Path(tmp) / 'punisher_game.dll', iso)
            self.assertFalse((Path(tmp) / 'prepare.running').exists())
            return code, out.getvalue().splitlines()

    def test_no_disc_is_a_wrong_input(self):
        code, lines = self.run_prepare(None)
        self.assertNotEqual(code, 0)
        self.assertTrue(lines[-1].startswith('wrong-input game '))

    def test_another_file_is_a_wrong_input(self):
        with tempfile.NamedTemporaryFile(suffix='.iso', delete=False) as f:
            f.write(b'\0' * 65536)
        try:
            code, lines = self.run_prepare(f.name)
        finally:
            Path(f.name).unlink()
        self.assertNotEqual(code, 0)
        self.assertTrue(lines[-1].startswith('wrong-input game '), lines[-1])
        self.assertTrue(all(l.startswith(('progress ', 'wrong-input ', '[setup]')) for l in lines), lines)


if __name__ == '__main__':
    unittest.main()
