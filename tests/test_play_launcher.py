import contextlib
import importlib.util
import io
import json
import os
import shutil
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock

SCRIPTS = Path(__file__).resolve().parents[1] / 'scripts'
sys.path.insert(0, str(SCRIPTS))
spec = importlib.util.spec_from_file_location('play_native', SCRIPTS / 'play_native.py')
play = importlib.util.module_from_spec(spec)
spec.loader.exec_module(play)


class PlayLauncher(unittest.TestCase):
    def test_presenter_default_and_explicit_reference(self):
        # Inherited debug settings must not silently defeat the selected path.
        source={'RECOMP_D3D_PRESENT':'0','RECOMP_PRESENT_VSYNC':'0'}
        self.assertEqual(play.play_environment(source,Path('saves'),1)['RECOMP_D3D_PRESENT'],'0')
        env=play.play_environment(source,Path('saves'),1,d3d_present=True)
        self.assertEqual(env['RECOMP_D3D_PRESENT'],'1')
        self.assertEqual(env['RECOMP_PRESENT_VSYNC'],'1')
        self.assertEqual(env['RECOMP_PRESENT_ON_CHANGE'],'1')
        reference=play.play_environment(source,Path('saves'),1,d3d_present=False)
        self.assertEqual(reference['RECOMP_D3D_PRESENT'],'0')
        self.assertEqual(reference['RECOMP_PRESENT_VSYNC'],'1')
        self.assertNotIn('RECOMP_PRESENT_ON_CHANGE',reference)

    def test_presenter_requires_matching_event_patch(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);p=root/'patches/xboxrecomp/z-new-frame-presentation.patch'
            p.parent.mkdir(parents=True);p.write_bytes(b'fixture')
            receipt={'framework_patch_hashes':{p.name:play.digest(p)}}
            self.assertTrue(play.event_presenter_capability(receipt,root))
            self.assertFalse(play.event_presenter_capability({},root))
            p.write_bytes(b'changed')
            self.assertFalse(play.event_presenter_capability(receipt,root))

    def test_async_semaphore_requires_patch_and_current_sources(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);p=root/'patches/xboxrecomp/z-async-semaphore-release.patch'
            p.parent.mkdir(parents=True);p.write_bytes(b'fixture')
            names=('src/renderer/d3d11_renderer.cpp','src/probe_graphics.c')
            for n in names:(root/n).parent.mkdir(parents=True,exist_ok=True);(root/n).write_bytes(n.encode())
            receipt={'framework_patch_hashes':{p.name:play.digest(p)},
                     'source_sha256':{n.replace('/','\\'):play.digest(root/n) for n in names}}
            with mock.patch.object(play,'ROOT',root):
                self.assertTrue(play.async_semaphore_capability(receipt))
                self.assertFalse(play.async_semaphore_capability({}))
                (root/names[1]).write_bytes(b'changed')
                self.assertFalse(play.async_semaphore_capability(receipt))
                (root/names[1]).write_bytes(names[1].encode());p.write_bytes(b'changed')
                self.assertFalse(play.async_semaphore_capability(receipt))

    def test_widescreen_requires_patch_and_current_sources(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);p=root/'patches/xboxrecomp/z-display-aspect.patch'
            p.parent.mkdir(parents=True);p.write_bytes(b'fixture')
            names=('src/patches/widescreen/widescreen.c','src/probe_graphics.c')
            for n in names:(root/n).parent.mkdir(parents=True,exist_ok=True);(root/n).write_bytes(n.encode())
            receipt={'framework_patch_hashes':{p.name:play.digest(p)},
                     'source_sha256':{n.replace('/','\\'):play.digest(root/n) for n in names}}
            with mock.patch.object(play,'ROOT',root):
                self.assertTrue(play.widescreen_capability(receipt))
                self.assertFalse(play.widescreen_capability({}))
                (root/names[0]).write_bytes(b'changed')
                self.assertFalse(play.widescreen_capability(receipt))

    def test_gpu_present_requires_patch_and_current_sources(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);p=root/'patches/xboxrecomp/z-gpu-frame-handoff.patch'
            p.parent.mkdir(parents=True);p.write_bytes(b'fixture')
            names=('src/renderer/d3d11_renderer.cpp','src/probe_graphics.c')
            for n in names:(root/n).parent.mkdir(parents=True,exist_ok=True);(root/n).write_bytes(n.encode())
            receipt={'framework_patch_hashes':{p.name:play.digest(p)},
                     'source_sha256':{n.replace('/','\\'):play.digest(root/n) for n in names}}
            with mock.patch.object(play,'ROOT',root):
                self.assertTrue(play.gpu_present_capability(receipt))
                self.assertFalse(play.gpu_present_capability({}))
                p.write_bytes(b'changed')
                self.assertFalse(play.gpu_present_capability(receipt))

    def test_gpu_present_is_not_inherited(self):
        env=play.play_environment({'PUNISHER_GPU_PRESENT':'1','RECOMP_PRESENT_ADAPTER':'performance'},Path('saves'),1)
        self.assertNotIn('PUNISHER_GPU_PRESENT',env)
        self.assertNotIn('RECOMP_PRESENT_ADAPTER',env)

    def test_guest_vsync_off_requires_current_sources(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder)
            names=('src/patches/frame_sync/frame_sync.c','src/probe_graphics.c')
            for n in names:(root/n).parent.mkdir(parents=True,exist_ok=True);(root/n).write_bytes(n.encode())
            receipt={'source_sha256':{n.replace('/','\\'):play.digest(root/n) for n in names}}
            with mock.patch.object(play,'ROOT',root):
                self.assertTrue(play.guest_vsync_off_capability(receipt))
                self.assertFalse(play.guest_vsync_off_capability({}))
                (root/names[0]).write_bytes(b'changed')
                self.assertFalse(play.guest_vsync_off_capability(receipt))

    def test_runpb_return_requires_recorded_patch(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);(root/'patches/xboxrecomp').mkdir(parents=True)
            patch=root/'patches/xboxrecomp/zz-runpb-return.patch';patch.write_bytes(b'patch')
            receipt={'framework_patch_hashes':{patch.name:play.digest(patch)}}
            with mock.patch.object(play,'ROOT',root):
                self.assertTrue(play.runpb_return_capability(receipt))
                self.assertFalse(play.runpb_return_capability({}))
                patch.write_bytes(b'changed')
                self.assertFalse(play.runpb_return_capability(receipt))
        self.assertEqual(play.RUNPB_RETURN_ENV['RECOMP_PB_RUNPB_RETURN'],'1')

    def test_draw_merge_requires_patch(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);(root/'patches/xboxrecomp').mkdir(parents=True)
            patch=root/'patches/xboxrecomp/zz-draw-merge.patch';patch.write_bytes(b'patch')
            receipt={'framework_patch_hashes':{patch.name:play.digest(patch)}}
            with mock.patch.object(play,'ROOT',root):
                self.assertTrue(play.draw_merge_capability(receipt))
                self.assertFalse(play.draw_merge_capability({}))
                patch.write_bytes(b'changed')
                self.assertFalse(play.draw_merge_capability(receipt))

    def test_upload_ring_requires_current_renderer(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);name='src/renderer/d3d11_renderer.cpp'
            (root/name).parent.mkdir(parents=True);(root/name).write_bytes(b'renderer')
            receipt={'source_sha256':{name.replace('/','\\'):play.digest(root/name)}}
            with mock.patch.object(play,'ROOT',root):
                self.assertTrue(play.upload_ring_capability(receipt))
                self.assertFalse(play.upload_ring_capability({}))
                (root/name).write_bytes(b'changed')
                self.assertFalse(play.upload_ring_capability(receipt))

    def test_saved_fps_cap(self):
        with tempfile.TemporaryDirectory() as folder:
            path=Path(folder)/'settings.ini'
            self.assertEqual(play.saved_fps_cap(path),60)
            path.write_text('# menu\nrender_scale=2\nfps_cap=120\n')
            self.assertEqual(play.saved_fps_cap(path),120)
            self.assertEqual(play.saved_render_scale(path),2)
            path.write_text('fps_cap=0\n')
            self.assertEqual(play.saved_fps_cap(path),0)
            path.write_text('fps_cap=5\n')
            self.assertEqual(play.saved_fps_cap(path),60)

    def test_saved_switches(self):
        # Options > Recomp Options / F1: uncensored=, widescreen= (None = the launcher's default)
        with tempfile.TemporaryDirectory() as folder:
            path=Path(folder)/'settings.ini'
            self.assertIsNone(play.saved_switch(path,'uncensored'))
            path.write_text('# menu\nuncensored=0\nwidescreen=1\nfps_cap=60\n')
            self.assertIs(play.saved_switch(path,'uncensored'),False)
            self.assertIs(play.saved_switch(path,'widescreen'),True)
            path.write_text('uncensored=yes\nwidescreen=2\n')
            self.assertIsNone(play.saved_switch(path,'uncensored'))
            self.assertIsNone(play.saved_switch(path,'widescreen'))

    def test_saved_aspect(self):
        # widescreen=0..3 is 4:3, 16:9, 21:9, 32:9 (issue #3); 21:9 is shown at 64:27.
        with tempfile.TemporaryDirectory() as folder:
            path=Path(folder)/'settings.ini'
            self.assertIsNone(play.saved_aspect(path))
            for value,aspect in (('0','4:3'),('1','16:9'),('2','21:9'),('3','32:9')):
                path.write_text('widescreen='+value+'\n')
                self.assertEqual(play.saved_aspect(path),aspect)
            path.write_text('widescreen=4\n')
            self.assertIsNone(play.saved_aspect(path))
        self.assertEqual(play.aspect_environment('4:3'),{})
        self.assertEqual(play.aspect_environment('16:9'),{'PUNISHER_WIDESCREEN':'1','RECOMP_DISPLAY_ASPECT':'16:9'})
        self.assertEqual(play.aspect_environment('21:9'),{'PUNISHER_WIDESCREEN':'21:9','RECOMP_DISPLAY_ASPECT':'64:27'})
        self.assertEqual(play.aspect_environment('32:9'),{'PUNISHER_WIDESCREEN':'32:9','RECOMP_DISPLAY_ASPECT':'32:9'})

    def test_saved_render_scale(self):
        with tempfile.TemporaryDirectory() as folder:
            path=Path(folder)/'settings.ini'
            self.assertEqual(play.saved_render_scale(path),1)
            path.write_text('# menu\nrender_scale=3\n')
            self.assertEqual(play.saved_render_scale(path),3)
            path.write_text('render_scale=9\n')
            self.assertEqual(play.saved_render_scale(path),1)

    def test_surround(self):
        import argparse
        with tempfile.TemporaryDirectory() as folder:
            path=Path(folder)/'settings.ini';args=argparse.Namespace
            self.assertEqual(play.surround_environment(args(surround=None),path),{})
            path.write_text('surround=1\n')
            on={'RECOMP_AUDIO_SURROUND':'1'}
            self.assertEqual(play.surround_environment(args(surround=None),path),on)
            self.assertEqual(play.surround_environment(args(surround=False),path),{})
            self.assertEqual(play.surround_environment(args(surround=True),Path(folder)/'none'),on)
            self.assertEqual(play.surround_environment(args(surround=True,legacy_audio=True),path),{})

    def test_ps_spec_requires_current_sources(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);names=['src/renderer/ps_spec.h','src/renderer/nv2a.hlsl','src/renderer/d3d11_renderer.cpp']
            for name in names:(root/name).parent.mkdir(parents=True,exist_ok=True);(root/name).write_bytes(name.encode())
            receipt={'source_sha256':{name.replace('/','\\'):play.digest(root/name) for name in names}}
            with mock.patch.object(play,'ROOT',root):
                self.assertTrue(play.ps_spec_capability(receipt))
                self.assertFalse(play.ps_spec_capability({}))
                (root/names[1]).write_bytes(b'changed')
                self.assertFalse(play.ps_spec_capability(receipt))

    def test_gpu_fog_requires_patch_and_sources(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);(root/'patches/xboxrecomp').mkdir(parents=True)
            patch=root/'patches/xboxrecomp/zz-gpu-fog.patch';patch.write_bytes(b'patch')
            names=('src/renderer/d3d11_renderer.cpp','src/renderer/resident_geometry.hlsl','src/renderer/fixed_function.hlsl','src/renderer/resident_program.cpp')
            for n in names:(root/n).parent.mkdir(parents=True,exist_ok=True);(root/n).write_bytes(n.encode())
            receipt={'framework_patch_hashes':{patch.name:play.digest(patch)},'source_sha256':{n.replace('/','\\'):play.digest(root/n) for n in names}}
            with mock.patch.object(play,'ROOT',root):
                self.assertTrue(play.gpu_fog_capability(receipt))
                self.assertFalse(play.gpu_fog_capability({}))
                (root/names[1]).write_bytes(b'changed')
                self.assertFalse(play.gpu_fog_capability(receipt))
        self.assertEqual(play.RUNPB_RETURN_ENV['PUNISHER_FIXUP_THROTTLE'],'40')

    def test_shader_cache_requires_current_sources(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder)
            names=('src/renderer/shader_cache.h','src/renderer/d3d11_renderer.cpp')
            for n in names:(root/n).parent.mkdir(parents=True,exist_ok=True);(root/n).write_bytes(n.encode())
            receipt={'source_sha256':{n.replace('/','\\'):play.digest(root/n) for n in names}}
            with mock.patch.object(play,'ROOT',root):
                self.assertTrue(play.shader_cache_capability(receipt))
                self.assertFalse(play.shader_cache_capability({}))
                (root/names[0]).write_bytes(b'changed')
                self.assertFalse(play.shader_cache_capability(receipt))

    def test_decode_fast_requires_patch_and_renderer(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder)
            patch=root/'patches/xboxrecomp/z-decode-hot-paths.patch';patch.parent.mkdir(parents=True);patch.write_bytes(b'patch')
            renderer=root/'src/renderer/d3d11_renderer.cpp';renderer.parent.mkdir(parents=True);renderer.write_bytes(b'renderer')
            receipt={'framework_patch_hashes':{patch.name:play.digest(patch)},
                     'source_sha256':{'src'+'\\'+'renderer'+'\\'+'d3d11_renderer.cpp':play.digest(renderer)}}
            with mock.patch.object(play,'ROOT',root):
                self.assertTrue(play.decode_fast_capability(receipt))
                self.assertFalse(play.decode_fast_capability({}))
                renderer.write_bytes(b'changed')
                self.assertFalse(play.decode_fast_capability(receipt))

    def test_decode_fast2_requires_both_patches(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder)
            first=root/'patches/xboxrecomp/z-decode-hot-paths.patch';first.parent.mkdir(parents=True);first.write_bytes(b'one')
            second=root/'patches/xboxrecomp/zz-decode-hot-paths-2.patch';second.write_bytes(b'two')
            renderer=root/'src/renderer/d3d11_renderer.cpp';renderer.parent.mkdir(parents=True);renderer.write_bytes(b'renderer')
            receipt={'framework_patch_hashes':{first.name:play.digest(first),second.name:play.digest(second)},
                     'source_sha256':{'src'+'\\'+'renderer'+'\\'+'d3d11_renderer.cpp':play.digest(renderer)}}
            with mock.patch.object(play,'ROOT',root):
                self.assertTrue(play.decode_fast2_capability(receipt))
                second.write_bytes(b'changed')
                self.assertFalse(play.decode_fast2_capability(receipt))
                self.assertTrue(play.decode_fast_capability(receipt))

    def test_decode_fast_is_not_inherited(self):
        env=play.play_environment({'PUNISHER_DECODE_FAST':'1','PUNISHER_DECODE_VERIFY':'1'},Path('saves'),1)
        self.assertNotIn('PUNISHER_DECODE_FAST',env)
        self.assertNotIn('PUNISHER_DECODE_VERIFY',env)

    def test_shader_cache_is_not_inherited(self):
        env=play.play_environment({'PUNISHER_SHADER_CACHE':'x','PUNISHER_SHADER_CACHE_VERIFY':'1'},Path('saves'),1)
        self.assertNotIn('PUNISHER_SHADER_CACHE',env)
        self.assertNotIn('PUNISHER_SHADER_CACHE_VERIFY',env)

    def test_guest_vsync_is_not_inherited(self):
        env=play.play_environment({'PUNISHER_GUEST_VSYNC':'0','RECOMP_PB_RUNPB_RETURN':'1','RECOMP_PB_RING_DEVICE':'1'},Path('saves'),1)
        self.assertNotIn('PUNISHER_GUEST_VSYNC',env)
        self.assertNotIn('RECOMP_PB_RUNPB_RETURN',env)
        self.assertNotIn('RECOMP_PB_RING_DEVICE',env)

    def test_widescreen_is_not_inherited(self):
        env=play.play_environment({'PUNISHER_WIDESCREEN':'1','RECOMP_DISPLAY_ASPECT':'16:9'},Path('saves'),1)
        self.assertNotIn('PUNISHER_WIDESCREEN',env)
        self.assertNotIn('RECOMP_DISPLAY_ASPECT',env)

    def test_async_semaphore_is_not_inherited(self):
        env=play.play_environment({'PUNISHER_ASYNC_SEMAPHORE':'1','PUNISHER_ASYNC_FENCE':'1'},Path('saves'),1)
        self.assertNotIn('PUNISHER_ASYNC_SEMAPHORE',env)
        self.assertNotIn('PUNISHER_ASYNC_FENCE',env)

    def test_indexed_program_selection_strips_inherited_audit(self):
        source={'PUNISHER_PROGRAM_BATCH':'1','PUNISHER_PROGRAM_BATCH_AUDIT':'1','PUNISHER_PROGRAM_BATCH_BROKEN':'1'}
        self.assertNotIn('PUNISHER_PROGRAM_BATCH',play.play_environment(source,Path('saves'),1))
        env=play.play_environment(source,Path('saves'),1,indexed_programs=True)
        self.assertEqual(env['PUNISHER_PROGRAM_BATCH'],'1')
        self.assertNotIn('PUNISHER_PROGRAM_BATCH_AUDIT',env)
        self.assertNotIn('PUNISHER_PROGRAM_BATCH_BROKEN',env)

    def test_indexed_program_shader_receipts(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);names=['src/renderer/resident_program.cpp','src/renderer/resident_program.h']
            for n in names:
                p=root/n;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(n.encode())
            receipt={'source_sha256':{n:play.digest(root/n) for n in names}}
            with mock.patch('fixed_batches.indexed_fixed_capability',return_value=True):
                self.assertTrue(play.indexed_program_capability(receipt,root))
                for n in names:
                    p=root/n;old=p.read_bytes();p.write_bytes(b'changed')
                    self.assertFalse(play.indexed_program_capability(receipt,root));p.write_bytes(old)
            with mock.patch('fixed_batches.indexed_fixed_capability',return_value=False):
                self.assertFalse(play.indexed_program_capability(receipt,root))

    def test_fixed_index_epochs_require_explicit_gpu_selection(self):
        source={'PUNISHER_FIXED_INDEX_EPOCH':'1'}
        for kwargs in ({}, {'fixed_index_epochs':True}, {'indexed_fixed':True}):
            self.assertNotIn('PUNISHER_FIXED_INDEX_EPOCH',play.play_environment(source,Path('saves'),1,**kwargs))
        selected=play.play_environment(source,Path('saves'),1,indexed_fixed=True,fixed_index_epochs=True)
        self.assertEqual(selected['PUNISHER_FIXED_INDEX_EPOCH'],'1')

    def test_fixed_index_receipt_requires_exact_patch(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);patch=root/'patches/xboxrecomp/z-fixed-index-epoch.patch'
            patch.parent.mkdir(parents=True);patch.write_bytes(b'fixture')
            receipt={'framework_patch_hashes':{patch.name:play.digest(patch)}}
            self.assertTrue(play.fixed_index_capability(receipt,root))
            self.assertFalse(play.fixed_index_capability({},root))
            patch.write_bytes(b'changed')
            self.assertFalse(play.fixed_index_capability(receipt,root))

    def test_indexed_fixed_is_explicit_and_does_not_inherit_diagnostics(self):
        source={'PUNISHER_FIXED_STATE_BATCHES':'1','PUNISHER_FIXED_BATCH_AUDIT':'1',
                'PUNISHER_FIXED_STATE_CACHE_TEST':'1','PUNISHER_RESIDENT_FIXED':'1'}
        control=play.play_environment(source,Path('saves'),1)
        self.assertNotIn('PUNISHER_RESIDENT_FIXED',control)
        selected=play.play_environment(source,Path('saves'),1,indexed_fixed=True)
        self.assertEqual(selected['PUNISHER_FIXED_STATE_BATCHES'],'1')
        self.assertEqual(selected['PUNISHER_RESIDENT_FIXED'],'1')
        self.assertNotIn('PUNISHER_FIXED_BATCH_AUDIT',selected)
        self.assertNotIn('PUNISHER_FIXED_STATE_CACHE_TEST',selected)

    def test_indexed_fixed_receipt_requires_runtime_renderer_and_shader(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);patch=root/'patches/xboxrecomp/z-indexed-fixed-state.patch'
            patch.parent.mkdir(parents=True);patch.write_bytes(b'fixture patch')
            files=['src/renderer/d3d11_renderer.cpp','src/renderer/fixed_function.hlsl']
            for name in files:
                p=root/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(name.encode())
            receipt={'framework_patch_hashes':{patch.name:play.digest(patch)},
                     'source_sha256':{name.replace('/','\\'):play.digest(root/name) for name in files}}
            self.assertTrue(play.indexed_fixed_capability(receipt,root))
            self.assertFalse(play.indexed_fixed_capability({},root))
            for path in [patch,*[root/name for name in files]]:
                original=path.read_bytes();path.write_bytes(b'changed')
                self.assertFalse(play.indexed_fixed_capability(receipt,root));path.write_bytes(original)

    def test_register_spans_are_explicit_and_do_not_inherit_audit(self):
        source={'PUNISHER_REGISTER_SPANS':'1','PUNISHER_REGISTER_SPAN_AUDIT':'1'}
        control=play.play_environment(source,Path('saves'),1)
        self.assertNotIn('PUNISHER_REGISTER_SPANS',control)
        selected=play.play_environment(source,Path('saves'),1,register_spans=True)
        self.assertEqual(selected['PUNISHER_REGISTER_SPANS'],'1')
        self.assertNotIn('PUNISHER_REGISTER_SPAN_AUDIT',selected)


    def test_gp_backend_is_explicit_and_verified_before_play(self):
        source = {'PUNISHER_GP_DSP': '1', 'PUNISHER_GP_DLL': 'inherited.dll',
                  'PUNISHER_HRTF_OPTIMIZED': '1', 'RECOMP_PAD_SCRIPT': 'fire'}
        ordinary = play.play_environment(source, Path('saves'), 1)
        self.assertNotIn('PUNISHER_GP_DSP', ordinary)
        self.assertNotIn('PUNISHER_GP_DLL', ordinary)
        interpreted = play.play_environment(source, Path('saves'), 1, gp_dsp=True)
        self.assertEqual(interpreted['PUNISHER_GP_DSP'], '1')
        self.assertNotIn('PUNISHER_GP_DLL', interpreted)
        with tempfile.TemporaryDirectory() as folder:
            dll = Path(folder)/'backend with spaces.dll'
            dll.write_bytes(b'synthetic identity fixture, never loaded')
            receipt = dict(exit_code=0, dll_sha256=play.digest(dll),
                           donor_commit='aa54c34cae1c09410d74c69a44210a9867fe2d16',
                           archive_sha256='ff031c6daf89f4c2c78a5943920bf483b044e8ec805feaf1efe32c80f991b09c')
            dll.with_suffix('.dll.build.json').write_text(json.dumps(receipt))
            selected = play.play_environment(source, Path('saves'), 1, gp_jit=dll)
            self.assertEqual(selected['PUNISHER_GP_DSP'], '1')
            self.assertEqual(selected['PUNISHER_GP_DLL'], str(dll.resolve()))
            self.assertNotIn('PUNISHER_HRTF_OPTIMIZED', selected)
            self.assertNotIn('RECOMP_PAD_SCRIPT', selected)
            with self.assertRaises(ValueError):
                play.play_environment(source, Path('saves'), 1, gp_dsp=True, gp_jit=dll)
            dll.write_bytes(b'changed binary after receipt')
            with self.assertRaises(ValueError):
                play.play_environment(source, Path('saves'), 1, gp_jit=dll)

    @unittest.skipUnless(os.name == 'nt' and (SCRIPTS.parent/'build/native/RelWithDebInfo/test_crash_dump.exe').exists(),
                         'Build the Windows synthetic crash fixture first')
    def test_actual_child_crash_preserves_dump_and_build(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder).resolve()
            exe = root/'build/native/RelWithDebInfo/punisher_probe.exe'
            exe.parent.mkdir(parents=True)
            shutil.copy2(SCRIPTS.parent/'build/native/RelWithDebInfo/test_crash_dump.exe', exe)
            pdb = exe.with_suffix('.pdb')
            shutil.copy2(SCRIPTS.parent/'build/native/RelWithDebInfo/test_crash_dump.pdb', pdb)
            exe.with_suffix('.exe.build.json').write_text(json.dumps(
                dict(sha256=play.digest(exe), pdb_sha256=play.digest(pdb))))
            xbe = root/'private/extracted/default.xbe'; xbe.parent.mkdir(parents=True)
            xbe.write_bytes(b'synthetic launcher fixture, not a game')
            fixture = root/'private/benchmarks/fixture'; fixture.mkdir(parents=True)
            (fixture/'save').write_bytes(b'synthetic profile')
            fixture.with_suffix('.json').write_text(json.dumps(play.inventory(fixture)))
            with mock.patch.object(play, 'ROOT', root), mock.patch.object(play, 'FIXTURE', fixture), \
                 mock.patch.object(play, 'EXPECTED_XBE', play.digest(xbe)), \
                 mock.patch.object(sys, 'argv', ['play_native.py','--legacy-audio']):
                result = play.main()
            self.assertEqual(result, 0xC0000005)
            logs = list((root/'private/play/logs').glob('*.json'))
            self.assertEqual(len(logs), 1)
            report = json.loads(logs[0].read_text())
            self.assertTrue(report['fixture_unchanged'])
            self.assertTrue(report['crash_dump_written'])
            dump = logs[0].with_suffix('.dmp')
            self.assertEqual(dump.read_bytes()[:4], b'MDMP')
            self.assertEqual(play.digest(dump), report['crash_dump_sha256'])
            self.assertTrue(report['failed_build']['pdb_matches_receipt'])
            archive = Path(report['failed_build']['directory'])
            self.assertEqual(play.digest(archive/exe.name), play.digest(exe))
            with play.exclusive_session(root/'private/play/session.lock'): pass

    def test_player_without_fixture_starts_empty_profile(self):
        # A player has only the ISO: no developer checkpoint fixture exists.
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder).resolve()
            exe = root/'build/native/RelWithDebInfo/punisher_probe.exe'
            exe.parent.mkdir(parents=True)
            shutil.copy2(SCRIPTS.parent/'build/native/RelWithDebInfo/test_crash_dump.exe', exe)
            xbe = root/'private/extracted/default.xbe'; xbe.parent.mkdir(parents=True)
            xbe.write_bytes(b'synthetic launcher fixture, not a game')
            missing = root/'private/benchmarks/absent_fixture'
            with mock.patch.object(play, 'ROOT', root), mock.patch.object(play, 'FIXTURE', missing), \
                 mock.patch.object(play, 'EXPECTED_XBE', play.digest(xbe)), \
                 mock.patch.object(sys, 'argv', ['play_native.py','--legacy-audio']):
                play.main()
            saves = root/'private/play/saves'
            self.assertTrue(saves.is_dir())
            self.assertFalse(missing.exists())
            report = json.loads(next((root/'private/play/logs').glob('*.json')).read_text())
            self.assertFalse(report['seeded'])
            self.assertIsNone(report['fixture'])
            self.assertNotIn('fixture_unchanged', report)

    def test_saved_recomp_options_reach_the_next_start(self):
        # Options > Recomp Options / F1 write settings.ini; the next start applies it.
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder).resolve()
            exe = root/'build/native/RelWithDebInfo/punisher_probe.exe'
            exe.parent.mkdir(parents=True)
            shutil.copy2(SCRIPTS.parent/'build/native/RelWithDebInfo/test_crash_dump.exe', exe)
            xbe = root/'private/extracted/default.xbe'; xbe.parent.mkdir(parents=True)
            xbe.write_bytes(b'synthetic launcher fixture, not a game')
            ini = root/'private/play/settings.ini'; ini.parent.mkdir(parents=True)
            def check(*flags):
                out = io.StringIO()
                with mock.patch.object(play, 'ROOT', root), \
                     mock.patch.object(play, 'FIXTURE', root/'private/benchmarks/absent_fixture'), \
                     mock.patch.object(play, 'EXPECTED_XBE', play.digest(xbe)), \
                     mock.patch.object(play, 'widescreen_capability', lambda receipt: True), \
                     mock.patch.object(sys, 'argv', ['play_native.py', '--check', '--legacy-audio', *flags]), \
                     contextlib.redirect_stdout(out):
                    play.main()
                return json.loads(out.getvalue()[out.getvalue().index('{'):])['settings']
            ini.write_text('uncensored=0\nwidescreen=0\nfps_cap=120\n')
            saved = check()
            self.assertEqual(saved['PUNISHER_ENV_KILL_COLOR'], '0')
            self.assertEqual(saved['PUNISHER_ASSET_OVERLAY'], '0')
            self.assertEqual(saved['PUNISHER_FRAME_CAP'], '120')
            self.assertNotIn('PUNISHER_WIDESCREEN', saved)
            self.assertEqual(saved['PUNISHER_SETTINGS'], str(ini))
            ini.write_text('widescreen=3\n')
            self.assertEqual((check()['PUNISHER_WIDESCREEN'],check()['RECOMP_DISPLAY_ASPECT']),('32:9','32:9'))
            self.assertEqual(check('--aspect','21:9')['RECOMP_DISPLAY_ASPECT'],'64:27')
            self.assertNotIn('PUNISHER_WIDESCREEN',check('--aspect-4x3'))
            ini.write_text('uncensored=1\n')
            self.assertEqual(check()['PUNISHER_ENV_KILL_COLOR'], '1')
            self.assertEqual(check('--retail')['PUNISHER_ENV_KILL_COLOR'], '0')   # the flag still wins

    def test_failed_build_preserves_exact_executable_and_verified_symbols(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder); exe = root/'game.exe'; pdb = root/'game.pdb'
            exe.write_bytes(b'original executable'); pdb.write_bytes(b'original symbols')
            exe.with_suffix('.exe.build.json').write_text('{"receipt": true}')
            target = root/'failure.build'
            result = play.preserve_failed_build(exe, play.digest(exe), play.digest(pdb), target)
            exe.write_bytes(b'later rebuild'); pdb.write_bytes(b'later symbols')
            self.assertEqual((target/'game.exe').read_bytes(), b'original executable')
            self.assertEqual((target/'game.pdb').read_bytes(), b'original symbols')
            self.assertTrue(result['pdb_matches_receipt'])
            self.assertEqual(json.loads((target/'manifest.json').read_text()), result)
            with self.assertRaises(FileExistsError):
                play.preserve_failed_build(exe, play.digest(exe), None, target)

    def test_changed_build_is_not_mislabeled_and_symbols_are_not_assumed(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder); exe = root/'game.exe'; exe.write_bytes(b'original')
            expected = play.digest(exe); exe.write_bytes(b'rebuilt')
            with self.assertRaises(ValueError):
                play.preserve_failed_build(exe, expected, None, root/'wrong.build')
            self.assertFalse((root/'wrong.build').exists())
            result = play.preserve_failed_build(exe, play.digest(exe), 'missing-pdb', root/'missing.build')
            self.assertFalse(result['pdb_matches_receipt'])
            result = play.preserve_failed_build(exe, play.digest(exe), None, root/'unknown.build')
            self.assertIsNone(result['pdb_matches_receipt'])

    def test_diagnostics_cannot_leak_into_play(self):
        env = play.play_environment({'PATH': 'keep', 'RECOMP_PAD_SCRIPT': 'fire',
            'PUNISHER_BENCH_FRAMES': '1', 'RECOMP_WATCHDOG_SECS': '2',
            'PUNISHER_RENDERDOC_DLL': 'capture.dll', 'RECOMP_CLOSE_KEEPS_RUNNING': '1'}, Path('saves'), 2)
        self.assertEqual(env['PATH'], 'keep')
        for name in ('RECOMP_PAD_SCRIPT', 'PUNISHER_BENCH_FRAMES', 'RECOMP_WATCHDOG_SECS',
                     'PUNISHER_RENDERDOC_DLL', 'RECOMP_CLOSE_KEEPS_RUNNING'):
            self.assertNotIn(name, env)
        self.assertEqual(env['PUNISHER_RENDERER'], 'd3d11')
        self.assertEqual(env['PUNISHER_COMPACT_INPUTS'], '1')
        self.assertEqual(env['PUNISHER_PROTECTION_LEASES'], '1')

    def test_verified_seed_preserves_later_progress(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder); source = root/'fixture'; source.mkdir()
            (source/'save').write_bytes(b'checkpoint'); expected = play.inventory(source)
            dest = root/'play'/'saves'
            self.assertTrue(play.seed_saves(source, expected, dest))
            (dest/'save').write_bytes(b'new progress')
            self.assertFalse(play.seed_saves(source, expected, dest))
            self.assertEqual((dest/'save').read_bytes(), b'new progress')
            self.assertEqual(play.inventory(source), expected)

    def test_bad_fixture_does_not_create_save_copy(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder); source = root/'fixture'; source.mkdir()
            (source/'save').write_bytes(b'checkpoint'); expected = play.inventory(source)
            (source/'save').write_bytes(b'changed'); dest = root/'play'/'saves'
            with self.assertRaises(ValueError): play.seed_saves(source, expected, dest)
            self.assertFalse(dest.exists())

    @unittest.skipUnless(os.name == 'nt', 'Windows save-session lock')
    def test_second_session_cannot_share_play_saves(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder)/'session.lock'
            with play.exclusive_session(path):
                with self.assertRaises(RuntimeError):
                    with play.exclusive_session(path): self.fail('second session acquired lock')
            with play.exclusive_session(path): pass


if __name__ == '__main__':
    unittest.main()
