# Progress — 2026-11-18
2026-12-14 (GitHub issues #4, #5): #4 "tin can" 5.1: the APU decoded the HRTF taps of 3D sounds wrongly (inherited from xemu) and sent the filtered left ear to centre, LFE and reverb. Framework patch console-voice-filters takes the console-measured behaviour from xemu PR 3105 (raddad772): taps as minifloats, dry routes 4-7, plain SVF, ParaEQ, I3DL2 low-passes, 8-point resampler; src/audio_hrtf.h and its exactness probe follow. Same-route captures: L/R correlation -0.65..-0.9 -> positive, 0.2-3 kHz about +5 dB and 3-8 kHz about +10 dB against the bass, in stereo too (docs/SURROUND.md). The 2026-12-12 note that blamed the game's crosstalk program was wrong. Measured, not heard on real 5.1. #5 action camera: no defect; the game itself zooms in (60 -> 45 degrees), and the same moment at 32:9 is the 16:9 frame plus both sides (cam_32). #5 resolution: F1 > Graphics showed 4:3 sizes; it now shows the real ones (5120x1920 for 4x at 32:9), the size running now, and that a switch to 32:9 needs a restart. Linux (WSL) at 3336024: regenerated, built, ctest 41/41, live run at 32:9 with surround reached gameplay, 0 faults. Local master, not published.
2026-12-12 (GitHub issues #5, #4): #5 ultrawide: the v0.3.0 claim that the 32:9 3D view was correct was wrong; the game keeps the horizontal FOV and derives the vertical one, so 32:9 showed half the height. src/patches/ultrawide.inc (shared) widens the camera FOV at 21:9/32:9 (16:9 height kept, LOD distances kept) and gives the HUD, menus and text their 4:3 shape in the middle, clip rectangles included; at 32:9 the renderer draws 2x the width per Render Scale step (framework patch wide-handoff-frames). 16:9 and 4:3 unchanged (docs/WIDESCREEN.md). #4 5.1: the game has its own Dolby Digital mix; RECOMP_AUDIO_SURROUND=1 tells it the console is set to surround and the GP's bins 0-5 go out as six channels (stereo mixdown otherwise), framework patch surround-output, docs/SURROUND.md. Setting Surround Sound (surround=, --surround/--stereo, Recomp Options, F1, RecompLauncher), off by default, next start. Measured, not heard on real 5.1. Open: stereo plays only bins 0/1, so 2D sounds may be quieter than on a console. Windows ctest 110/110; Linux (WSL) build with regenerated code, ctest 41/41, and a live run at 32:9 with surround reached gameplay (two-channel device, mixdown active). Published as 7a4168a, released as v0.3.1 (the downloaded Windows package was set up from the disc and launched at 32:9 with surround), replies posted on #4 and #5 (both left open for the reporters).
2026-12-10 (GitHub issue #1, HD textures): texture packs (docs/TEXTURE_PACKS.md). DDS files named after a 64-bit hash of the guest texture data, in mods/textures, replace game textures at any size with the same shape (32-bit, BC1-BC5, BC7, mipmaps); --dump-textures writes the game's textures to mods/texture_dump. Shared renderer, so Windows and Linux alike. Movies, render targets and cube maps are excluded. In game: 260 textures dumped in the Crackhouse, a test pack of all 260 (2x BGRA and 4x BC1 with mips) loaded and visible, 0 faults (texture_pack_01/02). Windows ctest 109/109.
2026-12-10 (GitHub issues #3, #4): #4 pads: SDL 2.32 sees raw-input pads (Xbox One/Series, DS4Windows/Steam virtual pads) only through window messages, which the controller worker never pumped; it now sets SDL_JOYSTICK_THREAD and pumps (src/runtime/controller_sdl.c). Probe checks pass; no physical Xbox/DualSense pad tested here. #4 mono: menus and gameplay were bit-identical L/R. Framework patch hrtf-stereo: the VP re-applies a 3D voice's HRTF entry when the game rewrites it (about 13,000 rewrites per run were ignored), keeps the right ear for unity/zero coefficients, and maps HRTF submix slots to ears (the game routes 6, 8, 7, 9). Gameplay L/R correlation 0.49-0.94 (audio_stereo_14), 0 faults; xemu has the same defects. #3 ultrawide: the widescreen setting is now an aspect ratio, 4:3 / 16:9 / 21:9 (64:27) / 32:9 (widescreen=0..3, old values valid), in Recomp Options (Aspect Ratio), F1 (W cycles), both launchers (--aspect) and RecompLauncher. Framework patch window-fit-desktop shrinks a window wider than the desktop to fit, keeping its shape (Windows and SDL). Verified at 32:9 in gameplay and a live 32:9 -> 21:9 -> 16:9 change (ultrawide_02). HUD and menus stretch, as with the game's own 16:9. Windows ctest 108/108, launcher tests 50/50; Linux (WSL) build clean, ctest 39/39 (no Linux live run). Local master, not pushed or published.
2026-12-10 (Recomp Options): The recomp settings are now in the game's own Options menu (docs/RECOMP_OPTIONS.md): a fifth entry, Recomp Options, opens the game's Game Settings screen with our rows (Uncensored, Widescreen, Fullscreen, Frame Rate, Render Scale, Cheats subpage, Restore Default Settings), from the Apartment and the in-game pause menu. Wrappers on 6 menu functions (src/patches/recomp_options.inc, shared Windows/Linux); one settings backend (src/ui/recomp_settings.c) for this page and the F1 overlay, which stays as a fallback. settings.ini gains uncensored= and widescreen=, read by both launchers (--retail/--aspect-4x3 still win); RecompLauncher sets them as ini keys. Verified on Windows with pad and keyboard (tools/menu_probe/drive.py, recomp_options_02..05). Windows ctest 108/108, launcher tests 46/46; Linux (WSL) build clean, ctest 39/39, scripted run changed Frame Rate in the page. Branch recomp-options, not merged or pushed.
2026-12-08 (RecompLauncher): recomplauncher.json at the repo root ships at the top of both packages (docs/RECOMPLAUNCHER.md): Easy Setup from the player's Xbox ISO (xdvdfs default.xbe; Redump USA 41851 dump, CRC32 c98cc0f4, matches the project ISO), a windowless --prepare setup step (scripts/first_start.py prepare(): progress lines, wrong-input on a wrong file, 'Already built' when the module matches this release, cleanup after a cut-short run, Zig caches in {data}/cache), settings (Uncensored, aspect, render_scale, fps_cap), saves, logs. Packaged Windows test: cut-short run cleaned up and rebuilt (12.7 min, exit 0), re-run 'Already built' in 1.1 s, wrong file -> wrong-input exit 2, game starts without new args (870 frames, no faults). Fixed: Punisher.cmd always exited 0. Linux --prepare untested (same Python path). tests/test_recomplauncher.py 6/6.
2026-12-01 (frame-rate option): F1 menu Graphics page has Frame rate 60 (locked, default) / 120 / Uncapped. It applies at the game thread's next frame (punisher_frame_cap_set, src/patches/frame_cap.h) and is saved as fps_cap=N in settings.ini; both launchers use it when --fps-cap is absent. tools/uncensor_candidate/fps_menu_check.py (controller-driven) passed (fps_menu_01). Loading is not slowed by the cap (load_01: about 1.0 s either way, missions 1/4/8, 3 runs each). Windows ctest 107/107, launcher tests 39/39; Linux build clean, ctest 38/38 (2 DXVK tests flaky under -j8, pass alone).
2026-12-01 (hitches): Hitch frames traced with tools/cpu_profile/hitch_frames.py (2 ms dual-thread sampling lined up with flip times; PUNISHER_CPU_CAPTURE_MS/_LIMIT, bench log now prints the start QPC). Main cause: the executor's periodic report (every 10 s, ~150 unbuffered stderr writes on the walk thread, 3.5-6.9 ms). Framework patch 80z report-buffered buffers it (0.08-0.13 ms; PUNISHER_REPORT_UNBUFFERED=1 restores) and reads the vblank-ack clock once per ack pass. Capped confirmation (8 runs, cap_01): worst frame 17.1-20.5 ms (was 21-28), 0-0.6% over 17.7 ms, 99.2-100% within 1 ms. ctest 107/107.
2026-12-01 (locked 60 default): Frame limiter on the game thread (PUNISHER_FRAME_CAP, src/patches/shared_hooks.inc, top of the end-of-frame function sub_00194970; deadline-based, high-resolution sleep + 0.7 ms spin, a late frame resets the deadline). Launcher default --fps-cap 60 on both platforms, 0 = uncapped. Missions 1/2/4/8 capped: mean 16.67-16.68 ms, SD 0.29-0.55 ms, 98.7-99.4% of frames within 1 ms of 16.67, 0.3-0.9% over 17.7 ms (uncapped SD 1.45-1.91). Evidence cap_01. The perf harness (levels_01/play_env.json) is generated with --fps-cap 0 so speed gates still measure throughput; its mid-measurement screenshot dumps a BMP per flip for ~0.3 s (cap_01/levels_noshot.sh for pacing tests).
2026-12-01 (batched command runs default): Framework patch 79z pb-runs (PUNISHER_PB_RUNS=1, docs/LOCKED_60.md) dispatches long runs of the GPU command stream in one call: index pairs (ARRAY_ELEMENT16), zero NOP padding, the composite matrix, vertex-program and constant uploads and array formats (~57% of command words in Chop Shop). The first word of each run takes the full path; the rest get exactly its per-word effect. Verify mode (PUNISHER_PB_RUNS_VERIFY=1) runs both ways and compares: 0 differences over 110M runs in missions 1/2/4/8. Gate pbr_ab_01 PASSED: median 0.932 (Chop Shop 0.966, Lucky's 0.932, Funeral Home 0.933, Grand Nixon 0.872), p95 median 0.908; every mission's p95 now 14.5-16.2 ms, under 16.7. Default on both platforms, rollback --word-dispatch; ctest 107/107. Next: 60 Hz present cap and pacing (docs/LOCKED_60.md).
2026-12-01 (vertex cache default): Patch 78z vertex-cache-shared adds a program vertex cache and a shared form: cache hits hand inputs and triangles to the render worker by reference (ref-counted, immutable entries; fixed hits copy only position and w, 20 B/vertex). Verify mode 0 mismatches in 4 missions (8.95M fixed + 5.43M program hits). Gate fvc_ab_02 PASSED: median 0.927, every mission faster (Chop Shop 0.927, Lucky's 0.949, Funeral Home 0.891, Grand Nixon 0.927), p95 0.927. Default on both platforms, rollback --no-vertex-cache; ctest 107/107. Means now 12.4-13.7 ms, p95 16.4-17.6 ms. Next: method dispatch (~25% of decode), skinning (~7%), 60 Hz present cap (docs/LOCKED_60.md).
2026-12-01 (fixed vertex cache, opt-in): Framework patch 77z fixed-vertex-cache (PUNISHER_FIXED_VERTEX_CACHE=1, docs/VERTEX_CACHE.md) reuses the fetched vertices of repeated fixed-function batches, proven equal by memcmp of descriptors, indices and every guest byte read; verify mode 0 mismatches over 2.6M hits. Gate fvc_ab_01 FAILED (median mean ratio 0.986 > 0.97; Funeral Home 0.939, Lucky's Bar 0.967, Chop Shop 1.007, Grand Nixon 1.006); not a default. Also: thread-dump diagnostic no longer crashes on a garbage esp (module_host.c); summarize_modules.py --callers.
2026-12-01 (render worker default): Worker loading deadlock (self-wait through texture-decode flush) fixed by framework patch 76z decode-texture-detached. Gate worker_ab_01 failed (Grand Nixon 1.026, one slow run); worker_ab_02 passed (Grand Nixon x8, 0.825). Default on Windows and Linux, rollback --no-render-worker. Windows ctest 107/107 + 4 in-game checks; Linux ctest 37/38 (lavapipe flake passes alone), 200 s gameplay 0 faults. See docs/LOCKED_60.md.
2026-11-30 (Linux GPU presenter): The Windows renderer on Linux now presents to the SDL window itself (window_present_linux.inc; framework patch sdl-gpu-presenter-hook): frame hand-off, letterboxed display shape, F1 menu via ImGui DX11, render scale (2x verified). Linux launcher defaults match Windows including presentation (parity test). Linux ctest 38/38; Windows unchanged (107/107, Chop Shop 75 fps).
2026-11-30 (Linux default renderer): The Linux launcher runs the Windows D3D11 renderer (DXVK) with the Windows renderer defaults and rollback flags; --gl keeps OpenGL. tests/test_launcher_parity.py fails on any Windows/Linux setting difference outside the platform-only list (presenter, window, audio DLL, controllers, paths). Four missions (1, 2, 4, 8) ran on Linux with 0 faults (linux_levels_01). setup_from_iso.py builds the DXVK dependencies. Remaining: the Linux GPU presenter (render scale), real-hardware frame rates.
2026-11-30 (Linux deferred readback): Linux runs the full Windows renderer configuration except the GPU presenter: POSIX contiguous aliases, recorded page protections and host-I/O brackets (framework patches posix-contiguous-aliases, posix-protection-query, posix-host-io-observer), blocking fence waits for DXVK. ctest -R dxvk_ 32/32 on Linux; Crackhouse gameplay with 0 faults. Windows unchanged (107/107, Chop Shop 74 fps).
2026-11-30 (DXVK port): Linux builds and runs the Windows D3D11 renderer itself (docs/LINUX_DXVK.md): DXVK-native 3.1.1 (SDL2) + vkd3d-shader 1.19, pinned by platform/linux/tools/setup_dxvk_deps.sh; PUNISHER_RENDERER=d3d11 (gl still default). The 20 Windows renderer tests pass on Linux (mirrored from CMakeLists.txt); with resident programs, specialised shaders, GPU fog, batching and the upload ring the game reaches Crackhouse gameplay with 0 faults (lavapipe only in WSL, no fps claim). Not yet: deferred readback and its async/submit features, the GPU presenter, Linux defaults.
2026-11-30 (Linux parity): Host graphics glue is one shared file (src/probe_graphics_core.inc); the Linux launcher sets the same game-side defaults with the same rollbacks (widescreen 16:9, guest vsync off with the runpb guard and throttle, PFB service, decode fast, draw merge); a Linux run with them plus decode verify reached gameplay clean. Windows unchanged (all checks, ctest 107/107, Chop Shop 68 fps). Remaining difference: the renderer; plan in docs/LINUX_PORT_PLAN.md is one renderer on both platforms via DXVK-native (Tenchu Z's Linux route).
2026-11-29 (Linux menu parity): The controller F1 menu now works on Linux the same way (shared ownership rule src/runtime/pad_menu_filter.h; framework patch input-filter-hook; SDL reader platform/linux/pad_raw_sdl.h; Quit). The Linux build had been broken by Windows-only hooks (native matmul, unlock-all); these and the fixup throttle are now shared files (src/patches/shared_hooks.inc, fixup_throttle.inc). Fresh WSL clone: setup_from_iso.py end to end, Linux ctest 6/6 (controller 24/24), live pad menu run clean. Remaining Windows/Linux differences: launcher defaults (widescreen, guest vsync off, PFB service...) and the D3D11 renderer work missing from the GL back end (docs/LINUX_PORT_PLAN.md).
2026-11-29 (controller menu): The F1 menu is rebuilt in the Tenchu Z style (docs/F1_MENU.md): section list plus options, Resume/Quit, and full controller use (Back+Start or Guide opens and closes it; D-pad, A, B, LB/RB). The game sees pads at rest while it is open and until they are released (controller_sdl.c), and never sees the combo. New Graphics section: internal resolution 1x-4x, saved to the profile's settings.ini, applied by play_native.py at the next start. With the specialised shaders, 3x costs little in the Chop Shop (13.7 ms in one run). pad_menu_check passes; Linux glue is keyboard-only for now.
2026-11-29 (pixel shaders): New default PUNISHER_PS_SPEC (docs/PS_SPEC.md). The Chop Shop turned out to be GPU-bound at 640x480 (RTX 3070 Laptop 75-87% busy at about 100 W; 12 ms GPU draw time per frame). Cause: the general combiner pixel shader's register machine (16-entry array indexed from the constant buffer, held in local memory). Each combiner state now gets ps_main compiled with its control words as constants, on a worker thread through the shader cache; the general shader draws until a variant is ready. Self-test: 216 states from all 16 missions bit-identical over 7.1M pixels (mutation control detects 156). GPU draw time 12.0 -> 3.2 ms. AB/BA: the first gate (median <= 0.97) FAILED at 0.977; a second gate declared for a GPU-only change passed (Chop Shop 0.721, about 51 -> 71 fps; others 0.967-1.011). Rollback --general-pixel-shader. Diagnostics: GPU timestamp rows carry viewport/scissor/combiner labels; PUNISHER_DIAG_TRIVIAL_PS/GS and PUNISHER_DIAG_NO_IEEE (wrong images, attribution only). The GPU now waits on the CPU again.
2026-11-29 (swizzled tracking): New default PUNISHER_TRACK_SWIZZLED (docs/UPLOAD_RING.md): swizzled render-to-texture targets get deferred, page-protected readback instead of a GPU-waiting readback at every present sync (Chop Shop readbacks about 14,600 -> 613 per run). Four-mission AB/BA passed: median -9.7%, 4 of 4 faster (Chop Shop -13.5%, Lucky's Bar -11.1%, Funeral Home -8.3%, Grand Nixon -5.3%), p95 -7.3%. Shots match in 4 missions, the light-shaft room and the boss's damage flash. Rollback --eager-swizzled-readback. With the upload ring, slow missions now run about 50 (Chop Shop), 54 (Funeral Home), 59 (Grand Nixon) and 65 fps (Lucky's Bar).
2026-11-29 (upload ring): New default PUNISHER_VERTEX_UPLOAD_RING (docs/UPLOAD_RING.md): geometry uploads append with NO_OVERWRITE instead of a WRITE_DISCARD per draw, which the driver throttled (Chop Shop: 81k discards and 2.8 s in Map per 5 s; submit-thread capture). Four-mission AB/BA passed: median -5.7%, 4 of 4 faster (Chop Shop -8.8%, Funeral Home -6.7%, Grand Nixon -4.7%, Lucky's Bar 0%), p95 -2.2%. Rollback --no-upload-ring. Also opt-in: PUNISHER_ASYNC_REPORT=1 (GET_REPORT written by the submit thread when its queries finish; no measured gain alone), PUNISHER_TRACK_SWIZZLED=1 (untested). The render worker hangs loading Funeral Home and Chop Shop (docs/RENDER_WORKER.md). Remaining walk limit: the present sync drains the submit queue and waits for the GPU every frame.
2026-11-28 (levels): Multi-mission survey (docs/LEVEL_SURVEY.md): all 16 missions load and play with no faults; slowest are Grand Nixon Island, The Chop Shop and Grey's Funeral Home (about 35-45 fps in single runs, which vary a lot). New F1 Cheats button: Unlock all missions (the game's own unlock_all). Rejected: triangle-fast (multi-level AB slower in 3 of 4). Lead: in Grey's Funeral Home about 30% of merged batches are refused by the GPU paths (CPU transform).
2026-11-28 (native matmul): Opt-in PUNISHER_NATIVE_MATMUL (docs/NATIVE_MATMUL.md): the title's 4x4 matrix multiply (sub_002921A6, about 19k calls per frame, about 7% of the game thread) as exact host code through the recompiler's manual file; verify mode matched 17.1M calls. AB/BA -1.3% mean, -3.3% p95, every pair, but FAILED the declared 3% gate, so not a default. The game thread waits about 44% of its time in the end-of-frame fence wait (sub_00194970); that serialisation between game thread and pushbuffer walk is now the main limit.
2026-11-28 (apu env): The APU MMIO fault handler called getenv(RECOMP_APU_TRACE) on every access, about 8% of the game thread (game-thread profile game_prof_01). Framework patch apu-env-cache reads it once: active AB/BA -11.3% mean (16.26 -> 14.42 ms, about 62 -> 69 fps with the game's vsync on), p95 -15%, every pair. So game-thread work is on the critical path. Rejected the same day: reading the clock once per busy-bit pass (ack-clock-once, -1.0%, pairs split): those samples were the walk thread polling while idle. Also: framework patch headers must not carry diff timestamps (apply_framework_patches.py reads the path up to end of line).
2026-11-28 (draw merge): New default RECOMP_DRAW_MERGE (patch draw-merge, docs/DRAW_MERGE.md): consecutive draws with no state change are drawn as one batch. Active play -11.6% mean (18.64 -> 16.47 ms, about 54 -> 61 fps median) and -9.8% p95 with the game's vsync on; confirmation with guarded vsync off -17.8% (17.43 -> 14.33 ms, about 70 fps). Verify mode found no state change over a full active run; scenes match. Rollback --no-draw-merge.
2026-11-28 (D3D split): Measured whether a D3D-level replacement (HLE) or a rewrite could beat the pushbuffer walk (docs/D3D_SPLIT.md, diagnostic RECOMP_PB_SPLIT_STATS). In active play about 44% of walk time is in 37 pre-recorded static blocks no API hook can reach, about 57% is draw execution in either region, and HLE could remove only about 15-20% (ring state decode). Not pursued; next levers are per-draw cost and static-block caching.
2026-11-28 (garage): GPU fog and the RunPushBuffer fixup throttle are defaults (docs/GPU_FOG.md). Garage A/B v2 (vsync on, guard+throttle both arms): 48.76 -> 30.05 ms median (-38%), every pair; checkpoint non-regression -1.6% mean / -2.0% p95; scenes match; ctest 107/107, three launcher checks pass. Evidence private/test_evidence/gpu_fog_01.
2026-11-27 (later): Decode level 2 is the default (docs/DECODE_FAST.md): active AB/BA -6.1% (18.39 -> 17.27 ms in that session) and checkpoint neutral. Remaining decode-thread levers: method dispatch (about 8%), batch_triangles writes (about 2%) and skinning (about 3.5%).
2026-11-27 (later): Two new defaults. (1) Exact decode hot paths, PUNISHER_DECODE_FAST (docs/DECODE_FAST.md): line-level profiling showed the decode thread 95% busy in active play; patch 57z and renderer edits remove CRT isfinite calls, per-draw memsets, per-triangle tests, per-draw program keying and per-element index growth. A verify mode checks both forms. (2) Persistent shader bytecode cache (docs/SHADER_CACHE.md): removes 7 s of HLSL compiles under the renderer lock at startup and level load, which was the root cause of the intermittent 250-282 ms release delay. Pre-declared AB/BA (decode_hot_paths_02): checkpoint 14.01 -> 12.61 ms (about 79 fps), active 17.67 -> 17.29 ms median (58-64 fps across runs). Not yet a locked 60 in active play.
2026-11-27 (later): The game's own vsync switch is off by default (docs/GUEST_VSYNC.md): no per-frame BlockOnFence after present. Active gameplay AB/BA -9.3% (about 52 -> 57 fps); checkpoint -5.8% (about 76 fps); sustained 120 s run clean at 106 fps average. Host switches now also tick on the XDK swap and the idle hook.
2026-11-27 (later): Texture guard cache: a texture validated at the current texture_epoch skips guard_texture's three page walks per draw and stage (every guarded-page unprotection advances the epoch, so this is exact). AB/BA -2.7% mean (14.31 -> 13.93 ms, about 72 fps), p95 -1.5%. PUNISHER_GUARD_CACHE=0 is the reference.
2026-11-27 (later): The host-I/O texture epoch is now precise by default: file reads bump the validation epoch only when they unprotect a guarded texture page. Texture compares in active gameplay drop from about 596 MB to 0 MB per 5 s (the remaining compares all find real changes). AB/BA: -3.3% mean (14.55 -> 14.07 ms, about 71 fps), p95 -3.9%. PUNISHER_IO_EPOCH_PRECISE=0 is the reference.
2026-11-27 (later): Widescreen is switchable live in the F1 menu (Display, hotkey W): the game's projection value and the 16:9 display switch together. widescreen_check.py passes (aspect 0.75 -> 1.0 -> 0.75; captures reviewed).
2026-11-27 (later): About 69 fps in the checkpoint and 52 fps in active gameplay. Draw packets are recycled, and a fence release publisher publishes each release when the GPU completes it (no more multi-second delays during loading). AB/BA: -9.8% mean (16.02 -> 14.45 ms). Frames above 60 are timed correctly by the engine's variable delta (minimum 1/120 s).
2026-11-27 (later): 60 FPS REACHED in the checkpoint: the D3D11 submit thread is the default (docs/SUBMIT_THREAD.md). Draw packets run on a submit thread, and tickets use a D3D11.4 fence, so releases need no barrier. Quiet AB/BA: median mean 19.70 -> 16.43 ms (-16.6%, about 61 fps), p95 -14.1%. Replay is byte-identical in all modes; ctest 104/104; f1, runtime and active checks pass. Launcher --single-submit rolls back.
2026-11-27 (later): Cheats in the F1 menu (docs/CHEATS.md): the game's own developer switches invulnerable, slaughter_cheat (infinite Slaughter Mode) and Unlimited_env_actions, found by enumerating all 228 debug-console registrations. Live memory shows the exact bit and bytes set; the in-play effect is not yet observed by a person.
2026-11-27 (later): Higher internal resolution is a launcher option, --render-scale 2/3/4 (docs/RENDER_SCALE.md; renderer plus patch 56z). Guest-visible results stay in guest units (box-averaged readback, point-upscaled uploads, zpass/N^2). 28/29 renderer suites pass at 2x; the exact fixed-function oracle differs at edges by design. The 3x gameplay frame is verified at 1920x1440. Scale 2 costs +4.4% (AB/BA), so the default stays native.
2026-11-27 (later): GPU frame hand-off is the default (docs/GPU_PRESENT.md, patch 55z). GPU-owned front buffers reach the D3D11 window as shared textures; there is no per-frame readback/copy/revalidation. Quiet AB/BA vs the launcher's D3D11 CPU copy: median mean 18.46 -> 17.46 ms (-5.38%, about 57.3 fps), p95 -7.14%. The benchmark harness had been timing the GDI presenter; --d3d-present now matches the launcher.
2026-11-27 (later): Native 16:9 widescreen is the default (docs/WIDESCREEN.md). The game's own anamorphic projection (aspect float 0x00BA7B9C, x0.5625) is applied by a hash-gated hook, and the presenter shows the frame at 16:9 (patch 54z). Launcher --aspect-4x3 rolls back. Checks: ctest 99/99, f1 and runtime pass, window capture 853x480. Reporting the EEPROM widescreen flag stalled XDK D3D setup and was rejected.
2026-11-27 (later): Deferred method-5 fence signal is the default (PUNISHER_ASYNC_FENCE; launcher --sync-fence). NOPs, which were about 18.6M handler calls per run, no longer drain. Quiet AB/BA vs stage 1: median mean 18.70 -> 18.38 ms (-1.71%), p95 -1.02%, about 54.4 fps. Active gameplay 40.2 -> 42.2 fps (single runs). GPU completion waits are now near zero; the remaining cost is graphics-thread CPU work. docs/ASYNC_SEMAPHORE.md.
2026-11-27: Asynchronous guest semaphore releases are the default (docs/ASYNC_SEMAPHORE.md). The [D3D11 TIME] counters are per-5-second windows and agree with the stacks: about 30 GPU-draining syncs per frame cost about 4 ms. Releases now publish after real GPU completion tickets (patch 53z plus renderer). Quiet AB/BA: about 50.2 -> 52.8 fps (median mean 19.90 -> 18.93 ms, -4.87%; p95 23.18 -> 22.65 ms). Next: the method-5 fence interrupt still drains about 41% of releases.
2026-11-27: Single build confirmed on a quiet machine: about 49-50 fps in the 600-frame checkpoint scene (mean about 20 ms, p95 about 23.5 ms), equal to the old playable build; no slowdown in six runs. The next target for 60 fps is about 16.7 ms per frame, 3.3 ms below today; see FRAME_RATE_ARCHITECTURE.md and TWO_STAGE_SUBMIT.md.
2026-11-26 (later): Linux GP-JIT and fresh-clone setup done. The pinned dsp56300 v0.1.3 x86_64-linux release (hash in dependencies.json) builds punisher_gp_jit.so; gameplay 4.0-4.2 fps with it vs 3.5-3.9 C interpreter, 4.8-5.1 without GP. A fresh WSL clone ran setup_from_iso.py from the ISO alone (12 min 22 s) and played through play_native_linux.py; its 116 generated files equal the Windows tree except line endings (LF tree 80a11bf9...).
2026-11-26 (latest): Single build. The raw-program inputs from the archived playable candidate were merged into the normal build (renderer plus patch 52z, without the archived absolute include path); play_native.py enables them via a receipt capability check and uses the player's raw_candidate_1097 profile. Normal exe 40ff5322: F1 check passes; 600-frame benchmark 45.2/44.5 fps vs the old playable build's 44.7. One old-build run fell to about 10 fps from level start during a concurrent WSL compile; to be rerun quietly. Linux work paused by the user.
2026-11-26 (later): Linux parity with Windows. GL renderer is now the Linux default (CPU via PUNISHER_RENDERER=software); shared F1 menu on Linux via SDL glue and framework patch 51z; scripts/play_native_linux.py (uncensored default, --retail/--fresh/--scale, overlay hash check, keyboard, pinned controller DB); setup_from_iso.py Linux branch; GP DSP (xemu C) on Linux with JIT .so loading; generated code -O2; 6 Linux CTests incl. an SDL virtual-controller test. Windows rebuild of touched targets passes. Remaining differences (renderer optimisations, fps, untested Linux JIT and fresh Linux setup) are in the LINUX_PORT_PLAN.md parity table.
2026-11-26 (later): Two-stage graphics pipeline (FRAME_RATE_ARCHITECTURE.md) implemented as an opt-in candidate, 4a2e8f72 in private/test_evidence/two_stage_submit_02 (PUNISHER_SUBMIT_THREAD=1; inline is the legacy order). The correctness gates pass: 28 suite runs over 4 modes, both negative controls detected, and byte-identical corpus replay (20,880 crackhouse draws, per-draw hashes). The quiet AB/BA gate FAILS: mean 21.943->22.244 and 22.792->20.690 ms. The ~28 semaphore barriers per frame absorb the overlap. Not the default; see TWO_STAGE_SUBMIT.md.
2026-11-26 (later): In-game F1 menu (ImGui on the D3D11 present path, framework patch 50z fb-overlay-hooks). It has a single Uncensored toggle (on by default; U hotkey) that switches the live B&W flag and the blood-table overlay (from the next level load), plus display, refresh and controls info. f1_menu_check passed on the normal exe. See F1_MENU.md.
2026-11-26 (later): Linux OpenGL back end. platform/linux/gl_renderer.cpp ports the D3D11 base path (GLSL combiner shader, EGL surfaceless, clip control for D3D conventions), opt-in PUNISHER_RENDERER=gl. New tools/backend_replay records the back-end stream on Linux and replays it through GL and the real D3D11 renderer: title 95/95 and Profiles 1,113/1,113 surfaces bit-identical; Crackhouse 20,899 per-draw surfaces all within 2/255 except one pixel (9/255). Live: title, Profiles, War Zone and Crackhouse gameplay render; fps title 66–92 (software 5.8–11), gameplay 3.9–5.6 (software 0.2–0.4). Gameplay is bound by eager readbacks at ~50 syncs/frame; next is deferred readback on POSIX. See LINUX_GL_RENDERER.md.
2026-11-26 (later): UNCENSORED BY DEFAULT (user decision). The normal exe fc42439c and play_native.py run colour (flag 0x38E3C8 cleared; this also restores the 15 +Pal effects) plus the ISO-built overlay, which adds the gore-patch rail/piano blood and the historical Xbox patch v2.0 punch/face-smash blood (reconstructed: punch no_blood removed, the defined decals enabled). --retail restores censored. 9/9 runtime gates. The camera-centring censor is not located; no kill scene has been watched. See UNCENSORED_DEFAULT.md.
2026-11-26 (later): Further uncensoring stopped at evidence: the older XML table export and the effect diff show no cut blood in the remaining 24 env kills or 4 quick kills, and Gore Level is a player option (NONE/NORMAL/HIGH) on the options screen; see UNCENSOR_ANALYSIS.md. Linux: keyboard input reaches Profiles/New Profile, and game audio is produced (possible movie clipping; stub DSP); see LINUX_PORT_PLAN.md.
2026-11-26 (later): (1) ISO-only setup proven. In a fresh clone, scripts/setup_from_iso.py ran the whole chain (pinned dependencies, extract and verify, both patch stacks, generation, MSVC build, overlay, SDL, GP-JIT); its 116 generated files are byte-identical to this checkout. Its own play_native.py --fresh reached the Volition logo, the title screen and attract gameplay in 90 s with no faults. The run found that the shader-SDK patch step was missing from the command list (fixed). (2) Native Linux: platform/linux boots to the title screen under WSLg with software rendering (see LINUX_PORT_PLAN.md); framework patch 49z fixes the upstream AC'97 trap guard for Linux x86-64.
2026-11-26 (later): ISO-only inputs. The env_kills blood port is now a recipe applied to the Xbox table (the PC/gore comparison is an optional --crosscheck). make_overlay.py builds the overlay straight from the ISO with pinned hashes, and an audit-hook test shows the ISO is the only file read. play_native.py no longer requires the developer save fixture: with none (or --fresh) it starts an empty profile. An empty-save boot of c6c9bbbb reached the title screen and attract gameplay in 150 s with no faults. See BUILD_INSTRUCTIONS.md.
2026-11-26 (later): Restoration 2, gore-patch blood. Ported the gore patch 3.7 env_kills.tbl delta onto the Xbox table semantically (six rail kills lose no_blood and gain a head blood_area2 death effect; the piano lid hit uses blood_hit_1 because the Xbox has no blood_hit_0; the casket and forklift fixes are already in the Xbox table), at the same byte length. Added a byte-exact VPP repacker (identity repack proven on 4 retail archives), a 48-z framework patch g_xbox_host_path_override, and an opt-in PUNISHER_ASSET_OVERLAY that redirects only tables.vpp. Candidate c6c9bbbb passes 11/11 overlay gates; blood is not yet seen in a kill. See docs/UNCENSOR_GORE_TABLES.md.
2026-11-26: Hold lifted by explicit user request ("continue this project ... proceed how you see fit"). Switched focus from performance tuning to the untouched uncensor goal. Found the retail black-and-white env-kill switch (byte 0x0038E3C8 = 1, toggled only by the game's own "Env_kill_black_and_white" console command; 9 readers). Added the opt-in hash/value-checked host hook PUNISHER_ENV_KILL_COLOR. Candidate 80a13af4 (78e46e4a source set + hook) passes 7/7 runtime gates. The kill scene in colour has not yet been seen. Gore patch 3.7 analysed: its table change is env_kills.tbl blood only. See UNCENSOR_ENV_KILL_COLOR.md.


2026-11-19: Project placed on hold at user request. Documentation-only handoff and verified local latest-build/unfinished-work ZIPs created in private/holds/2026-11-19; original files remain in place. No new build or gameplay run. See PROJECT_ON_HOLD.md; resume only when explicitly requested.

2026-11-19: Current0237 dual-thread/GPU profile and exact clock candidate completed. Quiet AB/BA mean27.052697->26.909461ms and29.497408->27.423610ms; p9531.101245->30.163275 and37.576745->32.458550ms. Direction passes, magnitude uncertain. Applied patch60 after6M exact checks;900-frame movement/fire smoke delivers24 inputs, clean/fixture unchanged/reviewed scene00008, mean32.602492ms. New78e46e4a candidate keeps identical controller/render/presenter components; old builds backed up. See STABLE60_2026-11-19.md and clock_conversion_native_01/qualification.json.

2026-11-19: User confirmed237ef36e gameplay/controller working and delegated mission testing to themselves; engineering resumed for frame pacing. Verified full working-build ZIP backup under frame_pacing_01. Found GDI Sleep(16) window cadence; plain D3D toggle regressed native mean26.82->34.85ms and was REJECTED. Implemented new-frame notifications/coalesced owned snapshots, retaining PVIDEO changes and repaint polling. Replay600 produced/600 presented, zero measured skips; ready-to-submit p9518.054->0.110ms (host timing, not scanout/GPU).20 ownership/overlay checks and17 launcher tests pass. New0237c49f native600-frame run clean/fixture unchanged/reviewed scene: mean27.403ms,p9531.836ms versus working26.821/30.323; +2.17/+4.99%, within declared5% guard but p95 narrowly, no FPS gain claim. Qualified source patch59 applied; normal9070 remains untouched/GDI. User play launcher private/test_evidence/frame_pacing_event_01/play_candidate.py uses existing saves; --gdi-present rollback. User smoothness feedback pending. See FRAME_PACING.md and frame_pacing_event_01/qualification.json.

2026-11-19: Added optional SDL2 controller backend feeding the existing Windows XInput-shaped adapter, with native XInput fallback. Exact connected Bluetooth device recognized as 8BitDo Ultimate 2 using pinned SDL2 2.32.10 and vendored mapping database. Worker owns pumping/hotplug; stable ports, bounded snapshots, supported rumble only, joined cleanup. 76 virtual checks and106 actual Xbox USB-chain checks pass; missing/disabled fallback checks pass;5 existing input CTests and15 launcher tests pass. Controller candidate237ef36e launched successfully on existing raw_candidate_1097 saves; game log confirms port1 8BitDo. Physical sample was at rest; user gameplay confirmation still pending, no rumble available through this mapping. Normal9070 and protected unfinished files unchanged. No new FPS or full-suite claim. See docs/CONTROLLERS.md and private/test_evidence/controller_sdl_01/qualification.json.

2026-11-19 handoff: Raw-program native candidate10972fe4 completed quiet same-executable600-frame AB/BA comparisons: mean29.294631->26.886665ms and29.460580->26.537572ms; p9533.766745->30.339325ms and35.375320->31.100735ms. Both gates pass, clean exits and unchanged fixtures; four gameplay scenes reviewed. This is short-checkpoint evidence (~37-38FPS), not sustained60FPS. Full candidate suite, comparison to normal9070 and active-input qualification remain pending; normal binary not promoted. See docs/HANDOFF_2026-11-19.md.

2026-11-19: Added isolated actual-executor raw snapshot producer with exact compact/mask7/physical float3-color-float2 admission and original generic fallback. Index map/triangle expansion unchanged; position/color/UV copies retain per-attribute bounds/defaults and order, no retained guest data. Final3/3 CTests11.73s, matching reference/candidate corpus hashes over16009 callbacks (210 raw), full21844-vertex strips/fans/collisions/unaligned overlap and rejected raw handoff observed software fallback. 65753 guarded physical/alias/overflow/special-float comparisons pass; copied ABI matches renderer fixture. No new GPU special-value fidelity claim. Next isolated native candidate connecting both qualified fixtures, receipt/admission/visual checks, then complete same-executable mean/p95 comparison before any integration. Original synthetic speed gate remains failed, not relabeled. 9070/unfinished preserved, no game run/production change;60FPS/campaign still open. Evidence raw_program_executor_01/qualification.json; tools/raw_program_batch.

2026-11-19: Raw batch affinity control256 sequences passes outputs;14 waits>5ms in initial unpinned block, none in later pinned/pinned/unpinned blocks. Pinning not sole cause; no polling fix or repeated unchanged timing. Built copied actual-renderer raw ABI/28-byte indexed input path with separate shader/layout cache keys and immediate ownership. Final6/6 tests22.46s, including exact mixed-layout flush counts, physical/tiled mutation, host I/O, CPU readback, program/target/geometry changes, completion and existing renderer gates. Wrong-index control produces4 pixel failures. Original synthetic performance gate remains failed: this prototype is correctness/applicability work, not performance acceptance. Next implement isolated actual-executor raw snapshot eligibility/bounds/read-order/index/fallback tests, then require complete native measurement before integration. No production/native change or game capture;9070 and six unfinished hashes unchanged. Evidence raw_program_renderer_01/qualification.json and raw_batch_affinity_01;60FPS/campaign remain unverified.

2026-11-19: Implemented isolated raw snapshots within four-state programmable batches (tools/raw_program_batch), retaining actual shader/decoder corpus and immediate ownership. First qualification caught unequal logical buffer capacities; corrected02 uses identical31 draws/sequence.5,632,032 output components plus source/constants mutation and wrong-state controls pass. Complete wall gate FAILS2/4; all four CPU-cycle comparisons improve, no native trial/integration. Separate GPU diagnostic raw0.496-0.509ms versus decoded0.737-0.754ms does not reproduce long waits. Query-free phase diagnostic reproduces completion94.14/112.25ms per8 sequences on both arms versus4.63-8.23ms later; raw submission11.41-13.29ms versus24.48-30.88ms. Do not add nested/independent timings or call this an FPS gain/GPU regression. Next root-cause question: first-CPU fixture affinity/completion polling versus driver/GPU queue latency; bounded scheduling control before further path changes. 9070 executable and six unfinished hashes unchanged. Evidence raw_program_batch_diagnostic_01/report.json; no game run/production tests or campaign/60FPS claim.

2026-11-19: Current9070 normal-engine120-frame dual-thread/GPU profile clean, fixture unchanged, scene00003 reviewed. GraphicsCPU3468.75ms/game1031.25ms overlap3690.5855ms frame wall.441 wall stacks: fixed99, programmable98, completion77, command75; not additive CPU budgets.262 GPU draw intervals total2.876224ms within30.731264ms envelope; gaps are not proven idle. Initial profile01 omitted register spans and is explicitly non-normal, not a comparison. Added --normal-engine preset; corrected02 runtime settings match launcher, 21 harness/15 launcher tests pass. Current executable and six unfinished hashes unchanged; no performance integration. Next bounded architecture experiment should cover combined raw vertex ownership/decoding/transform/submission cost and whole-strip validity, not another skinning-only optimization or threshold/batch-limit sweep. Retained raw fixed fixture has exact w/validity across2688 cases per flip mode, but does not qualify a live GPU batch path. Evidence private/test_evidence/pfb_service_graphics_profile_02/review.json.60FPS/campaign remain open.

2026-11-19: Integrated measured PFB service as receipt-qualified normal launcher option (--serial-pfb reference). Native9070dff1,57 patches; exact3cfd rollback preserved.95/95 native tests163.87s with service enabled,9/9 actual-source fixtures0.40s, Python4 service/15 launcher/18 harness tests and default/reference checks pass.900-frame active smoke delivers24 inputs, clean exit/unchanged save fixture, scenes00003/00007 reviewed; mean32.34959ms,p9538.447925ms qualification only. Joined142763 clears include loading. Benefit basis remains same-exe AB/BA3.62/4.00% mean,9.10/9.51%p95; one normal comparison31.9198->28.8968ms also passes but is noisier. Next graphics-thread CPU work (~29.65ms/active frame), particularly repeated transform/validation/packing and real compatible-draw consolidation including ownership costs; no new ack-cadence sweep.60FPS/campaign remain open. Evidence pfb_service_integration_01/qualification.json.

2026-11-19: Revised PFB candidate e9ca passes bounded120frame admission,106494 cumulative clears/7636 expirations, joined shutdown and reviewed scene00003. Quiet600frame same-exe AB/BA both pass: mean30.175077->29.081822 and30.009292->28.809110ms (3.62/4.00% reduction); p9535.296925->32.085405 and35.257865->31.905610ms (9.10/9.51%). Process CPU lower20.61/21.98%, includes helper; game CPU overlaps graphics/wall. All five runs clean/save fixture unchanged/live scenes reviewed. Normal3cfd and unfinished hashes preserved; no integration yet. Next compare preserved normal, apply reviewed production patch/launcher selection, full candidate tests and active smoke before promotion. Evidence pfb_service_native_03/acceptance.json.

2026-11-19: Event-driven PFB worker implemented; bounded100us/store wake, owner permission and joined teardown.9/9 fixtures0.44s including exact native scanner both modes. Candidate da5fac7b120frames clean/unchanged fixture, scenes00003/00004 reviewed2276/008; mean30.9693/p9542.6635ms qualification only. ExitProcess bypassed worker atexit report, so no ack-count/join qualification. Revised e9ca8cde built/restored with explicit post-measurement shutdown/report, not yet run. Next bounded revised admission with positive clear count, then quiet same-exe mean/p95 both orders if clean. Normal3cfd and unfinished hashes unchanged. Evidence pfb_service_native_03/qualification.json.

2026-11-19: Implemented isolated owner-controlled PFB service gate, shared-lock atomic bit16 clear/exclusive permission close.64 forced real-thread close/ack interleavings pass; unrelated bits and requests after close preserved. Actual flip policy held/release path passes. Total6/6 tests0.16s. No runtime integration or FPS claim; current3cfd and six unfinished hashes unchanged. Next native candidate wiring with closed-by-default segment permission and bounded event-driven pending-store service; include helper CPU in complete mean/p95 gate. Evidence pfb_service_gate_01.

2026-11-19: Actual guest handshake fixture executes four unchanged private routines. Eight scenarios pass; final5/5 CTests0.10s. Late patch is handled by post-flush recheck/NOP restoration without sleeping; previous missing-wakeup negative alone was not a deadlock proof. Exact0x2000 threshold and two off-ring GET paths exercised. Excess stale GET still selects sleep incorrectly in negative control. No runtime/game-speed change; current3cfd and unfinished hashes preserved. Next isolated PFB-service prototype must maintain packet-bounded publication and owner-thread flip state, then pass real completion/resource tests before native measurement. Evidence pfb_handshake_01.

2026-11-19: PFB publication fixture completed: actual walker and private unchanged distance helper; 4/4 tests pass in0.07s. Ring-local packet lag max8192 bytes versus first patch admission9216, but delayed-patch negative schedule proves a distance snapshot alone is insufficient. A peer reset during final submit is lost64/64 by reference; isolated final CAS preserves64/64 and resumes replacement ring. No production change, new game capture or speed claim. Next resolve complete patch/flush/recheck handshake and off-ring CALL fence mapping before separate PFB service. Current3cfd and six unfinished hashes preserved. Evidence private/test_evidence/pfb_publication_01/qualification.json; tools/pfb_publication_probe.

2026-11-19: Added external read-only all-thread CPU census; busy/idle/exited-worker fixture and missing/reused-identity controls pass, exact2015.625ms CPU reconciliation. One unchanged3cfd120-frame diagnostic clean/fixture unchanged/live scene00004 reviewed. External3799.9833ms window accounts8593.75ms process CPU exactly: graphics3328.125, initial/game2437.5, APU1156.25, NVIDIAworker1125, presentation328.125, USB171.875, timer31.25, XAudio15.625ms. No errors/missing endpoint identities. HelperprocessCPU62.5ms/maxcollection4.3071ms; external window differs from internal3577.909ms and is not quietFPS. Start symbols identify thread owners, not hot instructions or tail causes; overlapping CPU totals must not be added to frame wall. Audio/driver account~81% of prior two-thread residual here, not proven decoder-tail cause. No runtime optimization, audio bypass or old-candidate retry. Next architectural audit: PFB publication/GET mutation/resource ownership versus genuine completion using retained xemu/Ghidra and actual walker fixtures before any ack change. Source/working3cfd/six unfinished hashes unchanged. Evidence thread_census_native_01/qualification.json and tools/thread_census.

2026-11-19: Native batch decoder82c260c5 builds/restores normal3cfd exactly.120-frame audit clean/fixture unchanged/live scene reviewed; cumulative512481 batches/114177097 vertices include loading. First quiet600-frame same-exe pair mean29.852952->28.690156ms improves3.90%, p9534.51058->35.59493 worsens3.14%; gate FAILS. Both clean/fixture unchanged/live2276/008 scenes reviewed. No reverse pair, baseline comparison, integration or unchanged retry. Retained all-row analysis: candidate block3 p9540.724ms; gfx CPU-625ms/game-484.375ms while other-thread residual+1062.5ms. Residual is not causal attribution; current two-thread profiles leave substantial process CPU unattributed. Next all-thread CPU census aligned to benchmark, with lifecycle/missing coverage and diagnostic overhead gates; one bounded normal-build capture only if needed. No new FPS/60FPS/campaign claim. Working3cfd/source/six unfinished hashes verified. Evidence batch_decode_native_01/qualification.json, pair_01.json, tail_review.json.

2026-11-19: Isolated batch-format decoding in tools/batch_decode_probe passes final3/3 CTests,65753 guarded checks and actual-producer byte equivalence. Specializes physical mask7 float3/color/float2 once per batch; fresh ordered reads, exact bounds/defaults, generic inline/immediate/format fallback. Historical477/512 callbacks eligible, not current admission. Early per-vertex variants and short separate-process comparisons show unrelated-path variation; final05 adjacent longer same-process timing improves all9 eligible pairs (512vertices28.47-31.92%), fallback median worst -3.10%, individual controls noisy. CPU producer+owning sink only; no GPU/game gain or integration. Current3cfd/source/six unfinished hashes unchanged. Next isolated default-off native build, audited admission and quiet same-exe mean/p95 both orders; stop first-pair failure, compare accepted candidate to preserved normal before integration. 60FPS/campaign remain open. Evidence batch_decode_05/qualification.json and report.json.

2026-11-19: Index candidate2c072cbf builds with default-off option; guarded builder restores exact3cfd exe/PDB/receipt and renderer/executor/scanner.120-frame admission clean/unchanged fixture, scene00003 reviewed2276/008; cumulative2124675 deliveries/97178400 words include loading. First quiet same-exe600-frame pair FAILS: mean29.681553->29.837592ms(-0.526% reduction),p9534.48649->36.81023(-6.738%). Both clean/scenes reviewed, no audit/profile/RenderDoc/concurrent build/GPU work. Stop under declared first-pair gate; no reverse repeat or production integration. Native dispatch benefit is unproven despite offline gain. Current3cfd and six unfinished hashes unchanged. Receipt runner rejects nonexperiment before save clone. Evidence index_span_native_01/pair_01.json. Next investigate actual-producer batch format specialization using retained fetch_attr evidence, with exact read-order/bounds/fallback and complete-cost gates; no new capture needed.

2026-11-19: Implemented copied actual executor/walker bulk ARRAY_ELEMENT16/32 dispatch in tools/index_span_probe. Final4032 equivalence cases and3/3 CTests pass4.86s, including full65536 indices/8192 register bytes after partial PUT, inactive primitives, odd/full saturation, callback-mutated later commands, existing jump/call/DMA_GET tests and trace/invalid rejection. Initial2-word timing inconsistent; final threshold>=4. Per-word admission check slowed constants in02; moved once per packet in03. All10 eligible size/method groups improve every ABBA pair. Noneligible16/64-word constant medians3.2036->3.2339ms/10.53355->10.54115ms per20000 loops;4-word1.28095->1.31615ms, residual cost retained. CPU dispatch only, no GPU/game gain claim. Production3cfd/six unfinished hashes unchanged; no new native run. Next isolated native candidate with default-off option and bounded admission audit, then quiet same-exe mean/p95 comparisons both orders if eligible volume is present. Preserve all alias/fence/error and save gates; no integration from synthetic gains. Evidence index_span_01/02/03, final report index_span_03/report.json.

2026-11-19: Offline completion diagnostic passes32 timestamped replays per run with unchanged GPU outputs. Initial reference:1004 polls every replay, long final GetData wall despite~0.75ms draw intervals. Separate backoff avoids stall, but same-exe ABBA no longer reproduces it in reference; reference median poll0.743/0.760ms vs backoff1.142/1.148ms(unpinned/pinned). No generally beneficial polling fix; keep diagnostic-only. One current3cfd120-frame native profile clean/unchanged save/scene00003 reviewed2276/008. Wall3812.0377ms, graphicsCPU3437.5ms, gameCPU2312.5ms(overlap);264 GPU draws sum2.814976ms/envelope24.762368ms, other commands/gaps not idle proof.5455 PFB waits total1509.799ms nested, max2.2876ms; last-false-ready max0.9072ms, no offline long stall.459 disjoint gfx stacks:program114,fixed114,command77,completion69,other52; remaining categories retained. No native performance claim or code change. Next actual-executor/walker bulk index-packet prototype with exact saturation/primitive/register/DMA_GET/partial-PUT/callback gates; command volume/benefit unproven. Evidence direct_submit_timing_01/backoff_01/poll_abba_01 and program_batch_profile_01/review.json; protected six hashes unchanged.

2026-11-19: Added isolated direct-owned-vertex destination fixture; production3cfd26d7 unchanged.115198 exact decoded vertices/5632032 GPU components, guest mutation ownership and negative controls pass. Initial direct_submit_01 complete wall loses0.59-1.26% all4 pairs despite CPU-only cycle gains7.06-22.21%. Phase follow-up justified by flat timings: submission lower all4 orders, but completion changes232-256ms/20passes to17-18ms within run; complete gate fails2/4. No integration or native run. Nested submission/completion wall is not GPU duration; coarse short-window GetThreadTimes readings include zeros. Do not conclude decoding itself is slower or promote CPU-only gains. Next one bounded timestamp/event-poll diagnostic in this fixture to separate GPU duration from host scheduling before more optimization trials. Existing native comparisons remain separate evidence. Presentation CPU-copy path confirmed but retained low attribution/final-frame-transfer evidence does not justify rewrite. Six unfinished hashes preserved; tools/direct_submit_probe and private/test_evidence/direct_submit_phases_01/report.json.

2026-11-19: Integrated measured four-record programmable batching in native3cfd26d7 (56 framework patches unchanged). Renderer bytes match measured69864f21 candidate; rebuilt executable differs, no binary-identity claim. Receipt-qualified normal default with --unbatched-programs reference; benchmark --indexed-programs explicit. Full95/95 native tests179.36s with option enabled, actual integrated-source5/5 fixture19.21s, launcher15/harness17 and three launcher configurations pass.900-frame active smoke delivers24 inputs, exit0/no faults/unchanged save fixture; scenes00003/00008 reviewed live textured2276/008. Mean32.9183ms(30.378FPS),p9541.5967ms is qualification only, not matched speedup or steady30/60FPS. Acceptance performance basis remains prior same-source quiet AB/BA1.04/6.07% mean and0.39/5.92%p95 gains. Original six unfinished hashes and8a66 rollback preserved. Evidence program_batch_integration_01/qualification.json. Next address broader submission/ownership costs, not another batch-limit sweep; campaign and60FPS remain open.

2026-11-19: Revised indexed-program native69864f21 builds and restores normal8a66.120-frame audit clean/unchanged fixture, live scene00003 reviewed2276/008; counters prove admission(cumulative, not window rates). Four quiet600-frame same-executable runs pass both-order gate: mean30.5256->30.2084ms(1.04%) and32.2469->30.2896ms(6.07%); p9536.5429->36.4001(0.39%) and39.4936->37.1561(5.92%). All clean/fixture unchanged/scenes reviewed. No concurrent builds/GPU tests in comparisons. Magnitude varies; no fixedFPS/sustained claim. Next reviewed production integration, receipt-qualified launcher/reference switch, full regressions and active-input smoke. Evidence program_batch_native_02/comparison_summary.json. Six unfinished hashes and normal8a66 retained.

2026-11-19: Implemented copied-renderer four-record programmable batching with full per-draw resource validation and owned constants/inputs. Final5/5 tests pass27.08s, including exact equal-constant coalescing; negative wrong-index yields4 pixel failures. Initial nativeb71ffcc2 builds/restores8a66 and completes120-frame clean smoke, fixture unchanged/scenes00002/3 reviewed2276/008. Initial native predates equal-constant reuse; revised fixture not yet built natively. Smoke overlapped offline GPU/build work and is NOT speed evidence. Shutdown counters absent; next recipe includes opt-in periodic admission audit. Next build revised candidate then isolated matched timings. Evidence program_batch_renderer_01/qualification.json and program_batch_native_01; no production integration.

2026-11-19: RenderDoc reused historical77dae4ef capture:12 programmable draws sampled; focused consecutive3250/3286/3322/3358 retain shader/resources/samplers/pixel+geometry constants/output/raster state while vertex rows96-99 change. Implemented isolated indexed programmable constants with owned vertices/indices/192-row records and4-byte vertex tags. Both4/16-state variants pass5,632,032 GPU component comparisons, borrowed-constant mutation and wrong-state negatives. Four4-state pairs reduce synthetic total28.915-31.119ms to10.482-11.697ms; draws477->122.16-state exploratory477->33. Not native gains: real pixel/resource/fence boundaries excluded. Production8a66/six unfinished hashes unchanged. Next copied-renderer batching fixture preserving every per-draw validation and flush/alias/completion boundary. Evidence program_batch_applicability_01/02 and program_batch_01; tool tools/program_batch_probe.

2026-11-19: Implemented isolated immutable GPU decoded-input reuse in tools/gpu_lease_probe using actual renderer page generations/read leases.2/2 alias/lease CTests pass7.25s;5,632,032 GPU output components, queued mutation, early-reset refusal and stale negative control pass. Four warm pairs: -15.30,+12.82,+7.31,+18.99% total-wall reductions; all cold pairs regress27.68-39.10%. Reject integration under predeclared all-warm-pairs gate. No native run or production change; current8a66 and six unfinished hashes unchanged. Evidence gpu_lease_01/report.json. Next inspect existing programmable submission/constant-change boundaries for batching applicability; do not retune or rerun this cache unchanged.

2026-11-19 cumulative audit: preserved b73 versus current8a66, one matched quiet600-frame pair: mean36.3296->30.2239ms (16.81% lower), p9544.0314->34.5221ms (21.60% lower). Both clean/fixture unchanged/scenes reviewed; same compiler settings. Directional net benefit, not repeated or sustained60FPS evidence. Current120-frame dual-thread/PFB/GPU capture: graphicsCPU3609.375ms over3857.3641ms wall (93.57%); gameCPU2515.625ms overlaps.465 graphics stacks: programmable121, fixed106, command88, completion71, other50, presentation22, ordinary5, clipping2. GPU296 draws total2.935328ms within22.500352ms envelope; other commands/gaps excluded from draw sum.5440 PFB pairs1556.9997ms nested upper-bound wall:1093.6692 command/other,149.1221 Map,134.314 End/Flush,176.2387 poll,0 flip-held,3.6557 yield/reschedule. No pacing fix justified. Evidence cumulative_engine_01 and fixed_epoch_profile_01; no production changes. Next isolated GPU-owned decoded-input reuse feasibility to remove decode/copy/upload together; prior failed CPU-cache/raw-atlas candidates stay closed, exact coherence/completion and complete-cost gates required.

2026-11-19: Integrated fixed-only index generations through reviewed patch56 and receipt-qualified normal launcher; --clear-fixed-indices retains reference. Candidatef2604921 quiet AB/BA confirms mean32.4352->30.6721ms(5.44%) and32.5181->30.2839ms(6.87%); p95 improves6.96/8.62%. All four600-frame runs clean/fixture unchanged/scenes reviewed. Production8a66bf5a passes95/95 native CTests163.45s with option enabled, actual-source fixture7/7(64.75s), launcher13/13/harness16/16 and three launcher configurations.900-frame active smoke completes24 inputs, exit0/no faults/unchanged fixture; images reviewed2276/008 then2276/002. Active mean34.5500ms(28.944FPS) is not matched speedup. Sources/settings match trial; rebuilt .text differs, no binary-identity claim. Six unfinished hashes preserved. Evidence fixed_index_epoch_integration_01/qualification.json. Next confirm cumulative performance against preserved b73 under current matched conditions, before another micro-optimization;60FPS/sustained/campaign gates remain.

2026-11-19: Fixed-only index-generation trial implemented in copied integrated producer.7/7 fixture tests pass53.66s;630 actual callback cases/630 forced wraps preserve populated inputs, indices, state and acceptance. Ownership-inclusive ABBA synthetic totals improve12.49/14.97% at4strips/state and12.67/22.91% at16;1-strip initial control outlier retained. New workload follows indexed GPU admission; earlier programmable epoch rejection remains closed. Isolated nativef2604921 builds and completes120-frame exact-state smoke, exit0/unchanged fixture/no faults; scene00003 reviewed live2276/008. Normalb1/source and six unfinished hashes restored/verified. Native quiet comparisons pending; no production integration. Evidence fixed_index_epoch_01 and fixed_index_epoch_native_01; tool tools/fixed_index_epoch.

2026-11-19 current profile b1dc2253: one120-frame dual-thread/PFB/GPU capture complete, clean/fixture unchanged, live scene00003 reviewed. Frame wall3901.552ms; graphicsCPU3625ms (92.91%), gameCPU2437.5ms. These overlap and are not additive. GPU one294-draw frame:2.911136ms draw intervals within33.714176ms envelope; gaps include submission/other commands.469 stacks per thread; disjoint graphics paths fixed preparation128, programmable110, completion85, command61, outside59, presentation18, ordinary7, fixed fallback1. Game180 direct PFB-spin and171 original-driver event-wait stacks (distinct categories).5513 exact PFB pairs total1541.4921ms upper-bound wall, nested in frame wall:1087.5999ms command/other,138.8 Map,133.2452 End/Flush,178.8373 poll,0 flip-held,3.0097 yield/reschedule. No avoidable pacing delay proved.21 fixed-producer stacks in CRT fill loop; native disassembly confirms16KiB cache_slot memset. Next fixed-only generation-bookkeeping fixture on newly admitted tiny strips, preserving all input/state/ownership/completion checks. Prior programmable index-epoch failure remains closed. Evidence indexed_fixed_profile_01/{review,path_partition,pfb_summary,dual_summary,fixed_clear_sites}.json.

2026-11-19: Integrated indexed fixed-state batching as framework patch55 and receipt-qualified launcher default; --cpu-fixed retains reference. Native b1dc2253 passes95/95 CTests(166.30s), actual-source fixture6/6(61.92s), launcher11/11 and harness14/14. Two900-frame active runs complete24 inputs each, exit0/no faults/unchanged fixture; four images reviewed live. Indexed35.9132ms vs CPU38.1848ms mean; p9546.6662 vs47.2291ms. This single active regression screen complements prior repeated quiet7-8% mean gains, not sustained60FPS acceptance. Initial legacy shader expression regression was caught and fixed without relaxing pixel gates. Six unfinished hashes preserved. Evidence indexed_fixed_integration_01/qualification.json. Next one bounded dual-thread/GPU/PFB profile on this exact executable to choose the next substantial engine change.

Implemented renderer-owned indexed fixed-state batches:60 immutable68-row records, per-vertex state index, unchanged resource/completion boundaries. Isolated sequence/alias/wrong-index gates pass; nativea4bc3e41 exact-state smoke clean and reviewed. Four quiet600-frame runs confirm mean improvements7.08%/7.84%, p957.05%/9.90%, graphicsCPU about3ms/frame lower (separate metric). All scenes reviewed, exits clean, fixtures unchanged. Productiona4/unfinished preserved. Next reviewed production integration, full native suite and bounded input smoke. Evidence indexed_fixed_native_01/comparison_summary.json.

Isolated fixed GPU candidate77dae4ef completes exact-state native smoke and RenderDoc replay, but quiet600-frame CPU/GPU comparison regresses35.1555->40.9798ms mean(+16.57%) and42.2190->46.9317ms p95(+11.16%). Reject integration; no reverse run. Six fixture tests pass24.27s, including a copied-executor subchannel guard fix caught before native use. RenderDoc confirms692 fixed draws/912 total, median24indices. Ten adjacent transitions change active normal matrices; nine retain textures/pixel constants. Mode5 uses all four matrices, so equality protects real inputs. Next renderer-owned per-vertex indexed fixed-state batching fixture, not threshold tuning or another gameplay replay. Productiona4 and unfinished preserved; evidence fixed_append_native_04/comparison_summary.json.

Fixed copied-executor pending-group boundaries; eight scenarios and deliberate missing-drain control pass. Historical applicability audit finds all1126 source strips textured, so the untextured external collector admits zero and stays ineligible. Implemented distinct renderer-owned fast append: full target/texture/state validation remains per draw, ownership stays in existing queue. Real physical/tiled alias test proves earlier blue output survives texture mutation, later red/green updates and CPU target reads see pending work. Final6/6 tests pass23.03s. Variant6 saves13.3-23.7% in four synthetic orders; not native FPS. Productiona4/unfinished unchanged. Next isolated native shared-state+renderer-append trial, validating admission/scene then matched benefit. Evidence owned_fixed_boundaries_01/report.json.

Implemented isolated owned fixed-function grouping, preserving all unfinished fixed_function_probe files. Unlike the idealized strip experiment, each accepted strip immediately owns prepared inputs/indices/constants/state. Ownership alone was mixed; additionally sharing68-row state construction/finite validation gives19.2-24.3% lower fixture total wall in four final orders. Exact state reconstruction checked;3/3 regressions pass12.83s, borrowed-source mutation/textured rejection pass, all6 paths match pixels. Historical4 groups/1126 strips/5989 vertices, synthetic untextured workload: not native FPS. No game run or production change. Next implement/test all pending-group ordering/completion/fallback boundaries before native admission. Evidence owned_fixed_groups_01/report.json; tool tools/owned_fixed_groups.

Closed the isolated native decoded-input cache without integration. Nativee581ec94 verifies589807 cumulative hits against fresh decoded attributes/index mapping, clean120-frame run and reviewed live checkpoint. Final alias/cache tests4/4 pass12.16s, including blocked writer and GPU ownership. Four600-frame same-executable quiet runs: forward mean improves3.36%/p957.54%; reverse mean regresses0.12%/p951.02%, so the predeclared gate fails. Graphics-thread CPU savings0.52/0.29ms per frame are separate and do not establish wall benefit. All five final scenes reviewed. Currenta4f46363/source files/unfinished hashes restored and verified. Evidence decoded_cache_build_01/comparison_summary.json. Next return to existing larger graphics-thread costs, not more cache tuning or gameplay replay.

Bounded native generation observation completed on diagnostic31d05a29:120 benchmark intervals,exit0,unchanged fixture,no faults; scene00003 reviewed live2276/008. Across32 flip-index buckets (first possibly partial),11,004 eligible callbacks include9,358 cross-flip unchanged-generation matches(85.04%),640 same-flip matches,1,006 key misses,zero changes/guard failures. This makes a native decoded-input cache trial worthwhile; it is not a measured game speedup. Counter fixture plus alias tests3/3 pass9.05s. Normal a4f46363 and source files restored; protected work unchanged. Next implement isolated cache under read leases, verify exact native decoded outputs, then matched timing before integration. Evidence vertex_observation_live_01/observation_summary.json.

Isolated exact page-generation/read-lease prototype passes 2/2 actual-renderer alias tests (6.67s) and exact decoded-output comparison on 477 historical reconstructed draws. Same-value tiled alias writes force 331 misses. Four alternating pairs save 27-40% CPU wall time with static warm reuse but lose 69-92% when clearing entries between sequences. No native integration or FPS claim. Historical capture has 152 repeated keys/477 callbacks but no frame IDs or write history. Next: one bounded native key/generation observation across frames before cache integration. Evidence vertex_lease_01/report.json; tool tools/vertex_lease_probe. Current a4f46363 and six unfinished hashes preserved.

Closed isolated program-descriptor caching without native integration. Three CTests pass; full-executor corpus hashes match and 15,716 mutation comparisons pass. Same-core ABBA with the retained nine-instruction dominant program improves tiny batches but not the larger representative compact workload (19.919 -> 19.978 ms per 1,000 batches). Retained median is 258 vertices; only 15/477 callbacks have <=4. Native a4f46363 and unfinished hashes preserved. No game run. Next architectural question: exact write-tracked vertex reuse across frames, not more descriptor timing.

Integrated matrix-register batching through reviewed framework patch54. New native a4f46363 passes95/95 CTests(136.46s), actual integrated-path fixtures4/4(3.41s), harness13/13 and launcher9/9. Normal launcher enables the exact receipt-qualified patch; --scalar-registers retains control. Smoke completes185intervals over5s with batching audit enabled,exit0/no faults/fixture unchanged; scene00004 reviewed2276/008. Prior b73 exe/PDB/receipt preserved; six unfinished hashes unchanged. Quiet3-5% evidence remains the performance basis, not this instrumented smoke. Sustained v2 scalar control also collapsed(54.223s), so candidate was not launched. Gate explicitly revised; sustained gameplay/60FPS/campaign acceptance still open. Evidence register_span_integration_01.

Corrected active benchmark stick strength:25% was below the original30% deadzone. Retained Ghidra controller trace uses processed mode for both sticks; copied unchanged helper now passes96 cases including25%=zero and40%=nonzero. Workload version2 uses40%, same command count/duration. One unchanged-b73 diagnostic completes900frames/all24inputs/exit0/fixture unchanged;107 valid observations show up to0.5884m displacement, changed camera basis and health3, late live image reviewed. Two near-exit reads fail and remain marked invalid. No optimization gain claimed; historical timing retained with movement/camera claims corrected. Next sustained same-binary v2 control/candidate comparison for register spans.

Added opt-in duration-aware benchmark completion: both frame minimum and requested wall duration must be met; row cap/deadline preserve partial evidence and fail. Existing fixed-count mode retained. Actual recorder11/11 and harness12/12 tests pass. Current b73 and experimental6cce binaries not rebuilt; min-duration option rejects old receipts before copying saves. This fixes the >40 FPS/4800-frame cutoff, not workload liveness or game performance. Next qualify comparable surviving active workload before register-span promotion. Evidence benchmark_duration_01.

Register-span active promotion gate failed: control4800 frames/139.771s at34.342 FPS, candidate finished early after84.173s with disappearing texture traffic; its57.025 FPS is NOT a gameplay gain. One diagnostic repeat confirms health3->2->1, player invalidation and a GAME OVER image. Both candidate runs exit0/fixture unchanged/no recognized faults; neither passes sustained acceptance. Quiet3-5% benefit remains limited evidence. No production integration; b73 and six unfinished files preserved. Next use a comparable surviving active workload with read-only liveness checks, not another encounter investigation. See tools/register_span_probe/README.md.

Register-span quiet native comparison confirms benefit in both orders: mean28.015 ->27.157ms (3.06%) and28.467 ->26.975ms (5.24%); p95 improves2.57%/4.16%. Four600-frame runs on identical6cce4b28, audit/profile off, clean exits/fixture unchanged; all four scene images reviewed. Same source/settings except paths and span switch. Normalb73/unfinished preserved; no integration yet. Next sustained active same-binary A/B, not more quiet retiming. See tools/register_span_probe/README.md.

60 FPS target explicitly selected by user. Opt-in register-span native build6cce4b28 preserved separately;95 existing CTests pass137.54s, harness10/10. One batching-disabled volume audit completes120 frames/exit0/fixture unchanged; final cumulative report delta1.484M eligible packets averages14.037 words. Scene reviewed, no performance gain claimed. Normalb73/unfinished and default CMake configuration preserved. Next same-build quiet A/B; see tools/register_span_probe/README.md.

Combined real DMA walker/executor register-span gate passes11680 cases, comparing every lit draw, all registers, callback order/mutation, partial GET and semaphore state. Four isolated CTests pass. Synthetic16-word mixed-stream median16.1556 ->10.1241ms per1000 streams; not D3D/native FPS. Plain one-word eligibility overhead remains visible. Normalb73/unfinished preserved. Next actual eligible packet volume/native comparison; software raster queue not exercised. See tools/register_span_probe/README.md.

Register-packet candidate implemented outside production. Actual executor copy passes8256 register-span equivalence cases; actual walker with recording executor passes512 partial-PUT/range/subchannel/nonincrementing cases and existing regressions. Three isolated CTests pass. Multiword dispatch timing improves in the fixture; single-word shortcut loses and is excluded by the walker. No native gain or integration. Next: real walker+executor mixed-packet/queued-work gate and actual eligible packet volume. See tools/register_span_probe/README.md.

Sustained engine baseline completed on unchanged b73: 4800 frames / 142.787s, 33.616 FPS, p95 35.798ms. All five time blocks exceed 33 FPS; 545 frames exceed the 30 FPS budget. All 168 ordinary inputs delivered, live gameplay images reviewed, exit0/no logged faults/fixture unchanged. Nine harness tests pass. No runtime optimization or new native CTest claim. See SUSTAINED_ENGINE_WORKLOAD.md.

LTO reverse-order confirmation closes the candidate: same preserved binaries complete600 frames each,clean/fixture unchanged. Mean control28.1504 ->candidate27.9613ms (0.67%); p9532.9169 ->34.8396ms (5.84% worse). No integration or active candidate run. The earlier3% triage rule was explicitly reconsidered to test a modest positive signal; repeatability and tail regression now provide the stopping reason. Normalb73/build flags/unfinished unchanged.

Scoped kernel LTO evaluated through full executor and native runner. Offline corpus SHA256 matches, all18 workload medians improve; native95/95 CTests pass in138.74s. Quiet600-frame control/candidate means28.203 ->27.393ms,p9533.020 ->32.182ms. Positive2.87% mean signal falls below the predeclared3% forward gate, so no reverse pair/default integration. Exact b73 artifacts and normal build flags restored; unfinished hashes unchanged. See tools/executor_lto_probe/README.md.

Optional per-frame thread-cycle diagnostic implemented and tested (7 recorder/8 harness tests). One bounded diagnostic19c0d0f run completes900 active frames:33.6355fps,p9535.710ms,exit0,fixture unchanged. All100 over-budget frames exceed the overall median graphics cycles; wall/cycle correlation0.98137. Supports increased CPU execution, not a scheduling fix or specific operation. Exact normalb73 artifacts restored; no speedup or new full CTest claim. See FRAME_CYCLE_DIAGNOSTIC.md.

Existing active900-frame tail audit:56 of99 intervals above33.333ms start within the first15s, before verification capture requested about18.031s after observed measurement start. Maximum64.438ms is in5-10s bin. Screenshot overhead cannot explain all tails; no slow frames removed, no new game run or speedup. Working target remains stable30fps unless user chooses60. Evidence:active_tail_attribution_01/report.json.

Partitioned the retained current417 graphics samples into disjoint calling paths. Resident preparation/submission96, fixed transform/lighting61, ordinary handoff59, completion52; clipping/conversion24, presentation15. Remaining paths are explicitly classified. This rejects clipping-first micro-optimization without another probe or game launch. Wall samples are not exclusive CPU timings; no runtime change. See GRAPHICS_PATH_ATTRIBUTION.md.

Ordinary indexed transport candidate rejected: exact captured CPU and GPU expanded streams pass, but warmed completed sequence medians0.4313 ->0.5379ms (24.7% slower), losing all four pairs. Includes per-draw deduplication, both uploads, submission and completion. Historical12-draw identity-shader fixture, not native FPS. Nativeb73/six unfinished hashes unchanged. See tools/ordinary_index_probe/README.md; stop downstream re-indexing on payload savings alone.

RenderDoc ordinary transport audit completed without game launch or native change. Largest12 of105 ordinary draws cover22665/57786 vertices (39.22%);5686 exact unique128-byte records. Draw-local indexed payload estimate2901120 ->818468 bytes, excluding CPU indexing and extra upload. Historical e4c310ce capture, not current FPS. Evidence ordinary_reuse_02; whole-frame first attempt hit its deadline and remains preserved. Next gate: complete-cost indexed ordinary transport, not more encounter work.

Engine speed remains the user priority. Closed broad_progression_01: controlled exit0 after230.25s, fixture unchanged, no logged faults; low-health route stop, no new checkpoint or demonstrated engine defect. No further encounter automation as the next task. Current active baseline remains33.752fps mean/p9535.333ms; no runtime change or new speedup.

Reconciled the current blocker list against retained evidence and code. Removed superseded active instructions from BLOCKERS.md into a byte-identical history copy: high-water is not live exhaustion; audio now defaults to actual GP; timer and narrow Slaughter gates already have evidence. No newly reproduced native defect found. Broad mission/checkpoint acceptance remains the principal missing evidence; no new game run or runtime patch. Evidence:current_blocker_review_01/report.json.

Normal play now uses the same verified original-GP JIT backend as the accepted engine benchmarks. Staged exact DLL/receipt under build/native/audio; missing/damaged defaults fail explicitly, legacy bypass remains an explicit diagnostic option. Staging4/4 and launcher8/8 tests pass; staged backend passes662542-record/3056-frame movie replay, both zero-input controls fail as expected. Nativeb73/saves/unfinished preserved; no new game run or FPS gain. See AUDIO_GP_RUNTIME.md.

Active engine benchmark completed on unchangedb73:900 measured intervals,24 input commands delivered during measurement,33.752fps mean/29.628ms,p9535.333ms. Five180-frame blocks all exceed33fps;99/900 frames exceed33.333ms. Clean137.156s process,fixture/unfinished unchanged. Includes one verification capture burst; no quiet speedup or sustained-combat claim. Eight harness tests pass. See ACTIVE_ENGINE_WORKLOAD.md.

Exact-order RGB lighting experiment closed without integration: full-executor corpus passes7168 cases/5505024 compared bytes across normal modes. Same-core ABBA unskinned median326.158 ->321.099ms, skinned372.694 ->373.665ms per500000 batches; no convincing complete-path gain. Nativeb73/unfinished unchanged. Further tiny-loop tuning deferred; assess sustained engine workload before more speculative optimizations. See tools/lighting_simd_probe/README.md.

Owned-input GPU gate completed and rejected for integration. RenderDoc isolated a 16MiB baseline input-delivery discrepancy; 1MiB uninstrumented control passes full outputs and queued mutation/completion controls. Cold completed wall25.144 ->28.000ms per477 callbacks (candidate loses4/4); artificial warm25.151 ->26.241ms (2/4 wins). No native gain. Close this reuse candidate; preserve the baseline discrepancy as a fixture limitation. See tools/owned_input_gpu/README.md.

Engine-speed work in progress: isolated owned_input_gpu fixture builds, and its CPU reconstruction/ownership checks pass. GPU output comparison fails first at output point106745 (eligible draw239); no GPU performance timings accepted and no production integration. Retained private/test_evidence/owned_input_gpu_01 diagnostic logs and initial failure artifacts. No new gameplay run. User priority remains engine throughput, not encounter-specific automation.

Captured-input reuse is mostly distant:of39749 repeated dominant-layout vertex address pairs,38361 recur380 resident callbacks later;only1388 are adjacent. Added bounded owned-input/version prototype and exact captured-output checks. Final split-source CPU gate:reference1.880ms versus candidate2.308ms per477-draw cold sequence;warm artificial replay roughly tied. No native change or speedup. Any next GPU prototype must include this ownership cost and prove upload/completion benefit. See tools/owned_input_probe/README.md.

One bounded resident-input footprint capture completed:512 accepted callbacks,8.96MB file;346154 guest-attribute observations,121721 repeated identical decoded observations(35.16%),zero observed changed repeats. Dominant layout float3/float2 stride20 plus packed color stride4;4 programs. This is reuse evidence, not safe-cache proof or FPS. Diagnostic hook removed;exact b73 executable/PDB/receipt restored. Next use actual layout/size sequence and complete ownership costs for architectural input reuse. See tools/input_footprint_probe/README.md.

Index-epoch bookkeeping experiment completed and rejected for integration. Offline tiny draws improved, but same-binary quiet600-frame control/candidate means27.6676 ->28.4684ms; p9532.0127 ->33.5298ms. Both clean;95/95 candidate CTests pass. Exact b73 native/PDB/receipt restored and experimental runtime patch/benchmark option removed. Actual measured-window resident counters average1056 triangle indices/callback, limiting tiny-draw fixture relevance. See tools/index_epoch_probe/README.md.

Prepared-attribute full-executor candidate rejected: both correctness corpora pass, but ABBA timing shows regressions in most workloads, including full-path controls. No native change or FPS gain. Close decoder micro-optimization branch; prioritize eliminating repeated upstream graphics preparation with preserved state/ownership. See tools/prepared_attribute_probe/README.md.

Current b73 engine profile confirms graphics CPU88.6% of one core and game wait/PFB79.1% of samples; one GPU frame2.658ms draw intervals. New draw-local float decoder probe passes1,711,617 checks and improves tiny-batch decoder cost. NOT integrated; next full-executor cost/visibility gate, then quiet native A/B. No more encounter automation. See ENGINE_THROUGHPUT.md.

User course correction: stop treating individual encounter automation as the main
engineering objective. Ended newly launched live_08 through controlled exit before
RenderDoc capture (66.390s, exit0, fixture unchanged). No gameplay acceptance.
Priority is now a consolidated current-build blocker assessment and the highest-impact
measured runtime/rendering change, followed by sustained playability validation.
Do not resume hostage-route work unless evidence identifies a native defect or it
is required by a bounded integration gate after engineering progress. Existing
encounter results are supporting coverage, not the project completion criterion.

Hostage evidence review: same-height hostile/hostage reference separation only
0.081 degrees; later hostile moves0.69981m during static aim attempt. Missing actor
occurred after25.178s observed guest-clock advance versus120.672s wall interval.
Neither proves death cause or a renderer bug. Added guarded read-only lifecycle
observer with6 passing tests; next observer integrates it but is not live validated.
No new boot/native change. See INTERROGATION_STATE.md for the bounded RenderDoc gate.

Window target release now passes in mission_progress_live_07; reward500 banks,
HUD2776/pending0. Reached the north kitchen and hostage-room tutorial, player health3.
Window break repeats with10 alternating80% pulses and unchanged target health4.49524.
Static pulse recipe alone failed; held-state check fix passed retained5/12 cases.
Hostage rescue/next checkpoint NOT passed: blocked sightline, moving-target alignment
failed, protected DC00DB disappears without any player RT inputs. Clean802.516s exit,
3392 samples; native/fixture/unfinished unchanged. See INTERROGATION_STATE.md.
Next resolve hostage-room obstruction and dynamic aiming before replaying that encounter.

Window interrogation now reaches BROKEN and dialogue state3 with ordinary inputs
in mission_progress_live_06. Live context confirms kind1, D8, K45, control mode4;
health-dependent stress branch applies. Visible BROKEN/+500; pending reward500,
HUD still2276, charge4.0375. Target alive4.67893, final player health3. Clean523.25s
exit,2058 samples/364 active, no logged faults; native and unfinished hashes unchanged.
See INTERROGATION_STATE.md. Next release target using acknowledged tutorial inputs
and progress north; no new mission/checkpoint or sustained-performance pass.

Window-pressure source trace: original non-type4 branch has positive-motion
and health-dependent stress gain; full health factor below25% capacity is conditional
on this branch, not yet proved active for the window. Retained29 recovery intervals
have median3.49985 units/guest-second versus original3.5. Added read-only pressure
context capture (5 tests) for missing type/stage/parameters. No new boot or native
change. See INTERROGATION_STATE.md. Next capture context before pressure decisions.

mission_progress_live_05 validates the active window-interrogation observer:
mode17, held D600D5, live meter/band/health and motion response. Automated route
reaches window tutorial in40.453s after entry, player health3 throughout. Pressure
trials do NOT break target: all1224 active samples state0, max timer0; target ends
health15.4313. Clean512.469s exit. Route/observer lifetimes separated after live_04
exposed a too-short approach budget. See INTERROGATION_STATE.md for both outcomes.

mission_progress_live_03 reached the window tutorial with health3 throughout;
237.516s controlled exit,644 samples,6857 additional health/camera reads. Original
pointer failure NOT reproduced; interrogation states still unverified. A real
Windows latest.json sharing denial was reproduced on a small fixture and fixed
with bounded diagnostic-only retries (6 tests). See INTERROGATION_STATE.md.
Next use the retained faster route with state acknowledgments, not manual retries.

Bounded mission_progress_live_02 stopped on an observer invalid-pointer error;
native cleanup exited0 after168.031s with no runtime fault lines.317 samples
validate only inactive interrogation state, not held/interrogation fields. Shortcut
through the first room reached the bat room but health fell3 ->1; no new encounter
or checkpoint pass. Error address/stack was not retained, so cause is unresolved.
A bounded read-transcript recorder with5 passing tests now instruments the next
private driver; no checks bypassed. See INTERROGATION_STATE.md. Native/fixture/
unfinished unchanged. Next capture must localize this observer failure before
claiming live interrogation validation; do not repeat the shortcut as proven safe.

Interrogation acknowledgment now traced to original instructions: actor state
1 ->2 requires more than3 guest seconds strictly inside the meter band; state3
is a separate dialogue-gated transition. Private read-only observer implemented,
eight synthetic tests pass, including guest float boundary rounding and stale
identity rejection. No new gameplay run or native change; live validation remains
required. See INTERROGATION_STATE.md. Next use these fields in the next bounded
progression run, then complete the window interrogation and onward checkpoint.

Mission progression run `mission_progress_live_01` completed a controlled native
exit after 1619.765 seconds, with 7303 read-only samples and no reported faults.
The unchanged b73a7619 executable traversed the first adjoining room, actual bat
room, and window corridor; normal choke interrogation reached BROKEN, contextual
kills and a civilian interaction produced pending reward 850. HUD remains 2276:
850 is not banked score. Final health 3, window special interrogation entered
(camera mode 5), completion unverified. No mission/checkpoint or performance pass.
Fixture and six unfinished-file hashes match. See VERIFIED_ACTOR_DAMAGE.md.

Correction to the immediately preceding milestone: adjoining_room_live_02 reached
the first adjoining/fine-aim room, not the bat room. The bat room lies beyond its
west door. The longer run below establishes that distinction from actual frames.

Adjoining-room entry controller corrected: opening the door does not guarantee
player traversal. Bounded ordinary forward pulses now pass; live_02 reaches the
bat encounter and banked HUD2426 (+150), but rescue/room exit remain incomplete.
Native exit249.781s clean; fixture/unfinished unchanged. Harness now permits an
explicit120-1800s mission session (default240 unchanged); five lifecycle tests
pass. No longer live test yet. See VERIFIED_ACTOR_DAMAGE.md.


navigation_route_live_02 verifies the forward-first doorway route: ordinary X
KICK DOOR, source crosses x21 to19.12743, adjoining room visible, health3. Native
exit167.062s controlled/no faults; fixture/unfinished hashes unchanged. Controller
review timeout retained: crossing preceded timeout, late decision did not execute.
No mission/checkpoint pass. See VERIFIED_ACTOR_DAMAGE.md; reuse this entry route.


Bounded navigation_gap_live_01: right-first approach blocked before z-63 gap.
Six right and eight forward pulses stop at x27.72872/z-66.77461; health 3.
276 samples, 150.297 s clean controlled exit, fixture/unfinished hashes unchanged.
No portal/checkpoint pass. Next use proven forward strip before lateral approach.
See VERIFIED_ACTOR_DAMAGE.md. Native unchanged; no new CTest/performance claim.


Slaughter prerequisite follow-up: original-XBE caller registers and four helper
predicates traced with read-only Ghidra. Camera mode 1 and additional actor/weapon
checks precede the charge gate; 00193B80 returns its scalar in XMM0, despite the
inferred integer decompiler signature. Existing bounded effect/ordinary activation
evidence revalidated; no new gameplay run or native change. See
SLAUGHTER_ACTIVATION_GATE.md. Next mission navigation/checkpoint gate remains open.


Banked reward now verified in progression_live_01: section components become
[0,0,2276,100], pending 0 and HUD 2376, with matching frame. Earned Y activation
and normal return observed. Sixteen bounded movement pulses advance to x 21.41,
then forward motion stops at the wall; no checkpoint/room transition claim.
Native exit 278.532 s cleanly. Body-height mesh scan identifies a candidate route
around z-63, not a proven portal. See VERIFIED_ACTOR_DAMAGE.md.


Bounded lethal-hit/reward control passes on native b73a7619: two acknowledged
player shots, two same-target damage 12 entries, health 20 -> 8 -> removed, pending
reward 100/reward counter 1/charge +0.5 and visible +100. HUD total stays 2276; banked
score not claimed. Earlier follow-through correctly withheld shot 2 after actor
moved 0.35953 units. Reacquisition branch added privately but executed zero pulses
in the successful run; no benefit claim for that branch. Exit 141.343 s cleanly.
See VERIFIED_ACTOR_DAMAGE.md. Next ordinary mission progression, not hit-only boots.


Positive actor-hit gate PASS on unchanged native b73a7619: collision names
CF00CE, original damage helper receives 12, health 20 -> 8, firing/hit counters 0 -> 1.
Score unchanged; no kill claim. Rightward route establishes torso exposure. First
capture-overlapped RT produced no firing; revised capture-free control requires
unpaused simulation progress and firing acknowledgment. Native exits after 143.500 s
cleanly. See VERIFIED_ACTOR_DAMAGE.md.


Retained-frame depth probing now covers 63 actor references through the final
frame. A 50-event timeline attributes one newly exposed surface to draw 6386;
post-vertex bounds place it near CF00CE head, only about 13x14 screen pixels.
Existing aim tolerance is too broad for that partial exposure. Added read-only
RenderDoc depth probe; no new game run or native change. See ELIGIBLE_TARGET_EXPOSURE.md.


Eligible CF00CE upper-reference test aligns within 0.364 degrees, but explicit
visible exposure fails; no shot. Native exits after 116.109 s cleanly. Current RenderDoc
pixel history identifies a separate wood-slat panel draw 4780 in front of the
reference; extracted mesh matches two pixel depths within 1.315e-7. Prior single-
draw clearance was incomplete, not a native defect. See ELIGIBLE_TARGET_EXPOSURE.md.


Movement/aim test succeeds geometrically (10 pulses, -0.949959 Z; three aim
corrections/233 ms), but visible target absent; no shot. Root diagnostic mistake
identified: original shot-query filter 0015E6D0 rejects object+80 bit1000, set on
D300D2 live (E81000). Health/position alone selected an ineligible object. New
read-only eligibility observer passes 560 unchanged-helper comparisons and
identity/flag-change controls. Upper reference points on eligible CF00CE/D100D0
clear retained mesh without movement; next driver prepared, not run. Native exits
143.750 s cleanly; no production changes. See ACTOR_ELIGIBILITY_TRACE.md.


Bounded movement control completed: eight 50-ms left-stick pulses move source
and camera -0.711365 Z, unchanged X/Y. Center ray clears the retained wall after
pulse seven, but the last pose still has 1/81 perturbed rays blocked and misses
the predeclared -0.9 target offset. Stops without aiming/firing. Native controlled
exit 100.078 s, no faults, fixture unchanged. Measured response now informs next
12-pulse/600-ms ceiling with unchanged 1.5-unit displacement stop and stronger
81-sample clearance checks. Revised driver prepared, not run. See AIM_GEOMETRY_TRACE.md.


Retained RenderDoc wall mesh now supplies a measured sightline candidate without
a new game run. Draw 548: 1235 nondegenerate triangles; current target ray hits
x=21. GPU transform reconstructs observed camera within 3.03e-6 units and three
predicted depths match pixel history within 1.62e-7. A -1.0 Z camera shift avoids
this draw in all 81 sampled perturbations. Other draws/guest collision still
unverified. Next bounded ordinary left-strafe measurement, then live exposure
review before any traced shot. See AIM_GEOMETRY_TRACE.md.


Settled-camera diagnostic integrated and verified: six offline tests pass; live
alignment reaches -0.2587 yaw/-0.1522 pitch in five corrections totaling 391 ms,
versus prior failed 1000-ms correction sequence. Exposure gate correctly withholds
fire. Native controlled exit 135.890 s, no faults, fixture unchanged. One RenderDoc
capture replayed: draw 548 renders intervening wall and writes depth; later draws
fail depth near reticle. No guest actor identity inferred from GPU draw IDs.
Next establish a clear sightline by measured repositioning, not another aim-only
shot at blocked centers. No production change. See AIM_GEOMETRY_TRACE.md.


Expanded read-only aiming inventory beyond the original three actors. Bounded
exposure_live_01 targeted D300D2 but stopped after four corrections without
alignment or firing; 98.407 s controlled exit, no faults, fixture unchanged.
Retained response disproves constant-gain extrapolation: 250-ms effective gains
were 2.25..2.82x the 100-ms calibration, with residual cross-axis rotation.
Offline settled-camera guards and conservative response proposals pass; no live
convergence claim. Exposure remains unproven. RenderDoc loaded, no capture
requested. No production change. See AIM_GEOMETRY_TRACE.md.


Full-input calibration and one-shot trace completed on unchanged native b73a7619.
Two axes calibrated, one correction reached -0.3063 yaw / -0.5775 pitch degrees;
one shot recorded a world collision at (21,4.3878,-69.4923), no actor/damage event.
Retained frame shows crosshair on the wall; impact precedes selected actor center
by about 6.47 units along the view. This supports occlusion, not a damage defect.
110.625 s controlled exit, no faults, fixture unchanged. Stop selecting targets
by angle alone: next establish an exposed actor/line of sight before another shot.
See AIM_GEOMETRY_TRACE.md. Earned Slaughter effect gate remains separately passed.


Live aim calibration rejected the first 100-ms 40% horizontal pulse: measured
rotation -0.01154985 degrees, below the predeclared 0.05-degree minimum. No vertical
pulse, corrections, shot or tracer attachment. aim_live_01 ended cleanly in
94.015 s / 160 s ceiling, exit 0, no faults, fixture unchanged. Original stick
normalization traced with Ghidra; unchanged generated helper passes 80 offline
value/ABI cases. 40% raw becomes 0.166605622 after the 30% deadzone; full input
becomes 1.0. Downstream camera response remains unresolved. No production bug or
speedup claimed. Next one bounded full-magnitude calibration with unchanged
rejection/alignment gates. See AIM_GEOMETRY_TRACE.md.


Original weapon-origin/direction and actor-ray routines traced. Third-person
camera-guided adjustment differs from stored weapon direction. Read-only geometry
reader now measures live-capable camera-space errors to original fallback-volume
centers, with identity/basis checks. Historical three-target angles and analytic/
negative controls pass; no current aim or hit claim. Next one bounded live stick
calibration, then one shot only if measured alignment succeeds. See AIM_GEOMETRY_TRACE.md.

First current-build external shot trace succeeds: impact route 00162830 has
collision handle FFFFFFFF and a world/material reference; no damage-dispatch entry.
Single trigger advances firing counter 0 -> 1, with no health/reward change.
This explains this miss; no damage/runtime defect is established. Trace detaches
cleanly, one event, zero repairs. Game controlled exit 110.281 s, no faults,
fixture/native/PDB/unfinished work preserved. Next measured positive actor-hit
control, not another guessed aim sequence. See SHOT_PATH_TRACE.md.

External collision-call tracer implemented independently of the native build.
Five synthetic debugger cases pass: two-thread TLS/entry capture, timeout detach,
unrelated fault/breakpoint forwarding and bounded event cap. Current PDB and
compiled linker-thunk calls validate the reviewed collision-to-damage path.
No title attachment this milestone; native and unfinished work unchanged.
Next one bounded shot trace at 00162830/000F0BE0 with exact EXE/PDB hashes,
then correlate collision identity with damage/reward. See tools/call_watch/README.md
and SHOT_PATH_TRACE.md. No FPS or gameplay-acceptance claim.

Single-trigger firing control passed on unchanged native b73a7619: one RT input,
original weapon-index-0 firing counter 0 -> 1, visible ammo 8 -> 7. No sampled
health/reward/charge change. 115 read-only samples; 104.390 s controlled exit,
no faults, fixture/unfinished work preserved. Original collision-to-impact-to-
damage route traced; reader validated against historical dump and negative
controls. Actual collision identity remains missing. Next validate bounded
collision/damage tracing before another aiming attempt. See SHOT_PATH_TRACE.md.

Bounded selected-target test completed on native b73a7619: 255.797 seconds,
controlled exit zero, no logged faults, fixture and unfinished work unchanged.
Full-log analysis corrects the paused-snapshot impression: 12 of 58 unpaused
samples have target flag 1 (790 total samples), across three non-protected actors.
No same-identity health change, reward or charge increase was observed. Original
collision helper can accept an actor other than the selected handle; flag 1 is
not a shot-hit receipt. Do not repeat blind aiming or diagnose a permanently
false predicate. Next instrument actual shot/collision outcomes with a shared
clock before another combat gate. See RETICLE_TARGET_TRACE.md.

Current-build actor damage observation: full handle 0x00D000CF changes health
5 -> 2.5 -> 1.25; no hostile kill or reward increase. 879 samples, clean controlled
272.359-second exit, no faults, fixture/native/unfinished work unchanged. Original
XBE contains matching protected-actor halving/counter branch; historical actor
flags support it, but live branch predicates were not captured. Do not mistake
this hands-up target for an enemy-combat gate. Read-only detail observer now adds
raw classification flags/counter for the next targeted test. No production fix.
See ACTOR_DAMAGE_GATE.md; mission completion remains unverified.

Current-build score observer passes its HUD control, but timed combat replay does
not reproduce a hit: 810 samples retain score 2276, pending reward 0 and charge
1.5375. Target is visibly off reticle before final shots. Clean controlled exit
174.422 s, no faults, fixture/native/unfinished work unchanged. Do not infer a
score bug or repeat blind timed aiming. Original actor handle lookup now traced;
read-only observer validates 51 historical actors and rejects reused/removed slots.
Next visual-feedback aiming plus identity-checked damage/reward observation.
See REWARD_SCORE_TRACE.md; no production change or additional Slaughter test.

Reward/score observation clarified offline; no new playthrough or native change.
Original HUD sums per-section banked scores, while player+0x14F8 is pending reward.
Historical dump components [0,0,2276,0] reproduce HUD 2276; individual fields do not.
Unchanged generated ceil/integer helper chain passes 276 finite-input/ABI cases.
Read-only score observer passes retained-dump and negative controls. No arithmetic
fix justified. Next capture pending/banked reward with the proven aiming sequence
before inferring a combat failure from unchanged HUD. See REWARD_SCORE_TRACE.md.

Ordinary earned-charge/Slaughter activation gate now passes on native b73a7619.
Read-only observation recorded charge 1.5375 -> 2.0375 during ordinary firing;
normal Y activated the effect, drained charge to zero and exited. No gameplay
state writes. HUD score stayed 2276: no confirmed kill is claimed. Corrected
harness completed in 232.266 s, controlled exit, no faults, fixture unchanged.
696 samples and effect frame retained in combat_charge_live_02. All six unfinished
files match. Existing RenderDoc evidence reused; no native change or FPS claim.
See COMBAT_CHARGE_GATE.md. Next confirmed combat/interaction and mission coverage;
do not repeat activation-only boots or weaken original thresholds.

Ordinary combat/charge gate interrupted by a reproduced capture-trigger sharing
violation, not an identified native crash. Fine aim/rotation/firing work, but no
kill or charge increase; final aiming sequence was never delivered. Exact build
and honest interruption report retained. Harness now retries only Windows 32/33
within two seconds and preserves reports on orchestration failures. Four focused
Windows/lifecycle tests pass; no game rerun for this fix. Native b73a7619 unchanged.
See COMBAT_CHARGE_GATE.md. Next bounded normal combat with corrected harness and
observed aim direction; no input-only or diagnostic-charge acceptance.
New untracked PC gore-patch archive is preserved and inventoried, not applied.

Slaughter refusal traced to original charge gate: checkpoint has 1.5375, needs >=2.
Current-build ordinary Y control remains inactive. A clearly labeled isolated
four-byte charge setup to the normal maximum 20 enables original Y activation;
effect drains and returns to normal rendering. This is diagnostic, not earned
charge/combat acceptance. RenderDoc captures/replays 308 draws and confirms scene
source plus dependent lookup bindings. Controlled exit 116.969 s, no faults,
immutable fixture unchanged. Native b73a7619 unchanged; six unfinished paths match.
Corrected offline replay decoding for current 656-byte constants: 0 -> 9 decoded
states, identical output pixels. See SLAUGHTER_ACTIVATION_GATE.md. Next bounded
ordinary combat/charge and interaction coverage; no further effect workaround.

Read-only original-XBE Ghidra audit and current-build timer measurement pass.
The title uses elapsed seconds, original 1/120..0.25-second bounds, and a separate
scale divisor. Two unpaused windows advance guest timers within 0.2% of host time;
two paused windows hold gameplay timers constant. 450 samples, 45-second capture,
137.484-second controlled session, no faults, immutable fixture unchanged.
Native b73a7619 unchanged; existing 95/95 CTests apply. No pacing fix or FPS claim.
See TITLE_FRAME_TIMING.md. Next trace Slaughter activation prerequisites and reuse
retained effect fixtures; do not repeat cadence captures or the failed combat route.
All six unfinished paths remain byte-identical.

Integrated a reproduced shared-TSC initialization race fix through patch 53.
The old counter returns 1,000,000 guest seconds then zero in a forced concurrent
first-use test; Windows once initialization prevents the partial-origin read.
Rate remains 733333333 Hz, matching original-XBE wrappers verified with Ghidra.
Four bracketed real-clock intervals per implementation pass; this is not a speedup.
Full native build, launcher preflight and 95/95 CTests pass (137.08 seconds).
New native b73a7619...; no game run on it yet. No causal claim about combat or TLS.
See GUEST_CLOCK_INITIALIZATION.md. Next audit title frame-delta consumers before
inferring normal simulation speed. All six unfinished paths remain unchanged.

Bounded current-build combat/effect attempt did not pass: no scored kill or
Slaughter activation verified. Game Over and subsequent checkpoint return are
visually verified, but the late RenderDoc request hit the unchanged watchdog
(exit 3); no .rdc or controlled exit completed. Do not label the run successful.
Exact failed exe/PDB/receipt preserved. See CURRENT_COMBAT_ATTEMPT.md.
Next inspect simulation clock/cadence contracts before repeating combat routes.
No native change; six unfinished paths preserved; size 97.0276 decimal GB.

Current-build normal-menu section reload passes: unpaused ammo 8 -> 6, confirmed
Restart Section restores 8, and post-reload firing yields 7. Score stays 2276.
Controlled exit zero after 176.485 seconds; no logged faults or fixture changes.
This is one bounded functional scenario, not death/reload, the historical TLS
crash fix, sustained combat or mission completion. See CURRENT_RELOAD_GATE.md.
Next bounded combat/effect validation; do not repeat quiet timing or reload loops.
Native 13515c00 and unfinished work remain unchanged; size 96.7391 decimal GB.

Current native 13515c00 passes the short quiet checkpoint gate: 600 intervals,
mean 27.846 ms, p95 32.591 ms, 35.911 FPS; 23 intervals exceed 33.333 ms, max
42.192 ms. No profiler/RenderDoc/GPU timestamps, faults or fixture changes.
Scene verified. This is not a historical speedup, sustained combat result or
campaign completion. See QUIET_CURRENT_GATE.md. Move to bounded functional
integration; do not keep optimizing idle fixtures after this gate passes.
All unfinished paths are preserved. Project size 96.5986 decimal GB.

Read-only Ghidra audit scanned 868,576 instructions; its 13 low-bit matches
are not confirmed inline packet construction. Retained five-draw fixture has
zero inline words. This is limited evidence, not proof of global absence.
Keep inline candidates offline and deprioritize this branch until title usage
is demonstrated; no native fix is justified by synthetic correctness alone.
See INLINE_TITLE_AUDIT.md. Next bounded gate is quiet current-build frame timing,
then functional integration if the documented budget passes. No game run here;
native 13515c00 and all six unfinished files remain unchanged.

Expanded inline controls expose two independent fidelity issues. Width-only
fix fails 56/64 mixed layouts; component alignment plus element-span checks pass
all 64. Correct layout still fails all four fixed-transform output comparisons;
removing the unconditional inline transform bypass passes all four exactly.
Both are isolated candidates, not production fixes or game-speed claims. Pinned
xemu layout/draw source supports investigation but is not a hardware oracle.
Next inspect title inline packet state before changing its transform behavior,
and cover malformed element bounds/restoration. See tools/inline_layout_probe/
README.md and private/test_evidence/inline_layout_02. Native and unfinished work
remain byte-identical; no game run.

Offline inline-layout defect reproduced: signed-short and packed-normal formats
are assigned too many bytes, dropping all three synthetic primitives. A separate
candidate passes exact decoder-boundary comparisons (nine attributes per case),
with the float control unchanged. No production change or title-use claim.
The initial output fixture exposed the separate inline transform exception and
was not a valid equivalence oracle; failures are retained. Next resolve mixed
format alignment and transform semantics before integration. See
tools/inline_layout_probe/README.md and inline_layout_01/report.json.
Native 13515c00 and all six unfinished paths remain unchanged.

Current bounded GPU capture: native 13515c00..., 294 draws, 2.745920 ms GPU
draw intervals inside a 21.170176-ms envelope. The 18.424256-ms gaps remain
unclassified. Graphics CPU is 3156.25 ms over 3425.5546 ms wall (92.1% of one
core). Prioritize host preparation/submission/dependencies over shader tuning.
No quiet FPS gain or completion-policy change accepted. Six affected CTests,
seven harness controls and offline timestamp/pixel/error controls pass.
See GPU_TIMESTAMP_CAPTURE.md. Campaign and sustained combat remain unverified.
Earlier entries below are historical, including their then-current next steps.

Isolated DSP v1.0.0 is rejected for startup: eight exact trace replays pass,
but worst-frame wall regresses 1.72--1.80x despite lower medians. Buffered compiler
counters attribute 98.712 ms inside a 99.204-ms candidate frame to compilation.
This is not proof of the historical live underrun's cause. Established DLL/native
and all six unfinished paths remain unchanged. See GP_JIT_V1_EVALUATION.md.
Next causal measurement: bounded live GPU timestamps, validated offline first;
RenderDoc replay duration cannot substitute for current GPU execution timing.

Allocator pressure coverage: three complete exhaustion/reclamation cycles pass
348,371 checks; disabling reclamation fails the same oracle. Five related CTests
pass. High-water is not occupancy: current capture reports peak live 45,584 KiB,
while the synthetic test returns to zero live bytes at high-water 65,408 KiB.
No allocator fix or capacity expansion is justified; mission lifetimes remain
unverified. See CONTIGUOUS_PRESSURE.md. Next independent investigation: retained
cold-JIT audio startup evidence, without adding latency or hiding underruns.
Native 2d291147 and all six unfinished paths are preserved.

Mixed-upload model does not reproduce the costly Map tail (final p95 66�83 us
versus captured 256 us); no upload-policy candidate is justified. Actual copied
renderer controls pass; failed/limited/stale attempts are explicitly retained.
See MIXED_UPLOAD_REPRODUCER.md. Stop this synthetic performance branch and address
bounded real keyboard/window input coverage, which scripted pad tests do not prove.
The available Windows UI API rejects timed holds; this gate remains untested,
not satisfied by repeated taps. Continue independent correctness work.
Native 2d291147... and all six unfinished paths remain unchanged; no game run here.

Retained RenderDoc resource audit adds CPU API evidence without a game run:
ordinary 8-MiB vertex-buffer Maps account for 4.762 of 6.647 ms recorded Map wall
in the historical e4c310ce frame; resident inputs 1.598 ms, indices 0.252 ms.
All use DISCARD. This is captured CPU API metadata, not current GPU/frame time.
Next reproduce the mixed-stream Map pattern offline before proposing a distinct
allocation/batching candidate. See RENDERDOC_UPLOAD_RESOURCES.md.

Owned grouping experiment rejected: actual executor preparation plus owned input/
state copying, rebased indices and real renderer submission is slower than CPU in
three of four orders, despite reducing 1,126 strips to four submissions. Pixel
and ownership controls pass in the narrow untextured fixture. No production or
unfinished probe files changed, no new game run, no threshold/FPS promotion.
See OWNED_GROUPING.md. Next localize upload/driver costs from retained evidence;
do not repeat this queue design or the idealized consolidation timing.

Current live diagnostic now succeeds: native 2d291147..., 120 intervals, 5,476
exact PFB pairs, both thread captures complete. Graphics CPU is 3,125 ms over
3,346.497 ms wall; 77.2% of game samples are event wait/PFB poll. Paired PFB wall
is 66.61% command/other work, 21.62% completion End/Flush+poll, 11.62% geometry
Map; flip holds are zero. Not quiet FPS or sustained gameplay acceptance.
See CURRENT_PFB_PROFILE.md for evidence, nested timing limits and ranked actions.
Next: complete owned grouping experiment offline, preserving the unfinished probe
and current correctness gates. No production performance policy is promoted.

Implemented opt-in diagnostic wall deadline (PUNISHER_BENCH_MAX_MS / harness
--max-measure-ms). At the next completed flip it flushes real CPU/PFB and frame
buffers; partial completion exits 97, logs BENCH PARTIAL, and is reported only
as partial_metrics. Normal gameplay and completion/fence checks are unchanged.
Five actual-recorder deadline tests, seven harness tests, launcher check and six
affected native renderer/alias/completion/protection tests pass (26.01 s).
New native SHA: 2d29114750b428f423295d392bcf8ffba1291041984db7005f04e0e892887af7.
No live run on this build yet; this is evidence-retention work, not an FPS gain.
Evidence: private/test_evidence/frame_deadline_01. Initial synthetic disabled
fixture timeout was fixed by reducing its sleep-loop count, not raising limits.

Latest live attempt: one 600-interval sparse PFB capture on bcbbee98... reached
the expected scene but hit the unchanged 160-second watchdog before completion.
No frame/PFB trace was finalized; no speedup or live sparse-recorder acceptance.
Coarse rendering was already slow before recording. Next fix diagnostic partial
retention with an offline-tested wall deadline before any rerun. See
PFB_SPARSE_LIVE.md; all failed-run evidence and exact build are preserved.

Full unchanged native CTest suite: 94/94 passed in 218.59 seconds; reference
completion passed again in 3.19 seconds. Launcher check and 192/2,049-query
diagnostic scope/completeness checks pass. No production behavior changed.

Completion isolation update: the unchanged three native completion tests now pass
(reference 4.36 s), without a production fix or relaxed gate. The new copied
split fixture also completes all 2,048 reference iterations. Earlier timeouts
are intermittent and remain unexplained, not fixed. Bare D3D11 and split-scope
results, instrumentation limits, and denied WPR recording are documented in
COMPLETION_ISOLATION.md. Historical failure notes below remain evidence.

Completion timeout follow-up: the bounded offline phase trace attributes 20.031 s
of 20.047 s to polling, 11.6 ms to End/Flush; 19.943 s of pending-event observation
is nested in polling. It ends after 233 real queries with partial code 97, not a
reference-test pass. GPU queue/scheduling versus actual execution remains unknown;
these are not live game timings. See PFB_SPARSE_AND_CADENCE.md.

## Sparse PFB recorder and service-boundary experiment

Implemented request-scoped sparse recording after 3e37238. The deterministic
fixture preserves every paired latency, exclusive phase and nested completion
span with 93.00% fewer rows; final 30-second stress retains all 1,891 pairs without
overflow. Native diagnostic bcbbee98... / 52 unchanged framework patches builds;
no new game launch or FPS acceptance. Previous e4c310ce build is archived.

Actual-walker offline variants show that 64-header cadence does not reduce the
long-packet worst gap; parameter-boundary acknowledgments occur behind published
GET and are rejected. Production cadence/ownership/fences remain unchanged.
Three PFB, two CPU and six harness controls pass. Selected native regressions are
10/11: completion-reference times out, including an isolated old-recorder control.
Do not call this full regression acceptance. Bounded progress instrumentation
shows slow completed queries rather than a stationary wait in the sampled prefix.
See PFB_SPARSE_AND_CADENCE.md for measurements, source/tool review and failure logs.

## Current RenderDoc frame inspection

One completed current-build capture on e4c310ce... replays 294 draws with 4.294656 ms
summed GPU event duration (offline replay only). Nine selected draws have active
t0 bindings and populated post-transform streams. Exported VS/GS/PS, state and
texture previews reveal no confirmed missing-texture/model defect. No production
change accepted. Replay PNG matches raw replay RGB; adjacent live screenshot does
not exactly match, so visual fidelity remains unverified. See RENDERDOC_CURRENT_FRAME.md.
Capture exits 0, fixture unchanged, no strict faults; original unfinished hashes
preserved. Storage 95.61 GB logical. Reuse this RDC for targeted pixel/draw debugging.

## PFB latency: bounded prefix, no production fix

After ff0b4cb, diagnostic e4c310ce... / 52 patches adds optional PFB entry/atomic
ack brackets and exclusive worker phases. One 600-interval run hit its event cap:
exit 95, complete=false. Retained 2.261 s prefix has 3,657 paired handshakes,
mean 0.226 ms / p95 0.582 ms. Of 824.85 ms accumulated handshake wall time,
65.99% is command/other worker work, 21.99% completion End/Flush/poll, 11.77%
geometry Map, 0.25% worker yield, and zero flip holds. Pending-event overlap is
nested in those totals, not additive GPU duration. No OS ready-time split or
production benefit is proven; no scheduling/completion fix is integrated.

The capture failure is preserved; no repeat playthrough or FPS claim. Next fix
recorder event density offline, then audit/test acknowledgment service cadence at
existing safe boundaries. See PFB_LATENCY.md for identities, source lines, risks
and explicit acceptance gates. Original unfinished hashes match; 90.18 GB logical.
Two PFB + two CPU + six harness controls, three hook-linkage and nine relevant
renderer/alias/completion CTests pass; not a new full-suite/gameplay acceptance.

## Dual-thread profile and bounded raw-fetch experiment

After 213c8ff, optional shared-clock graphics/game stack capture passes its
controls and one bounded 600-interval unpaused checkpoint: exit 0, no faults,
unchanged fixture and reviewed expected scene. Diagnostic native 7aadd6a4... /
50 patches is archived alongside the original 4dd55265... build. No production
rendering or completion behavior changed. Diagnostic 35.14 fps is not a paired
gain or sustained-play result.

Game samples are 844/2043 in event wait and 773/2043 in the PFB-flush polling
routine sub_00323100. Graphics samples still lead at sync and upload. This points
to graphics scheduling/completion, not a hot gameplay algorithm. PFB pacing and
actual semaphore completion remain intact. The exclusive GPU/driver/ready-wait
split remains unmeasured; next classify request-to-ack latency by boundary reason.

The isolated raw-fetch fixture passes 64 visible CPU/GPU comparisons, borrowed
and queued ownership checks, a stale-input negative control and bounds rejection.
Half-sized uploads do not give consistent total gains: raw is slower at 24
vertices in all four orders, and mixed at 384. No integration or timing retry.
Two sampler, six harness and nine relevant native regressions pass. Unfinished
CMake/fixed_function_probe files remain byte-identical to the initial snapshot.
See DUAL_THREAD_RAW_FETCH.md and private/test_evidence/dual_raw_01,
dual_threads_unpaused_01 and raw_fetch_owned_01. No runtime/framework rewrite.

## Storage cleanup requested by the user

The 460.20-GiB logical / 89.08-GiB allocated project was inventoried before
cleanup. Removed 370 archived historical sparse partition images, two completed
synthetic FATX disks, 1,267 hash-identical extracted/cache asset copies and 705
compiler intermediates: 386.80 GiB logical size retired. The project is now about
73.43 GiB logical / 31.34 GiB allocated; 57.73 GiB of physical project storage was
recovered. Current executables/symbols, actual saves, active profiles,
source assets and unique evidence remain. Screenshots, dumps and reference disks
are losslessly NTFS-compressed. See STORAGE.md and the private cleanup audit.
Launcher --check passes with the same native 4dd55265... and save fixture.

The interrupted strip benchmark is preserved in fixed_strip_groups_01 and the
working tree. Four historical runs / 1,126 strips / 5,989 references render the
same 120 visible pixels in four variants. Consolidated GPU controls are faster,
but the existing per-strip GPU queue is slower than CPU in three of four orders.
The idealized consolidation excludes ownership costs; no runtime change or gate
reduction is accepted. A fixture buffer-size error was corrected and retained;
both existing submission/mutation CTests pass. No title run was performed.

## Packaged vertex programs compared through the existing pipeline

After 6bfb813, vertex_asset_corpus validates all nine ordinary Xbox vertex assets
(155 unchanged instructions) and emits 576 deterministic interpreter-reference
cases. Existing full and packed GPU comparisons each pass all 576 cases / 18,432
components, using 1e-4 + 2e-5*abs(reference) tolerance. Max raw x/y error is
0.000324249, depth 0.000335693, other components 3.57628e-7. No nonfinite outputs;
each program has 64 distinct outputs. A one-component stale oracle is detected
by both CPU and GPU comparisons. Four parser/reproducibility/preservation tests
pass; all 576 program payloads recheck exactly against the supplied assets.
Evidence packaged_vertex_programs_01 pins sources, corpus, probes and results.
Native executable remains 4dd55265...; no game run or FPS claim.

A read-only audit of the retained optimized frame finds all nine selected
pixel states already use the existing combiner shortcut (whole replay GPU sum
4.66432 ms). This does not justify a broader pixel-specialization rewrite.
Next assess whether small CPU fixed-function strips share enough adjacent state
to aggregate into the already-tested GPU path. Establish opportunity first;
do not lower the measured size gate or repeat closed polling/upload experiments.

## Packaged pixel programs compared offline

After 66e0df8, the optional --pixel-program fixture reads exact PSB0 definitions
from private files and renders 64 controlled input/constant cases per program.
All 13 supplied shaders pass 832 CPU-combiner/D3D11 comparisons within one byte
per channel in 4.388 s; all 63 successive outputs change for every program.
Eight malformed/unsupported definitions fail with the expected diagnostics.
Two existing renderer CTests pass in 9.33 s. No runtime/native-exe change or
game launch. Exact fixture/source/binary/input hashes and logs are retained in
packaged_pixel_programs_01. This covers synthetic point-sampled inputs, not
actual materials or original-hardware equality. Next inspect the nine packaged
vertex programs with the existing offline CPU/GPU comparison pipeline.

## Packaged bump-mapping operation implemented and verified

After a0fd8aa, runtime patch 50 forwards NV097's 00/01/11/10 matrix order,
discards stage-zero writes and retains owned state across queued draws. D3D11
and scalar raster now implement unsigned-input 2D mode 6, including signed
blue/green decoding, fractional filtered values, unprojected coordinates and
linear texture scaling. Invalid dependencies, bump cubemaps and mode 7 still
stop explicitly in D3D11. No gameplay code, aliases or completion rules changed.

All 94 native CTests pass in 166.85 s; four patch-stack and four resource tests
also pass. Matrix delivery plus 24 real scalar raster cases pass. Each of three
GPU variants (ordinary, constant cache, compact resident) passes 480 texel cases,
two filtered cases and queued matrix/palette mutation checks. Four separate
negative processes require exact stop diagnostics. Previous exe/PDB/receipt and
exact measured sources/binaries are archived in bump_mapping_01. The initial
sandbox MSBuild stall is retained; its verified process tree was stopped before
the successful rebuild. New native exe 4dd55265..., 50 patches.

All 13 unchanged packaged shader definitions now have supported mode numbers;
this is metadata coverage, not full material/campaign proof. No game launch or
performance claim. Next exercise the actual packaged shader definitions against
CPU/GPU outputs offline. See BUMP_MAPPING.md and RESOURCE_COVERAGE.md.

## Complete archive census exposes a packaged shader gap

After 4287b99, read-only Ghidra loader analysis verifies sector-based VPP
directories, per-member alignment and decoded/stored lengths. The extended
reader validates all 163 archives / 57,320 members, including 56,826 exact
zlib streams, in 13.031 s; initial limited-reader failures remain archived.
All source hashes recheck unchanged, all 62 earlier table hashes match, and
13 Python tests pass. Ordered duplicate names are inventoried without extraction.

The census classifies 1,705 version-8 XEGs / 26,552 texture records into GPU
formats 0x0B/0x06/0x02; two version-7 containers remain explicit unknowns.
All 13 packaged pixel-shader definitions parse. embm and embm_mask request
stage mode 6, currently rejected by our D3D11 backend. This is a concrete
static compatibility gap; later-mission use/crash is not claimed. Next deliver
its register forwarding and offline pixel/mutation tests, without another
checkpoint playthrough. Runtime/exe unchanged. See RESOURCE_COVERAGE.md and
private/analysis/resource_inventory_01 (Ghidra, census, hashes, failed attempts).

## Windows input-to-USB chain verified offline

After 954f5fd, tests/test_input_usb_chain.c compiles the actual Windows pad
adapter, keyboard/map, disabled raw-mouse path and USB device report code.
Only Windows XInput endpoints are deterministic substitutes; expected wire
bytes are independent. All 6,494 checks pass: 1,000 polls each of physical and
keyboard holds, all buttons/ports, analog extremes, merging, disconnect/reconnect,
release, opposing directions, clear-on-focus-loss entry, short taps, buffer
bounds and host rumble delivery/status. Five targeted CTests pass in 0.28 s.
No physical-device, real window-message, OHCI DMA or title coverage is claimed.
Exact sources/binary/symbols are archived in input_usb_chain_01; native exe
unchanged. Ordinary CPU-transformed draws already merge in Renderer::draw, so
no new batching implementation or timing run is justified from that idea.

## Startup audio timing isolated offline

After d85a87b, replay_gp_trace and replay_gp_trace_dll accept an exclusive
--timings CSV. Eight fresh-process replays of two retained traces preserve
exact output and bus transactions. Cold JIT frame maxima are 54.3–59.8 ms,
versus 0.55–1.24 ms for C; warmed median frames are 107–112 versus 223–241 us.
Both cold frames produce silence. Two retained startup WAVs also remain silent
through sample 12,000, but neither is paired with the smoke's 42.8-ms underrun:
its audibility and precise cause remain unproven. No buffering/gain/runtime
change or game run. The retained original processor capture has EP reset=0
only at initial listener entry; it does not justify an EP implementation.

All six timing negative checks pass (existing-file preservation, missing path,
zero-input bus mismatch, each backend). Exact probes/sources and observations
are in private/test_evidence/gp_cold_timing_01. Native exe remains 32a0ffda....
Next verify the actual Windows input-to-USB chain offline, including held keys,
pad merging and connection transitions; physical hardware remains a separate gate.

## Original controller input and profile interoperability verified

Verified original XInput return/caller breakpoints supply bounded input without
changing instructions, status, axes or progression. xemu_controller_02 plus
select_02 each pass 1,200 calls; the zero-key fixture is listed but rejected by
the original load UI. Exit 0, source disk/firmware unchanged. Failed low-RAM
guard and attach-handshake attempts remain archived.

An explicit signature-only copy preserves all 29,932 payload bytes and changes
the trailing HMAC using the read-only captured original key. Reopened FATX
inventory passes, native fixture/default keys remain untouched; 19 Python tests.
The first signed run hits a probe single-step guard before loading. Replacing
single stepping with caller hardware breakpoints preserves interrupt handling;
signed_load_02 accepts the profile and loads the saved Crackhouse section-2 room,
score 2276/ammo 008. Its 3,648 calls preserve original return status/stack and
all axes. Input releases/detaches, exit 0 at 236.125 s, source hashes unchanged.
Archived original/native images visually match the room and framing; this is
not pixel equality or mission acceptance. Native executable/runtime unchanged.
See XEMU_SAVE_REFERENCE.md. Reuse retained references; no new same-scene run.

## Constant-state optimization closed without a runtime change

Retained RenderDoc capture audit verifies 176 resident constant records against
their saved raw bytes. Across 168 same-shader pairs (even allowing intervening
ordinary draws), all 83 full-buffer changes also change used constants. Zero
unused-only changes support no new optimization. Replay hit its 150-second
bound after 180 raw records; four lack indexed metadata and are not counted.
This is partial-frame evidence, not a complete 203-indexed-draw audit. Failed
replays, exact script, shader disassembly and hashes remain in constant_state_02.
No additional replay/game run is justified. Next unblock original controller
input through verified XInput execution for functional reference comparison.

## CPU matrix-reuse experiment rejected

The actual executor with register-write-invalidated prepared matrices passes
98,304 exact mutation comparisons and detects a stale-cache control. Its 144
small-strip timing rows have identical paired output hashes, but median ratios
range 0.846-1.166x and 7/24 workloads regress. Six-index,
six-strip reuse regresses to 0.846x. No consistent gain supports integration;
the prototype remains isolated under tools/prepared_skinning_probe. No game run.
Evidence and exact binaries/sources: private/test_evidence/skin_executor_01.

The optional-GPU caller guard passes 3 targeted native tests (9.29 s); full
89/89 applies to its immediately preceding build. Current native exe 32a0ffda...
/ PDB 8ddde9de... has 49 patches and remains CPU fixed-function by default.
Next inspect retained shader-state captures for redundant constant changes
before implementing another optimization or collecting additional gameplay.

## Fixed-function game gate closed: no qualifying batches

After 44077f9, fixed_candidate_unpaused_01 completes 600 intervals, exit 0 in
130.766 s, unchanged fixture and no faults. scene00003 was viewed: expected
unpaused Crackhouse room, score 0002276/ammo 008. 29.8789 fps, mean 33.4684 ms;
GPU-worker CPU 18,312.5 ms. No fixed-function GPU draws qualified, so this is
not a speedup result and a second timing run was omitted. Launcher unchanged.

Retained historical traces explain the size mismatch: each has zero batches
with 768 indices; tiny strips dominate. Some trace files overlap and are not
independent/current samples. Preserve the optional large-batch implementation;
do not lower its gate after the small-batch regression. Next test CPU prepared
matrix reuse across small strips, with actual register-write invalidation and
exact mutation checks, entirely offline before any integration/title run.
A caller-side null guard avoids entering the optional adapter when disabled.

## Live fixed-function handoff passes offline gates

After 09c7f6c: opt-in fixed-function drawing is connected through an owned,
shared-state renderer queue and exact CPU projection preflight. The final
executor/GPU corpus passes 3,808 pairs (2,991 visible, 2,151 accepted GPU,
1,657 fallback/rejection), including textures, topology and state changes.
Deliberate wrong position fails 1,834 pairs. Live-shader mixed depth passes
543 visible cases in each normal mode. Native 89/89 (142.94 s), patch 4/4,
checkpoint Python 6/6. Final synthetic 108-row matrix draws 120 pixels per row,
paired hashes match; qualifying large batches improve 1.90-2.65x.
Small/changing batches regress and remain CPU: consumer requests >=256 decoded
vertices and >=768 indices, lighting/light/normal present. No title result yet.
Candidate 972bdec7... / 48 patches; prior executable and exact measured sources/
binaries are archived. See RESIDENT_FIXED_FUNCTION.md. Next one same-executable
bounded checkpoint comparison; do not promote the launcher on offline timing.

## Fixed-function preflight and archived-output drawing pass

After e035dcd, CPU weighted-position/projection preflight preserves exact w and
whole-batch rejection. Each normal mode passes 5,376 raw/prepared cases, with
4,424 valid/952 rejected, zero validity/color/prepared-w failures. Expanded
threshold cases have maximum absolute depth error 0.25 at depth 4,000,000
(w below the clipper floor); maximum scaled error remains 2.38419e-7.

Actual renderer propagation of archived outputs passes per mode: 735 triangles,
557 nonempty, 161 rejected batches (7 mixed validity), 14 eye and 7 near-plane
crossings; 630 mixed CPU/resident depth cases match. A deliberate depth error
fails (710,628 depth pixels). These are archived-output tests, not a live FFP
shader handoff. Evidence: private/test_evidence/fixed_function_preflight_02.
Exact binaries/sources/inputs retained; native exe 7df2b33a... remains unchanged.
Next implement shared-state FFP submission, verify ownership/fallback, and time
small/large batches offline before any new title comparison.

## GPU fixed-function numerical feasibility passes

After fdb67d9, an isolated HLSL transform/light implementation matches the actual
CPU executor on 2,688 synthetic cases on Intel UHD and 5,376 on RTX 3070 Laptop
(ordinary/normal-flip). Exact validity and quantized color, maximum float
difference 1.90735e-6, no comparison failures. A one-pixel shader mutation fails
all 2,268 valid cases as intended. Exact probes/sources and failed setup logs
retained. See tools/fixed_function_probe/README.md.

No renderer integration, title run, drawing or performance claim. Native exe
7df2b33a... / 47 patches remains unchanged. Main integration issue: current CPU
rejects the whole batch on any failed projection, whereas per-triangle shader
rejection differs. Next qualify a CPU projection-validity preflight with GPU
normal/light/projection work, preserving the exact CPU w for this decision;
then test clipping/depth and actual submission cost before title acceptance.

## Removed disabled-survey work; rejected decoder micro-optimization

After 016d71c, attribute decoding passes 1,710,081 exact checks but regresses
seven of ten isolated timing workloads. Its candidate remains outside production;
exact measured source/binary and failed extraction-build log are retained. No
title run. See tools/attribute_fetch_probe/README.md.

The dense profile also reveals 53 direct samples in the method-survey counter,
which ran despite its output being disabled. Patch 47 gates both counting sites
on the existing survey switch. 16,408 checks preserve every delivered command
and GET position; survey-on and recorded delivery tests pass. Isolated walker
off/on gain 1.48–1.53x, not game FPS. Native 87/87 (135.23 s), patch stack 4/4
(2.855 s). Exe 7df2b33a...; see PB_SURVEY_COST.md. No new title run.
Next assess a GPU fixed-function transform/light adapter with exact offline
inputs and explicit fallback requirements; existing within-batch vertex reuse
and SIMD math already apply, so do not reinvent them.

## Buffered worker profile identifies attribute decoding

After 52c58b5, optional in-memory stack capture passes its controls and the full
native suite passes 85/85 (136.84 s). One fixed-checkpoint diagnostic completes
600 intervals, no faults, unchanged fixture and reviewed expected scene. It
captures 2,368 GPU-worker stacks over 19.833 s with zero failed samples, one
truncated unwind and no depth-cap stacks. Exact executable/PDB are archived.
See BUFFERED_CPU_CAPTURE.md. No new quiet FPS claim or game playthrough.

Attribute fetching has 195 direct samples; buffer mapping and real completion
waits lead the first-project-frame counts. Next test attribute decoding offline
against the retained implementation, all formats/bounds/defaults and exact bit
patterns. Closed upload-ring/polling experiments stay closed. Diagnostic native
exe cbfb94f3... retains the 46 accepted runtime patches; normal sampling is off.

## Fixed-function feasibility: retain the isolated math experiment

After 4598545, the SDK fixed shader is not a direct fit for the existing weighted
skinning/light/projection contract. A prepared SIMD matrix layout passes 131,073
exact offline checks, but benefits depend on reuse: 16–256 vertices 1.33–1.57x,
every-vertex changes slower, three-vertex reuse 0.94–1.11x. The helper is isolated
under tools/prepared_skinning_probe; production skinning and native exe 9d22c425
are unchanged. No game test or speed claim. Measured binary/PDB/source preserved.
Next improve bounded sampling density on the actual GPU worker; existing 5-Hz
samples are too sparse to rank the remaining cost confidently. Windows WPR is
available, but the current token is not administrative; no recording was started.

## Compact vertex handoff improves the matched game workload

After 18ccd5d, patch 46 provides an explicit compact consumer capability so the
executor directly writes live attributes instead of expanding 256-byte records.
7,688 exact offline pairs and GPU ownership/clipping/depth tests pass; full
native suite 84/84 (136.17 s). Sparse CPU transport improves 1.06–1.28x; dense
programs retain full records. See COMPACT_VERTEX_HANDOFF.md.

One same-executable 600-interval unpaused pair passes with actual GP-JIT audio,
scalar HRTF, no faults, unchanged fixture and reviewed expected scenes:
26.7272 -> 29.4127 fps (+10.05%), GPU-worker CPU -9.11%, process CPU -10.95%.
Exe 9d22c4252a3724103c0f0dd5ecfea46572e7f7a5b0abc07ae750bf5476c87078.
The play launcher selects compact inputs; eight launcher tests and default/GP
preflights pass. Benchmark/reference defaults preserve the full-record control.
Still below steady 30 fps; full mission/campaign remain open. No repeat timing
of closed variants. Next inspect the retained fixed-function CPU transform cost
and determine an offline GPU-resident feasibility gate before another title boot.

## Repaired GP runtime passes input smoke; interactive option added

gp_heap_fix_input_smoke_01 completes 600 intervals, exit 0 at 140.156 s, no faults
and unchanged fixture. Reviewed fresh captures show the expected room and ammo
008 -> 006 after scripted shots. All 132 audio windows report one unchanged
startup starvation of 42.8 ms and one underrun, with zero refused audio blocks.
This diagnostic is not a quiet performance pair; no full-mission claim.

The normal launcher now accepts explicit --gp-jit PATH / --gp-dsp, validates the
DLL receipt before launch/save creation, and keeps default audio and inherited
diagnostic isolation unchanged. Eight launcher tests pass (0.258 s); default and
GP-JIT preflights pass. No native rebuild needed; exe remains a9d2b8ea... with 45
runtime patches. README and build instructions now describe current evidence.
Next use retained rendering evidence for a structural CPU-cost target; do not
repeat the closed HRTF/polling/upload-ring experiments or chase the rare TLS
failure without a new captured trace.

## Original save-signature difference verified (after f4ae08e)

Bounded read-only GDB capture reaches the original XBE entry in 13.828 s,
verifies original code bytes, reads the per-title key exports and exits 0.
All source media unchanged. The original signature key is nonzero; the native
save's HMAC verifies with zero and fails with that original key. Ghidra plus
original instructions confirm the 16-byte ordinal-325 path and flags-zero
caller. Failed headless capture and sandbox-blocked first Ghidra launch retained.
See XEMU_SAVE_REFERENCE.md. No key bytes published; no saves or runtime defaults
changed. UI save loading remains untested. Preserve existing progress until a
verified explicit migration/copy workflow is justified.

Next gate underway: gp_heap_fix_input_smoke_01, one scripted movement/fire run
with repaired heap ownership, actual GP-JIT, scalar HRTF and host audio diagnostics.
This is functional acceptance, not a quiet FPS comparison or mission playthrough.

## Isolated FATX reference prepared; input gate remains open (after adc801d)

Pinned XboxDev FATX builds in a local Python environment. New sparse disks pass
four synthetic round-trip/mutation checks; all five unchanged native UDATA files
round-trip exactly. A single snapshot-backed xemu session boots to PRESS START;
keyboard binding is confirmed, but automated taps do not reliably advance it.
No save was selected, so save compatibility and scene parity remain untested.
The session is stopped at 310.843 s; QMP sandbox socket denial required child
termination, not a game fault. All source disk/firmware/EEPROM hashes unchanged.
See XEMU_SAVE_REFERENCE.md. No native runtime change or new FPS claim.

Offline finding: the 29,952-byte save ends with a valid zero-key SHA-1 HMAC of
its 29,932-byte payload, matching the native ordinal-325 zero initialization.
Next verify the original per-title key contract before considering save-key
setup/migration. Do not patch a checksum or guest control flow to claim acceptance.

## Polling experiment closed; original checkpoint comparison next

The same-executable 600-interval pair completes cleanly with reviewed expected
scenes and unchanged fixtures: 27.1542 fps reference, 26.3317 candidate (-3.03%).
No observed game benefit despite the exact offline helper improvement. The
candidate patch/build are archived; the active stack returns to 45 patches.
Restored exe a9d2b8eacdd03c6a46e04a2f4c7767ee6bea216508d365bf963ddd5aa43894c9;
four allocator/GP-memory/alias checks pass (0.11 s). Experimental full suite
passed 80/80. See VBLANK_POLL_COST.md. No more HRTF or polling pairs without
new evidence. Next: prepare a separate xemu disk with a byte-verified copy of
the native checkpoint and determine whether original execution accepts it.
No save compatibility, original gameplay or full mission claim yet.

## HRTF game gate: clean, no performance benefit (after 5070831)

The same corrected executable completes both 600-interval runs, with expected
fresh scenes, no faults and unchanged fixtures. Scalar gives 25.9896 fps;
optimized HRTF gives 25.1408 fps (-3.27%) and 1.48% more total process CPU.
The log confirms the SIMD path was active. This pair shows no game benefit;
keep scalar default and close further HRTF timing without new evidence.
See AUDIO_HRTF_PERFORMANCE.md and private heap_name_hrtf_pair.json.

The following investigation used retained GPU-worker stacks. Six timed samples land in the vblank
ownership clock query; inspection shows that query runs for all six ack
registers although only two use its result. Evaluate eliminating those four
unused queries offline, preserving each relevant register's fresh ownership
check. Offline comparison passes 1,835,010 checks and is 2.54–2.66x faster
for the polling function. Patch 46 integrates this narrow change plus a
same-executable reference switch. Four patch-stack and six benchmark tests
pass; full native regression passes 80/80 (108.53 s). The same-executable
saved-scene pair is in progress. Exe
a68c2bf45ca11184135134610a972d137a7177867193506c2353c9ab711a595a.
See VBLANK_POLL_COST.md. No new FPS claim from the local helper timings.

## Captured GP store proves effects corruption cause (after 8293615)

The same-build scalar saved-scene gate reaches Crackhouse, then faults before
300 intervals complete. Thus HRTF optimization is not required for the fault,
and the GP subpage correction does not resolve it. That run yields no FPS.
The full dump and matching executable/PDB are preserved. Offline inspection
traces the invalid curve pointer to a damaged drgboat_rat02 effects header;
the adjacent rat01 header is also damaged. A hardware watch then catches the
GP copy overwriting the valid rat02 header. Empty coalesced heap records break
the old ownership search, which selects a later free block and the wrong backing.

Patch 45 searches nonempty records and verifies both bounds. The actual-runtime
synthetic reproduction improves from 31,730 failures to zero across 147,520
checks. Seven diagnostic fixture cases pass, including rearming; failed and
inconclusive title attempts are retained. See HEAP_NAME_CORRUPTION.md and
CRASH_EVIDENCE.md. Exe 40594b7bdf07052e838d7806a10d4dd01dba2332d9d6ef40b426f03202ad96d3.
Full native regression passes 80/80 (109.53 s). The corrected scalar/GP-JIT
saved scene completes all 600 intervals at 25.9896 fps, exit 0, no faults and
unchanged fixture. Fresh scene00003.bmp shows the expected Crackhouse room.
This is bounded integration acceptance, not full mission completion or a
same-build speedup from the allocator fix. Next: measure opt-in HRTF against
this same executable/control. Both GP/JIT and HRTF remain opt-in for now.

## GP bulk access honors subpage mappings (after 0d56ce0)

A real synthetic reproduction shows GP page-sized copies can cross a heap
backing boundary and read/write the wrong storage. An image edge can also
split a page. Patch 44 resolves bounded spans; the actual runtime helper now
passes all 17,226 checks, including untouched alternate storage. The old
page-only algorithm remains a failing control. No game/DSP instructions changed.

Full native 79/79 passes (112.24 s), plus four patch-stack tests. Exe
82df6ea8cab7f55b15deecd99bc3ec9041c2a5e213e15fe7edd0c2f92f605892.
See AUDIO_GP_MEMORY_SPANS.md. This does not establish the cause of the earlier
curve fault. Same-executable scalar/HRTF saved-scene acceptance is in progress;
both GP/JIT and HRTF optimization remain opt-in until reviewed results.

## Original movie output compared without another native launch (after 6408d15)

Process-specific Windows capture now works with the supplied xemu. Its bounded
startup recording finishes cleanly, with isolated reference files unchanged.
A synthetic tone proves unrelated audio is excluded. Replaying the retained
native WAV through the actual XAudio2 backend accounts for every frame with
zero underruns. Original/native output envelopes correlate 0.99945–0.999996
across the movie windows; the loud ending is also in the original. Windows
processing explains why pre-host rail counts differ. No arbitrary audio fix
is justified; exact waveform/full gameplay fidelity remains unproven.

See AUDIO_REFERENCE_OUTPUT.md for failed disk-driver/screenshot attempts,
hashes, comparison limits and three passing numerical tests. Native exe stays
6ae8fa9cdd85e290af977d5326f74743734dd539a04b751a5a15afe4a2a95497.
Next: inspect GP bus transfers crossing a heap/contiguous boundary within one
physical page using synthetic memory; do not attribute the curve fault yet.

## Exact HRTF candidate and stronger crash evidence (after 73f131a)

One diagnostic checkpoint localizes substantial APU cost to the HRTF filter.
The candidate matches 1,841,280 output floats and full state across 28,770
offline cases, with 1.52–4.67x filter speedups. It stays opt-in: the scalar
same-build scene completes at 22.6244 fps, but the candidate faults before
measurement in guest curve lookup 00020B80. No game speedup is accepted and
causality is unknown. Exact failed exe/PDB are retained; Ghidra confirms an
invalid input pointer/count, distinct from the old TLS fault. No replay loop.

Benchmark now preserves full memory dumps and launch-matching builds on faults.
26 affected native tests and six Python benchmark tests pass, including a real
synthetic crash/dump/archive. Current exe 6ae8fa9cdd85e290af977d5326f74743734dd539a04b751a5a15afe4a2a95497.
See AUDIO_HRTF_PERFORMANCE.md and CRASH_EVIDENCE.md. Next independent gate:
compare the remaining native startup audio transient with original xemu output.
The supplied xemu has no SDL disk driver; that bounded failed attempt is retained.
Windows process-specific capture is being evaluated; no reference output yet.

## Offline trace resolves C/JIT divergence (after f90a367)

The first different word is X:01cd at frame 368. An instruction watchpoint
finds missing IFcc decoding in the pinned C interpreter: it incorrectly
executes a conditional CLR. The JIT agrees with the DSP56300 manual.
The focused build-copy correction passes all 32,768 synthetic cases and every
bus/output byte across both live traces (6,204,416 output words). Zero-input
controls fail as expected. Original donor checkout/JIT DLL/game code unchanged.

Native C correction integrated; 22/22 affected audio tests pass. Exe
1e82bbbba2ab70e3ecea67b8db55aad81694d94e69f9121e9ba671bfc3ffe4b4.
MSVC C/JIT replay and the single-frame stepped replay also pass. No game
launch needed. See AUDIO_DSP_CONDITIONAL.md. Remaining gates: output transient,
23.44-fps fixed-scene performance, pool capacity and full gameplay validation.

## Original comparison proves static movie PCM alias (after 8079933)

Native CPU buffers match xemu's U8 format, 53,248 silence bytes and 89,792
decoded bytes exactly. The APU instead reads a separate contiguous allocation
at that same physical number. A same-executable image-exclusion control fixes
the source route and reduces five-second output clipping from 69,659 channel
samples to zero; mean changes from -19,626.04 to -119.50. Decoder/DSP unchanged.

Patch 42 makes image separation strict, including pinned physical requests;
the native project defaults to this mode. Synthetic overlap/preference/strict
tests and existing heap alias/graphics checks pass. Exe 494c572e0af7da6388748d51561ec57082d472928704394824172def5cbe6d3a.
Python 28/28 and full native 72/72 pass. Strict 20-second startup mean -99.48;
no clipping in first 19 seconds, 3,140 rail samples in final-second transient.
The original/native decoded prefix remains exact. Live trace replays all JIT
bus/output bytes; C still diverges (now frame 368), so GP/JIT stays opt-in.
The single 300-frame Crackhouse gate has the expected inspected scene, exit 0,
no faults or fixture mutation: 23.4355 fps, mean 42.6703 ms, p95 50.5427 ms.
This is slower than the previous different build; no speed-up claim. No pool
refusals, peak 46,008 KiB/high-water 64,300 KiB. Next: offline DSP state
localization and performance work, without replaying the level.
Details/evidence: AUDIO_OUTPUT_DIAGNOSIS.md.

## Output gate exposes an upstream audio defect (after 8079933)

Original EP is disabled at captured initialization. Real native GP-to-monitor
output matches all 640,000 stereo fixture frames; mute/broken-route controls
pass. A real 20-second startup recording fails quality: 901,470 rail samples
and strong negative DC. No gameplay/navigation was performed.

Bounded bus recording localizes the distortion before GP: JIT replays the
3,000-frame live stream exactly, but VP inputs are already distorted. C replay
has an unresolved different scratch address at frame 279; static fixtures do
not establish dynamic-update equivalence. Pre-filter voice capture points to
movie PCM at physical 00a8f340, resolver class win, inside the image .data.
Original format is also U8 stereo (do not change it); xemu's original buffers
are correctly centered. CPU-side passive unlock capture is being built to
verify the concrete image/window alias hypothesis. Details, failures and next
gate: AUDIO_OUTPUT_DIAGNOSIS.md. Default play audio remains unchanged.

## Verified GP JIT removes the measured interpreter penalty (after be354c9)

The unchanged pinned xemu JIT wrapper and official dsp56300 v0.1.3 library now
run behind an optional versioned DLL boundary. Offline C/JIT runs compare all
10,240,000 output words, X/Y memory, scratch and final state exactly across
5,000 impulse and 5,000 noise frames. Both transport suites pass; omitted
bootstrap fails as expected. The actual MSVC caller boundary is byte-identical
and about 2.2 times faster than its C interpreter. No title instructions changed.

Native startup selects the JIT and matches the original xemu listener, flags
and 264 converted parameter bytes. Real MMIO/concurrency tests pass with the
DLL; full native 69/69 passes (108.56 s), Python 16/16 (3.22 s). The bounded
stationary checkpoint completes 300 intervals at 27.1028 fps, mean 36.8965 ms,
p95 42.5038, no faults or fixture mutation. scene00002.bmp was inspected and
matches the expected unpaused room/HUD. This is 25.6% above the preceding C-GP
run (21.5815 fps), near the preceding legacy control (26.4607); these JIT and
C runs use different executables, so the offline boundary timings are the
stronger causal speed evidence. Normal play settings remain unchanged.

Evidence: gp_backends_02, gp_jit_boundary_01, gp_jit_unpaused_01,
native_audio_jit_capture_01; details and commands: AUDIO_GP_JIT.md.
Current exe b6c6d106a20b130aa3bbdc4b8fd40d2d913b7bbac4887a455647ad9a31be7b3e;
DLL ce39ed86ee9dd52a13bb87aac1cb673688be20cb9f052d5d2785a0a7b468c649.
Next verify the actual GP output routing and host audio before promoting this
mode. EP/full audible fidelity and mission/campaign completion remain open.

## Opt-in native GP fixes captured state; performance gate remains (after d1e9690)

The original six-program GP graph now runs in the native APU behind
PUNISHER_GP_DSP=1. Recorded patches 40/41 connect serialized MMIO, physical aliases,
reset/bootstrap and frame/idle execution, and trap the GP aperture. Synthetic ack
is disabled in this mode. The first native capture timed out because old GP memory
was ordinary RAM; the new real guest-window fixture covers this missing connection.

native_audio_gp_capture_02 completes in 7.156 s. Listener input, flags and all 264
converted bytes exactly match xemu. Old capture remains a failing control (four
coefficients and one flag word). MSVC/Clang full-graph state matches all 2,216 bytes.
Full CTest 69/69 passes in 112.63 s; 16 Python tests pass in 3.73 s. No generated
game-code edits. Previous native exe/PDB/receipt preserved. Current exe SHA:
f0cf5d5cf4de519bf3644b29f040642063c266c61bf572ced5e8fdc16db35075.

Two bounded stationary checkpoint runs on this same binary complete 300 intervals
each with no faults or fixture mutation; expected scenes visually verified.
GP on: 21.5815 fps, mean 46.3359 ms, p95 58.1724. GP off: 26.4607 fps, mean
37.7918 ms, p95 43.8168. About 18.4% lower FPS with GP. Historical 33.48 fps is
not the matched control. Evidence gp_dsp_{unpaused_01,control_unpaused_01} and
gp_dsp_comparison_01.json. Default launcher stays on the previous audio mode.

Next evaluate faster GP execution offline, preserving these correctness gates.
The pinned xemu uses dsp56300 JIT v0.1.3; official Windows archive hash verified
under _Tools/dsp56300-0.1.3, not yet executed or integrated. Do not keep replaying
the game to seek speed. EP/full audible fidelity, first-mission completion and
campaign remain open. Details and GPL provenance: AUDIO_GP_RUNTIME.md.

## GP device bridge and complete original graph (after 4627b23)

New project GP transport wraps the unchanged xemu C core with CPU windows,
reset/bootstrap, scatter/gather and FIFO callbacks plus sticky bus/budget faults.
53 synthetic checks pass; omitted bootstrap fails four. Original bootstrap and
all six effect programs execute 64 frames offline, clear their own doorbell,
load all 1,824 code words exactly and reproduce 14 captured reverb delay lengths.
Omitted doorbell fails the upload check, exit 2. No synthetic graph terminator.

An initial verification-only assertion came from inferring the code base from
the CPU descriptor. Traced original DMA and call both use P:$171, two words
before the advertised pointer. Corrected the fixture, preserving all original
bytes and donor assertions. Evidence: audio_gp_transport_01 and
title_gp_bootstrap_verified_02; failed audit/trace runs retained. Runtime and
native executable unchanged. Next integrate serialized GP MMIO/frame work behind
an opt-in switch, then one bounded initialization comparison with xemu.

## GP-state cause reproduced offline (after 9b5785d)

Supported sparse regeneration isolates 14 original converter/math functions in
0.2 s, with no generated edits. The exact same listener and converter produce
the native 264-byte payload with zero GP state, and the xemu 264-byte payload with
captured GP state. Initial image state also matches xemu exactly. Zero state is
a failing reference control (four dwords). Stack/register/buffer sentinels pass.
Evidence: audio_conversion_02; no game launch or native binary changes.

An unmuted synthetic preset converted by the original routines now runs through
both actual DSP reverb and the pinned SDK host reverb. Of 131,072 samples, 45,724
differ by more than one 24-bit unit; max 13,853.6, RMS 112.274. Initial histories
are zero, so this is an offline fixture, not a captured audible game comparison.
The first fixture failed on sign-extended CPU coefficients; fixed the fixture's
24-bit transfer masking to match actual donor DMA. Both donor trees unchanged.
Exact integer crosstalk/state comparison and failing bypass control still pass.
Evidence: punisher_dsp_reverb_compare_02; first failure retained in _01.

Next connect verified DSP core to GP memory windows, reset/bootstrap, physical
scatter/gather and frame scheduling in a bounded offline bridge before enabling
it in the native APU. Do not paper over missing GP state with coefficient values
or treat the SDK's approximate host effects as complete title audio support.

## Working xemu title reference and native audio capture (after 7a41e22)

The user's newly configured xemu boots the original title with Complex 4627 and
HDD. A private XISO built with XBE patching disabled matches all 426 original
files / 2,927,486,953 bytes. Firmware, EEPROM and HDD copies plus snapshot mode
preserve their original hashes. Actual original instruction bytes match at the
listener and effect-transfer hardware breakpoints. Six GP states, listener and
converted parameters captured in 17.375 s; THQ intro and PRESS START BUTTON screen
visually verified. No gameplay. Reference closed via QMP. Failed first debugger
attempt retained: fixed repeated same-PC traps with remove/step/reinsert.

Native passive capture uses supported wrappers/entry hooks and preserves original
bodies, registers, results and stack. It rejects MMIO and guarded memory. Full
native build and 64/64 CTests pass in 176.76 s; 20 upstream hook tests pass. Only
recomp_0087.c changes for the entry hook; 115 byte-identical files retain mtimes.
Bounded native startup captures four events in 5.735 s and stops intentionally.
Exe SHA: 3445d72c11f8b593b3f138a8174d69ef410fe3150210b0a5f30b47ba554f57d3.

Both paths receive identical 48-byte listener input, but four of 66 converted
parameter words are zero native/nonzero xemu, and flags differ 4 vs 7. Focused
Ghidra proves native GetEffectData reads unimplemented GP MMIO, including delay
sizes consumed by conversion. This establishes a reference-backed discrepancy,
not an audible result (startup listener is muted). Next isolate that conversion
and correct GP-state transport before enabling effects. Offline SDK reverb
comparison is prepared but unexecuted. No FPS/performance or mission claim.
Evidence: xemu_audio_capture_02, native_audio_capture_01, audio_capture_ctest.log,
audio_capture_comparison_01.json; details in AUDIO_BINDINGS.md.

## Actual reverb program and scratch transport (after b10c358)

The effect reference now connects the real xemu C wrapper/peripheral/DMA path,
with bounded synthetic scratch and strict rejection of unimplemented peripherals.
The title's original reverb code executes 1,024 frames / 32,768 samples per channel:
6,362,559 instructions, 31,899 scratch reads, 14,386 writes, 32,000 nonzero samples.
All four outputs are nonzero. Initial image state and zeroed scratch are used;
captured listener settings and SDK reverb comparison remain outstanding.

Strict reference timing: 126.316 ms for 682.667 ms of synthesized audio, including
fixture memory/output work and while a native build was active. Not whole-game
performance. Crosstalk still matches all 40,960 samples and 16,000 state values;
bypass control still fails 50,732 comparisons. Both donor source trees unchanged.
Evidence: private/test_evidence/punisher_dsp_reverb_strict_01.

Focused Ghidra exports traced the original audio bindings and deferred listener
conversion. An opt-in passive
capture is being built via supported generated wrappers. Native build/CTest and
one bounded startup capture remain pending; prior build/generated sources saved.

## Actual DSP effect execution and exact native candidate (after 13e5f0f)

Pinned SDK decoder reads the private 16,796-byte pun_dspfx.bin: six effects,
recognized reverb/crosstalk and four identical unrecognized programs. Both donors
remain unchanged. The actual crosstalk code executes on xemu's C interpreter in
a bounded standalone fixture. A trace diagnosed the initial missing graph
terminator; a fixture RTS after the unchanged image now models graph fallthrough.

New offline-only integer candidate src/audio_crosstalk.c matches 40,960 output
samples and 16,000 internal-state values exactly across ten cases / 320 frames.
The bypass control fails with 50,732 mismatches, exit 2. Includes impulse, noise,
sustained input, existing output-bin values and crosstalk on/off. The SDK float
version has small rounding differences and a larger clipping-order mismatch when
output bins are nonempty; no in-game audible claim. No native runtime/binary change.

Evidence: private/test_evidence/punisher_dsp_crosstalk_integer_02; provenance and
limits in tools/dsp_effect_probe/README.md. Native game and 62 registered CTest
cases are untouched. Next inspect original title effect-download/listener/state
bindings with focused Ghidra; verify dynamic routing/flags before integration and
extend the reference to reverb/remaining programs. No game replay is needed yet.

## DSP DMA and bootstrap reference (after 6664d90)

The isolated reference now compiles xemu's actual DMA, wrapper and C backend in
addition to the interpreter. All 339 checks pass: 29 core, 284 transfers and 26
bootstrap/transport. X/Y/P, 16/24-bit transfers, circular writeback, stereo FIFOs,
descriptor chains, freeze/unfreeze, code-cache invalidation, peripheral flags,
cycle carry and VM restoration are covered. Disabled execution/DMA/bootstrap
fail 9/270/4 assertions respectively. Build log is empty; donor source unchanged.
Evidence: private/test_evidence/xemu_dsp_transport_02. The first omitted-bootstrap
control hit uninitialized poison; the fixture was corrected to use valid sentinels,
and that earlier failed experiment remains in xemu_dsp_transport_01.

No native runtime or game executable changes. The probe's JIT selection aborts;
all measured execution is the real C interpreter. CPU MMIO/scatter-gather/frame
integration and title fidelity remain open. Found private/extracted/data/audio/
pun_dspfx.bin (16,796 bytes) and the pinned XboxXBERecomp host effects decoder;
next compare that title image with recognized effects and the isolated interpreter
before deciding whether full DSP or selected native effects gives the better path.

## Executable DSP reference core (after 28c6205)

Pinned xemu v0.8.139 sparse source checkout is clean at
aa54c34cae1c09410d74c69a44210a9867fe2d16. The actual unmodified C interpreter and
debug helpers compile with the installed Clang, using small standard-C/endian
headers and disabled optional trace output. No BIOS, HDD or game data is needed.

scripts/probe_xemu_dsp.py records source/executable hashes and bounded commands.
Synthetic execution passes 29 checks: reset, X/Y/P memory, mix-buffer aliases,
peripheral callbacks, NOP/ADD, REP, JSR/RTS, and opcode invalidation after a program
write. The no-execution control fails nine assertions as expected. Build has no
reported warnings/errors. Evidence: private/test_evidence/xemu_dsp_core_01.

This is an isolated reference executable; game runtime and validated executable
remain unchanged. Current APU also ignores most GP/EP MMIO, so the next gates are
scratch/FIFO DMA and processor reset/transport before actual-title program/output
comparison. No native effects restoration or whole-audio speed claim is made.
GPL-2.0-or-later donor provenance is documented in tools/xemu_dsp_probe/README.md.

## Offline audio contracts and identified effects gap (after af28be9)

Ten existing pinned framework audio fixtures are integrated into native CTest:
ADPCM, mixdown plus negative control, IRQ, lifecycle, DSP-ack model, physical
aliases, stereo EEPROM, voice processing and fake XAudio2 queue/error behavior.
All 10/10 pass in 0.48 s. No game/audio device is opened. Previous full 52-test run
is unchanged; 62 are now registered, not a newly executed full 62-test suite.
Game executable SHA remains b405b9e3652cff0944e1ec6dd265021bd02b9d24206b4abd072dc71b8284a33d.

Source inspection confirms the runtime bypasses GP effects and EP DSP program
execution, directly mixing bins to stereo. Thus full effects fidelity is a known
missing implementation. xemu v0.8.139 has a C interpreter suitable for isolated
assessment, independently of missing boot firmware/HDD. Next inspect/build that
reference core with synthetic programs before considering runtime integration.
See AUDIO_COVERAGE.md for scope, provenance and the GPL/LGPL distinction.

## Retained crash evidence without another game run (after 399998d)

The old region_control log has no native registers/dump, so its TLS-array failure
remains unresolved. Normal launcher sessions also omitted the optional dump path.
The launcher now supplies a unique private dump path and preserves executable,
available PDB and receipt after an unexpected nonzero exit. Hash checks reject a
changed executable and distinguish verified from unknown/missing symbols.

The existing native writer is isolated for direct tests and called before guest
TLS/stack diagnostics through the supported host-preparation script. An actual
guard-page fault produces a dump whose exception, address, thread, registers,
thread information and modules are verified. An unhandled synthetic child then
tests the actual launcher's 0xC0000005 return, dump/build archive, unchanged fixture
and lock release. No game run or generated game-code change is needed.

Full native 52/52 passes in 107.68 s; focused dump retest passes; launcher 7/7,
including the real synthetic-child crash. All private evidence and limitations
are in CRASH_EVIDENCE.md. Latest executable SHA-256:
b405b9e3652cff0944e1ec6dd265021bd02b9d24206b4abd072dc71b8284a33d.
Receipt records its PDB hash as well. Last rendered-game acceptance is the prior
keyboard checkpoint, last quiet performance remains 33.48 fps; neither is retested
solely for this diagnostic-only change. No native game process remains.

Next functional gate remains first-mission completion with a new bounded route
or a concrete failure to diagnose. Preserve the section-2 fixture and avoid
repeating rejected navigation/buffer experiments. Physical-controller, held-key
movement, full audio fidelity, campaign and uncensor restoration remain open.

## Keyboard launcher acceptance (after 0dfd54b)

Offline reproduction confirms down/up messages between polls disappear from the
old held-key table. Framework patch 39 adds an optional Windows button minimum;
play_native.py selects 50 ms. Movement/aim keep exact held state, autorepeat does
not renew the minimum, and focus loss clears pending inputs. Zero remains the
upstream default. See KEYBOARD_INPUT.md for behavior and limits.

Deterministic real-source tests: 309 assertions in each mode; unchanged source
fails 21 short-tap assertions, corrected source passes all, and both zero-minimum
controls pass. Original keyboard and frozen-map suites join native CTest.
Full native 51/51 passes in 108.86 s, launcher helper tests 4/4, all 39 patches
reproduce. Current executable SHA-256:
f1d0482989d129a7859c026423018f82b8fd16e52e38076ac400853d583e8645.

One actual corrected launcher run uses Windows keyboard input only: Enter opens
profiles, Z selects PUNISHER/Apartment/War Zone/Crackhouse and restores section 2,
3 fires (observed ammo 008 -> 007), Enter pauses, X resumes, Alt+F4 closes normally.
Exit 0, existing play saves preserved, immutable fixture unchanged, session lock
released, no game process left. No strict fault found. Evidence:
private/test_evidence/keyboard_launcher_acceptance/after_fix.json and
private/play/logs/20261117_195640_180830.log/.json. This is keyboard menu/button
acceptance, not physical-controller, held-movement, mission or performance coverage.

Next inspect existing rare-crash evidence offline and ensure future local failures
retain matching dumps/symbols. Do not replay a long mission to seek the old fault.

## Function-boundary repair and actual launcher check (after cb483b9)

Focused read-only Ghidra analysis identifies two real routines truncated by
candidate entries inside instruction operands. Framework patch 38 continues the
original instruction stream while preserving overlapping candidates. Supported
rediscovery/regeneration changes four bodies and removes three redundant aliases;
all other function bodies match. No hand-edited generated C or success stubs.
See TRANSLATION_BOUNDARIES.md for addresses, original-byte evidence and receipts.

157 upstream/project disassembler tests pass. Old implementation fails both new
overlap regressions; synthetic generated native control fails its stack checks,
corrected control passes. Exact old/new game-function error-path probes likewise
show the missing epilogue versus restored stack/registers and balanced IRQL calls.
Full native 47/47 passes in 90.14 s; all 38 patches reproduce.

Quiet function_boundaries_unpaused_01: 300 intervals, 33.4768 fps, p95 33.2118 ms,
exit 0, no faults, fixture unchanged. Fresh scene00004 viewed and accepted as the
expected unpaused checkpoint. Prior executable/PDB and generated outputs preserved.
Current executable SHA-256: 03ef20022f0dbfa247467c281612df44eee6125fee47110980f918ca858f97b4.

Actual play_native.py launch seeds separate saves once; a second focused diagnostic
preserves them. Both reach the rendered title/attract sequence and close normally
with Alt+F4, exit 0, fixture unchanged. Short Enter taps do not open the menu.
The diagnostic logs VK_RETURN reaching the window with keyboard mode enabled;
source inspection shows a down/up pair between guest polls is lost. This is not
accepted as keyboard gameplay coverage. Logs: private/play/logs/20261117_194633_051666
and 20261117_194820_494962. Next reproduce short-tap handling offline, then validate
one bounded keyboard menu/checkpoint path after a measured correction.

The real SGDT/far-jump helper and unreached BINKDATA candidate remain strict;
neither this repair nor the tail audit establishes a fix for the old TLS crash.

## Lit skinning reuse and bounded combat check (after 9f8e7b4)

One isolated 345.25-second continuation verifies camera movement, room traversal,
pistol reload and a scored kill (2276 -> 2376). It does not reach a new section
transition; the attempt was deliberately ended rather than repeating navigation.
Exit 1 is operator termination, not a clean autonomous game exit. No strict faults,
unchanged fixture, 337 audio reports with zero starvation/underruns/refused submits.
Evidence: mission_continuation_01/manifest.json and review.json. No save promotion.

Offline inspection finds fixed-function lighting re-fetches and re-transforms the
same skinned position. Runtime patch 37 reuses position/weights within one vertex,
preserving unskinned lighting's implicit w=1. Compile-time original arithmetic
remains a differential control. Hand-calculated colors pass all seven skin modes;
3,584 cases per normal mode compare all 2,752,512 output bytes exactly, including
non-unit position w, memory/state mutations, absent attributes and current weights.
Both normal modes also matched a preserved unchanged executor before extending w.

Short timings were noisy and rejected. Three rounds of 500,000 batches in both
orders reduce skinned transport wall median 410.0219 -> 361.3611 ms and 404.5290 ->
361.7521 ms; thread CPU totals fall 11.54%/10.39%. This is synthetic CPU transport,
not game FPS. Full native 47/47 passes in 91.84 s; all 37 framework patches reproduce.

Quiet lighting_reuse_unpaused_01 completes 300 intervals at 33.0261 fps, mean
30.2791 ms/p95 33.9355 ms; fresh scene00004 viewed, expected unpaused checkpoint,
exit 0, no faults, unchanged fixture. This is current absolute throughput, not a
same-executable game speedup pair. Launcher preflight passes with the new receipt.
Next audit the four remaining generated strict instruction stops with focused
Ghidra evidence; do not repeat the mission route or reopen closed buffer experiments.

## Delivered-input smoke, audio accounting and local play launcher (after 8450ab7)

Initial movement/fire smoke is rejected: its screenshot preceded firing because
the pad-script clock begins at first USB poll, ~7 s after process launch. The
harness now waits for the final PAD delivery event, two seconds of settling,
then capture and five seconds before measurement. Delayed-clock Python regression
passes; checkpoint controls 5/5.

`playable_input_audio_smoke_02` observes final script time 101 s at process time
108.032 s; fresh scene00004 at 110.237 s shows ammo 008 -> 006 and expected unpaused
Crackhouse. Movement/look commands were delivered, but this image does not
quantify their small displacement. Exit 0, 300 intervals, no strict faults,
unchanged fixture. Audio diagnostics: 118 reports, zero reported starvation,
underruns or refused submits; measured window queue minimum 1024 samples and
maximum submit gap 8.9 ms. This is device accounting, not listening/reference
fidelity, combat completion or mission acceptance. Diagnostic throughput 31.94
fps is separate from the quiet 31.95-fps idle result.

Added `scripts/play_native.py`: validated renderer settings, keyboard fallback,
separate persistent `private/play/saves` seeded once from verified fixture, session
lock, private logs, normal close-to-exit. No diagnostic inputs, capture or watchdog
leak into play. Launcher helpers 4/4 and actual `--check` preflight pass; no play
directory was created and no interactive launcher session was run. README now
describes current evidence instead of the obsolete 2-3-fps software-only status.
Next gameplay gate is a bounded continuation from the existing checkpoint, with
new failures captured rather than repeating earlier mission sections.

## Offline CPU transport follow-up (after 24d09c0)

Added `test_vertex_cache --transport-bench`: three rounds each of 50,000 fixed
and programmable batches through the actual executor and validating synthetic
callbacks. No GPU/game participates. Startup-only environment lookups in the
programmable path cost much more than expected in this fixture. Patch 36 caches
capture/near-clip options, consistent with the existing scalar clip path; the
capture trigger file remains dynamic.

Forward/reverse programmable medians 248.5866 -> 25.1932 ms and 254.5277 ->
25.8392 ms (~89.85% reduction), identical fixed output digest and all callback
checks pass. Fixed medians stay around 38-39 ms. These are synthetic transport
timings, not FPS. Added capture-fallback and disabled-near-clipping tests;
full native 45/45 passes in 90.72 s. Quiet unpaused integration completes 300
intervals at 31.9466 fps (mean 31.3022 ms, p95 34.7980 ms), expected fresh
scene00004, exit 0, no strict faults and unchanged fixture. This clears 30 fps
on average for the short idle window; steady delivery/combat/audio/mission
coverage remain open. Next bounded movement/firing smoke from the same save,
without a manual playthrough or another speculative renderer experiment.
See RENDERER_UPLOAD_DIAGNOSTICS.md and executor_transport_pair_summary.json.

## Actual GPU capture identifies redundant combiner stages (after e691f03)

User-provided MCPX and retail 3944 BIOS load correctly in xemu's paused memory
map and remain unchanged. No instructions executed; compatible modified/debug
BIOS and HDD remain necessary for title boot. Native work continues independently.

Integrated optional one-interval RenderDoc capture and offline replay/substitution.
One bounded 30-interval checkpoint captures 311 draws; replay RGB matches fresh
scene00008 exactly. GPU work totals 19.25 ms. Slow draws use four combiner stages,
but three merely copy the result, defeating the existing one-stage fast path.

Added an exact identity-tail shortcut with a same-executable disable control.
Offline substitution reduces GPU duration sum from 20.022272 to 4.664320 ms and
preserves all 1,228,800 output bytes. Scalar-reference tests pass 1,960 ordinary
and one-bit-mutation cases; the disabled control also passes. Full native suite
42/42 in 92.21 s; checkpoint Python 4/4 and GDB RSP 5/5. Quiet 180-interval
same-executable/source pair improves 21.0857 -> 29.6649 fps (+40.6877%). Both fresh
scene00011 images show the expected paused checkpoint; exit 0, unchanged fixture,
no strict faults. Keep the shortcut enabled. Corrected unpaused idle checkpoint
passes 300 intervals at 29.1386 fps (p95 39.16 ms), with expected fresh scene00013,
unchanged fixture and no strict faults. Not combat/audio/mission acceptance.

The first unpaused attempt is rejected (selected capture still paused). Source
inspection also finds legacy periodic dumps can capture partial render targets
when the flip trigger is absent. Recorded patch 35 restricts configured flip
mode to completed flips. Synthetic trigger/pixel/legacy tests and affected raster
fixtures pass 4/4; full native 43/43 passes in 91.63 s. Finalized offline replay
and shader substitution again match all 16,384 synthetic output bytes. Corrected
unpaused profile completes 300 intervals cleanly; scene00003 viewed. Ordinary
Map is now ~1.92 ms/frame versus the earlier ~11.87. The final 140-presentation
renderer window has ~4.56 ms geometry upload / 5.68 ms whole flush. Nearby CPU
profile windows show ~5,200 batches/frame and ~5 ms fixed transforms; nested,
not additive or exactly coextensive. Next build offline executor batch transport
measurements and isolate repeated CPU work; do not reopen failed buffer tuning.
See RENDERER_UPLOAD_DIAGNOSTICS.md and XBOX_TOOL_EVALUATION.md.

## Requested Xbox tool evaluation (after 2e4789e)

Both recompilers remain at the existing upstream HEAD pins; all 34 runtime and
five SDK patches reproduce. Keep the working runtime and shader reuse. Installed
the matching Ghidra XBE loader: 36/36 sections exact, correct entry/base, 152/152
kernel labels. Whole-program analysis timed out at 180 s; focused import audit
and symbol analysis succeeded. Independent extract-xiso output matches all 426
files / 2,927,486,953 bytes; original ISO hash remains unchanged.

Built current XbSymbolDatabase: 407 records, 351 unique addresses, 253 additional
candidate addresses. Its validator reports six known errors despite CTest's
permissive success rule; do not treat signatures as proven. Cross-check exposed
reversed logical D3D_MakeRequestedSpace slots. Existing callee/caller evidence
confirms MinimumSpace=stack, RequestedSpace=EAX. Corrected reviewed configuration,
regenerated through SDK and added asymmetric wrapper/reverse-call assertions.
SDK suite 4/4 in 2.29 s; tool-audit Python 4/4. No playable-runtime/FPS change.

xemu 0.8.139 portable GDB probe passes paused-reset stop/register/memory reads,
with stable registers and checksum validation; RSP Python 5/5. No Xbox firmware,
HDD or title execution was tested. Optional user file-location question is pending;
it does not block native work. See XBOX_TOOL_EVALUATION.md for full provenance,
commands, limitations and evidence. Next continue bounded RenderDoc capture/replay
to diagnose the real ordinary-upload Map cost; no manual playthrough is needed.

## Ordinary upload Map is the main measured renderer cost (after ec87311)

Added profile-only flush subdivisions and per-input Map/copy/Unmap counters.
Two clean 180-interval diagnostics preserve the fixture and show expected fresh
scene00019 captures. Ordinary Map is ~11.87 ms/frame; resident Map ~2.43 ms,
ordinary copy ~0.29 ms. State/constants/binding/readback are much smaller.
See RENDERER_UPLOAD_DIAGNOSTICS.md for exact windows, scope and receipts.

Tested append on resident data, unbound uploads and smaller ordinary buffers
offline. All pixels match, but the ring result is inconsistent and the other two
are slower in both orders. Keep them disabled; no game launches spent on them.
Full native suite 42/42 in 88.44 s, including combined packed/ring/ownership tests.

Installed portable official RenderDoc 1.47 under the authorized _Tools folder.
Next integrate a bounded actual D3D11 capture and use replay/GPU counters to
understand real Map backpressure. Do not continue speculative buffer tuning or
claim the synthetic workload reproduces full-game GPU cost.

## Geometry replay closes the cache experiment (after b6bf97a)

Built a triggered 4096-submission signature trace and offline policy simulator.
All synthetic signatures match independently generated Python hashes; policy
controls 4/4 and benchmark controls 4/4. Full native trace build 38/38 in 75.00 s.
pc_geometry_trace_01 completes cleanly with unchanged fixture and no faults;
fresh expected scene00009 viewed. Its 21.189 fps is diagnostic only.

The actual trace has 877 distinct geometries/111.89 MB. Replayed 27 configurations;
wider vertex samples plus 64 MiB/512 entries reduce modeled uploads 247.66 ->
174.17 MB. Wider keys alone barely help traffic. Implemented the bounded revision
with exact equality and entry/byte-pressure GPU eviction checks: 38/38 tests in
74.87 s. Offline both orders remain faster with identical pixels, but the clean
pc_geometry_revision_profile_01 remains 19.372 fps. Fresh scene00019 viewed;
180 intervals, exit 0, fixture unchanged, no faults. No quiet pair or default
promotion; close geometry caching as a performance experiment.

Final-frame Map+transfer is only ~0.53 ms per frame in the measured window.
Next split the larger renderer flush CPU scope into state/constant/input/draw
stages. Do not replace presentation or reopen cache tuning without new evidence.

## PC reference and immutable geometry cache (2026-11-17)

Inspected the supplied PC installation read-only with PE inventory and Ghidra.
Verified persistent mesh vertex/index buffers, indexed bindings and separate
dynamic streams. All five inventoried binaries remain unchanged; no game code or
assets are copied. See PC_RENDERER_REFERENCE.md for evidence and source links.

Applied persistent host buffers as opt-in PUNISHER_GEOMETRY_CACHE with full owned
input/index byte comparisons, second-sighting admission and bounded eviction.
Offline both orders improve 14.1977 -> 11.4412 and 15.4651 -> 11.57665 ms with
identical pixels. Full native suite 38/38 in 74.64 s; benchmark Python 4/4.
Unsampled input/index mutations, caller ownership and queued eviction pass.

pc_geometry_cache_profile_01 completes 180 intervals, exit 0, fixture unchanged,
no strict faults. Fresh scene00019 viewed: expected paused scene, score 2276/ammo
008. Diagnostic 19.574 fps does not establish a game gain. Sampled-key collisions
and eviction cause substantial turnover; no quiet pair or default promotion.
Next inspect the 16-byte key windows against captured attribute layouts offline;
broader vertex sampling is a hypothesis, not yet a performance conclusion.

## Synchronous protection leases recover texture coverage (after 6f1001f)

Found a concrete gap left by the prior file-I/O experiment: synchronous protection
queries/changes permanently retired their pages. Added a 34th reviewed runtime
patch and disabled PUNISHER_PROTECTION_LEASES option using bounded access windows
around the actual native calls. Preserve native error/results, requested readonly
or no-access protection, pending-I/O exclusion and fresh exact revalidation.
Full native suite 36/36 in 67.48 s; five-way complete-memory equivalence plus
concurrent protection/query tests pass. Patch-stack/benchmark Python checks 8/8.

protection_lease_profile_01 completes 180 intervals, exit 0, unchanged fixture and
no strict faults. Fresh scene00019.bmp reviewed: expected paused Crackhouse with
score 2276/ammo 008. Host exclusions fall to zero for sampled texture pages and
the tracker finally skips comparisons. Measurement checks 481,989,248 bytes,
versus ~43.3 GB in prior diagnostics; readback remains 223,641,600 bytes.
Diagnostic 20.2991 fps is promising but not a quiet paired gain. Next run one
same-executable quiet reference/candidate pair; keep the option experimental.

Quiet pair protection_pair_reference_01 / protection_pair_candidate_01 confirms
17.3425 -> 21.2325 fps (+22.43%), mean 57.6617 -> 47.0976 ms. Both use identical
executable/source hashes, complete 180 intervals, exit 0, preserve the fixture
and report no strict faults. Fresh reference scene00010 and candidate scene00011
were viewed: expected paused Crackhouse, score 2276/ammo 008. No full-frame pixel
equivalence claimed. Exact comparisons fall 43,331,616,000 -> 482,062,976 bytes
(-98.89%); readback stays 222,412,800 bytes. GPU-thread CPU falls 8484.375 ->
6203.125 ms. Evidence summary: private/test_evidence/protection_pair_summary.json.
Thirty fps and broader unpaused fidelity remain open; retain experimental gating.
User now asks to inspect the existing PC installation for useful techniques.

## Packed resident inputs (after b63b225)

Added opt-in PUNISHER_PACKED_INPUTS. The shader's conservative input mask selects
owned float4 lanes, its HLSL input signature and D3D11 layout. The reference keeps
all 16 lanes. Program upload-ring offsets now use bytes so changing strides cannot
overlap outstanding data. Index ownership, state/texture boundaries and completion
remain intact. No runtime dependency patch or generated-code edit is needed.

Sparse slots through 15, constant-only color, clipping/depth, caller mutation,
shader switches and the packed/ring combination pass. All 32 previously captured
game vertices across four programs retain exact CPU replay and GPU outputs within
the established tolerance (vertex_packed_inputs_01). Full native suite 35/35 in
63.60 s; benchmark Python checks 4/4 (packed_inputs_full_tests.log).

New resident workload: 512 draws/frame, each 384 unique vertices/768 indices,
three live attributes, 32 eager completion boundaries, exact 64-KiB texture.
packed_inputs_probe_01 runs both orders: 13.7756 -> 10.0677 ms and 15.3857 ->
10.33965 ms, all 16,384 pixels bytes identical (F7DE804B9B83A925). Upload bytes
726,673,920 -> 154,151,424 across the workload. This establishes a synthetic
transport benefit, not game FPS.

packed_inputs_profile_01 completes 180 intervals, exit 0, unchanged fixture, no
strict faults. Fresh scene00019.bmp reviewed: expected paused Crackhouse, score
2276/ammo 008, no observed new geometry issue. Diagnostic 16.3423 fps does not
establish a game-level improvement. Keep packing opt-in; no quiet pair yet.
The collected profile still shows ~11 ms/frame of exact texture comparisons and
~15 ms/frame in flush. Do not spend further boots on upload micro-optimizations.
Next investigate the remaining comparison coverage from actual host-access call
sites; preserve the established exclusions unless a bounded lifetime is proven.

## Exact constant uploads: no offline speedup (after 05ebf76)

Added disabled opt-in PUNISHER_CONSTANT_UPLOAD_CACHE for fully owned shader
constants. Every byte is compared, independently for pixel/viewport, program and
geometry buffers. Changed data always uses DISCARD and a new owned snapshot.
GPU tests cover constants 0 and 191, queued color changes, caller mutation,
program switches, clipping, depth and ordinary/resident transitions.

constant_cache_probe_01 runs both orders with identical full output. Uploads fall
4494 -> 28, but medians are 16.34 -> 16.84 and 16.23 -> 16.53 ms. No speedup;
keep disabled and stop timing this change. No game launch. Full native suite
33/33 in 57.12 s (constant_cache_full_tests.log).

Next concrete source of traffic: resident input transport currently copies all
16 float4 attributes. The four existing captured programs conservatively read
3, 4, 10 and 3 attributes (masks 0007, 001B, 1F9B, 0007): potential strides 48,
64, 160 and 48 instead of 256 bytes. Validate packing and actual draw equality
offline before any game measurement; preserve required attributes and ownership.

## Offline completion queue: no reproducible speedup (after 242c996)

Added a bounded 64-event GPU query queue for offline probes only. Queries are
reused after real completion; tickets retire in order. Unprotected dirty targets
reject enqueue and retain synchronous visibility. Protected alias reads, 257
successive events, query reuse, fallback and shutdown drain pass. Full native
suite 32/32 in 50.27 s (queued_completion_full_tests.log).

Same-executable deferred-reference/queued workload reads back once each frame.
Both produce identical pixels and complete all 448 issued events. Forward median
18.42 -> 16.40 ms looked promising; reverse 17.38 -> 17.97 ms did not confirm it.
Evidence: queued_completion_probe_01, queued_completion_reverse_01. No reliable
speedup and no live semaphore integration. Stop this experiment without game
runs. Next inspect redundant uploads of fully owned shader constants; preserve
all guest texture checks and completion boundaries.

## Native upload-ring experiment closed (after 4b4c3f9)

Added opt-in PUNISHER_VERTEX_UPLOAD_RING for ordinary vertices, programmable
inputs and indices: append with WRITE_NO_OVERWRITE, discard only initially or
when the unused tail cannot hold the upload. Constants retain their original
policy. Actual GPU fixtures cover wrap, caller mutation before completion, mixed
draws and full-memory readback equivalence. Full native suite: 31/31 in 47.76 s
(upload_ring_full_tests.log).

The shared offline workload produces identical output with 4494 -> 4 discards,
but median time increases 15.04065 -> 16.0108 ms (vertex_upload_ring_probe_01).
This is no performance benefit. Keep the option disabled and the regression
fixture; close this experiment without another timing pair or game launch.
Next: inspect actual GPU wait attribution and whether ordered completion can
overlap useful work. Do not weaken semaphore or CPU visibility semantics.

## Comparable offline submission result (after f41c514)

Added a shared synthetic workload and benchmark_submission.py: 12 measured frames
after two warmups, 5120 pretransformed textured triangles/frame, state changes
every 16 draws, 32 eager CPU-visible completions/frame, a fully compared 64-KiB
texture and 64x64 target. Both real backends use RTX 3070 Laptop GPU; all 16,384
output bytes agree, digest 80B212A2EBFA2925. Reports record executable/source hashes,
per-frame timings and pixels. No game launches.

Forward pair sdk_submission_probe_01 median: D3D11 15.55 ms, exact SDK D3D12
30.19 ms. Reverse pair sdk_submission_reverse_01: SDK 29.64 ms, D3D11 18.46 ms.
This synthetic case gives no performance reason for a wholesale SDK switch.
It excludes gameplay/transforms/presentation and the production deferred policy;
do not translate it into game FPS. Preserve the SDK correctness groundwork but
stop migration performance work without a different measured opportunity.

Next native opportunity: flush discards its entire 8-MiB vertex buffer for small
uploads. Investigate append-only dynamic vertex/index uploads with discard only
on wrap, retaining exact texture checks. Microsoft documents this pattern; test
queued data ownership and wraps offline before any checkpoint timing run.

## Actual alternative SDK GPU execution (after 1e38a6f)

Linked the pinned SDK's actual D3D12 renderer, shaders, vertex/texture code and
texture dumper into sdk_gpu_probe. The harness supplies a hidden Win32 window,
settings, logging and synthetic guest-memory transport. Rendering, uploads,
GPU waits and readbacks execute SDK code on RTX 3070 Laptop GPU. ImGui v1.91.0
resolved commit is pinned and its MIT license retained. No game assets downloaded.

Added a reviewed direct Backend::Draw32 adapter through the existing pipeline;
threaded backends explicitly remain unsupported until ownership is integrated.
GPU checks pass: full-surface clear, ordinary and decoded DRAW_ARRAYS triangles
above 65535, identical full 64x64 coverage, uploaded geometry/index ownership,
queued texture versions, 256-KiB localized edits, P8 palette edits and LESS/EQUAL
depth ordering. SDK 4/4 pass in 2.29 s; actual D3D8 binding object still compiles.

The initial mutation regression FAILED: the SDK reuses a texture within a frame
even when guest bytes change. Added opt-in PUNISHER_SDK_EXACT_TEXTURES: per-draw
full byte/palette comparison and owned upload snapshots. The original SDK policy
still fails the same negative control, while exact mode passes. This option is
required for any Punisher SDK migration until complete write tracking exists.
It addresses guest textures, not every render-target/CPU synchronization issue.

Evidence: sdk_gpu_resources_test.log (original failure), sdk_gpu_exact_test.log,
sdk_gpu_validation_tests.log/details.log, sdk_gpu_reference_negative.log. Missing
COM include and helper-declaration compile failures are preserved and corrected.
Current D3D11 game path is unchanged; no new playthrough/benchmark or performance
gain claimed. Next: an offline comparable submission benchmark, then complete
recorded state/resource integration if the backend offers useful headroom.

## SDK geometry transport (after 73449f0)

Compared the new offline walker to the actual production pusher: 128 deterministic
streams, partial PUT boundaries, calls/jumps, a 70,001-method queue and mutable
callback pass. Historical first submission matches all 287 method deliveries.
Register inspection confirms that its missing vertex descriptors cannot support
a complete draw replay. No new game launch was needed.

Added checked SDK patch Assemble32 and project-owned geometry snapshots. Actual
SDK assembler tests pass for dense/sparse indices above 65535, CPU-converted
layouts, ten primitive types, signed base offsets, 16-bit API equivalence and
collector-to-assembler DRAW_ARRAYS. Queued geometry survives guest mutation and
temporary reuse. SDK 3/3 pass and actual D3D8 source compiles. No SDK raster result
or performance gain claimed. See RECORDED_COMMAND_REPLAY.md.

Next: link the actual SDK D3D12 backend in a bounded synthetic graphics fixture,
verify real clear/draw/readback, then address full recorded state/resources. The
existing profile's ~5300 callbacks/frame motivates submission investigation;
inspection shows these largely correspond to original batches, so no arbitrary
cross-command texture-check skipping was added.

## Recorded-command and texture coverage gates (2026-11-17, after ea2340a)

Added bounded offline NV2A command replay with partial packets, CALL/RETURN/jumps,
owned raw state/indices and explicit unsupported stops. The existing private loop
snapshot's first submission yields five indexed strips (387 words, 287 methods).
Its next software fixup stops explicitly because the snapshot lacks the low-memory
record. Separately generated the original fixup function through supported SDK
analysis ranges and executed it on synthetic records: linked records, odd-byte
copies, return patches, flags/registers and ordered replay callback pass. Actual
SDK tests 2/2; no generated code edits or full alternative renderer boot. See
RECORDED_COMMAND_REPLAY.md for commands, limitations and retained failed link log.

Added texture-exclusion attribution and balanced synchronous host-I/O leases.
Completed I/O may rearm only before another exact comparison; pending operations
and guest protection accesses remain permanently excluded. Alias/overlap/blocked
pipe/pre-device tests pass; full native suite 29/29 in 37.02 s. Runtime patch stack
now contains 33 patches. Evidence: texture_io_full_build.log/full_tests.log.

Two diagnostic checkpoint runs (texture_coverage_profile_01 and
texture_io_lease_profile_01) each complete 180 intervals, exit 0, unchanged saves,
no strict faults. Fresh scene00019 captures reviewed: expected paused Crackhouse,
score 2276/ammo 008. Both compare 43,340,463,360 texture bytes and skip ZERO bytes.
Balanced I/O reduces host-excluded pages from 8162 to 7096, but remaining host
exclusions still reject every sampled texture. Diagnostic 16.92/16.57 fps is not
a paired gain. Close this performance experiment; no quiet timing pair or further
exclusion relaxation. Texture tracking remains experimental and opt-in.

Next: differential command delivery against the working pusher, then complete
state/resource ownership for an offline graphics adapter. Current performance
remains below playable; no manual playthrough performed for these changes.

## 2026-11-17: sustained retry and texture lookup cost

`copy_control` completes its 3600-second diagnostic window (3601.156 seconds, watchdog exit 3). After the poker-room death and Restart Section, the retry repeats basement interrogation/knockout, second quick kill, shotgun pickup, upstairs quick kill, three scored upstairs gun kills, TV-room traversal and fine-aim tutorials. It reaches the double doors with eight shells and roughly three-quarters health. No new strict renderer stop or native crash occurs in this run; this does not resolve the earlier rare TLS crash. No mid-mission checkpoint is reached. The final attack command was sent after watchdog expiry and is not counted as executed.

A stage-local descriptor lookup now reuses stable texture-map entries and sampler objects while retaining every guest texel/palette comparison. The reference path remains available with `PUNISHER_TEXTURE_LOOKUP_REFERENCE`. A 100,000-draw microbenchmark measures 41.282 ms reference versus 28.651 ms cached, with identical full-memory digest F0E21EE3BD92106C and zero failures. Shader, hardware, and bounded/full readback tests pass. The added queued texture-rewrite check verifies that descriptor reuse does not hide changed texels. This is a small synthetic CPU improvement; live frame-rate improvement is not established.

Latest verified milestone: **Crackhouse basement and upstairs firearm combat work; Slaughter Mode now renders the scene and returns to gameplay after fixing its dependent lookup and missing image copy**. The recorded pushbuffer loop and severe character stretching are fixed. The opt-in D3D11 path reaches roughly 10.8–11.3 fps in the starting alley; performance remains below the target. Mission checkpoints, completion, campaign and restoration remain unverified.

Completed: Git initialization and exclusions; persistent rules; toolchain audit; pinned research checkouts; ISO hash and private extraction; independent byte comparison of all 426 files; XBE analysis; function/ABI discovery; native C generation and linking; alternative raw C++ generation and compilation of all 64 partitions; VPP inspector; static uncensor leads and read-only PC/Xbox table comparison.

Checkpoint history: `e747eb6` established the feasibility baseline. The next checkpoint contains reproducible dependency patches and their tests. Obtain the current full commit with `git rev-parse HEAD`; the private checkpoint receipt records it without creating a self-referential tracked hash.

Two diagnosed startup blockers are corrected:
- Runtime cache-volume queries now use XBE initialization flags (64 KiB for this executable), with per-handle metadata and exact cache-device recognition. Eight synthetic assertions pass; guest startup passes its original volume check.
- The translator now evaluates sign branches on predecessor edges when a merged zero-flag state cannot describe the sign. The synthetic regression failed before the fix and passes after it; 21 upstream flag tests and compiled synthetic negative/positive/zero loop cases pass. Regenerated game code progresses beyond the previous timing loop.

Historical execution before the GPU fix: private/test_evidence/native_sign_fixed.log (5 seconds) and native_graphics_30s.log (30 seconds) both end at the watchdog with matching captured guest registers, recent calls and NV2A USER PUT/GET 00943BCC. Stack includes return 003210B7 into the D3D-section routine 00322C90; this routine calls 00322C20, which reads GPU-related state. This is a localization lead, not proof of the exact stuck instruction or missing GPU operation. No unknown-call bypass or game-check removal was introduced.

Historical next task (completed below): add narrowly scoped diagnostics to localize the active graphics wait and its read values, then compare the original instructions with generated code and the runtime NV2A state updates. Fix the demonstrated translator/runtime cause; do not skip the wait. Rebuild and capture a real first frame before claiming graphics success.

Reproduction: docs/BUILD_INSTRUCTIONS.md. Dependency modifications are stored in patches/ and applied against pinned revisions. Evidence and commercial/generated artifacts remain ignored. Initial failures retained include sandbox build stalls, MSVC alternative-tool GNU attribute incompatibility, Debug compiler option conflict, and original alternative HLE ABI placeholders. The successful alternative result is raw object compilation only. Deeper reference issue-history review, full gameplay, restoration verification, Linux and SteamOS remain unfinished.


## Continuation from e19c184: first frame verified

The original wait is now diagnosed and resolved. Guest registers match the loop at 00322DC0 polling device+0x30: completion stayed 3 while the submitted release value was 11. The template left GPU execution disabled and the executor had no semaphore target. The project now enables DMA command execution, validates and resolves the dynamically allocated semaphore from the hash-gated XDK device pointer, and lets actual 0x1D70 release commands write their submitted values. No fence mirroring or skipped waits are used.

Guest-built event handling and paced vblank are also enabled: after releasing the semaphore, the game waits on its inline-initialized event at device+0x1DBC. With those implemented runtime paths active it loads shaders and tables.

**First rendered game frame visually verified:** private/test_evidence/first_flip00002.bmp shows the complete legal splash (logos, textured background and copyright text). Its hash and inspection record are in first_frame_verified.json. The default-config run graphics_defaults.log reproduces progress. This is not yet the main menu.

Two CTest targets pass, including synthetic mapped/unmapped/misaligned semaphore-pointer checks. Next runtime stop: unresolved indirect call 0032FAE4 in XPP, return 00330264. Its original entry prologue was inspected and added to config/observed_functions.json; full rediscovery/regeneration is running. Continue with the regenerated build and trace the next observed stop.


## Continuation after dffc95b: title screen verified

The observed XPP seed generated successfully (11,151 discovered functions / 11,153 translated bodies). Enabling the implemented MCPX APU/AC97 model lets DirectSound initialize and the translated Bink decoder play intro.bik. Captured intro_frame00004.bmp shows the THQ animation; audio output quality has not been assessed.

The later loading-screen stall was not a parser failure. Optional native all-thread sampling found main at guest 000BC835 waiting for BA77D9, with the loading worker inside D3D waiting on the event at device+1DCC. The GPU executor ignored software method 5. The original software-method jump table maps 5 to 0032894E, which only calls KeSetEvent(miniport+1A4). This is the same guest event as device+1DCC. The project now delivers that completion event only when method 5 is consumed, using a validated address and existing guest event shadow machinery. No wait is skipped and no completion is fabricated on a timer.

The gpu_notification run reaches a visually inspected Press Start title screen (notify_frame00009.bmp). It remains there awaiting input. Pointer/event-routing synthetic tests pass. Host template wiring now calls the OHCI initializer when RECOMP_USB is enabled; previously the environment flag alone did nothing. Actual USB enumeration then stopped at unsupported CLI at 003363CD, paired with STI at 003363DE.

CLI/STI lifting and POPFD interrupt-mask restoration are now implemented with a host serialization lock around maskable ISR callbacks, without changing guest IRQL. Native tests cover cross-thread exclusion, repeated CLI/STI, and saved IF/DF/CF restoration. Six Python tests and three CTest targets pass. Regeneration completed; the native rebuild is underway for the USB integration run. This models the observed critical sections; exact instruction-after-STI interrupt-shadow timing is not yet modeled or validated.

Optional PUNISHER_SAMPLE=1 records native thread PCs and guest caller chains every ten seconds. It briefly suspends each thread to capture its context, then resumes it before symbol formatting. This is diagnostic-only and off by default.


## Main menu integration verified

The regenerated CLI/STI build enumerates the USB gamepad and responds to scripted/live Start, A and d-pad reports through the translated driver. In menu_integration.log, profile creation writes SaveMeta.xbx and PUNISHER under private/saves, then plays blur01.bik. A normal Start input skips that movie and reaches the Apartment main menu. **menu_frame00038.bmp is visually verified**, with its hash recorded in main_menu_verified.json. USB and APU are now enabled by default in the probe.

The integration run is bounded by a watchdog; reaching a menu is judged from rendered frames and input responses, not the eventual watchdog exit code. Entering War Zone and loading the first mission is now in progress. Audio underruns are reported and fidelity/performance need separate work. Profile persistence is now verified across a fresh process (see below).


## Profile reload and mission selection

Fresh process mission_integration reloads the existing PUNISHER profile successfully and reaches Apartment (mission_frame00053.bmp), then War Zone (mission_frame00058.bmp). Selecting Crackhouse reaches a new native failure, STATUS_INVALID_HANDLE (0xC0000008), after mission-resource reads, at 242.609 seconds. The process exits before its 300-second watchdog. An exception-specific native stack trace has been added without suppressing the exception; reproduction is in progress.

The diagnostic reproduction (mission_handle_trace.log, exit 0xC0000008 at 103.344 seconds) identifies Bink worker 002ECAE0 calling NtWaitForSingleObjectEx before its events exist. Original disassembly at 002ECBC7 requests CreateThread flag 4; 001CA104 forwards the low-byte CreateSuspended boolean to PsCreateSystemThreadEx. The bridge discarded it. suspended-worker.patch threads that flag through both spawn helpers to native CreateThread. The non-Ex entry retains normal unsuspended creation. Native rebuild and existing three CTest targets pass; mission integration validation is running.

Integration passes the previous failure: mission_fixed00029.bmp visually confirms the Crackhouse briefing with video preview and objectives. The actual game resumes the suspended workers normally. Start Mission has been selected; level loading is being checked.

## First level draw and new stall

Checkpoint 81c4438 contains the verified suspended-worker fix. In mission_suspended_fixed.log, Start Mission loads Crackhouse resources and produces a 3D scene (mission_fixed00037.bmp and 00040.bmp visually inspected). The scene contains severely stretched geometry and stops advancing: GPU flip/draw counters remain constant while device threads continue until the 240-second watchdog (exit 3 at 241.031 seconds). This is not a passing gameplay test. A repeat run with native thread sampling (level_thread_sample) is collecting the blocked call chain before further renderer changes.

Native sampling confirms main is in KeWaitForSingleObject from D3D 00322C90, with raster workers idle. Instrumented level_pb_stop.log demonstrates two command-count truncations at 4,194,305/4,194,309 words, both with zero unknown opcodes. The old walker and poller advanced GET to PUT despite pending commands. pushbuffer-yield.patch now preserves position and resumes pending queues. Existing DMA regressions plus a 70,001-command producer-release scenario pass; the same tests fail against the unmodified walker (pb_walk_regression.json). Four CTest targets pass. Actual level validation is running (level_yield).

The level_yield integration ends at its 210-second watchdog (exit 3 at 210.968 seconds). Queue truncation is gone, but recorded pushbuffer execution cycles near physical 015A7xxx–015A9xxx with PUT 009552DC; 200+ yielded scans still produce no new flip. This is a remaining control-flow/guest-update problem, not a passing gameplay result. Retaining commands makes it observable instead of discarding the queue. Next: capture the ring and recorded-buffer jump words at a yield, identify which original routine writes their return targets, and verify the relevant translator/runtime synchronization before changing rendering. Initial level imagery remains distorted.

## Continuation from 71e177e: recorded-buffer fixups

A 64 MiB physical-RAM diagnostic snapshot at a yielded scan identifies the loop. The same recorded buffer at 015A7000 is submitted at ring addresses 00986DB4 and 00987508, but its tail still jumps to the first submission's continuation. The second submission is preceded by software method 0x0D. Original XDK dispatch 003287E0 routes low bits 13 to 0032890C, selects a 20-byte record at 0032C6E4 + index*20, decrements the outstanding-fixup counter and invokes 00321950. The runtime previously ignored this method.

The project now executes that already translated fixup routine when the GPU consumes method 13, using a private guest stack and restoring translated CPU state. Original fixup code writes the return jump and applies the game's fixup data; no jump destination is guessed. A host memory barrier supplies visibility without recursively waiting for the same GPU worker to acknowledge a write-combine flush. Five CTest targets pass, including callback register/stack isolation and method-to-record routing. Integration is running in gpu_fixup.log. Snapshot data stays private; pb_loop_diagnosis.json records addresses and evidence.

Integration confirms the recorded-buffer loop is resolved. gpu_fixup.log continues presenting the opening 3D scene at roughly 4–5 fps until the 240-second watchdog (exit 3 at 241.063 seconds); fixup_frame00027.bmp, 00032.bmp and 00044.bmp were visually inspected. Geometry remains severely stretched. The active next task is a complete frame trace of draw/shader state and the transition to player control, not more queue skipping.

## Geometry and mission-transition investigation after fe3ad7e

Offline vertex capture/replay now preserves program, constants and inputs in ignored binary snapshots. All 192 captured vertices produce identical positions in the decoded and field interpreter paths (vertex_replay_comparison.json). This does not prove shader correctness. A complete opening-scene trace contains 6,626 fixed-function batches with NV097 skin mode 5 (four matrices, final generated weight); the renderer previously ignored skinning. Weighted model-view position transformation is implemented, with six native CTest targets passing. Visual integration passes for the opening scene: skinning_frame00038.bmp shows intact bodies, clothing and table, without the earlier horizontal strips (skinning_verified.json). Full mission rendering remains unverified. Reference semantics: xemu hw/xbox/nv2a/pgraph/glsl/vsh-ff.c, and the pinned runtime NV097 register definitions. Skinned lighting now uses weighted model-view positions and inverse model-view normals; specular and other pre-existing lighting limitations remain.

Prior geometry_trace reaches actual nycrack loading but exhausts the 64 MiB contiguous arena: 2,457,600 bytes requested, 61,108 KiB occupied, largest free run 1,020 KiB. The runtime deliberately retains freed allocations unless RECOMP_HEAP_RECLAIM is enabled. The probe now enables its existing reclamation path; no memory limit is enlarged. reclaim_mission is validating that path. reclaim_frame00042.bmp visually shows the Crackhouse exterior cinematic, beyond the opening interrogation room; no gameplay claim yet.

reclaim_mission ends at the 540-second watchdog (exit 3 at 541.0 seconds), with no contiguous-arena exhaustion. It stops after the exterior cinematic at a new wait: stack return 00023EC7 repeatedly calls 00188900, polling controller feedback completion. skinning_feedback is collecting native stacks, four feedback statuses and OHCI transfer statistics. The recorded GPU queue is drained normally. All nine patches were applied to an isolated fresh pinned-source copy and reproduce every dependency edit (patch_validation.json); normalized patch line endings avoid Windows CRLF ambiguity.

## After fa0b050: feedback ordering and software rendering

skinning_feedback reaches nycrack2 and continues presenting until its 380-second watchdog (381.0 seconds, exit 3). The earlier feedback wait is intermittent, not resolved. Static inspection shows the original request function raises IRQL, submits the transfer, stores pending status, then lowers IRQL; completion writes the same status from a DPC. With the runtime DISPATCH gate off, a DPC may run beside the raised thread and complete before that pending store. The existing exclusion path is being evaluated; both upstream dpc_order and irq_progress tests pass in the project build. No feedback completion is fabricated.

Native samples place the main rendering cost in pixel combiners, texture sampling and rasterization. RelWithDebInfo uses /Ob1, restricting unmarked helper inlining. A /Ob2 combiner microbenchmark produces an identical output hash for five million synthetic pixels and takes 0.481 s versus 0.647 s; whole-game benefit remains unverified. The compiler setting is scoped to the three software GPU sources, without fast-math changes. crackhouse_control is the longer integration run of the previous binary.

## Crackhouse control verified

The headless crackhouse_control run was deliberately stopped at 564.593 seconds (exit FFFFFFFF) to rebuild and collect completed frames. Its periodic draw-surface dumps sometimes captured shadow maps or incomplete scenes; they are insufficient to judge missing HUD/characters. gated_control enables RECOMP_FB_WINDOW and the RECOMP_FB_DUMP_FLIPS trigger. A desktop capture attempt timed out waiting for app approval; subsequent inspection uses the probe's own presented-frame BMPs.

Presented gated_frame00096.bmp confirms the HUD and first movement tutorial. A dismisses it. Left-stick input advances Frank and triggers the next tutorial (00159.bmp and 00236.bmp); after its dismissal, right-stick input rotates the camera (00307.bmp). These are functional gameplay checks, not a playable-performance claim: frame rate remains approximately 2–3 fps. The gate-enabled run has not reproduced the earlier feedback wait so far. Eight native CTest targets pass. The next checks are further tutorial progression, combat and rendering/performance, with continued regression coverage for feedback completion.

## Exact software GPU fast paths after d6b26a5

The captured opening frame uses diffuse, texture-times-diffuse and doubled RGB variants. Guarded combiner fast paths preserve other programs through the general evaluator. Power-of-two texture wrap/mirror and rectangular Morton addressing now avoid repeated signed divisions and bit-deposit loops; samples still read live guest memory. Differential tests cover 289 power-of-two rectangles, signed wrap/mirror coordinates with non-power-of-two fallbacks, 120,000 combiner inputs and float edge cases. Finite outputs match bitwise; NaNs match classification (payload/sign are not guaranteed). All nine CTest targets pass.

Five million synthetic combiner pixels take 0.041925 seconds versus 0.533186 seconds in the general evaluator with the same output hash; this is a microbenchmark, not a whole-game speedup. fast_control reaches Crackhouse with intact character geometry and working tutorial progression: presented fast_frame00200.bmp and 00253.bmp were inspected. Observed in-level rate is about 3.4–3.6 fps, still inadequate. Opening scenes were about 5.4–7.5 fps. All ten patches apply to fresh pinned source and reproduce dependency edits (patch_validation.json). Further raster/sampler optimization and combat checks continue.

## Worker-local raster statistics after 6126b8b

fast_control ends at its 700-second watchdog (701.125 seconds, exit 3), without the old GPU/feedback stalls. Presented frame 00452 shows Frank at the far end of the alley beside the dumpster and body; combat remains unverified. The next bottleneck includes shared writes to s_gpu pixel statistics and adjacent worker counters for every pixel. Workers now accumulate statistics on their own stacks, publish after the join, and merge totals on the executor. The Windows small-batch worker-count diagnostic also resets correctly. Ten CTest targets pass, including the upstream overlapping-quad raster regression covering worker row ownership, draw ordering, pool reuse and serial fallback. A private 100-batch comparison takes 0.925806 seconds before versus 0.462048 after; both report zero incorrect pixels. worker_control is validating actual mission performance and presentation. Eleven patches reproduce all dependency edits from fresh pinned source.

## Texture-layout caching and batch timing after ccf07e7

worker_control was deliberately stopped at 631.078 seconds (FFFFFFFF) to link the next build. Completed worker_frame00581.bmp shows the intact first tutorial; 00644 and 00711 show movement to the far wall and along the fence. It remained responsive, but combat is not verified. The opening alley remains approximately 3.4–3.6 fps; the worker-counter synthetic gain did not materially improve this scene. Facing the far wall reaches approximately 6 fps, so different viewpoints must not be compared as identical workloads.

Texture address geometry is now prepared when dimensions change through texture state, rather than recomputing the same bit layout for each texel. Guest texels and palettes remain live. A backend texture decode explicitly prepares its temporary layout too. The native raster harness now additionally decodes five changing rectangle shapes and immediate texel rewrites; addressing comparisons cover power-of-two and non-power-of-two layouts. All ten CTest targets pass. Optional RECOMP_GPU_PROFILE records batch and raster-flush wall time to identify the next bottleneck; no timing threshold changes game execution. Thirteen patches apply to fresh pinned source, reproduce all edits, and are recognized as already applied on the working dependency. profiled_control is the next integration run, with frame tracing available.

## Compatible-draw queue experiment after ee283c3

The exact byte-to-float lookup and direct-inlining experiments were both discarded: output hashes matched, but synthetic timings were slower than the existing external conversion (unpack_experiments.json). No change from those experiments remains. profiled_control confirms intact level rendering and input; the first tutorial frame is profile_frame00077.bmp, movement is 00151.bmp. Typical alley timing is roughly 3.6–3.8 fps, with approximately 3.9–4.0 seconds spent in batches and 2.8–3.0 seconds in raster flushes per five-second reporting interval. A full frame trace has 6,463 batches (5,567 fixed-function and 896 programmed), including 1,266 shadow-target batches.

Optional RECOMP_RASTER_DEFER retains owned transformed triangles across vertex-only draw commands. Every other method, target/state change, semaphore release, scan completion, direct screen-space write and presentation drains pending work. Possible color-target texture feedback keeps per-draw completion. Frame tracing uses immediate completion for accurate per-batch pixel counts. The 2,048-triangle capacity still drains in order. Eleven CTest targets pass, covering copied vertex lifetime, overlap order, target switch, semaphore, capacity, and draining before final GET publication. The same 48,000-small-draw synthetic workload takes 5.105895 seconds immediate versus 2.397324 deferred; whole-game validation is next, with the option still off by default.

The new overlap between reviewed patches exposed a false already-applied failure in the patch script. It now reconstructs exact stack prefixes in an isolated temporary repository, recognizes the current prefix, and applies only remaining patches; unrecognized local edits and a wrong pin are refused without mutation. CRLF is compared consistently and patch context allows its whitespace. Ten Python tests pass, including fresh/repeat overlapping stacks, partial prefix with CRLF, and preservation checks. Fourteen patches reproduce all dependency edits.

profiled_control ends normally at its 900-second watchdog (901.0 seconds, exit 3), with no previous feedback or recorded-buffer stall. deferred_control is now running the opt-in queue with the same input schedule and timing diagnostics.

## Exact blend path and hardware feasibility

The opt-in deferred renderer reaches the intact Crackhouse tutorial (deferred_frame00056.bmp) and movement (00099.bmp); it reduces flush counts but the initial alley remains roughly 3–4 fps. It is not enabled by default. Four common blend pairs now have an integer UNORM8 implementation, with generic fallback for all other states. All 67,108,864 combinations of source channel, destination channel and source alpha across four modes match the existing float-and-pack result; 400,000 packed random samples also match. Twelve native targets pass. Ten million synthetic mixed blends take 0.220502 seconds float versus 0.196900 integer with an identical hash. Native mission validation of the blend build is pending.

A local D3D11 capability probe successfully creates the Intel UHD hardware device at feature level 11.0. BGRA8, RGBA8 and B5G6R5 render targets and D32/D24S8 depth targets are supported. The existing backend interface drops combiner instructions, palettes and higher texture coordinates, so it cannot faithfully replace the CPU renderer without extension. Hardware rendering is the next substantial performance path; no hardware-rendered game frame is claimed.

## Full backend state bridge after da816a3

The backend handoff now carries raw diffuse/specular outputs, four float4 texture coordinates including projection q, fog, all combiner words, all four texture descriptors including palettes/border/cube state, and surface clear/clip/depth metadata. Legacy fields remain available. The shared texture decoder now honors the descriptor palette. The upstream fixed-function backend regression plus new handoff/palette assertions pass; all thirteen native targets pass. Sixteen patches reproduce dependency changes. This does not install a hardware renderer yet.

Adapter enumeration also finds an NVIDIA GeForce RTX 3070 Laptop GPU with about 8 GiB dedicated memory; the default D3D11 device had selected Intel UHD. The hardware backend should explicitly select an appropriate hardware adapter. deferred_control ends at its 900-second watchdog (901.063 seconds, exit 3). blend_control is now validating the integer blend path with deferred batching off, so its result can be compared with the prior immediate renderer.


## Opt-in D3D11 renderer bring-up

blend_control ends at its 900-second watchdog (901.031 seconds, exit 3), with the immediate software path still roughly 3–4 fps in the initial alley. The experimental PUNISHER_RENDERER=d3d11 backend selects the RTX 3070 and retains CPU guest vertex processing while translating the complete combiner/texture/render state into D3D11 draws. It copies transient vertices, tracks live texel and palette changes, supports partial clears and real occlusion queries, and synchronizes readback before presentation and guest semaphore completion. Unsupported states stop with diagnostic exit 94. It remains opt-in; hardware fidelity and gameplay are not established.

Fifteen native CTest targets pass, followed by a rebuilt hardware test containing 128 GPU-versus-scalar general-combiner cases (within one UNORM output byte). Hardware checks cover owned vertices, depth rejection, alpha blending, partial clear, live texture/palette upload, and real query reset/results. The isolated hardware texture test deliberately uses a simple test decoder; the separate backend-state suite covers the real paletted Xbox decoder. Ten Python tests pass; seventeen patches reconstruct all dependency edits. hardware_control is running, with a visually intact profile screen (hardware_frame00079.bmp) and apartment transition (00098.bmp). No hardware-rendered Crackhouse frame is claimed yet.

The first hardware run also reaches the exterior Crackhouse cinematic (hardware_frame00113.bmp), with recognizable intact geometry and text. It remains slow, around 2.5–3.5 fps in these scenes, so this is rendering bring-up rather than a playable-performance milestone. Draw submission consumes most measured time. Repeated whole-target CPU-memory comparisons are a concrete suspect; the next change will validate host writes at synchronization boundaries instead of rescanning unchanged in-flight targets on every draw.


## Hardware submission cost diagnosis

hardware_control was deliberately ended after 252.109 seconds (exit 0xFFFFFFFF) for a rebuild, after intact exterior/cab cinematic captures. Validating a target once after a completion/readback boundary, rather than rescanning its whole guest allocation at every draw, improves the next run's cinematic sections to roughly 9–12 fps. A new regression verifies that CPU writes made after readback remain visible. target_control reaches the actual Crackhouse tutorial with its HUD (target_frame00166.bmp); performance there still needs a stable measurement. This does not yet establish playable performance.

The next experiment separates hardware submission at scan boundaries from software state-change drains. Hardware draws already copy all guest render state and vertices, so state changes need not prevent compatible draws from being combined. Explicit semaphore finish, presentation synchronization and occlusion-query reads still complete the queued work. Scan/GET ordering and backend callback reset tests pass, as do hardware tests including stencil ZERO, post-completion host writes and 128 combiner cases. Eighteen patches reproduce dependency edits. New optional hardware counters will show draw/flush counts and validation/readback traffic in the next run.


target_control verifies tutorial dismissal and actual movement (target_frame00183.bmp); its stable initial-alley rate is roughly 4.1–4.6 fps. It was ended for rebuilding at 270.188 seconds. batched_control reaches the intact tutorial (batched_frame00053.bmp), but stable alley timing remains roughly 4.4 fps despite reducing about 146,000 callbacks to 9,400 hardware submissions per five-second interval. That interval also reads back about 965 MiB. The run was ended at 271.86 seconds for the next controlled change; both intentional terminations report 0xFFFFFFFF.

Linear target transfers now copy whole rows, and swizzled transfers prepare their address layout once per surface. Hardware regressions additionally check swizzled partial clear/readback and RGB565 targets. All fifteen native tests pass. Optional counters now time target validation, texture sampling/upload, submission and synchronization (nested scopes), and the existing thread sampler records cumulative user/kernel CPU time. transfer_control is validating these changes; no performance gain from them is asserted yet.


transfer_control reaches the same initial-alley tutorial at about 6.2 fps after row transfers, then verifies movement to the dumpster and farther down the alley. Its CPU samples identify the GPU command thread using approximately 9.7 seconds of CPU per ten-second sample interval; the game thread often samples inside its GPU/time wait. Draw transfer scopes alone do not account for all that CPU time. The next diagnostic splits fixed/programmed vertex processing and includes native-runtime caller frames. Nineteen dependency patches reproduce the tree; targeted software-raster/backend tests pass. This remains a performance investigation, with no combat or level completion claimed.


A remaining uncached RECOMP_PB_EXEC_VERBOSE lookup ran once per draw batch. An isolated native benchmark takes 5.163653 seconds for two million absent lookups on this host, making it a measurable candidate at hundreds of thousands of batches per reporting interval. Its result is now cached like the executor's other fixed diagnostic switches. All fifteen native targets pass after the change and new transform accounting; twenty patches reproduce dependency edits. cache_control is the next integration run, with an accelerated menu-input schedule and native caller/CPU timing. No gain from the diagnostic cache is asserted before that run is measured.

The raised double door beside the first dumpster and the fenced passage at the far left did not establish the mission route. The guide at https://gamefaqs.gamespot.com/xbox/919350-the-punisher/faqs/35399 identifies an initial purse-snatching encounter and later descending stairs; those remain navigation clues, not verified game progression. Inspecting nycrack2.vpp with the current strict VPP reader rejects unequal length words, so compressed member extraction remains unverified and the archive was not changed.


## First enemy interaction verified

cache_control reaches the first mugger through the right-hand opening before the first dumpster. The grab tutorial (cache_frame00152.bmp), held-enemy state (00233), interrogation choice (00272), help (00317) and pressure meter (00342) are visually verified. Full-deflection scripted pressure kills the enemy and triggers the failure penalty (00367); this is not a successful interrogation. Talking to the rescued civilian awards points (00417). Frame hashes and exact limits are recorded in first_encounter_verified.json. No firefight, mission completion or uncensor restoration is verified.

Starting-alley timing after caching the per-batch diagnostic option is roughly 6.4-6.8 fps. Programmable vertex processing takes about 1.3 seconds per five-second reporting interval there, fixed function about 0.2 seconds, and framebuffer synchronization about 0.8 seconds. Native samples repeatedly land in unbuffered per-200-draw progress logging. Those detailed progress lines are now opt-in with RECOMP_PB_EXEC_VERBOSE; periodic GPU reports and errors remain available. An optional PUNISHER_SAMPLE_FAST mode samples the busiest previously measured thread every 200 ms between full ten-second inventories.

The scripted USB test controller now accepts an optional 0-100 stick percentage after hold time (for example, live lup:1000:25). It changes only requested synthetic input, not game pressure or AI behavior. Direct report tests pass for 25%, 50%, full throw, neutral, chord directions, expiration, controller isolation and rejection of invalid percentages. Twenty-two patches reproduce dependency changes. Full integration of logging changes and finer scripted input is next.


cache_control completes its 900-second watchdog (901.156 seconds, exit 3), with no prior feedback/pushbuffer stall reproduced. The logging consolidation initially failed compilation because a flip diagnostic still referenced the old local verbose variable; that reference was corrected. A fresh full build and all sixteen CTest targets pass (quiet_analog_build_fixed.log / quiet_analog_ctest_fixed.log), including analog input. quiet_control is now running the logging/input changes with optional fast busiest-thread sampling. Its sampling overhead means its frame rate is diagnostic, not a clean release-performance measurement.


## Successful first interrogation and semaphore lookup cost

quiet_control verifies a successful choke interrogation: partial scripted stick input places pressure in the target zone, the countdown completes and BROKEN! appears with 200 points (quiet_frame00282.bmp). Y then knocks out the held mugger for another 150 points (00313); talking to the civilian brings the displayed total to 550 (00330). Evidence hashes are in successful_interrogation_verified.json. Close-camera environment polygons still show distortion. No firefight or mission completion is claimed.

Fast CPU sampling repeatedly identifies VirtualQuery in the semaphore resolver. The resolver now reads live device/target words under structured fault handling instead of making three protection queries per release; invalid reads return no target, and guard-page rejection restores the consumed guard flag. Tests cover target replacement, unmapping, no-access and guard protection. An isolated 200,000-lookup benchmark drops from 0.264424 to 0.000876 seconds, but whole-game improvement remains to be measured. Hardware counters now include synchronization count.

quiet_control was intentionally ended at 861.765 seconds (exit 0xFFFFFFFF) for the rebuild. The fresh full build and all sixteen CTest targets pass (guarded_full_build.log / guarded_full_ctest.log). guarded_control is measuring the new resolver and synchronization counts before further gameplay.


guarded_control reaches the same starting alley/tutorial at roughly 8.5-9 fps after the semaphore change, versus about 6.4-6.8 fps previously. Captures and periodic reports remain diagnostic (fast sampling enabled). The next transfer optimization walks disjoint Morton masks with fixed-size copies instead of rebuilding each pixel address. Tests cover 242 power-of-two dimension/format pairs, unaligned buffers, padded rows and untouched padding/guards against an independent bit-deposit reference. Hardware regressions pass; 2,000 256x256 RGBA transfers take 0.106380 seconds versus 0.228788 for the previous address loop. Full integration is pending.

Repeated transformed indices are now reused only within a draw, with bounded collision-checked slots and no cross-draw state. Context-writing vertex programs bypass reuse. Regressions verify colliding indices, fresh vertex/matrix values on the next draw, and nine real constant updates for nine repeated indices; cached and reference runs both pass. Twenty-three dependency patches reproduce all SDK changes. The apparent stationary camera beside the parked car recovered after moving clear of its collision; no new input wait is established.

guarded_control was deliberately ended after 563.453 seconds (exit 0xFFFFFFFF). The rebuilt transfer/reuse probe passes all nineteen CTest targets (vertex_transfer_full_build.log / vertex_transfer_full_ctest.log); ten Python tests also pass. reuse_control starts a longer gameplay run with fast sampling off, retaining ten-second CPU samples and periodic GPU timing.


reuse_control reaches the initial alley at roughly 10.8-11.3 fps with draw-local vertex reuse, swizzle walking and fast sampling disabled. It still transfers more than 2 GiB of render-target data per five-second interval. Bounded readback now copies the conservative projected draw bounds intersected with the scissor, with a one-pixel rounding margin and full-region fallback for nonpositive/nonfinite w. A one-pixel transfer still waits for actual completion of depth-only or fully clipped draws. Ninety-six randomized draw/clear sequences produce the same full guest-memory digest B070F701C53503DC with bounded and full-surface readback; independent region/swizzle checks pass. Integration is pending.

The optimized reuse_control run repeats a successful interrogation (reuse_frame00299.bmp, BROKEN! and +200 points; hash recorded in reuse_interrogation_verified.json). All twenty native CTest targets pass after rebuilding the renderer/test targets, including an automatic bounded/full readback digest comparison (region_all_ctest.log). The running game still uses the prior full-readback executable; bounded readback game integration awaits relinking after this run.

reuse_control reaches the basement: the left-hand corner stairwell lies between the building and chainlink fence, while the parallel passage on the other side is a dead end. Descent, opening the metal door with A, interior hallway traversal and the skull-marked enemy tutorial are visually verified (reuse_frame00641, 00710, 00796; basement_entry_verified.json). Firearm use and checkpoint completion are not yet verified.

reuse_control verifies the marked basement enemy grab, successful interrogation (+475) and knockout (+143, total 1168), with hashes in basement_interrogation_verified.json. The interior samples around 22-24 fps. The run ends at its 1800-second watchdog (1801.109 seconds, exit 3), without reproducing the earlier graphics/input waits. No firearms or completed checkpoint are claimed. The bounded-readback probe is now fully rebuilt (region_full_build.log); the previously completed twenty-test suite covers these exact sources.

region_control is the bounded-readback integration run, with a 7200-second diagnostic watchdog to allow sustained mission navigation. No gameplay checkpoint is available yet; this fresh process restarts the mission normally.

region_control visually reaches the intact starting tutorial. Bounded readback reduces reported transfers from about 2.3 GiB to about 1 GiB per five seconds, but the initial-alley frame rate stays around 10-11 fps; no clear whole-game speedup is claimed. A private SIMD MAC experiment passes randomized scalar/vector comparison but improves its 24-instruction microbenchmark only 1.07x (469.3 versus 437.2 ns/vertex), so it is not promoted to runtime or patches.


## 2026-11-17: basement exit and first firearm combat

The live region_control run repeats the marked basement interrogation (+500) and knockout (+143), then reaches the second enemy by following the walkway around the railing. Grab and quick kill award 135 points, total 1128. This resolves the apparent route blockage without changing progression logic. The side door beside the first table was not required for this route. A published Prima guide was inspected privately to clarify navigation.

The shotgun pickup works with Black when close to the table. The HUD shows eight shells, then seven after firing and the reload tutorial. The first-floor door opens with X at the Kick Door prompt. A shotgun kill in the upstairs room increases score from 1128 to 1228, with six shells displayed. Screenshots and hashes are recorded in private/test_evidence/firearm_progress_verified.json. No checkpoint or mission completion is claimed; the run remains active for further combat. No source changes were needed for these interactions.

The upstairs firefight adds two more scored shotgun kills (+95 and +90, banked total 1413), then the gated-civilian room and TV-room crouch/dive tutorials are reached. Another shotgun kill brings the banked total to 1498. Enemy fire damages Frank; he dies during this encounter. Reload completes and restores the starting-alley tutorial, so no mid-mission checkpoint was reached. The return screen is verified, but recovery stability is not: region_control subsequently exits with access violation 0xC0000005 at 2537.234 seconds. Native disassembly places sub_002921A6+0x2616 at a host TLS-array load, rather than a guest matrix load; native register capture and optional minidump diagnostics are added for reproduction. No checkpoint completion is claimed.


A targeted hardware regression reproduces stale pixels when guest CPU memory rewrites a completed render target before sampling it through the direct SRV path. Revalidate source targets before sampling and invalidate all target validations at synchronization, including read-only targets. The regression fails before and passes after; renderer shader, hardware and bounded/full readback equivalence tests pass. This is a proven consistency fix, not evidence that the remaining scene distortion is resolved.


## Repeated restarts and Slaughter Mode blocker

The full renderer/crash-diagnostic build passes all 20 native tests (rt_cpu_all_ctest.log, 14.57 seconds). reload_control completes three Restart Section menu operations, then repeats the opening mugger, marked basement interrogation (+500), knockout (+143), second enemy quick kill and shotgun pickup. The earlier native TLS-load crash does not recur in this run.

Using the normal pause menu between capture/inspection steps, the run progresses through the upstairs and TV-room firefights, the fine-aim corridor tutorial, another enemy (+70), and the double-door encounter. Two subsequent standard-enemy interrogation attempts fail with -20 penalties; basement pressure timing does not generalize. Grabbing the double-door enemy recovers a shotgun with eight shells. At the Slaughter Mode tutorial, pressing Y triggers strict D3D11 STOP for an unsupported texture-stage operation. Exit 94 at 1926.671 seconds is a failure, not mission completion. Evidence: slaughter_stop_verified.json and reload_control.log. No checkpoint is confirmed. A fresh slaughter_control run adds exact stage/mode/program diagnostics and tests whether activation can reproduce from the starting alley.


## Slaughter Mode dependent texture lookup

slaughter_control reproduces the stop earlier, after the first basement interrogation and knockout (exit 94, 830.640 seconds). The diagnostic identifies stage 1, mode 16 (dependent GB), program 0x201, 256x1 texture format 0x19. This removes the need to reach the later upstairs tutorial for reproduction.

The D3D11 bridge now implements dependent AR/GB texture lookups from selected earlier stage colors, with sequential evaluation and validation of input-stage indices. A framework patch forwards method 0x1E78 in combiner state. Hardware regressions cover both channel pairs at stages 1–3 and every valid earlier input; the old backend fails with the strict unsupported-operation stop. All 20 native tests pass after implementation (dependent_after_test.log, 17.21 seconds), including shader compilation, state forwarding and bounded/full readback equivalence. All 24 framework patches apply fresh and reproduce the working SDK. Actual Slaughter Mode rendering remains under integration test in dependent_control; software dependent-stage support is still absent.


The b8c7bcc integration run dependent_control activates Slaughter Mode after the marked basement interrogation and knockout. The knife tutorial appears, the renderer no longer exits 94, and normal rendering returns when the effect expires. However, the effect image is mostly black with horizontal colored streaks. Subsequent basement quick kill, shotgun pickup/reload, upstairs entry and three scored firearm kills continue. The run is intentionally stopped for instrumentation; it does not end in a native crash or mission completion.

A frame trace captures the effect's four-stage combiner and dependent-GB lookup from a 640x480 linear texture at 0x80D48000, an address also used for a smaller R5G6B5 shadow target. This is a lead for stale/reused image data or an unimplemented GPU image-copy operation, not a root-cause conclusion. An opt-in PUNISHER_DEPENDENT_DUMP now snapshots actual GPU sample resources without changing guest memory. The four affected renderer/state tests pass (effect_capture_tests.log, 12.70 seconds). effect_control replays the route with full method tracing enabled for the next capture.


## Slaughter source image copy diagnosed

The GPU snapshot in effect_source_stage0.bmp already contains the horizontal streaks before the dependent lookup. The full method trace submits NV062 surface state on subchannel 3 (source 0x009C4000, destination 0x00D48000, ARGB format 0xA, pitches 2560) followed by NV09F coordinates and a 640x480 copy on subchannel 2. The existing executor discarded these subchannels. The title's independently inspected initialization binds object handles 0x10 and 0x11 to subchannels 2 and 3 and sets operation 3 (SRCCOPY).

A hash-gated project handler now implements those verified object bindings and SRCCOPY rectangles, with bounded physical spans, separate row pitches, and real hardware finish/readback before CPU transfer. Finish invalidates render-target CPU validation, so the subsequent texture sample sees copied pixels. Unknown operations/formats fail rather than pretending to copy. The framework adds a non-3D method hook and public finish entry point. All 21 native tests pass (image_copy_tests.log, 15.83 seconds); all 25 patches freshly apply and reproduce the working SDK. copy_control is the new integration run; visual correction is not yet claimed.

The shortened input replay drifted in effect_control and was canceled by clearing only the host diagnostic controller queue through its PDB symbol. Manual input reached the basement and captured the defect. No guest state was edited. Both previous diagnostic runs were intentionally stopped for rebuilds; their exit 0xFFFFFFFF is not a game crash.


## Corrected effect and continued combat verified

copy_control at 86ab3c0 captures a complete scene in copy_source_stage0.bmp, replacing effect_control's black/streaked source. Slaughter activation and knife tutorials render Frank and the environment; expiration returns to ordinary rendering. The private record slaughter_image_copy_verified.json hashes the before/after source and observed tutorial frame. A second activation after the double-door shotgun enemy also renders without the former corruption or a strict stop. No console baseline is available, so exact effect fidelity is not claimed.

The same run repeats the second basement quick kill, shotgun pickup/firing/reload, upstairs entry, a scored upstairs kill, a TV-room kill, fine-aim corridor and double-door enemy quick kill (+200). It reaches the poker room beside the stairs, but Frank runs out of ammunition and dies there. Game Over and Restart Section work; the game returns to the starting-alley tutorial. No mid-mission checkpoint was reached and the previous rare post-death native crash is not yet ruled out. Continuing the retry with weapon pickups/ammunition management is required.

Full integration build passes all 21 native tests in 14.69 seconds (texture_lookup_full_build.log / texture_lookup_all_tests.log).


## First Crackhouse checkpoint verified

The e67634d lookup_control run completes the poker-room route and climbs the exit stairs into a loading screen. Section 2 loads with score 2276 and eight pistol rounds. Movement, camera and door kicks work. Combat death followed by Restart Section returns to this second-floor room rather than the starting alley, confirming the checkpoint. A subsequent firearm kill scores +100. The private record crackhouse_section2_verified.json hashes transition and retry evidence. This reload does not reproduce the rare native TLS crash; that fault remains open. Mission completion, acceptable performance and exact visual fidelity are not yet verified. Continue from section 2.


## Extended section-2 combat and snapshot optimization

lookup_control subsequently verifies a window special kill (+1000), later Slaughter kill (+255) and return to ordinary rendering, two normal interrogations (+200 and +190) and knockouts (+150). It reaches the later staircase and upstairs kitchen. The window special interrogation was not completed successfully; its follow-up normal attempt fails (-20). The hostage encounter incurs civilian penalties and is not a successful rescue. Later combat death and another Restart Section return to section-2 entry without a native crash. The run is deliberately stopped for rebuilding, not treated as mission completion. Evidence: section2_extended_verified.json.

Native samples repeatedly include Renderer::readback snapshot assignment. Linear targets now update only the completed rectangle in the validation snapshot; full guest-byte comparison before reuse remains. Swizzled targets retain the full snapshot copy. PUNISHER_SNAPSHOT_FULL provides the original snapshot path independently of full readback. Four targeted tests pass (snapshot_tests.log, 15.81 seconds), including CPU edits outside partial clears and three-way full-memory equivalence. A 2000-completion microbenchmark takes 287.514 ms with full snapshots versus 180.677 ms with bounded snapshots; both return digest F2C9CDB3FB93812E and zero failures. This is a synthetic partial-clear benefit, not a measured gameplay speedup.

The full native build passes all 21 tests (snapshot_all_tests.log, 17.74 seconds). lookup_control ends by deliberate host termination after 6629.188 seconds (0xFFFFFFFF), with the checkpoint retry intact.


## Saved checkpoint, hostage rescue and final gauntlet

snapshot_control at adb93a0 resumes the saved section-2 checkpoint in a fresh process (score 2276), confirming persistence beyond Restart Section. The run verifies the window-marked normal interrogation (+475), release/progression, Slaughter combat and the first successful hostage rescue: the captor falls (+90), both civilians remain alive, and talking awards +200 with health recovery. The later upper-floor hostage encounter is not a verified rescue.

Traversal reaches the fire escape, climbs its ladder, and enters the upper floor. The bunk-room marked normal interrogation completes (+575) followed by knockout (+120). The double doors open into the final gauntlet, where combat continues into the kitchen. Frank dies during a kitchen interrogation; Game Over and Restart Section return to section 2 at score 2276 without reproducing the native TLS crash. Damage and mission completion remain unverified. Evidence: snapshot_live_verified.json, snapshot_navigation.txt and snapshot_control.log. No source changes were needed for these interactions.

At the paused section-2 entry, diagnostic windows remain about 11 fps: roughly 0.9 seconds of vertex-program transformation, 0.35 seconds of fixed-function transformation, 0.7 seconds of texture sampling/validation and 1.2 seconds of synchronization per five-second reporting interval (nested measurements). Snapshot traffic matches bounded readback traffic. This does not establish a whole-game performance gain.


## GPU software callback validation cost

Repeated native samples include protection-query validation in GPU callbacks. Software-method event and fixup-record checks now use bounded volatile reads under the existing SEH filter, preserving guard flags on rejection and retaining live address checks. The actual callback, counter decrement, fixup execution and GPU completion order remain unchanged. Tests cover event records crossing into uncommitted, guarded and inaccessible pages, remapping, and no signal on rejection.

The 200,000-event validation benchmark measures 0.231148 s for protection queries versus 0.002714 s for bounded reads, identical checksum. The full native build passes all 21 tests in 18.14 s (callback_reads_all_tests.log); actual gameplay impact is not yet established. snapshot_control is deliberately stopped at 3462.266 seconds (0xFFFFFFFF) for rebuilding; callback_control starts the integration retry. An independent private forced-inlining experiment matches randomized vertex-program references but changes decoded timing only from 419.5 to 413.7 ns/vertex, so it is not promoted.


## User-directed research and engineering reset

Reviewed both public Tenchu Z repositories and the closer original-Xbox Tenchu RFD repository, including SDK pins, configuration, graphics/memory code, live-control tools and testing structure. The revised plan in RELEASE_PLAN.md replaces repeated manual Crackhouse retries with bounded benchmarks, an API-level framework feasibility comparison and reusable graphics captures. No framework migration or imported code has been implemented by this research.

callback_control repeated opening combat, marked normal interrogation (+500), release, and a successful hostage rescue (+85 captor, +200 talk/full health), then reached the four-enemy room. It later exited 0 after the framebuffer window closed at 9237.64 seconds, as recorded in callback_control.json/log. No probe process remains. This is not mission-completion evidence. Current tested code baseline remains 2605982 (21 tests passing); the next task is the benchmark/ABI feasibility work, not another manual playthrough.

## Repeatable checkpoint benchmark and bounded graphics audit

Implemented isolated hashed save fixtures, scripted checkpoint load/pause, fresh-capture validation and a 180-flip measurement with controlled exit. Two runs reach the paused section-2 entry: median 78.007/78.753 ms, p95 83.721/86.073 ms, mean 12.693/12.568 fps. Both preserve fixture hashes and have no strict faults. These are paused-scene baseline measurements, not a performance improvement or mission acceptance. Three Python evidence tests and all 21 native tests pass. See GRAPHICS_BENCHMARK.md for commands, evidence and limitations.

The repeatable XboxXBERecomp source/config audit identifies five missing mandatory device data bindings, unresolved startup ABI, omitted recorded-buffer fixups and unsupported pushed array draws. The latter two limitations also exist at Tenchu RFD's SDK pin. Full migration is deferred at these concrete gates. An isolated Clang 19 shader-generator prototype builds and compiles three synthetic HLSL vertex shaders successfully; it does not change the game renderer or prove numerical equivalence. Next task: capture raw vertex inputs/constants/programs and CPU-reference outputs for offline GPU differential replay. No manual mission retry was run.

## Offline vertex corpus and CPU/GPU comparison

One bounded isolated checkpoint run, vertex_corpus_01, collects 32 programmable vertices from four programs, with constants, decoded attributes, microcode and CPU outputs. Both offline CPU implementations reproduce the captures bit-for-bit. The unmodified alternative shader generator initially differs on unwritten secondary-color alpha (24/32 records); an explicit adapter default fixes that mismatch. Hardware passes the stated absolute/relative tolerance; WARP is bit-identical. Maximum hardware XY error is 0.000061 pixels, raw-depth error two units. No complete-frame or depth-test equivalence is claimed.

Offline batch experiments reject GPU transform followed by CPU readback: every tested batch size is slower than CPU. With results kept resident, GPU execution is promising (0.691–0.853 ms for twenty 4096-vertex dispatches versus 11.66–20.74 ms CPU), but excludes transfers/drawing and is not a game speedup. Matched compiler experiments show no Clang advantage; no compiler switch is made. Production rendering remains unchanged. Next implementation: optional raw-program batch handoff that retains GPU results through drawing, with CPU fallbacks and full draw/clipping/depth comparison first. Fixed-function capture and whole-frame replay remain outstanding.

22 native tests pass in 17.84 s; four benchmark/record Python tests and four patch-stack tests pass. Reviewed SDK patch count is 26. Offline replay is now one command with source/executable/corpus hashes and a timeout. Commands, evidence and limitations are in GRAPHICS_BENCHMARK.md. No manual combat or repeated playthrough was used.

## GPU-resident drawing with measured checkpoint improvement

Implemented an opt-in programmable draw callback and native vertex/geometry shaders, preserving positive-W/title-near clipping and existing raster/depth/texture state. Indexed input reuse replaces costly expanded vertices; owned compatible draws then share GPU submissions. Guest texture edits and CPU/resident transitions preserve order, and completion callbacks still perform actual synchronization/readback. Fixed-function, fog, context-writing, relative-constant and unsupported cases retain CPU fallback. MSVC links the pinned MIT shader generator using a separate reviewed integer-hash portability patch. HLSL files are now explicit CMake configure dependencies.

The first expanded-input prototype regressed to 11.52 fps and was improved rather than promoted. A same-executable pair measures CPU reference 80.130 ms median / 12.370 fps versus indexed resident 69.712 ms / 14.321 fps. Final owned queuing with all four observed shaders measures 66.495 ms median, 69.679 ms p95 and 15.015 fps (resident_queued_02). Every bounded run completes 180 flips with unchanged save fixtures and no strict faults; screenshots confirm the paused section-2 scene. These are paused workload measurements, not unpaused game speed or mission acceptance. The final build is about 21% above the measured reference but still below the 30-fps gate.

Sixteen synthetic clipping scenarios match coverage and color within one byte. Seven depth modes at three depths verify resident depth is observed by ordinary draws. Tests cover indexed/non-indexed submission, input ownership, guest texture edits, strip/fan order, context/fog fallback and registration reset. All 24 native tests pass in 20.00 s; eight Python checks pass. Offline replay now selects the same RTX 3070 as the game: all 32 captured vertices/four programs pass tolerance, CPU exact. No full-frame equivalence is claimed. See GRAPHICS_BENCHMARK.md for detailed variants, artifact paths, precision limits and build commands.

Resident drawing remains opt-in via PUNISHER_RESIDENT_PROGRAMS=1 / benchmark --resident. Next: complete textured draw fixtures, mixed CPU/GPU depth-equality validation and profiling of remaining texture validation/synchronization costs. No manual combat/playthrough was performed. Reviewed dependency changes: 29 XboxRecomp patches and one XboxXBERecomp portability patch; upstream MIT license retained under third_party/.

## Three-project renderer source review (2026-11-17)

Reviewed pinned OpenShao, DarkwatchDarkerEdition and DefJamFFNY-recomp sources and their relevant SDK paths; findings and source links are in RENDERER_REFERENCE_RESEARCH.md. DefJam is the closest runtime lineage. Both inspected SDK texture paths use sparse large-texture signatures, so their lower validation cost does not establish complete mutation detection. Useful transfers are owned resource snapshots, explicit GPU-written generations, synchronization reason metrics, safe shader-cache invalidation and bounded fixture-based regression. No runtime code, dependency pin or game asset changed; no gameplay run or new performance claim. Next: separate comparison/upload/wait timing, add offline adversarial texture/mixed-depth cases, then prove write coverage before bypassing exact comparisons.

## Texture/wait measurements and mutation gates

Implemented separate texture comparison/decode/upload/snapshot, target validation,
readback copy/Map/copyback and query timings, plus synchronization cause counters.
Offline fixtures now cover localized large-texture edits, same-frame edits, palette
changes, allocation reuse, repeated stages and overlapping target completions.
Added opt-in same-draw identical-stage reuse and batched pending readback copies,
with reference/optimized complete-memory digest comparison. Exact checks across
draws and actual completion semantics remain intact.

One diagnostic and one quiet same-executable pair use the isolated checkpoint,
without manual combat. Profile windows show ~11 ms/frame texture comparison,
~11 ms Map and ~5 ms copyback/snapshot. Quiet reference 14.198 fps versus batched
14.258 fps (0.43%) does not establish a meaningful speedup; options remain off.
All three runs exit 0, preserve fixture hashes and have reviewed expected scene
captures. All 24 native tests and eight Python checks pass before final small
cleanup; final renderer-specific checks cover that cleanup. See GRAPHICS_BENCHMARK.md
for logs, timing scope and the benchmark/final-build distinction. Next: distinguish
semaphore/image-copy completion and prove alias-aware write/read coverage before
larger texture/readback reductions. Dependencies unchanged.

## Alias-aware observed writes and range-based image completion

Implemented validated image-copy source/destination range callbacks and observed
write generations. Known tiled/contiguous aliases invalidate matching targets;
unknown/cross-window ranges remain conservative. An opt-in range-copy path only
reads back overlapping targets, preserving partial destination pixels and leaving
proven-disjoint dirty targets pending until normal completion. Exact texture
checks, semaphore and present semantics remain unchanged. This tracks image-copy
writes, not all arbitrary guest stores.

A new offline test creates real alias mappings and compares the full 64-MiB final
memory digest against full completion. Alias visibility, partial writes, deferred
disjoint targets, range bounds and final completion pass. All 25 native tests pass
in 28.41 s; eight Python checks pass. One bounded diagnostic checkpoint completes
180 intervals without faults or fixture mutation, with reviewed scene identity.
It records 320 image-copy writes but zero dirty readbacks avoided; none occur in
the measured windows. Stopped this experiment without a quiet timing pair. No
playable-performance gain claimed. See GRAPHICS_BENCHMARK.md for artifacts.
Next: establish comprehensive CPU read/write coverage across actual alias domains
before separating semaphore completion from CPU visibility. No dependency edits,
manual gameplay, or repeated playthroughs.

## CPU access tracking proof with actual GPU readback

Added an isolated tools/access_probe fixture, not linked into the game. It tracks
read/write faults across two mapped aliases, obtains current bytes from a separate
renderer-owned view via an owner-thread service, and preserves real GPU completion
while deferring CPU readback. Read-first/write-first, neighboring data, concurrent
consumers, failure-without-stale-exposure and unrelated faults pass. An omitted-alias
negative control demonstrates why partial catalogs are insufficient.

The synthetic 200-epoch GPU sweep reduces readbacks from 200 to 20 at 10% CPU access;
100% access avoids none. This is not a game performance result. All 26 native tests
pass in 28.39 s. No game run or playthrough was needed. Live rollout remains gated
on a complete alias/private-view API, coordinated rearm with all consumers stopped,
and owner-thread request servicing without circular waits. The runtime's public
mapping handle names low RAM, not the contiguous backing needed here. See
CPU_ACCESS_TRACKING.md for source/API evidence, results and an ordered integration
contract. Production semaphore readbacks and texture checks remain intact.

## Deferred renderer integration and measured result (2026-11-17)

Integrated opt-in PUNISHER_DEFERRED_READBACK from checkpoint 7976bcc. A verified
contiguous/tiled alias catalog plus private mapping permits CPU fault-triggered
readback. Both views are revoked before CPU validation/GPU writes; one renderer
mutex serializes immediate-context calls and fault handling. Actual GPU completion
still precedes semaphore release. Nonaligned, unknown, overlapping, host-I/O and
protection-operation ranges remain eager. Delayed faults after target retirement
retry only previously owned pages that are currently RW. Page-watch debugging
disables deferred mode. Exact texture checking is unchanged. The runtime stack
now has 32 reviewed patches, including MmSet/QueryAddressProtect retirement.

A same-executable quiet 180-interval pair measured 14.0055 -> 15.8182 fps (+12.94%),
mean frame time 71.4005 -> 63.2183 ms, p95 81.9618 -> 72.0178 ms. Readback bytes
fell 3,908,111,244 -> 221,184,000 (-94.34%); texture checks stayed about 43.35 GB.
Both runs exited 0, no strict faults, unchanged fixture; fresh scene00009 captures
were reviewed and show the same intended paused Crackhouse section-2 camera/menu.
Evidence: deferred_quiet_reference_01, deferred_quiet_candidate_01 and
private/test_evidence/deferred_quiet_pair_review.json. The measured executable
precedes the final delayed-fault and Mm protection safety additions; no timing
claim is made for those additions. No manual playthroughs.

The full 26 native tests passed before the final audit additions; targeted alias
and renderer equivalence checks validate those additions. Eight Python patch-stack
and benchmark evidence tests pass. Real Windows pipe I/O, pre-creation exclusions,
concurrent aliased readers/writers, partial clears, resize, overlap, delayed and
unrelated faults are exercised offline. See CPU_ACCESS_TRACKING.md for design.

This is useful progress, not playable performance or full visual equivalence.
Keep the option experimental pending unpaused/fidelity coverage. Next work is an
offline check of redundant completion waits and remaining exact texture comparison
cost; do not repeat range-copy/stage-reuse experiments without new evidence.

## Completion reuse after c2585ca

Added a submitted/completed work serial to the deferred renderer. Only a successful
GPU event advances completion; new draws, target/sample uploads, depth clears and
copies invalidate reuse. Polling follows an explicit Flush with DONOTFLUSH flags.
PUNISHER_COMPLETION_REFERENCE retains repeat-event behavior for offline comparison.
Cumulative wait/reuse/time counters and texture traffic by backing domain support
one diagnostic opportunity check, rather than repeated timing pairs.

The offline production-renderer fixture submits 128 changing GPU colors with 16
completion callbacks per color. It checks pixels through alternating CPU aliases.
Reference: 2,048 real waits, 122.996 ms event time, 131.852 ms loop wall time.
Reuse: 128 real waits, 1,920 reused completions, 5.857 ms event time, 15.800 ms loop.
These are synthetic measurements, not game FPS. Both cases are now bounded native
regressions. All 28 native tests pass in 34.60 s; eight Python patch-stack/benchmark
evidence tests pass. Evidence: deferred_completion_offline_01.log and
private/test_evidence/deferred_completion_full_tests.log. A diagnostic checkpoint
will decide whether actual repeated waits justify further work.

Diagnostic opportunity check completed: deferred_completion_profile_01 exited 0,
180 intervals, no strict faults and unchanged fixture. Reviewed scene00019.bmp
shows the expected paused checkpoint. Final counter window: 2,200 new event waits,
80 reused completions (3.51%). This is too small to justify another timing pair;
retain the tested cheap reuse and move on. Diagnostic FPS 15.5157 is not a paired
speedup claim. All measured texture-check bytes belong to contiguous storage;
43,335,394,560 bytes were compared during the measurement. The next experiment is
alias-complete texture write tracking with target/host-I/O exclusions and offline
mutation checks, not broader unsound snapshot reuse.

## Alias-complete texture write tracking (after ab242de)

Added a separate opt-in PUNISHER_TEXTURE_WRITE_TRACKING path (benchmark flag
--texture-write-tracking also enables deferred readback). Texture and palette
pages are readonly in BOTH verified contiguous aliases before their initial exact
comparison. Read access remains normal. A CPU write fault opens both views under
the renderer lock and invalidates cached validation globally. The next sample
rearms both views before comparing again. A cached texture can skip byte comparison
only while all required pages remain guarded and its validation epoch matches.
This deliberately starts with coarse invalidation; it never infers cleanliness
from only a descriptor or observed image-copy operation.

Render-target pages and all host-I/O/protection exclusions are permanently removed
from texture tracking. Creating/resizing a target retires overlapping readonly
pages before GPU ownership, and private GPU copyback cannot silently modify a
tracked texture page. Existing guest/debugger protection is preserved. Shutdown
restores readonly pages while mappings are still valid. Unknown aliases and missing
catalogs fall back to exact comparisons.

The real-renderer resource_alias fixture now compares eager, ranged, deferred and
texture-tracked complete 64-MiB memory digests. It checks immutable reuse, a texture
crossing two pages, stores through both aliases, neighboring stores on shared pages,
concurrent neighboring writes during rearm, palette edits, queued mutations, host
retirement and reuse as a render target. The initial mutation fixture passes with
digest 61C8C2D774399FE9. Full validation and one diagnostic opportunity measurement
are required before claiming game benefit; the option remains experimental.

Texture-watch diagnostic texture_watch_profile_01 completed 180 intervals, exit 0,
unchanged fixture, no strict faults, and reviewed expected scene00019.bmp. It
skipped ZERO comparison bytes and observed zero write faults; full comparison
traffic remained 43,350,140,160 bytes. The current conservative coverage admits no
useful real texture reuse. Do not claim a gain or spend a quiet timing pair on it.
Keep this experimental fixture/foundation only; exclusion attribution would be
needed before revisiting it. Final full native suite: 28/28 in 37.94 s, evidence
texture_watch_full_tests.log; benchmark Python evidence checks: 4/4.

Next inspection shifts to non-resident draw work. Existing GPU TRANSFORM counters
attribute about 468 ms per five-second reporting window to fixed-function CPU
transforms (roughly six ms/frame), so a bounded offline skinning microbenchmark is
justified before considering a larger GPU fixed-function replacement. Draw-request
counts are not equivalent to GPU submissions or transformed vertex counts.

## Reference-project tools adopted (2026-11-17, after ad2d92e)
Researched primary OpenShao, Darkwatch, Def Jam and Tenchu Z build/diagnostic
sources; detailed links and applicability are in RENDERER_REFERENCE_RESEARCH.md.
Removed forced /Od from non-Debug gameplay builds; /O2 /Ob2 now defaults on,
with PUNISHER_OPTIMIZE_GUEST=OFF retaining the reference. Built all 114 generated
units successfully (optimized_guest_build_01.log). Preserved the old executable.

Quiet pair optimized_build_reference_01 / optimized_build_candidate_01 completed
180 intervals each, exit 0, unchanged fixtures, no strict faults. Fresh scene00010
captures were viewed: same paused Crackhouse location, menu, score 2276 and eight
rounds; slight character pose difference, not pixel equivalence. Throughput was
16.27689 -> 16.33830 fps (+0.38%, no established FPS benefit). Game-thread CPU
6125 -> 4203.125 ms (-31.38%); process CPU 19906.25 -> 18000 ms (-9.58%).
Retain optimized build for CPU headroom, not a claim of playable performance.

Added repeatable scripts/analyze_sdk_abi.py and tools/ghidra/ExportAbiEvidence.java.
Executed pinned SDK XBE-to-PE converter (12,734 exports), then Ghidra headless;
20 ABI evidence exports saved privately. Seven caller/callee-reviewed mappings
are metadata in config/xbe_sdk_abi_review.json, not production HLE overrides.
Direct3D_CreateDevice retains only three inputs from its public six-argument API;
SDK adaptation and 13 remaining ABI mappings/data bindings still block migration.
Python benchmark checks 4/4 pass; both modified scripts compile. Earlier native
28/28 suite remains applicable to unchanged renderer/runtime code.
Next: finish ABI/data-binding evidence and a bounded HLE adapter probe before
choosing the alternative API renderer; keep the current executable as baseline.

## Reviewed SDK bindings and SIMD skinning (2026-11-17, after fd9413d)
Completed all 20 scanner ABI entries with callee/caller evidence, including the
SetShaderConstantMode tail caller. Corrected scanner IsBusy at 0x323070 to
BlockUntilNotBusy: the original code waits, so substituting a query was unsafe.
Added a reviewed SDK patch for eliminated LTCG arguments: unused slots consume
no register/stack and trap if the host reads them. CreateDevice has three such
slots, SetRenderTargetFast one. Recovered all eight required graphics globals,
plus default-state init 0x325500 and FVF object 0x32BF80. Ghidra confirmed default
init/device init in private/analysis/ghidra_graphics_bindings/evidence.

scripts/prepare_sdk_bindings.py --generate creates a private overlay and generated
probe without changing scanner output. Generation succeeds with --xdk; all 20
maps and the actual SDK D3D8 source compile. sdk_abi_probe passes register delivery,
stack cleanup, reverse calls and eliminated-slot traps. Static reviewed audit now
has zero unresolved ABI maps, zero missing CreateDevice globals and default/FVF
bindings. This is not a linked alternative renderer or validated game boot.
See SDK_BINDINGS.md for commands, source limits and remaining pushbuffer gates.

Moved on to a measured existing-runtime cost: SIMD across skinning output rows,
retaining multiply/add order and scalar fallback. The bounded offline probe's
8192 seven-mode position/normal cases match bitwise. Six alternating rounds show
1.13-1.58x speedup in the integrated helper; this is not a game-FPS result. Added
8192 wider finite-mantissa/exponent comparisons to the regression fixture.
Rebuilt the port and all native fixtures: 28/28 pass in 37.52 s. SDK ABI test passes;
benchmark and patch-stack Python checks 8/8. Evidence: skinning_full_tests.log,
skinning_probe_integrated.log, sdk_abi_probe_tests.log, sdk_binding_build.log.

One diagnostic checkpoint skinning_simd_profile_01 completes 180 intervals, exit 0,
unchanged fixture, no strict faults. Fresh scene00019.bmp reviewed: expected paused
Crackhouse, score 2276/ammo 008, no observed new geometry issue. Diagnostic 16.5036 fps,
mean 60.5928 ms is not a paired FPS gain. Fixed transform counters ~407-410 ms per
reporting window remain diagnostic only. Old executable preserved privately at
pre_skinning_simd_reference. No manual playthrough or quiet timing pair used.
Next SDK gate: recorded-command replay/adapter for vertex arrays, control flow and
fixups; do not switch the working runtime or repeat boots with known unsupported
commands. Playable performance and unpaused broader fidelity remain open.

## Line primitives: shadow-edge streaks fixed (2026-11-29)

Playtest report: coloured streaks and yellow patches on the floor near characters,
with or without the upload ring and swizzled tracking (so not from those defaults).
Bisecting widescreen, the fixed-function batches and decode/fog/merge/raw-program
did not remove them. A frame trace (Chop Shop) shows the game's projected shadows:
each frame it draws character silhouettes into 256x256 swizzled R5G6B5 targets
(0x03410000...), then subtracts them from the floor (blend SRC_ALPHA/ONE, reverse
subtract) with clamped lookups. Before the silhouettes it draws a fan plus four
LINE_STRIPs along the target border. The executor dropped every line primitive
("points and lines: not yet", and the n<3 early return), and the fan's 0.53125
pixel offset misses row 0 and column 0, so those texels kept stale bytes and the
clamped lookup stretched them across the floor.

New framework patch `...-draw-lines.patch`: LINES, LINE_STRIP and LINE_LOOP are drawn
as quads one pixel across the minor axis (CPU transform path, culling off for the
line). `RECOMP_DRAW_LINES=0` is the rollback. New renderer diagnostic
`PUNISHER_TARGET_DUMP=<prefix>` + `PUNISHER_TARGET_DUMP_TRIGGER=<file>` (needs
`PUNISHER_SUBMIT_THREAD` off) dumps each directly sampled render target once.

Evidence (private/test_evidence/fl_td_01, fl_td_02): edge texels that were not
black per target, top/left/bottom/right, before 168/79/0/1 ... 188/80/1/1, after
0/0/0/0 on every target. ctest 107/107, launcher tests 35/35, f1_menu_check,
runtime_check_default and widescreen_check pass (fl_checks_01). The user confirmed
in play (2026-11-29) that the streaks are gone.
