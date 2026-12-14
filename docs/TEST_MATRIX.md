# Test matrix — 2026-11-18
2026-12-14 voice filters and 32:9 labels: Windows ctest 110/110 (audio_apu_vp with console-measured taps, dry sends and resampler weights; audio_hrtf_exact; recomp_settings); before/after captures tin_* and hw_* (surround and stereo), 0 faults; action camera at 32:9 against 16:9 in four interactions (cam_32); F1 Graphics page at 32:9, started and switched live (fix3). Linux (WSL) at 3336024: regenerated, built, ctest 41/41, live run at 32:9 with surround reached gameplay, 0 faults.
2026-12-12 ultrawide view and 5.1: Windows ctest 110/110 (new ultrawide_math); launcher, parity and RecompLauncher tests pass; live at 32:9 and 21:9 (menus, pause, Recomp Options, Crackhouse gameplay; ultrawide_04), six-channel capture with the camera turning (surround_03, surround_04), options page (surround_05). Linux (WSL) with regenerated code: ctest 41/41; live at 32:9 with --surround to Crackhouse gameplay and pause, SDL two-channel mixdown, 0 faults. Mix functions checked numerically: downmix levels and clipping, LFE -6 dB at 120 Hz. Restore Default Settings and the return to Game Settings checked (surround_06).
2026-11-30 Linux fresh clone of 4d90839: setup_from_iso.py end to end OK; 116 generated files identical to Windows (LF); ctest 38/38 except a load-only occlusion flake (dxvk renderer --resident line 549, 3/32 without and 4/32 with the upload ring under 8-way parallel lavapipe; Windows 0/24); manual scan guard test passes.
2026-11-30 Linux GPU presenter: run with presenter + F1 menu by pad, 0 faults, 5036 hand-offs (linux_gpu_present_01); render scale 2 frame 1280x960 (linux_render_scale_01); Linux ctest 38/38; Windows ctest 107/107, pad_menu/runtime/widescreen checks pass, Chop Shop 13.29 ms; launcher parity incl. presentation.
2026-11-30 Linux default renderer: launcher parity test passes (Windows vs Linux settings identical outside platform-only keys); Linux missions 1/2/4/8 with the full renderer, 0 faults (linux_levels_01); launcher-settings run reaches gameplay (warm cache); launcher tests 37/37 + Linux launcher 2/2.
2026-11-30 Linux full renderer config: ctest -R dxvk_ 32/32 (lavapipe); game run with all Windows renderer settings except GPU present reaches gameplay, 0 faults (linux_dxvk_06); Windows ctest 107/107, runtime_check_default pass, Chop Shop 13.53 ms.
2026-11-30 Linux D3D11 on DXVK: ctest -R dxvk_renderer 20/20 (lavapipe); game runs d3d11 renderer-only (linux_dxvk_01) and with GPU features (linux_dxvk_04) reach gameplay, 0 faults; Windows after the shared-source changes: ctest 107/107, runtime_check_default and pad_menu_check pass.
2026-11-30 Linux parity (shared host core, launcher defaults): Linux GL gameplay run with launcher settings + decode verify 200 s, 0 faults, 16:9 (linux_parity_02); Linux ctest 6/6, test_play_native_linux 2/2; Windows pad_menu_check, f1_menu_check, runtime_check_default, widescreen_check pass, ctest 107/107, Chop Shop 14.66 ms 0 faults (pwin_01).
2026-11-29 Linux menu parity: fresh WSL clone setup_from_iso.py OK; Linux ctest 6/6 (linux_controller 24/24 incl. menu reader and filter); live Linux pad menu run 0 faults (linux_pad_menu_01); Windows pad_menu_check, f1_menu_check, runtime_check_default, widescreen_check pass; ctest 107/107; launcher 37/37; unlock-all and fixup throttle still active on Windows (unl_04).
2026-11-29 controller F1 menu: pad_menu_check PASS (pad_menu_02/pad: open, toggle, back, sections, close by pad; byte 0->1); f1_menu_check, runtime_check_default, widescreen_check pass; ctest 107/107; launcher tests 37/37; saved render_scale=3 picked up by --check.
2026-11-29 pixel-shader specialisation default: self-test 216 states bit-identical (7,077,888 px), mutate control 156 detected (ps_spec_01); psspec_ab_01 FAIL (median 0.977 > 0.97); psspec_ab_02 PASS (Chop Shop 0.721, others median 0.988, p95 median 0.983); 16-mission run clean; f1_menu_check, runtime_check_default, widescreen_check pass; ctest 107/107; launcher tests 36/36; shots and light-shaft room match.
2026-11-29 swizzled tracking default: swz_ab_01 four-mission AB/BA PASS (median 0.903, 4/4, p95 0.927); f1_menu_check, runtime_check_default, widescreen_check pass with the new defaults; ctest 107/107 (same renderer source); launcher tests 35/35; on/off shots match (levels_01/sw_sheet.png, swb_hit_cmp.png, lightshaft_01/ls_grid.png).
2026-11-29 upload ring default: ring_ab_01 four-mission AB/BA PASS (median 0.943, 4/4); ctest 107/107; f1_menu_check, runtime_check_default, widescreen_check pass; launcher tests 35/35; ring vs reference shots match (vs_sheet_14, vs_sheet_8).
2026-11-27 decode level 2 (exe 71e14e12): ctest 107/107, and 107/107 verify; in-game verify level 2 clean; active AB/BA PASS -6.1%; checkpoint -0.46% (neutral, no regression); f1/runtime_default/widescreen PASS; launcher tests 31/31; benchmark tests 21/21 (decode_hot_paths_03).
2026-11-27 decode fast + shader cache (exe 21b3bf72): ctest 107/107, and 107/107 with PUNISHER_DECODE_VERIFY=1; in-game verify run clean (decode_verify_active_01); shader cache verify 8/8 byte-identical (sc_verify); launcher tests 30/30; benchmark tests 21/21; AB/BA active -2.1% and checkpoint -10.0%, all gates PASS (decode_hot_paths_02); f1_menu_check, runtime_check_default and widescreen_check PASS with both defaults on.
2026-11-27 guest vsync off (exe 6e1c1a47): ctest 107/107 (frame_sync test); active AB/BA 19.35 -> 17.56 ms and checkpoint AB/BA 14.04 -> 13.22 ms, both favouring it in every pair (guest_vsync_01); sustained 12,762 frames clean at 106 fps; widescreen_check, f1_menu_check, runtime_check_default and the cheat probe PASS.
2026-11-27 guard cache (exe df833e23): ctest 106/106 (texture suite with the cache off too); AB/BA walk 14.03/14.31/14.38 vs cache 13.83/13.93/13.94 ms mean, gate PASS (guard_cache_01/gc_ab_result.json); f1_menu_check and runtime_check_default PASS.
2026-11-27 precise I/O epoch (exe 3461e7fc): ctest 105/105 (texture suite in both modes); AB/BA ref 14.45/14.55/15.21 vs precise 14.07/14.06/14.31 ms mean, gate PASS (io_epoch_01/io_ab_result.json); f1_menu_check and runtime_check_default PASS.
2026-11-27 live widescreen toggle (exe 4c9f6988): widescreen_check PASS 8/8 (widescreen_toggle_check_01); ctest 104/104; f1_menu_check PASS.
2026-11-27 sustained stability with all new defaults (exe 9c6c8e9f; submit thread, packet pool, release publisher, async releases and fence, GPU hand-off, widescreen): --sustained-workload 6,696 frames over 120 s of repeated look/move/fire, exit 0, no faults, workload complete, 55.8 fps (p95 22.2 ms), max release delay 16 ms, 27,611 hand-offs with 0 declined (sustained_defaults_01). Captures reviewed.
2026-11-27 pool + publisher (exe 93e27203): ctest 104/104; replay identical; AB/BA no-pool 15.98/16.10/16.02 vs pool 14.30/14.52/14.45 ms mean, max delay 16 ms everywhere, gate PASS (publisher_01/pub_ab_result.json); f1_menu_check and runtime_check_default PASS; active 900 frames 51.7 fps clean.
2026-11-27 submit thread (exe 9827fdbd): ctest 104/104 (4 new threaded+delay suites); deferred suites pass at a 500 us delay with leases; replay byte-identical HEAD/inline/thread/thread+delay; quiet AB/BA single 19.73/19.50/19.70 vs thread 16.43/16.07/16.76 ms mean, gate PASS (submit_thread_01/st_ab_result.json); f1_menu_check and runtime_check_default PASS; active 900 frames clean, 45.6 fps.
2026-11-27 cheats (exe 9b2632ac): ctest 100/100 (new cheats test); cheat_probe active runs: invulnerable bit 0x4 set only with the cheat (0x38001C vs 0x380018), slaughter/env bytes 1 vs 0, both clean; f1_menu_check PASS with the Cheats section.
2026-11-27 render scale (exe 693d6142): ctest 99/99 at scale 1; renderer suites at PUNISHER_RENDER_SCALE=2: 28/29 (renderer_fixed_submission exact-oracle edge differences expected); scale-3 runs clean, frame dump 1920x1440 reviewed; cost AB/BA scale 2 +4.4% (rs_ab_result.json); f1_menu_check and runtime_check_default PASS on the default path.
2026-11-27 GPU present (exe 9938c8a0): ctest 99/99; unittest 49/49; quiet AB/BA D3D11 CPU copy 18.46/18.40/18.69 vs hand-off 17.46/17.36/17.69 ms mean, gate PASS (gpu_present_01/gp_ab_result.json); f1_menu_check PASS (41,617 hand-offs, 0 declined); runtime_check_default PASS; window capture correct.
2026-11-27 widescreen (exe a26250cd): ctest 99/99 (new widescreen_hook); unittest 47/47; widescreen_check_01 clean 55.1 fps with an anamorphic guest frame; window capture 853x480 correct proportions; f1_menu_check PASS (widescreen_f1_menu_01); runtime_check_default PASS (widescreen_runtime_default_01); EEPROM-flag variant hung (ws_flag_only_01, rejected). Linux build not yet run.
2026-11-27 deferred fence (exe c2571147): ctest 98/98; unittest 45/45; replay presents identical vs stage-1 HEAD; f1_menu_check PASS (async_fence_f1_menu_01); runtime_check_default PASS (async_fence_runtime_default_01); quiet AB/BA ref 18.69/18.70/19.16 vs fence 18.37/18.45/18.38 ms mean, gate PASS (async_fence_01/fence_ab_result.json); active 900-frame run clean 42.2 fps vs sync reference 40.2 fps.
2026-11-27 async semaphore releases (exe 6c1c4439): ctest build/native 98/98 (new renderer_async_releases); launcher/benchmark/patch-stack unittest 45/45; replay title/crackhouse/profiles presents and crackhouse --hash identical HEAD vs working renderer, option unset/deferred/async (async_semaphore_01/replay.json); f1_menu_check PASS (async_f1_menu_01); runtime_check_default PASS (async_runtime_default_01); quiet AB/BA 600 frames sync 19.90/19.87/20.16 ms vs async 18.72/18.93/18.99 ms mean, p95 23.18/23.16/23.39 vs 22.93/22.47/22.65, gate PASS (async_semaphore_01/async_ab_result.json).
2026-11-27 single build, quiet machine (WSL idle), 600-frame --normal-engine --raw-program, order old/new/new/old/new/new: old playable 5b57dbd1 at 50.2/49.2 fps (mean 19.9/20.3 ms, p95 23.3/23.6); new single 40ff5322 at 48.4/49.6/49.7/49.7 fps (mean 20.1-20.7, p95 23.1-24.5). Equal within run noise; all six completed with gameplay at 46.5-48 fps from level start. Evidence private/test_evidence/quiet_ab_*.
2026-11-26 Linux fresh clone: setup_from_iso.py (Python 3.14 venv, capstone 5.0.7) PASS end to end, exe a7b6be20..., overlay accepted by the PATCHED_TABLES_VPP check, GP-JIT built; generated files 116/116 identical to Windows after CRLF->LF (tree_sha256_lf 80a11bf9...); launcher --fresh 50 s: GL, xemu-jit-0.1.3, colour applied, tables.vpp redirected, 0 fault lines. GP-JIT Crackhouse run: audio RMS 313, 4.0-4.2 fps. Evidence linux_parity_01/fresh_clone and runs/crack_o2_jit.
2026-11-26 Linux parity: ctest build/linux 6/6 (env_kill_color, asset_overlay POSIX, vpp_pack, dsp_conditional, audio_gp_transport, linux_controller 15/15 virtual pad); Windows parity_check build of touched targets + asset_overlay 11/11, env_kill_color, GP transport 53/53; Python test_patch_stack 4, test_play_launcher 18, vpp_pack 47, gp_backend_staging 4. Live Linux: F1 open/U/close captured; launcher run applies colour + overlay redirect; Crackhouse with GP audio (signal RMS 386) 3.5–3.9 fps, without 4.8–5.1. Not run: Linux fresh-clone setup (capstone), Linux GP-JIT, physical pads, SteamOS. Evidence private/test_evidence/linux_parity_01.
2026-11-26 two-stage submit: tools/two_stage_submit/tests ctest 31/31 (28 mode runs + 2 WILL_FAIL negative controls + 1 inline control). Corpus replay title/crackhouse presents identical across base x2/inline/depth1/thread/delayed; crackhouse per-draw hashes identical base/inline/thread (two_stage_replay_01/replay.json). Quiet 600-frame AB/BA c1-c4 clean, but the gate fails (comparison_c.json). Paused in-game capture identity is not deterministic (inline vs inline differ). Launcher --check passes in both modes.
2026-11-26 F1 menu: f1_menu_check passed (hint, open, U toggle logged and byte 0->1, close, no faults, fixture unchanged), private/test_evidence/f1_menu_01/run4. Mouse interaction and the Linux menu are not tested.
2026-11-26 Linux GL back end: backend_replay GL vs D3D11 (RTX 3070 both) title 95/95 exact, Profiles 1,113/1,113 exact (--hash), Crackhouse 20,899 per-draw surfaces: 1,180 exact, 20,887 within 2/255, 12 one-pixel 9/255; decodes 0 misses. Live GL runs, 0 fault lines: title, Profiles/New Profile (pad-script Start), War Zone, Crackhouse gameplay (fixture copy). FPS GL/software: title 66–92/5.8–11, gameplay 3.9–5.6/0.2–0.4. WSLg only; no SteamOS hardware; gamepad untested. Evidence private/test_evidence/linux_gl_backend_01.
2026-11-26 uncensored default: runtime_check_default 9/9 (default colour + overlay; --retail B&W + retail tables; bare exe uncensored; overlay has punch/face decals and rail blood; no faults; fixture unchanged). env_kill_color/asset_overlay CTests, overlay ISO-only audit and vpp_pack 47/47 pass. Kill scenes not watched.
2026-11-26 Linux input/audio: xdotool Enter at title -> Profiles/New Profile (linux_input_01 captures); 70 s RDPSink recording has signal (peaks 32768 in movies). Gamepad, audio fidelity and gameplay untested.
2026-11-26 setup/Linux: fresh-clone setup_from_iso PASS (generated tree efa2a912… identical, overlay e6ed4a06…, clone exe 0c230659…); clone play_native --fresh, 90 s: logo, title, attract gameplay, 0 fault lines (private/test_evidence/setup_fresh_clone_01). Linux punisher_linux 27017e24…, 150 s windowed: THQ logo, title, logo movie, 0 fault lines, about 7–11 game fps (private/test_evidence/linux_native_boot_01). Linux input, audio, gameplay and SteamOS untested.
2026-11-26 ISO-only: test_overlay_iso_only.py PASS (only file opened besides code: the ISO; output e6ed4a06 identical to the earlier overlay); port --crosscheck still matches the gore patch; test_play_launcher 18/18 including the new empty-profile test; fresh_boot_check 150 s from an empty save dir: title, attract gameplay, 0 fault lines, the game wrote its own Cache/UDATA files.
2026-11-26 uncensor gore tables: CTest asset_overlay 9/9 and env_kill_color pass; tests/test_vpp_pack.py 47/47; identity repack is byte-exact for tables/mini/misc/legals.vpp. Candidate c6c9bbbb runtime_check_overlay 60 s/mode: overlay redirect logged, colour byte 0 in 6/6 samples, retail byte 1 in 6/6 with no redirect, missing and wrong-size overlays exit 92, 52 tables.vpp opens per run, no fault lines, fixture unchanged. Kill-scene blood not tested.
2026-11-26 uncensor env-kill colour: CTest env_kill_color pass (also standalone /W4 /WX). Candidate 80a13af4 runtime_check 45 s/mode on cloned fixture: colour byte 0 in 5/5 live samples, retail byte 1 in all samples, invalid value exits 91, no fault lines, fixture unchanged (7/7). Candidate 01 retail gates failed from log interleaving only (superseded). Visual kill-scene colour NOT verified. Normal 9070 and protected files unchanged. Evidence uncensor_env_kill_color_02/runtime/report.json.


2026-11-19 hold handoff: No new runtime/gameplay tests. Verified ZIP CRCs and SHA-256 of every archived member for the latest playable package and unfinished work; all six protected original hashes still match. Existing qualification remains unchanged. See private/holds/2026-11-19/manifest.json and PROJECT_ON_HOLD.md.

2026-11-19: Clock conversion:3/3 extracted actual-helper CTests,6,000,000 equality cases, two fallback frequencies; repeated after patch60 integration. Native:four quiet600-frame runs plus900-frame24-input movement/fire smoke, all clean/fixture unchanged; five comparison/smoke scenes reviewed. Controller package and renderer/executor/header/presenter source hashes equal0237; six protected unfinished hashes and normal9070 verified unchanged. No fresh full95-test-suite or physical-controller retest claim. Evidence clock_conversion_native_01/qualification.json; see STABLE60_2026-11-19.md.

2026-11-19: User confirmed237ef36e gameplay/controller working and delegated mission testing to themselves; engineering resumed for frame pacing. Verified full working-build ZIP backup under frame_pacing_01. Found GDI Sleep(16) window cadence; plain D3D toggle regressed native mean26.82->34.85ms and was REJECTED. Implemented new-frame notifications/coalesced owned snapshots, retaining PVIDEO changes and repaint polling. Replay600 produced/600 presented, zero measured skips; ready-to-submit p9518.054->0.110ms (host timing, not scanout/GPU).20 ownership/overlay checks and17 launcher tests pass. New0237c49f native600-frame run clean/fixture unchanged/reviewed scene: mean27.403ms,p9531.836ms versus working26.821/30.323; +2.17/+4.99%, within declared5% guard but p95 narrowly, no FPS gain claim. Qualified source patch59 applied; normal9070 remains untouched/GDI. User play launcher private/test_evidence/frame_pacing_event_01/play_candidate.py uses existing saves; --gdi-present rollback. User smoothness feedback pending. See FRAME_PACING.md and frame_pacing_event_01/qualification.json.

2026-11-19: Added optional SDL2 controller backend feeding the existing Windows XInput-shaped adapter, with native XInput fallback. Exact connected Bluetooth device recognized as 8BitDo Ultimate 2 using pinned SDL2 2.32.10 and vendored mapping database. Worker owns pumping/hotplug; stable ports, bounded snapshots, supported rumble only, joined cleanup. 76 virtual checks and106 actual Xbox USB-chain checks pass; missing/disabled fallback checks pass;5 existing input CTests and15 launcher tests pass. Controller candidate237ef36e launched successfully on existing raw_candidate_1097 saves; game log confirms port1 8BitDo. Physical sample was at rest; user gameplay confirmation still pending, no rumble available through this mapping. Normal9070 and protected unfinished files unchanged. No new FPS or full-suite claim. See docs/CONTROLLERS.md and private/test_evidence/controller_sdl_01/qualification.json.

2026-11-19 handoff: Raw-program native candidate10972fe4 completed quiet same-executable600-frame AB/BA comparisons: mean29.294631->26.886665ms and29.460580->26.537572ms; p9533.766745->30.339325ms and35.375320->31.100735ms. Both gates pass, clean exits and unchanged fixtures; four gameplay scenes reviewed. This is short-checkpoint evidence (~37-38FPS), not sustained60FPS. Full candidate suite, comparison to normal9070 and active-input qualification remain pending; normal binary not promoted. See docs/HANDOFF_2026-11-19.md.

2026-11-19: Added isolated actual-executor raw snapshot producer with exact compact/mask7/physical float3-color-float2 admission and original generic fallback. Index map/triangle expansion unchanged; position/color/UV copies retain per-attribute bounds/defaults and order, no retained guest data. Final3/3 CTests11.73s, matching reference/candidate corpus hashes over16009 callbacks (210 raw), full21844-vertex strips/fans/collisions/unaligned overlap and rejected raw handoff observed software fallback. 65753 guarded physical/alias/overflow/special-float comparisons pass; copied ABI matches renderer fixture. No new GPU special-value fidelity claim. Next isolated native candidate connecting both qualified fixtures, receipt/admission/visual checks, then complete same-executable mean/p95 comparison before any integration. Original synthetic speed gate remains failed, not relabeled. 9070/unfinished preserved, no game run/production change;60FPS/campaign still open. Evidence raw_program_executor_01/qualification.json; tools/raw_program_batch.

2026-11-19: Raw batch affinity control256 sequences passes outputs;14 waits>5ms in initial unpinned block, none in later pinned/pinned/unpinned blocks. Pinning not sole cause; no polling fix or repeated unchanged timing. Built copied actual-renderer raw ABI/28-byte indexed input path with separate shader/layout cache keys and immediate ownership. Final6/6 tests22.46s, including exact mixed-layout flush counts, physical/tiled mutation, host I/O, CPU readback, program/target/geometry changes, completion and existing renderer gates. Wrong-index control produces4 pixel failures. Original synthetic performance gate remains failed: this prototype is correctness/applicability work, not performance acceptance. Next implement isolated actual-executor raw snapshot eligibility/bounds/read-order/index/fallback tests, then require complete native measurement before integration. No production/native change or game capture;9070 and six unfinished hashes unchanged. Evidence raw_program_renderer_01/qualification.json and raw_batch_affinity_01;60FPS/campaign remain unverified.

2026-11-19: Implemented isolated raw snapshots within four-state programmable batches (tools/raw_program_batch), retaining actual shader/decoder corpus and immediate ownership. First qualification caught unequal logical buffer capacities; corrected02 uses identical31 draws/sequence.5,632,032 output components plus source/constants mutation and wrong-state controls pass. Complete wall gate FAILS2/4; all four CPU-cycle comparisons improve, no native trial/integration. Separate GPU diagnostic raw0.496-0.509ms versus decoded0.737-0.754ms does not reproduce long waits. Query-free phase diagnostic reproduces completion94.14/112.25ms per8 sequences on both arms versus4.63-8.23ms later; raw submission11.41-13.29ms versus24.48-30.88ms. Do not add nested/independent timings or call this an FPS gain/GPU regression. Next root-cause question: first-CPU fixture affinity/completion polling versus driver/GPU queue latency; bounded scheduling control before further path changes. 9070 executable and six unfinished hashes unchanged. Evidence raw_program_batch_diagnostic_01/report.json; no game run/production tests or campaign/60FPS claim.

2026-11-19: Current9070 normal-engine120-frame dual-thread/GPU profile clean, fixture unchanged, scene00003 reviewed. GraphicsCPU3468.75ms/game1031.25ms overlap3690.5855ms frame wall.441 wall stacks: fixed99, programmable98, completion77, command75; not additive CPU budgets.262 GPU draw intervals total2.876224ms within30.731264ms envelope; gaps are not proven idle. Initial profile01 omitted register spans and is explicitly non-normal, not a comparison. Added --normal-engine preset; corrected02 runtime settings match launcher, 21 harness/15 launcher tests pass. Current executable and six unfinished hashes unchanged; no performance integration. Next bounded architecture experiment should cover combined raw vertex ownership/decoding/transform/submission cost and whole-strip validity, not another skinning-only optimization or threshold/batch-limit sweep. Retained raw fixed fixture has exact w/validity across2688 cases per flip mode, but does not qualify a live GPU batch path. Evidence private/test_evidence/pfb_service_graphics_profile_02/review.json.60FPS/campaign remain open.

2026-11-19: Integrated9070dff1:95/95 CTests163.87s with PUNISHER_PFB_SERVICE=1;9/9 exact-source fixtures0.40s;4 service receipt/report,15 launcher,18 harness tests. Default service and --serial-pfb launcher checks pass.900 active frames deliver24 commands, clean/fixture unchanged, reviewed scene00003/00007; joined service142763 clears/8596 expirations cumulative. Native normal comparison clean/reviewed, mean31.919799->28.896807,p9541.372705->33.064260ms, one pair only. Initial patch CRLF rejection and isolated fixture link errors retained; fixed without relaxed checks. Initial active storage preflight rejected before launch, then verified archival freed space. Qualification pfb_service_integration_01.

2026-11-19: e9ca revised120frame admission clean/unchanged fixture/reviewed2276/008, service106494 clears and joined shutdown. Four quiet600frame AB/BA runs clean, fixtures unchanged, all scenes reviewed. Both mean/p95 gates pass; processCPU41625->33046.875 and42796.875->33390.625ms. Counts128179/128057 enabled clears include loading; disabled runs no service report. No concurrent GPU/compile/profiling. Existing9 fixture passes remain separate; full candidate native suite/active workload/normal comparison pending. Evidence pfb_service_native_03/acceptance.json.

2026-11-19: Final9/9 publication/guest/gate/worker/exact-native-scanner tests pass0.44s;16 worker lifecycle tests use explicit expiration events. da5 native120frame clean/unchanged fixture/reviewed live scene; no matched speed result and missing atexit report. e9ca revised build restores exact normal sources/binary/PDB/receipt, scanner identical to tested da5; runtime qualification pending. Runner now fails missing/zero acknowledgment admission. Initial prepare ambiguous anchor failure retained before any source mutation.

2026-11-19: PFB service gate:64 real-thread admitted-clear/close interleavings, atomic unrelated-bit preservation, closed pending-request preservation, and actual flip stall/poll/release pass. Final6/6 CTests0.16s. No GPU/native performance claim. Current normal/source/unfinished hashes preserved; pfb_service_gate_01/qualification.json.

2026-11-19: Added actual-guest handshake test: eight scenarios/zero failures, total5/5 CTests0.10s. Executes unchanged wait/GET/distance/fence-list functions with synthetic flush/kernel boundaries. Covers future event, delayed patch/restoration, packet lag, exact recheck threshold+oneDWORD, excessive-stale negative, off-ring cursor fallback and short-list lookup. Bounds runaway accesses/time; no real GPU/event or FPS claim. Evidence pfb_handshake_01/qualification.json.

2026-11-19: PFB publication:4/4 isolated CTests pass0.07s, reference304768/candidate307008 checks, zero failures. Existing SDK walker regressions pass both variants; partial PUT/max packet/future patch/ring distances/multi-packet and delayed-write negative controls exercised. Actual peer reset during submit preserved0/64 reference versus64/64 CAS, candidate resumes replacement ring. Passing reference intentionally expects reset loss. Initial duplicate-stub LNK2005 fixed in generated wrapper. Not GPU/native performance or full handshake qualification. Evidence pfb_publication_01.

2026-11-19: Added external read-only all-thread CPU census; busy/idle/exited-worker fixture and missing/reused-identity controls pass, exact2015.625ms CPU reconciliation. One unchanged3cfd120-frame diagnostic clean/fixture unchanged/live scene00004 reviewed. External3799.9833ms window accounts8593.75ms process CPU exactly: graphics3328.125, initial/game2437.5, APU1156.25, NVIDIAworker1125, presentation328.125, USB171.875, timer31.25, XAudio15.625ms. No errors/missing endpoint identities. HelperprocessCPU62.5ms/maxcollection4.3071ms; external window differs from internal3577.909ms and is not quietFPS. Start symbols identify thread owners, not hot instructions or tail causes; overlapping CPU totals must not be added to frame wall. Audio/driver account~81% of prior two-thread residual here, not proven decoder-tail cause. No runtime optimization, audio bypass or old-candidate retry. Next architectural audit: PFB publication/GET mutation/resource ownership versus genuine completion using retained xemu/Ghidra and actual walker fixtures before any ack change. Source/working3cfd/six unfinished hashes unchanged. Evidence thread_census_native_01/qualification.json and tools/thread_census.

2026-11-19: Native batch decoder82c260c5 builds/restores normal3cfd exactly.120-frame audit clean/fixture unchanged/live scene reviewed; cumulative512481 batches/114177097 vertices include loading. First quiet600-frame same-exe pair mean29.852952->28.690156ms improves3.90%, p9534.51058->35.59493 worsens3.14%; gate FAILS. Both clean/fixture unchanged/live2276/008 scenes reviewed. No reverse pair, baseline comparison, integration or unchanged retry. Retained all-row analysis: candidate block3 p9540.724ms; gfx CPU-625ms/game-484.375ms while other-thread residual+1062.5ms. Residual is not causal attribution; current two-thread profiles leave substantial process CPU unattributed. Next all-thread CPU census aligned to benchmark, with lifecycle/missing coverage and diagnostic overhead gates; one bounded normal-build capture only if needed. No new FPS/60FPS/campaign claim. Working3cfd/source/six unfinished hashes verified. Evidence batch_decode_native_01/qualification.json, pair_01.json, tail_review.json.

2026-11-19: Isolated batch-format decoding in tools/batch_decode_probe passes final3/3 CTests,65753 guarded checks and actual-producer byte equivalence. Specializes physical mask7 float3/color/float2 once per batch; fresh ordered reads, exact bounds/defaults, generic inline/immediate/format fallback. Historical477/512 callbacks eligible, not current admission. Early per-vertex variants and short separate-process comparisons show unrelated-path variation; final05 adjacent longer same-process timing improves all9 eligible pairs (512vertices28.47-31.92%), fallback median worst -3.10%, individual controls noisy. CPU producer+owning sink only; no GPU/game gain or integration. Current3cfd/source/six unfinished hashes unchanged. Next isolated default-off native build, audited admission and quiet same-exe mean/p95 both orders; stop first-pair failure, compare accepted candidate to preserved normal before integration. 60FPS/campaign remain open. Evidence batch_decode_05/qualification.json and report.json.

2026-11-19: Index candidate2c072cbf builds with default-off option; guarded builder restores exact3cfd exe/PDB/receipt and renderer/executor/scanner.120-frame admission clean/unchanged fixture, scene00003 reviewed2276/008; cumulative2124675 deliveries/97178400 words include loading. First quiet same-exe600-frame pair FAILS: mean29.681553->29.837592ms(-0.526% reduction),p9534.48649->36.81023(-6.738%). Both clean/scenes reviewed, no audit/profile/RenderDoc/concurrent build/GPU work. Stop under declared first-pair gate; no reverse repeat or production integration. Native dispatch benefit is unproven despite offline gain. Current3cfd and six unfinished hashes unchanged. Receipt runner rejects nonexperiment before save clone. Evidence index_span_native_01/pair_01.json. Next investigate actual-producer batch format specialization using retained fetch_attr evidence, with exact read-order/bounds/fallback and complete-cost gates; no new capture needed.

2026-11-19: Implemented copied actual executor/walker bulk ARRAY_ELEMENT16/32 dispatch in tools/index_span_probe. Final4032 equivalence cases and3/3 CTests pass4.86s, including full65536 indices/8192 register bytes after partial PUT, inactive primitives, odd/full saturation, callback-mutated later commands, existing jump/call/DMA_GET tests and trace/invalid rejection. Initial2-word timing inconsistent; final threshold>=4. Per-word admission check slowed constants in02; moved once per packet in03. All10 eligible size/method groups improve every ABBA pair. Noneligible16/64-word constant medians3.2036->3.2339ms/10.53355->10.54115ms per20000 loops;4-word1.28095->1.31615ms, residual cost retained. CPU dispatch only, no GPU/game gain claim. Production3cfd/six unfinished hashes unchanged; no new native run. Next isolated native candidate with default-off option and bounded admission audit, then quiet same-exe mean/p95 comparisons both orders if eligible volume is present. Preserve all alias/fence/error and save gates; no integration from synthetic gains. Evidence index_span_01/02/03, final report index_span_03/report.json.

2026-11-19: Offline completion diagnostic passes32 timestamped replays per run with unchanged GPU outputs. Initial reference:1004 polls every replay, long final GetData wall despite~0.75ms draw intervals. Separate backoff avoids stall, but same-exe ABBA no longer reproduces it in reference; reference median poll0.743/0.760ms vs backoff1.142/1.148ms(unpinned/pinned). No generally beneficial polling fix; keep diagnostic-only. One current3cfd120-frame native profile clean/unchanged save/scene00003 reviewed2276/008. Wall3812.0377ms, graphicsCPU3437.5ms, gameCPU2312.5ms(overlap);264 GPU draws sum2.814976ms/envelope24.762368ms, other commands/gaps not idle proof.5455 PFB waits total1509.799ms nested, max2.2876ms; last-false-ready max0.9072ms, no offline long stall.459 disjoint gfx stacks:program114,fixed114,command77,completion69,other52; remaining categories retained. No native performance claim or code change. Next actual-executor/walker bulk index-packet prototype with exact saturation/primitive/register/DMA_GET/partial-PUT/callback gates; command volume/benefit unproven. Evidence direct_submit_timing_01/backoff_01/poll_abba_01 and program_batch_profile_01/review.json; protected six hashes unchanged.

2026-11-19: Added isolated direct-owned-vertex destination fixture; production3cfd26d7 unchanged.115198 exact decoded vertices/5632032 GPU components, guest mutation ownership and negative controls pass. Initial direct_submit_01 complete wall loses0.59-1.26% all4 pairs despite CPU-only cycle gains7.06-22.21%. Phase follow-up justified by flat timings: submission lower all4 orders, but completion changes232-256ms/20passes to17-18ms within run; complete gate fails2/4. No integration or native run. Nested submission/completion wall is not GPU duration; coarse short-window GetThreadTimes readings include zeros. Do not conclude decoding itself is slower or promote CPU-only gains. Next one bounded timestamp/event-poll diagnostic in this fixture to separate GPU duration from host scheduling before more optimization trials. Existing native comparisons remain separate evidence. Presentation CPU-copy path confirmed but retained low attribution/final-frame-transfer evidence does not justify rewrite. Six unfinished hashes preserved; tools/direct_submit_probe and private/test_evidence/direct_submit_phases_01/report.json.

2026-11-19: Integrated measured four-record programmable batching in native3cfd26d7 (56 framework patches unchanged). Renderer bytes match measured69864f21 candidate; rebuilt executable differs, no binary-identity claim. Receipt-qualified normal default with --unbatched-programs reference; benchmark --indexed-programs explicit. Full95/95 native tests179.36s with option enabled, actual integrated-source5/5 fixture19.21s, launcher15/harness17 and three launcher configurations pass.900-frame active smoke delivers24 inputs, exit0/no faults/unchanged save fixture; scenes00003/00008 reviewed live textured2276/008. Mean32.9183ms(30.378FPS),p9541.5967ms is qualification only, not matched speedup or steady30/60FPS. Acceptance performance basis remains prior same-source quiet AB/BA1.04/6.07% mean and0.39/5.92%p95 gains. Original six unfinished hashes and8a66 rollback preserved. Evidence program_batch_integration_01/qualification.json. Next address broader submission/ownership costs, not another batch-limit sweep; campaign and60FPS remain open.

2026-11-19: Native69864f21 admission120 frames clean/complete/fixture unchanged; periodic batch counters nonzero, scene00003 reviewed. Same-exe quiet AB/BA4x600frames clean/no faults/unchanged fixture, all four scene00003 reviewed. GatePASS: mean1.0391/6.0698%,p950.3909/5.9185%. Comparison flags confirm profile/RenderDoc off and selected program batching mode. Earlier5/5 final renderer fixtures remain correctness evidence; full production95-test/active-input qualification not yet rerun. Protected six hashes and normalexe/PDB/receipt restored and verified.

2026-11-19: program_batch_renderer_01:5/5 initial18.82s; program-change strengthening3/3 11.38s; final equal-record reuse5/5 27.08s. Indexed boundary result11 appends/11 flushes/zero failures; wrong-index negative4 pixel failures; existing renderer/alias zero failures. Initialb71 native120-frame smoke exit0/complete/fixture unchanged/no faults; measurement scene00002 and00003 reviewed. Revised fixture not natively qualified. No full95-test rerun or matched speed claim. Native receipt checks accept exact candidate and reject restored-source mismatch/wrong hash/missing patch.

2026-11-19: program_batch_01 builds with C++20 after retained C++17 std::popcount failure. Both4/16-record variants pass477-draw5,632,032-output-component comparisons at unchanged abs1e-4+rel2e-5 tolerance, borrowed constant mutation and wrong-state-index negative controls; all16 timed outputs checked. Four alternating pairs per limit retained;4-state feasibility gate PASS. This is stream-output only, not full renderer/alias/native qualification. Focused RenderDoc replay4/4events complete; prior12-event audit retained.

2026-11-19: gpu_lease_01: isolated current-renderer copies build;2/2 CTests pass(input_lease4.40s, existing_alias2.83s; total7.25s). Historical477-draw GPU stream-output corpus validates5,632,032 components with unchanged abs1e-4+rel2e-5 tolerance; cold/warm, queued source mutation, rejected early reset and deliberately stale-generation negative pass. Four warm/cold alternating pairs retained; performance gate FAIL. Explicit1MiB reference buffer used, historical16MiB failure unresolved. No new native/full-runtime test claim; previous95/95 qualification remains the current native evidence.

2026-11-19 cumulative audit: preserved b73 versus current8a66, one matched quiet600-frame pair: mean36.3296->30.2239ms (16.81% lower), p9544.0314->34.5221ms (21.60% lower). Both clean/fixture unchanged/scenes reviewed; same compiler settings. Directional net benefit, not repeated or sustained60FPS evidence. Current120-frame dual-thread/PFB/GPU capture: graphicsCPU3609.375ms over3857.3641ms wall (93.57%); gameCPU2515.625ms overlaps.465 graphics stacks: programmable121, fixed106, command88, completion71, other50, presentation22, ordinary5, clipping2. GPU296 draws total2.935328ms within22.500352ms envelope; other commands/gaps excluded from draw sum.5440 PFB pairs1556.9997ms nested upper-bound wall:1093.6692 command/other,149.1221 Map,134.314 End/Flush,176.2387 poll,0 flip-held,3.6557 yield/reschedule. No pacing fix justified. Evidence cumulative_engine_01 and fixed_epoch_profile_01; no production changes. Next isolated GPU-owned decoded-input reuse feasibility to remove decode/copy/upload together; prior failed CPU-cache/raw-atlas candidates stay closed, exact coherence/completion and complete-cost gates required.

2026-11-19 patch56 production8a66bf5a:95/95 native pass163.45s with PUNISHER_FIXED_INDEX_EPOCH=1; integrated fixture7/7 pass64.75s; launcher13/13/harness16/16. Default, clearing reference and CPU-fixed launcher --check configurations verified.900-frame active smoke/all24inputs clean/fixture unchanged/no faults; scenes reviewed2276/008->2276/002. Experimental f260 four600-frame quiet runs all clean/reviewed; repeat gate PASS5.44/6.87% mean and6.96/8.62%p95. Six unfinished source hashes unchanged. No current sustained/mission/60FPS acceptance claim. Evidence fixed_index_epoch_integration_01 and fixed_index_epoch_native_01.

2026-11-19: Fixed-only index-generation trial implemented in copied integrated producer.7/7 fixture tests pass53.66s;630 actual callback cases/630 forced wraps preserve populated inputs, indices, state and acceptance. Ownership-inclusive ABBA synthetic totals improve12.49/14.97% at4strips/state and12.67/22.91% at16;1-strip initial control outlier retained. New workload follows indexed GPU admission; earlier programmable epoch rejection remains closed. Isolated nativef2604921 builds and completes120-frame exact-state smoke, exit0/unchanged fixture/no faults; scene00003 reviewed live2276/008. Normalb1/source and six unfinished hashes restored/verified. Native quiet comparisons pending; no production integration. Evidence fixed_index_epoch_01 and fixed_index_epoch_native_01; tool tools/fixed_index_epoch.

2026-11-19 current profile: b1dc120 intervals/3901.552ms, both469-sample traces complete,5513 unambiguous PFB pairs, valid294-draw GPU timestamp frame, exit0/no faults/unchanged fixture. Scene00003 reviewed live. Symbolization checks exact exe/PDB; disjoint stack partition retained;21 fixed-call fill samples corroborated with native/CRT disassembly and CRT SHA. No runtime edits or new full-suite rerun for this diagnostic. Report indexed_fixed_profile_01/review.json.

2026-11-19 b1dc2253 integration: full native95/95 pass166.30s; actual-source indexed fixture6/6 pass61.92s (42 sequences, shared cache, non-3D register guard, wrong-index/position controls, textured alias/native-I/O ordering). Launcher11/11; harness14/14; all55 framework patches verified. Initial fixture5/6 failure retained; macro-form shader fixes exact legacy/indexed pixel equality. Two900-frame active runs complete24 inputs each, clean exits/unchanged fixtures/no faults; four images reviewed. Mean CPU38.184811->indexed35.913162ms; p9547.229060->46.666240ms. Single-order regression screen only. Six unfinished inputs unchanged; fixture depends on that preserved working tree. Logs indexed_fixed_integration_01 and indexed_fixed_integrated_{smoke,cpu}_01.

Indexed-state initial7/7 tests pass51.45s. Final sequence42 cases covers seven skinning modes and1/2/59/60/61/125 states: exact old/indexed GPU pixels, CPU coverage same/color<=1LSB. Final alias/wrong-state controls2/2 pass15.41s. Nativea4bc3e41 exact-state120-frame smoke plus four quiet600-frame runs clean/fixture unchanged/scenes reviewed; repeat gate PASS7.08/7.84% mean,7.05/9.90%p95. No new full native95-test claim yet.

Fixed append native qualification:6/6 isolated CTests pass24.27s; new non-3D-channel register-store guard test exercises cache off/on. Native77dae4ef120-frame exact-state/RenderDoc smoke exit0/unchangedfixture/no faults; live+replay scene reviewed. Two quiet600-frame same-exe windows clean, scenes reviewed, performance gate FAIL35.1555->40.9798ms, p9542.2190->46.9317. RenderDoc912draws, fixed shader confirmed in selected144-byte layouts; bounded adjacent matrix audit complete. No new full native95-test claim or production integration. Failed generator/build/API attempts retained in fixed_append_native_01/03 and fixed_append_fixed_pipeline_02.

owned_fixed_boundaries_01: final6/6 CTests pass23.03s. Original/wrong-position/shared-state checks; eight actual command cases (submit,finish,state,CPU fallback,query reset,semaphore,per-strip rejection,capacity); missing-boundary control requires specific failure. Renderer alias fixture exercises one successful textured append, tiled texture mutation, CPU reads of pending target through both aliases and native-I/O mutation, expected blue/red/green values. Seven paths share pixel digest; variant6 has1122 appends,4 state builds,0 external groups. CPU193.844/174.409/170.522/173.912ms vs variant6147.920/149.091/147.837/149.092 per100 synthetic sequences. No game run; nativea4 and six unfinished hashes preserved.

owned_fixed_groups_01: copied actual executor/renderer/protected fixture; final3/3 CTests pass12.83s (original regression, expected wrong-position failure, shared-state regression with byte-exact fresh-state checks). Source mutation leaves owned attributes/indices/constants/state intact; textured inputs decline. Six paths have identical120 visible pixels/digest38231235d6062025. Shared variant4 state builds+1122 hits produces4 renderer handoffs from1126 strips (not a measured D3D draw reduction). Four100-repeat rows: CPU198.387/182.137/176.296/176.086ms; owned+shared150.205/145.434/142.373/138.470ms. Submit is nested in total completion wall, no GPU duration. No native run. Pending boundary contract remains unimplemented; currenta4 and protected hashes verified.

decoded_cache_build_01: experimentale581ec94, final isolated4/4 tests pass12.16s. Actual decoder equivalence, owned hit, physical/tiled mutation, verification mode, exact index key, unknown fallback, blocked concurrent writer and GPU exclusion. Native verify120 intervals completes cleanly; last periodic cumulative report589807 hits=589807 verified,40519 misses,0 declined,4524936 owned bytes. Four quiet600-frame runs all complete,fixture unchanged,no faults; five final live scenes reviewed2276/008. Forward mean35.302663->34.116216ms,p9544.310905->40.969030; reverse34.386511->34.426835,p9540.531600->40.945360. Gate FAIL; no native integration. Normal a4/source/unfinished verified; no production full-suite rerun for isolated changes.

vertex_observation: isolated3/3 tests pass9.05s including actual-alias counter checks for same/cross-frame matches, changed generations, unrelated writes, inline rejection and unknown ranges. Diagnostic31d05a29 builds; normal source/exe/PDB/receipt restored. Live120 intervals completes cleanly;32 observation buckets total12124 callbacks/11004 eligible,9358 cross-frame stable,640 same-frame,1006 key misses,0 generation changes,0 guard failures;542168 owned bytes. Scene00003 reviewed. Failed first harness attempt only copied fixture before missing-import error; no game launched. Corrected single run reused verified untouched copy. Initial manifest path mismatch failed before mutation. No native speed claim; full production CTest suite not rerun.

vertex_lease_01: Python3.12.10 Release isolated build; final CTests2/2 pass6.67s. Physical/tiled writes, unrelated writes, native I/O active/pending, guest protection, writer confirmed inside blocked fault handler, explicit host access and GPU ownership tested; original alias fixture retained. Exact-output reference/cold/warm/mutation replay passes477 draws,331 misses after same-value writes. Four alternating pairs,100 sequences each: warm27-40% less wall; reset69-92% more. No GPU timing or live game; pages already guarded; reset includes clearing/allocation. Historical capture native96d66098 differs from unchanged currenta4f46363. Native suite not rerun for isolated tools.

program_descriptor_01: final isolated CTests 3/3 pass; reference/candidate full-output corpus SHA-256 matches, 15,716 metadata mutation comparisons pass. Four same-core ABBA processes retain 54 rows each; all input/index digests and copied-byte counts match. Actual retained nine-instruction program, synthetic geometry, owning CPU sink; no D3D or native performance claim. Larger dominant compact case does not improve; no native integration/run. Native a4f46363 and six unfinished hashes preserved. Initial parallel build stalled before compilation and its tests were Not Run; single-worker host build recovered.

register_span_integration_01: integrated nativebuild succeeds;95/95 CTests pass136.46s. Actual integrated executor/walker fixtures4/4 pass3.41s(8256 register cases,512 partial-walk cases,11680 combined cases); harness13/13,launcher9/9. Both play --check variants verify default batching vs scalar selection. register_span_integrated_smoke_01: nativea4f46363,185intervals >=5000ms despite120-frame minimum, enabled=1 audit valid,exit0,no faults,fixture unchanged,scene00004 reviewed2276/008. Diagnostic timings are not a new comparison. Version2 scalar control4800frames/54.223s fails active completeness with collapsed workload; candidate not launched. Exact b73 recovery and six unfinished hashes verified.

workload_stick_01: unchanged generated normalizer96/96 value/ABI cases, including both sticks and axes at raw±8191(25%)=zero and±13106(40%)=±0.166605622. ControllerPoll retained Ghidra trace calls processed mode0 for both. Harness12/12(.747s). engine_active_v2_validation_01:900frames,all24inputs,exit0,fixture unchanged,no faults;109 read-only samples,107valid, max displacement0.588406m,basis difference0.248950,valid health3; two near-exit WinError299 reads retained. scene00009 reviewed live/ammo001. Observer/screenshot instrumentation means no performance acceptance. Nativeb73 and unfinished hashes preserved; no full CTest rerun.

benchmark_duration_01: cmake --build build/completion_probe --config RelWithDebInfo --target frame_deadline succeeds. python tests/test_frame_deadline.py passes11/11(2.337s): fast completion extends beyond minimum frames; slow case still requires count; invalid/conflicting durations rejected;100000-row cap preserves partial output and exits97; prior deadline/cycle/disabled/error tests pass. python tests/test_checkpoint_benchmark.py passes12/12(.762s), including missing runtime acknowledgment/count/duration rejection and unsupported receipts rejected before save copies. No native game run or full CTest claim; b73/six unfinished hashes unchanged.

register_span_active_control_01:4800 frames,139.771s,mean29.119ms,p9534.159ms,34.342 FPS,all168inputs/late image/clean exit/fixture unchanged. candidate_01:4800frames84.173s,active gate FAIL, texture checks zero in final2400frames;57.025 FPS invalid as speedup. diagnostic_01:77 read-only samples,health3->2->1 then player invalidation; scene00005 lying player and scene01065 GAME OVER reviewed. Exit0/no faults/fixture unchanged; diagnostic timing excluded. Temporary screenshot completion-size bug caused extra captures, manually stopped and hash-verified into ZIP; corrected runner not rerun. No new CTest claim. b73/six unfinished hashes unchanged.

register_span_{control,candidate}_{01,02}:four600-frame runs exit0, no recognized faults, fixture unchanged, audit/profiling off. Identical6cce4b28 and source hashes; normalized settings differ only in span switch/output paths. All four scene00004 images reviewed2276/008. Forward/reverse mean reductions3.06%/5.24%,p952.57%/4.16%; both predeclared gates pass. b73/six unfinished hashes unchanged; no new native CTest or sustained-gameplay claim.

register_span_native_01:full native build succeeds to private output,95/95 existing CTests pass137.54s; experimental behavior separately covered by four isolated tests. Harness10/10 includes malformed/missing/mismatched/nonmonotonic audit rejection. register_span_volume_01:batching disabled,120 frames,exit0 after113.907s,no faults,fixture unchanged,scene00004 live room2276/008 reviewed. Eligible packet counts are cumulative before timing, not an FPS gain. b73/six unfinished hashes unchanged; CMAKE_PROJECT_INCLUDE cleared.

register_span_integrated_01:4/4 isolated CTests pass;11680 combined actual-walker/executor cases compare all register bytes, diagnostic total deltas, every lit draw including surface/state, callback order, later-word mutation, partial GET and actual semaphore word. Suppressed-mutation control gives the expected unmodified register. Sparse128KiB committed fixture, no game launch. Existing512 walker and8256 executor cases remain. No new native CTests/FPS claim; b73/six protected files unchanged.

register_span_03:3/3 isolated CTests pass. Executor8256 spans compare8192 register bytes and total counter deltas; invalid ranges/subchannels/null/count rejected. Actual generated walker with mock executor checks512 packet boundary variants plus existing callback/GET fixtures in both survey modes. Final CHECK failures propagate nonzero. register_span_02 retains timing; initial01 predates exit-status correction and is not final qualification. b73/six protected files unchanged; no native CTests or FPS claim.

engine_sustained_01: 4800 frames, 142.787 measured seconds, all168 fired commands, exit0 after253.266s, no recognized faults, immutable fixture unchanged. Starting/post-sequence images show live room2276 with ammunition008 ->002. b73 and six unfinished hashes unchanged. Harness9/9 passes, including queue capacity and missing-step rejection; no new native CTests. See SUSTAINED_ENGINE_WORKLOAD.md.

executor_lto_native_candidate_02 then control_02:600/600 frames each,exit0,no recognized faults,unchanged save fixtures. Fresh scene00004 images reviewed as expected room2276/008, not pixel equivalence. Same already-qualified8c7c88f and19c0d0f binaries; no new CTest claim. Mean benefit0.67%,p95 regression5.84%; confirmation gate fails. Normalb73 and six unfinished hashes verified; proposed CMake module removed without use.

executor_lto_01: both offline corpora pass15378 callbacks/45050726688 compared bytes and matching active-snapshot SHA256;216 ABBA timing rows preserve digests/counts. Native candidate8c7c88f rebuild passes95/95 CTests in138.74s. Quiet control19c0d0f/candidate each complete600 frames,exit0,no faults,fixture unchanged. Expected scene00004 room/score/ammo reviewed; unsynchronized appearance is not pixel equivalence. Native means improve2.87%, below forward gate; b73 executable/PDB/receipt and normal CMake configuration restored.

thread_cycles_build_01: actual frame recorder7/7 tests and checkpoint harness8/8 pass; native diagnostic build succeeds outside sandbox after stalled build tree stopped. engine_thread_cycles_01:900/900 rows with both cycle columns,24/24 active commands,clean137.328s exit0,no logged faults,fixture unchanged. Fresh scene00004/00009 reviewed. Exact normalb73/PDB/receipt restored, six unfinished hashes unchanged. Five partitions fully reconstruction-hash verified before retirement; no full native CTests rerun.

Existing active900-frame tail audit:56 of99 intervals above33.333ms start within the first15s, before verification capture requested about18.031s after observed measurement start. Maximum64.438ms is in5-10s bin. Screenshot overhead cannot explain all tails; no slow frames removed, no new game run or speedup. Working target remains stable30fps unless user chooses60. Evidence:active_tail_attribution_01/report.json.

engine_path_partition_01: read-only417-sample classification against current b73 symbol/capture summary, exactly one ordered category per sample and category sum417. No new capture, binary, CTests or speedup. Source review confirms existing transform cache, real completion boundaries and clipping finite/near-plane guards remain intact.

ordinary_index_transport_03: twelve private export hashes verified;22665 captured vertices/5686 unique records. CPU expansion and D3D integer stream-output baseline/candidate exact, position-collision/attribute/payload mutation controls pass. Eight warmed256-sequence blocks, no native FPS claim; candidate slower4/4 pairs. Compatibility export failures01/02 and initial startup-sensitive timing retained. Release probe build passes; nativeb73 and six unfinished hashes unchanged, no new native CTests.

ordinary_reuse_02: RenderDoc1.47 read-only replay exits0, bounded12-draw audit completes16.516s; input stride128, triangle counts, limits and full read sizes checked.22665 inputs/5686 exact unique records; payload2901120 ->818468 bytes including32-bit indices. No native GPU/output-equivalence or speed test claimed. b73 native and six unfinished hashes match baseline. ordinary_reuse_01 deadline failure retained.

broad_progression_01: controlled exit0 after230.25s, fixture unchanged, no logged faults. Low-health route stop; no checkpoint, mission pass, performance result or native defect claimed. No new native build/CTest run. Five generated sparse partitions fully reconstruction-hash verified and archived with recovery scripts.

current_blocker_review_01:read-only reconciliation of current executable/profile, memory-pressure oracle, title-timing, Slaughter and audio evidence. Prior BLOCKERS.md preserved byte-for-byte with recordedSHA256. No new native build, timing run, gameplay pass or CTest result claimed.

default_gp_play_01:staging4/4 and launcher8/8 pass; default,explicit C and explicit legacy preflights pass without game launch. Staged ce39ed86 DLL matches active-workload backend hash. default_gp_play_replay_01:C/JIT pass662542 records/3056 frames/3129344 output words; zero-input negative controls both reject at recorded bus mismatch. Nativeb73/six unfinished hashes unchanged; no native rebuild/full CTest claim.

engine_active_workload_01:900 intervals complete/exit0,no recognized faults,24/24 fired inputs after measurement begins,fresh pre/near-end images reviewed,fixture unchanged. Mean29.627519ms,p9535.333425ms; workload includes screenshot burst. Harness8/8 tests pass before run and after restoring old non-active log-read behavior. Nativeb73/six unfinished hashes match; no new native CTest run.

lighting_simd_01: standalone reference/candidate builds pass, original hand-calculated lighting checks and3584 expanded all-light mutation cases per normal mode pass; two2752512-byte dumps match exactly. Same-core ABBA timing set24 rows/500000 batches each retained with source/binary/PDB receipts. No production change, new native CTest or game-FPS claim. Existing mission session frames were verified to cover30 exit intervals only.

owned_input_gpu_01 final: standalone build and uninstrumented1MiB qualification pass477 callbacks/5632032 output floats, queued/borrowed mutation, early reset rejection and stale-source negative. Four alternating pairs per cold/warm category,8 passes per row, no cold wins. Default16MiB uninstrumented outputs fail; two focused RenderDoc captures pass and bindings replay inspected. Exact nativeb73 and six unfinished hashes verified unchanged. No full native CTest rerun.

owned_input_gpu_01 (unfinished): standalone build succeeds; CPU controls pass and477 draws compare5529504 reconstructed bytes,75449 unique versions/39749 hits. GPU output equivalence FAILS (46121 components of5632032; first point106745). Queued GPU mutation checks and performance gates were not reached. No new native CTest run or FPS claim. Failure logs retained; production runner unchanged.

owned_input_01:477 captured-layout draws/115198 vertices reconstructed;actual runtime decoder matches5529504 captured output bytes exactly,including separate position/UV and color source reads;all remapped indices verified. Ownership,changed versions,capacity/hash exhaustion and explicit reset controls pass. Final16 timing rows:four alternating pairs for cold and artificial warm sequences,128 passes each,CPU affinity mask1;wall/thread-CPU/cycles reported separately. Existing footprint parser controls pass after exposing slot stream. Native b73 and unfinished work unchanged;no GPU/game test claimed.

input_footprint_01: capture fixture passes missing-trigger,512-record,ownership/mutation,non-overwrite,four malformed-input and16MiB-cap controls. Instrumented real executor passes15378 callbacks/45050726688 compared bytes,zero failures while recording512 records. Benchmark tests7/7;one120-interval diagnostic game run clean,fixture unchanged,scene00003 reviewed. Parsed512 records/8960804bytes;reproduced diagnostic patch exactly. Restored b73 executable/PDB/receipt and53-patch stack;launcher preflight passes. No new full95-test or speed claim.

index_epoch_01: reference/candidate/forced-wrap corpora each15378 callbacks,45050726688 compared bytes,zero failures,matchingCF75E08A6EE7E2D8 input/index corpus digest;216 ABBA timing rows with matching payload digests/counts. Native4725569 candidate95/95 CTests140.14s (enabled),patch tests4/4,benchmark tests7/7. Native control/candidate600 intervals each clean,fixtures unchanged,scene00004 images reviewed; live benefit fails. Exact b73 executable/PDB/receipt restored;53-patch stack verified.

prepared_attribute_01: reference and candidate each pass 15,378 callback calls /45,050,726,688 compared bytes with zero failures. Four sequential ABBA benchmark runs retain216 rows; per-workload input/index digests, copied bytes and batch counts match. Candidate rejected on complete CPU-path timing. No game run, GPU timing or new native CTest claim; production binary and six unfinished files verified unchanged.

engine_profile_current_01:120 intervals, both417-sample CPU captures,5378 PFB pairs and298-draw GPU frame complete; clean exit,fixture unchanged, scene reviewed. batch_attribute_sizes_01:1,711,617 checks/zero failures,240 timing rows with matching digests/status counts. No full-executor or native performance gain claimed.

hostage_review_01:6 lifecycle fixture tests pass, covering actor/nonpositive health,
empty slot, non-actor, reused generation, invalid/index/nonfinite fields and concurrent
slot/header changes. Retained aim analysis:60/78 geometry samples; stationary first
target,0.69981m maximum displacement in second;0.081009-degree same-height overlap.
No animated head volume, collision/rescue, live lifecycle, GPU or native regression
claim. observe_progression08.py integrates capture and passes compile check only.

mission_progress_live_07: clean802.516s controlled exit,3392 read-only samples/554
active; release state acknowledgment passes, banked500/HUD2776 verified.10 alternating
80% pulses reach break with unchanged target health4.49524.2 retained-data held-gate
tests pass (modes5/12 plus wrong-target/dead/paused/transition negatives). Earlier
pressure hold and window position scripts fail, preserved. No player RT inputs;
hostage rescue, next checkpoint and performance NOT accepted. Native95/95 unchanged,
not rerun. Immutable fixture and six unfinished-file hashes match.

mission_progress_live_06:2058 read-only samples,364 active interrogation samples;
kind1,stage0,D8,K45,mode4 captured live. States0/1/2/3 observed, screenshot42 BROKEN
and+500; target alive4.67893, player final3, pending500/charge4.0375,HUD2276.
Clean523.25s controlled exit/no logged faults/fixture unchanged; native and6 unfinished
hashes match. Route guard and held-state12 timeout retained, manually recovered.
No new CTest run (same95/95 executable), FPS, mission or banked-score acceptance.

window_stress_01:5 context-reader tests pass; covers raw fields, inactive path,
changed stage, null pointer and nonfinite motion.29 retained unclamped recovery
intervals: median3.499847,min2.937779,max4.082934 units/guest-second; asynchronous
net rates, not exact branch replay. Original constants imply3.5 for capacity30.
No new game run, live context-field validation or native change;95/95 not rerun.

live_04:107.296s clean controlled exit; entry budget assertion failed, no game
fault. live_05:512.469s clean exit;2009 samples,1224 active window samples, player
health3, states observed[0], meter ratio min .889958, timer max0, target health
min15.4313. Held/mode/active meter observer PASS; break/dialogue/checkpoint NOT
VERIFIED. Route lifetime failure fixture PASS; native unchanged,95/95 not rerun.

2026-11-18: observation_io tests6/6 pass; real Windows read/replace sharing-lock
fixture passes (sharing_receipt.json). mission_progress_live_03:644 gameplay
samples plus6857 health/camera reads, health3, stable camera pointer, controlled
exit237.516s, fixture unchanged/no fault lines. Original observer pointer failure
not reproduced; live interrogation state1/2/3 NOT verified. Native unchanged,
prior95/95 CTests not rerun for diagnostic-only change.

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

2026-11-18 mission_progress_live_01: functional traversal/interactions PARTIAL;
1619.765 s controlled exit 0, no fault lines, 7303 samples, fixture unchanged.
Window special interrogation entered but not completed before bounded stop.
Full mission, next checkpoint, sustained combat FPS remain NOT VERIFIED.
Capture lifecycle tests: 5/5 in 0.227 s, including 1800 s fake-clock outer timeout
with explicit 10-second/180-cycle capture settings and preservation on failure.
Native b73a7619 unchanged; prior 95/95 CTests apply, not rerun for harness-only work.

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


progression_live_01: opening lethal hit repeated, pending 100 ->0, section +100,
HUD 2276 -> 2376 with matching frame. 626 continuation samples; earned Y active
and drain/normal return observed. Sixteen 150-ms movement pulses; final x 21.41
wall stop, no checkpoint or room-transition pass. Exit 278.532 s / 300 s controlled,
no faults, fixture unchanged. Native unchanged; prior 95/95 CTests not repeated.


two_shot_live_01: first hit PASS; second withheld after target moves 0.35953 units,
camera unchanged. Exit 146.421 s controlled/no faults/fixture unchanged.
reacquire_live_01: two acknowledged shots and two same-target damage 12 calls;
20 -> 8 -> removed, pending 100, counter 1, charge +0.5, visible +100. Exit 141.343 s
controlled/no faults/fixture unchanged. Exact health 0 not sampled; HUD total 2276
not banked. Reacquisition pulses 0: branch not live-validated. Native unchanged.


right_exposure_live_01: exposure PASS, firing NOT observed; 145.234 s exit 0,
zero trace entries, unchanged firing counter, RT overlaps RenderDoc capture.
input_delivery_live_01: exposure/firing/actor collision/damage PASS; 143.500 s
exit 0, health 20 -> 8, original damage 12, player firing/hit counters 0 -> 1. No kill,
score or charge gain. Both fixtures unchanged/no faults. Four progress-gate
controls PASS; native unchanged, prior 95/95 CTests not repeated.


RenderDoc depth probe: 63 retained-frame references; two pixel-history controls
match exactly. Config-driven controls reproduce final samples. Bounded 50-event
timeline identifies draw 6386; 348 post-VS vertices reconstruct a head-region
part. Initial 100-vector guard rejected actual 192-vector allocation; corrected
and replayed successfully. No new native session; prior 95/95 CTests unchanged.


eligible_upper_live_01: original eligibility/settled alignment PASS; exposure
rejected, no RT/tracer. Native exit 0, 116.109 s / 180 s, no faults, fixture unchanged.
RenderDoc 264 draws; full pixel history 49/50 records. Draw4780 geometry/depth
verification PASS at two pixels (max error 1.315e-7); source alpha 1 and depth-write
enabled. Partial first history preserved/superseded. Prior 95/95 CTests unchanged.


strafe_measured_live_01: movement/aim PASS, exposure rejected/no shot. Ten 50-ms
pulses (-0.949959 Z), three aim corrections/233 ms; final errors -0.351/-0.450 deg.
Native controlled exit 143.750 s, no faults, fixture unchanged. One RenderDoc
capture completed (not replayed this milestone). Original query eligibility:
560 generated-helper comparisons PASS with stack/preserved-register checks;
historical query-rejected/protected/self and changed-flag controls PASS.
Native unchanged; prior 95/95 CTests not rerun for private analysis.


strafe_exposure_live_01: bounded movement observation PASS, sightline/exposure
acceptance NOT reached. Eight pulses/400 ms, -0.711365 Z, X/Y unchanged. No aiming
calibration, RT, tracer or exposure-review handoff. Exit 0, controlled 100.078 s,
no faults, immutable fixture unchanged. RenderDoc loaded; no capture requested.
Offline margin counts fall 81,81,81,81,79,64,8,1; hypothetical extra -0.08 Z clears
81/81. Revised driver syntax/mesh checks pass, no live acceptance yet.


Offline wall-mesh verification PASS: five analytic ray controls, four independent
scalar/vector nearest-hit comparisons, camera reconstruction error 3.03e-6 units,
three GPU-depth comparisons max error 1.62e-7. -1.0 Z candidate clears the one draw
in 81 sampled perturbations. No new game run, navigation/visibility/actor hit or
FPS acceptance. Native unchanged; prior 95/95 CTests not rerun for private replay.


Settled controller: six offline tests PASS; live alignment PASS on D300D2 using
five corrections/391 ms. Eight accepted settled windows from 48 read-only samples.
Visible exposure rejected; no RT or collision tracer. Native exit 0, controlled
135.890 s / 180, no faults, immutable fixture unchanged. RenderDoc single capture
complete; replay, three pixel histories and five selected pipeline audits complete.
Prior native 95/95 CTests apply to unchanged executable, not rerun this milestone.


exposure_live_01: bounded lifecycle PASS, alignment/exposure NOT established.
Two calibration pulses plus four corrections; no RT, no tracer, no exposure-ready
handoff. Final errors +0.7185 yaw/+0.9643 pitch. Exit 0, 98.407 s / 180 ceiling,
controlled exit, no faults, immutable fixture unchanged. RenderDoc DLL loaded,
no capture requested; this is not RenderDoc frame validation. Offline response
analysis and motion-gate controls pass; no live adaptive-controller acceptance.
Native unchanged, previous 95/95 CTests not rerun for private diagnostics.


aim_full_live_01: PASS bounded calibration/trace lifecycle, NOT actor-hit acceptance.
Full-magnitude 100-ms yaw/pitch pulses passed; one 250-ms pitch correction and one
200-ms RT. Trace: one 00162830 entry, collision FFFFFFFF, no damage entry, zero
repairs, clean detach. 40 samples: firing count 0 -> 1, no health/reward/charge
change. Native controlled exit 110.625 s / 160, no faults, fixture unchanged.
Previous 95/95 CTests remain applicable to unchanged binary; no new suite run.


Live aim calibration rejected the first 100-ms 40% horizontal pulse: measured
rotation -0.01154985 degrees, below the predeclared 0.05-degree minimum. No vertical
pulse, corrections, shot or tracer attachment. aim_live_01 ended cleanly in
94.015 s / 160 s ceiling, exit 0, no faults, fixture unchanged. Original stick
normalization traced with Ghidra; unchanged generated helper passes 80 offline
value/ABI cases. 40% raw becomes 0.166605622 after the 30% deadzone; full input
becomes 1.0. Downstream camera response remains unresolved. No production bug or
speedup claimed. Next one bounded full-magnitude calibration with unchanged
rejection/alignment gates. See AIM_GEOMETRY_TRACE.md.


Aim geometry offline controls PASS: historical three-target read, five analytic
yaw/pitch examples, behind-camera classification, nonfinite/degenerate basis
rejection and changed-camera rejection. Original 0015F340/0015EBE0/00031200 traced
with read-only Ghidra. No new game run, current aim, skeletal-hit equivalence or
combat pass claimed. Native unchanged; prior 95/95 CTests still apply. See
AIM_GEOMETRY_TRACE.md and private aim_geometry_01/verification.json.

shot_collision_live_01: PASS bounded external title-trace control. 18-second
tracer window, one 00162830 entry, guest return 00162D47, collision handle FFFFFFFF,
world/material reference 037F569A, zero damage-dispatch entries, zero repairs,
clean detach. 116 samples: firing counter 0 -> 1, no health/reward/charge change.
Game exit 0 at 110.281 s / 150 s ceiling, controlled exit, no faults, fixture and
native/PDB/unfinished files preserved. Not a positive actor-hit, combat completion
or performance pass. Existing native 95/95 CTests unchanged. See SHOT_PATH_TRACE.md.

External collision-call tracer implemented independently of the native build.
Five synthetic debugger cases pass: two-thread TLS/entry capture, timeout detach,
unrelated fault/breakpoint forwarding and bounded event cap. Current PDB and
compiled linker-thunk calls validate the reviewed collision-to-damage path.
No title attachment this milestone; native and unfinished work unchanged.
Next one bounded shot trace at 00162830/000F0BE0 with exact EXE/PDB hashes,
then correlate collision identity with damage/reward. See tools/call_watch/README.md
and SHOT_PATH_TRACE.md. No FPS or gameplay-acceptance claim.

shot_control_live_01, b73a7619: PASS single-trigger/firing-accounting control,
115 samples; original counter 0 -> 1, visible ammo 8 -> 7, conditional hit counter
0. No sampled health/pending/charge change; not a hostile-hit or mission pass.
104.390 s / 140 s ceiling, controlled exit 0, no faults, immutable fixture and
unfinished work preserved. Historical record reader and three negative/sentinel
controls pass. Native unchanged; existing 95/95 CTests not rerun. See
SHOT_PATH_TRACE.md for original-call-path evidence and remaining collision gate.

reticle_target_live_01, unchanged b73a7619: 255.797 s / 300 s ceiling; controlled
exit 0, no logged faults, immutable fixture preserved. Read-only observer:
790 samples, 58 unpaused, 12 flag-positive (all unpaused), three non-protected
selected actors. No sampled same-identity health change; HUD 2276, pending 0,
charge 1.5374999046 throughout. PASS live selection observation; NOT PASS combat
hit/kill/reward or mission completion. Private analyze_live.py reproduces complete
interval/health analysis. New original-XBE Ghidra exports verify collision helper
and inventory lookup semantics. Re-run of the existing target oracle passes all
252 comparisons/predicate controls plus the historical no-target control. Existing 95/95 CTests apply to unchanged native;
not rerun for analysis/docs. See RETICLE_TARGET_TRACE.md.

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

Sparse PFB follow-up: three PFB controls, two CPU-capture controls and six harness
controls pass; final concurrent stress completes 30.016 s with 1,891 exact pairs,
20,950 retained rows and no overflow. Actual-walker variants match delivery/GET
digests on fixed streams, but parameter acknowledgments fail the publication guard.
Selected native regressions: 10/11, completion-reference TIMEOUT; isolated repeat
and preserved-old-recorder control also timeout. Bounded diagnostic prefix is not
a passing reference test. No new game/full-suite acceptance. Details and tool
source findings: PFB_SPARSE_AND_CADENCE.md.

Current RenderDoc audit: one capture completes on e4c310ce..., exit 0, unchanged
fixture, no strict faults. Offline replay has 294 draws; two bounded read-only
audits complete, final one inspecting nine VS/GS/PS/state/resource/mesh records.
Raw replay RGB equals exported PNG; adjacent live screenshot differs (17.34% of
pixels), so no live/replay or Xbox visual equivalence pass is claimed. No runtime
code changed or full native CTest run occurred. See RENDERDOC_CURRENT_FRAME.md.

PFB follow-up: two PFB recorder/accounting controls, two dual-stack controls,
six benchmark controls, four patch-stack controls, three hook-linkage CTests and nine renderer/compact/bump/
alias/completion/protection CTests pass (renderer subset 39.97 s). The one bounded
checkpoint capture FAILS completeness (event cap, exit 95); its reviewed expected
scene and unchanged fixture do not override that failure. 3,657 pairs in a 2.261 s
prefix are analyzable only with explicit --allow-prefix; no FPS or sustained-play
acceptance. Current diagnostic e4c310ce... / 52 patches; details in PFB_LATENCY.md.

Dual-thread/raw-fetch follow-up: two sampler controls and six checkpoint harness
controls pass; nine relevant native renderer/compact/bump/alias/completion tests
pass (55.99 s). One 600-interval capture on diagnostic 7aadd6a4... exits 0 with
no faults, zero failed/truncated samples, unchanged fixture and reviewed scene.
Raw-fetch fixture passes 64 visible CPU/GPU cases, borrowed/queued mutations,
stale-input negative control and three bounds rejections. Four timing orders
show no consistent complete-workload gain; no production integration. This is
not a fresh full 94-test rebuild/run or gameplay acceptance. Original build and
unfinished work are archived; see DUAL_THREAD_RAW_FETCH.md.

Storage cleanup: 1,267 secondary extraction/cache files match retained asset
SHA-256s; 370 historical sparse images have complete allocated-extent recovery
records and 74 verified blocks. One 786,432,000-byte reconstruction matches the
original full SHA-256. No unexpected missing files or size/mtime changes among
40,526 retained baseline files. Launcher --check passes, native 4dd55265... and
immutable save fixture unchanged. All 20,663 compressed artifacts match their
original SHA-256 hashes (145.5 s). Final project 73.43 GiB logical / 31.34 GiB
allocated, with 57.73 GiB physically reclaimed. No game launch or gameplay claim.
See STORAGE.md.

After 6bfb813: nine original vertex programs / 155 instructions generate 576
controlled cases. Full and packed GPU layouts each match all 18,432 output
components under the existing absolute/relative tolerance; CPU replay is exact,
no nonfinite outputs. Full/packed runs take 2.634/0.945 s (diagnostic throughput,
not a game benchmark). Four corpus-tool tests pass in 0.364 s; 576 payloads
match original hashes. A stale expected x component causes exactly one CPU/GPU
record failure and one component mismatch. Native runtime unchanged. Evidence
packaged_vertex_programs_01 retains exact inputs, generated HLSL, binaries and
source hashes. Nine inspected retained pixel states already take the shortcut;
no new replay or pixel-specialization implementation.

After 66e0df8: all 13 packaged PSB0 programs pass 832 controlled CPU/GPU pixel
comparisons (64 each, <=1 byte/channel), with 63 changed outputs each; 4.388 s.
Eight malformed/unsupported inputs are rejected by exact exit/diagnostic checks.
The existing ordinary and compact renderer CTests pass in 9.33 s. Only the
optional fixture changed; native 4dd55265... and its 94/94 evidence remain intact.
Evidence packaged_pixel_programs_01 includes private input hashes, exact sources,
probe/symbols and logs. No material fidelity, gameplay or performance claim.

After a0fd8aa: 94/94 native CTests pass (166.85 s), with new native exe
4dd552653a1b15708c25a41c5eea3f9f08acf77d1ba93fb295efe354b37b2842, 50 patches.
Actual matrix-register delivery, 24 scalar raster cases and three D3D11 variants
(480 texels + two filtered cases + queued matrix/palette ownership each) pass.
Wrong channel/transpose/projection/zero-matrix predictions differ in 264/144/468/
300 cases per variant. Four invalid configurations require exact exit 94/reasons.
Four patch-stack and four resource tests pass; all 13 original shader hashes
recheck and no packaged mode is unimplemented. This is not actual packaged
material rendering yet. Old/new binaries, symbols, receipts, sources and logs
are retained in bump_mapping_01, including the stopped sandbox build. No game run.

After 4287b99: Ghidra loader/resource exports succeed in read-only mode after
one retained sandbox Java-preference failure. All 163 VPPs / 57,320 entries
validate; 56,826 compressed streams have exact lengths/checksums/end markers.
All source archive hashes recheck unchanged and all 62 prior table hashes match.
Thirteen Python parser/resource tests pass; existing-output negative check preserves
the census. 1,705 XEGs classify (26,552 records), two version-7 containers remain
unknown. Both packaged mode-6 shaders reveal a current renderer coverage gap;
no rendering/title test yet. Evidence resource_inventory_01; native exe unchanged.

After 954f5fd: Windows input-to-USB chain passes 6,494 checks across actual
adapter/keyboard/USB sources with fixture Windows XInput endpoints. Physical
and keyboard holds each survive 1,000 polls; button/axis encoding, merging,
disconnect/reconnect, focus-clear entry, taps, bounds and rumble pass. Five
targeted input CTests pass in 0.28 s; no game or physical-device run. Evidence
input_usb_chain_01 includes exact sources/probe/PDB; native exe unchanged.

After d85a87b: eight cold GP replays (two traces, C/JIT, two alternating repeats)
pass exact bus/output checks. JIT maxima 54.3–59.8 ms; C maxima 0.55–1.24 ms.
Both cold frames are silent. Two other startup WAVs are silent through sample
12,000; no paired WAV establishes the earlier smoke underrun's audibility.
Six negative CLI/mutation checks pass. Evidence gp_cold_timing_01 includes
measured binaries, symbols, sources, timing CSVs and private analysis. Only
offline probe targets rebuilt; native executable/hash unchanged, no game run.

Original-reference input: xemu_controller_02 and select_02 each verify 1,200
successful original calls, exact stack locals and unchanged axis bytes. Original
UI lists then rejects the zero-key profile. Supervisor exits 0 at 312.344 s;
reference media unchanged. Signed FATX copy preserves every payload byte, passes
4 synthetic checks and reopened five-file inventory; 19 RSP/input/migration tests
pass (0.055 s). signed_load_01 stops on a single-step probe guard at poll 1770,
before load; source hashes unchanged, no game-crash claim. Caller-breakpoint
signed_load_02 accepts the copy and loads Crackhouse section 2, score 2276/ammo
008. All 3,648 input calls and actual caller returns verify, axes unchanged.
Button release/detach succeeds; exit 0 at 236.125 s and source hashes unchanged.
Original/native retained room images visually match; JPEG, scaling and animation
timing prevent exact pixel comparison. No native runtime or performance change.

After 685092a: constant_state_02 reaches the 150-second replay limit. Its 176
metadata records are independently hash-verified against 540,672 raw bytes;
180 raw buffers were saved, four lack indexed metadata and remain uncounted.
168 same-shader pairs ignoring ordinary-draw gaps contain 83 full changes and
zero unused-only changes. Four actual VS disassemblies establish used indices.
No complete-frame or runtime-performance claim; no further run on this idea.

After 44077f9: optional dispatch guard passes 3 targeted native checks in
9.29 s; native exe 32a0ffdabc3160a28525f7cbae0c2c436c2961c86c84ed4adfe2ba70566bc1e4,
49 patches. Full 89/89 remains evidence for its immediate predecessor. Isolated
prepared-executor probe: 98,304 exact comparisons, stale control detected,
144 hash-matched timing rows; 7/24 workload medians regress, range
0.845595-1.165815x. Rejected, no production math change or game run.

After 44077f9: one candidate checkpoint completes 600 intervals, exit 0 in
130.766 s, no faults, fixture unchanged, expected scene00003 visually reviewed.
29.878918 fps / 33.468414 ms mean / 39.91655 ms p95; no accepted fixed-function
GPU draws, hence no performance promotion or reference rerun. Historical trace
size histograms are preserved with source hashes in fixed_handoff_01; all six
files contain zero >=768-index fixed batches, and some overlap.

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

After e035dcd: preflight corpus has 5,376 cases per normal mode, 4,424 valid /
952 rejected, zero numerical/validity/color/exact-prepared-w failures. Maximum
absolute error 0.25 at depth 4,000,000 below the eye-plane floor; maximum scaled
error 2.38418579102e-7. Archived-output renderer per mode: 735 triangles / 557
nonempty, 161 rejected batches / 7 mixed-invalid, 14 eye and 7 near crossings,
zero coverage/channel errors; 630 depth cases, zero differing pixels/control
errors. Depth+1 mutation gives 710,628 differing depth pixels, expected failure.
Evidence fixed_function_preflight_02 archives exact probe/renderer binaries,
PDBs, inputs and sources. Earlier _01 evidence retained. No live FFP handoff,
normal-runtime change or title run; native executable hash remains 7df2b33a....

After fdb67d9: fixed-function GPU probe compares the actual CPU executor with
HLSL on 2,688 Intel cases and 5,376 RTX 3070 Laptop cases (both normal modes).
Each invocation has 2,268 valid/420 rejected outputs, zero comparison failures
and zero different quantized color bytes. Maximum absolute float error
1.90734863281e-6; NVIDIA scaled error 2.38418579102e-7. One-pixel GPU mutation
fails all 2,268 valid cases (expected exit 1). Binary/PDB/source snapshots and
failed name-collision/HLSL-identifier logs retained. No production integration,
draw test, title run or speed claim; native 87/87 still applies unchanged.

After 016d71c: attribute probe 1,710,081 exact checks and 60 timing rows; seven
of ten workloads regress, candidate rejected outside runtime, no game test.
Pure survey gate: 16,408 checks, complete command/GET transcript equivalence,
negative mutation control, all eight subchannels and both walkers; four targeted
tests pass (8.24 s). Twelve timing rows deliver identical digests for 20,480,000
commands/5,000 submissions each; DMA 136.4855 -> 92.1122 ms, segment 121.2962 ->
79.0969 ms. Patch-stack 4/4 (2.855 s), final native 87/87 (135.23 s). Exe
7df2b33a... / 47 patches. No title run or FPS claim. Failed extractor build and
LF/CRLF patch reconstruction logs retained. See PB_SURVEY_COST.md.

After 52c58b5: bounded sampler controls pass, including known hot functions,
disabled/capped collection, no live output, overwrite refusal, resumed target,
wrong executable and malformed clock rejection, and relocated exact-build
symbolization. Checkpoint Python 6/6 (0.710 s), native 85/85 (136.84 s).
compact_buffered_profile_01: 600 intervals, exit 0, 130.328 s, no faults, fixture
unchanged, scene00003 reviewed expected unpaused room/score2276/ammo008. 2,368
stacks in 19.833 s; zero failed samples, one truncated unwind, no depth cap or
attempt cap. Timed suspend/unwind sections 129.6992 ms, helper CPU 62.5 ms.
Diagnostic only, no quiet FPS claim. Exact exe cbfb94f3... and PDB archived.

After 4598545: prepared-matrix probe passes 131,073 exact checks and its
144 timing rows have matching output hashes for each workload. Preparation on
every vertex is slower; 16–256-vertex reuse improves isolated math 1.33–1.57x.
No executor/game comparison. The helper moved outside production; original
measured binary/PDB/source hashes preserved. Native executable and 46 runtime
patches remain unchanged; the preceding 84/84 native result still applies.

After 18ccd5d: 7,688 compact/full executor pairs match exactly, including layouts,
formats, inline/immediate data, topology, bounds, registration and fallback.
GPU clipping/depth/ownership/mutation checks pass; final native 84/84 in 136.17 s,
patch stack 4/4 in 3.108 s, checkpoint Python 6/6 in 0.723 s. CPU transport matrix
has 1.06–1.28x sparse gains, dense records unchanged. One fixture fallback test
initially used a degenerate triangle; corrected test and failed log retained.
Quiet same-exe compact reference/candidate: 600 intervals each, exit 0, no faults,
unchanged fixtures and reviewed scenes; 26.7272 -> 29.4127 fps, means
37.415109 -> 33.998961 ms, p95 42.422485 -> 38.23825 ms. GP-JIT/scalar HRTF on
both. Eight launcher tests (0.218 s) and default/GP preflights pass after enabling
compact transport there. See COMPACT_VERTEX_HANDOFF.md; no full-mission claim.

After c63e53e: gp_heap_fix_input_smoke_01 completes all 600 intervals, exit 0 at
140.156 s, no faults and unchanged fixture. Measurement scene00002.bmp and later
scene00003.bmp inspected: expected room, score 0002276, ammo 006 after two shots.
132 host audio reports: one startup starvation / underrun, 42.8 ms total, zero
refused blocks and no additional starvation. Diagnostics enabled: 25.4742 fps
is not a quiet comparison. Eight launcher tests pass in 0.258 s, including new
explicit GP selection and corrupted-DLL rejection; default/GP-JIT preflights
pass. No native runtime changes or rebuild. See AUDIO_GP_RUNTIME.md.

After f4ae08e: xemu_title_keys_01 headless capture times out without reaching
entry; xemu_title_keys_02 with the established display path succeeds in 13.828 s,
exit 0. Original entry/code verified, three data exports read, no guest-memory
writes, source-media hashes unchanged. Native save HMAC matches zero key and
fails original key offline. Six Ghidra function exports and original disassembly
retained; the initial preference-write sandbox failure is recorded. Native
runtime and saved progress unchanged. See XEMU_SAVE_REFERENCE.md.

After adc801d: pinned FATX binding builds on Windows; synthetic disk passes four
reopen/nesting/binary/empty/mutation checks and all five imported UDATA hashes
match the immutable fixture. xemu_checkpoint_load_01 reaches PRESS START but
does not select a save due unreliable automated taps. No scene/FPS acceptance.
QMP socket denial causes supervised termination, exit 1 at 310.843 s; all source
media unchanged. Both new scripts compile with py_compile. Native save's trailing
HMAC matches the zero-key 29,932-byte payload exactly (signature_audit.json).
See XEMU_SAVE_REFERENCE.md; native exe remains a9d2b8ea... / active 45 patches.

Polling game gate: vblank_poll_reference_unpaused_01 and candidate_unpaused_01
both complete 600 intervals, exit 0 (132.734 / 133.375 s), no faults, unchanged
fixtures and manually reviewed fresh scenes. Same exe a68c2bf4..., same GP-JIT,
scalar HRTF confirmed; log confirms each polling path. Reference/candidate:
27.1542 / 26.3317 fps, mean 36.8268 / 37.9770 ms, p95 41.7213 / 45.4178 ms.
No observed game gain. Candidate patch/build archived; original 45-patch runtime
rebuilt as a9d2b8ea..., four allocator/GP-memory/physical-alias tests pass in
0.11 s. Full 80/80 result below applies to the experimental build. See
VBLANK_POLL_COST.md and private vblank_poll_pair.json.

After 5070831: heap_name_hrtf_unpaused_01 completes 600 intervals, exit 0 at
134.328 s, no faults, unchanged fixture and reviewed expected scene00003.bmp.
Same exe/JIT as scalar control: 25.1408 vs 25.9896 fps; means 39.7760 vs
38.4769 ms, p95 48.5043 vs 44.7171 ms. Process CPU 53,578.125 vs 52,796.875 ms.
Actual SIMD dispatch confirmed. No observed game benefit; keep it opt-in.
No additional native build or full-suite run was needed for this option test.

Following offline GPU-worker investigation: patch 46 polling comparison passes
1,835,010 checks and the held-bit negative control. Three alternating pairs
show 2.54–2.66x local helper speedup; no game claim. Four patch-stack tests
(3.324 s) and six benchmark tests (0.905 s) pass. Full native regression passes
80/80 (108.53 s) for exe a68c2bf45ca11184135134610a972d137a7177867193506c2353c9ab711a595a.
See VBLANK_POLL_COST.md; failed constant-extraction build retained.

After 8293615: gp_span_reference_unpaused_01 scalar gate reaches the expected
room, exits 0xC0000005 at 123.515 s, and fails measurement completion. Fixture
unchanged; exact failed executable/PDB and 3,400,177,099-byte full dump retained.
No candidate run followed. Offline dump identifies the damaged effects-header
chain; writer unresolved. Six write-watch fixture cases pass, including three
shared aliases/new threads, timeout detach and unrelated exception forwarding.
Native executable remains 82df6ea8cab7f55b15deecd99bc3ec9041c2a5e213e15fe7edd0c2f92f605892.
Seven final write-watch fixture cases pass. The third bounded title watch
captures the GP store after one missed and one inconclusive attempt; no FPS
accepted from diagnostics. Patch 45 ownership test: original 31,730/147,520
failures; corrected 147,520/147,520 pass. Four patch-stack tests pass (3.276 s).
Corrected exe 40594b7bdf07052e838d7806a10d4dd01dba2332d9d6ef40b426f03202ad96d3;
full native 80/80 passes (109.53 s). heap_name_reference_unpaused_01 completes
600 intervals at 25.9896 fps (mean 38.4769 ms, p95 44.7171 ms), exit 0 at
133.750 s, no faults and unchanged fixture. Fresh scene00003.bmp inspected:
expected room, score 0002276/ammo 008. No same-build allocator speedup claim.
See HEAP_NAME_CORRUPTION.md.

After 0d56ce0: actual GP transfer/allocator/APU fixture fails 8,293 of 16,895
checks with the original page-only copy. Heap-only correction then exposes
195 image-edge failures. Final span correction passes all 17,226 checks;
old control fails as expected. Full native 79/79 (112.24 s), four patch-stack
tests (3.243 s) pass. Exe 82df6ea8cab7f55b15deecd99bc3ec9041c2a5e213e15fe7edd0c2f92f605892.
Same-build saved-scene acceptance is pending. No crash-causality claim.
See AUDIO_GP_MEMORY_SPANS.md; failure/build/test evidence retained.

After 6408d15: process-loopback synthetic tone passes unrelated-process rejection
with zero packet errors. Accepted xemu capture has 2,734,560 frames, exit 0 and
unchanged reference files. Native saved-WAV replay plays all 960,000 frames,
zero underruns/errors; no native title launch. Five output-envelope windows
correlate 0.999449–0.999996; waveform residuals remain. Three numerical alignment
tests pass (0.061 s). Failed absent-SDL-driver and unsupported-screenshot attempts
are retained. See AUDIO_REFERENCE_OUTPUT.md. Native runtime/build unchanged;
no new FPS/full-suite/mission claim.

After 73f131a: exact HRTF passes 28,770 cases / 1,841,280 floats and full state;
changed-coefficient control fails. Offline timing improves 1.52–4.67x. One
diagnostic scene completes; quiet scalar control completes 300 intervals at
22.6244 fps. Candidate crashes before measurement; no accepted candidate FPS.
Both fresh scenes were inspected. Invalid guest curve lookup is unresolved.
Current opt-in exe 6ae8fa9cdd85e290af977d5326f74743734dd539a04b751a5a15afe4a2a95497:
26/26 affected native tests (1.55 s), 6/6 Python benchmark tests (0.667 s),
including full-memory marker verification and actual synthetic crash/archive.
Expanded native suite has 77 cases; only affected tests run, prior full 72/72.
SDL disk capture attempt failed because the user xemu lacks that driver; no
original output was accepted. Details: AUDIO_HRTF_PERFORMANCE.md.

After f90a367: corrected IFcc/IFcc.U passes 32,768 synthetic cases; unchanged
C donor fails the same fixture as expected. Two retained real traces now
match every C/JIT bus/output byte (6,204,416 C output words), and zero-input
controls fail. Native affected audio 22/22 (0.84 s), corrected MSVC replay and
stepped-frame replay pass. Current exe 1e82bbbba2ab70e3ecea67b8db55aad81694d94e69f9121e9ba671bfc3ffe4b4.
Prior full native 72/72; expanded suite has 74, with affected 22 run here.
No new game run. See AUDIO_DSP_CONDITIONAL.md for retained probe assertion.

Image-alias fix after 8079933: CPU U8 format, 53,248 silence bytes and 89,792
decoded bytes match xemu exactly. Same-exe five-second output has 69,659 clipped
samples with overlap versus zero with image exclusion. Synthetic policy 0/1/2,
existing heap alias and graphics checks pass (5/5); Python 28/28. Strict-build
exe 494c572e0af7da6388748d51561ec57082d472928704394824172def5cbe6d3a.
Full native 72/72 (110.40 s). Strict 20-second recording mean -99.48, zero rails
for first 19 seconds, 3,140 in final second. JIT replays 662,542 records and
3,129,344 output words exactly; C fails a scratch read at frame 368, its negative
control inconclusive. One fixed-scene gate: 300 intervals, 23.4355 fps, mean
42.6703 ms/p95 50.5427, expected scene inspected, no faults/refusals or fixture
mutation. Slower than prior different build; no full-mission or fidelity claim.
Details and retained fixture failure: AUDIO_OUTPUT_DIAGNOSIS.md.

After 8079933 (diagnostic work ongoing): native monitor fixture matches 640,000
stereo frames for C/JIT impulse/noise; 625 submits/run, no dropped/duplicated
blocks. Mute is silent; cleared-output control differs in 635,442 bytes.
Synthetic bus trace replays both cores exactly except reported cycle counts;
zero input fails. Real trace JIT matches 671,592 records/3,075,072 output words;
C fails at frame 279 on a scratch address. Real 20-second audio recording has
901,470 rail samples: quality FAIL, no fidelity claim. Distortion is present
before GP/filtering. Original U8 format verified; original movie PCM centered.
Three runtime/mapping tests and 12 debugger tests pass. PCM observer build is
pending; no new complete native regression or gameplay/FPS claim at this gate.

After be354c9: C/JIT complete graph compares 10,240,000 output words plus full
X/Y/scratch/state byte-identically. Both transport suites 53/53; omitted
bootstrap fails four. MSVC-to-DLL output is also exact, about 2.2x faster than
MSVC C. Loaded-JIT runtime/MMIO tests 2/2; full default CTest 69/69 (108.56 s),
Python 16/16 (3.22 s). Native startup 7.391 s matches original listener/flags/
264 bytes. Fixed checkpoint 300 intervals, 27.1028 fps, mean 36.8965 ms,
p95 42.5038; expected scene inspected, exit 0, no faults/fixture mutation.
Evidence gp_backends_02, gp_jit_boundary_01, gp_jit_unpaused_01. This is not
full audio fidelity, mission completion or a same-binary game comparison.

After d1e9690: full native 69/69 pass (112.63 s), 16 Python tests pass (3.73 s).
Actual GP adapter 39 assertions/three lifecycles/concurrent accesses; real guest
mapping/VEH fixture decodes 146 faults and checks bulk scalar reads; legacy map
also passes. MSVC/Clang full-graph state is byte-identical (2,216 bytes).
Native startup 7.156 s: listener, flag payload and 264 parameter bytes match xemu
exactly; old capture fails four coefficients plus one flag word. Intentional
capture stop is exit 1; earlier 45-second mapping timeout retained.
Same-executable fixed checkpoint: 300 frames each, GP on 21.5815 fps vs off
26.4607, expected scenes inspected, no fault/fixture mutation. Default stays off.
No full-mission, audible fidelity or new keyboard/controller acceptance claimed.

After 4627b23: GP transport 53/53 checks; omitted bootstrap fails four. Complete
original graph: 64 frames, 1,824/1,824 code words, 14/14 delay lengths, initialized
flags and actual doorbell completion; omitted request fails descriptor check,
exit 2. 6,858 nonzero mix words, no FIFO writes (scratch output). Build logs empty.
Evidence audio_gp_transport_01 and title_gp_bootstrap_verified_02. Earlier wrong
verification-base assertions retained and explained in tools/audio_gp_probe.
Native binary and prior 64/64 CTest result unchanged; no game launch at this gate.

After 9b5785d: sparse original converter 14/14 translated, zero failures; three
264-byte comparisons exact (zero/native, captured GP/xemu, initial image/xemu).
Zero GP fails reference comparison in four dwords; stack/register/buffer guards
pass. Synthetic unmuted reverb: 131,072 samples compared, 45,724 over one-unit
error, max 13,853.6 and RMS 112.274 in 24-bit units. No audible equivalence claim.
State upload now models actual 24-bit DMA masking; initial assertion retained.
Integer crosstalk remains exact; bypass still fails 50,732 checks. Native binary
and prior 64/64 results unchanged, no game launch in this milestone. Eight RSP
tests pass for read-only behavior and allowed hardware-break/step controls.

After 7a41e22: native 64/64 CTests pass, 176.76 s; 20/20 upstream hook tests.
Capture fixture verifies enabled/disabled paths, original execution/results,
registers/stack, exact payloads and preservation of guarded memory. Native bounded
startup captures four events in 5.735 s; harness-stopped exit 1 is intentional.
xemu original-title capture succeeds in 17.375 s with exact stopped-code checks,
six GP state snapshots and listener/transfer payloads. Observed THQ intro and title
screen, no gameplay; originals' firmware/EEPROM/HDD hashes unchanged. All 426 XISO
files match the original manifest. Both listener inputs identical; 4/66 converted
words and flags differ. First breakpoint-driver failure retained and corrected.
No effects restoration, SDK reverb comparison or new FPS measurement claimed.

After b10c358: actual reverb executes 1,024 frames, 6,362,559 instructions and
46,285 scratch transactions with strict peripheral guards. Four nonzero output
channels, 32,000 nonzero samples total. Reference plus fixture: 126.316 ms in one
build-contended run for 682.667 ms audio. Crosstalk remains exact for 40,960 output
and 16,000 state values; disabled candidate still fails 50,732 comparisons.
Evidence: punisher_dsp_reverb_strict_01. Native capture build/acceptance pending.

After 13e5f0f: actual title crosstalk reference vs integer candidate: 40,960/40,960
output samples and 16,000/16,000 state values exact, ten cases / 320 frames. Bypass
control exits 2 with 50,732 mismatches. Image SHA unchanged, decoder/core donor
sources unchanged, empty build log. Early graph-fallthrough failures and their
disassembly retained. Native game, CTest counts and last FPS result unchanged.

After 6664d90: isolated DSP reference 339/339 checks (29 core, 284 DMA, 26 wrapper).
Disabled execution/DMA/bootstrap fail 9/270/4 assertions, exit 1 each; normal exits
0. Empty build log. Donor unchanged. Initial bootstrap control's invalid-memory
assert retained; corrected valid sentinels establish ordinary failing assertions.
No native CTest or game executable changes and no additional game session.

After 28c6205: separate pinned xemu DSP interpreter compiles without reported
warnings/errors and passes 29 synthetic checks. Disabled-execution control fails
nine expected assertions. Donor source unchanged; bounded compiler/run commands
and hashes retained. This does not add to native CTest counts or execute a game
DSP program. Native game binary/runtime unchanged; transport/fidelity gates remain.

After af28be9: 10/10 newly integrated upstream audio fixtures pass in 0.48 s;
prior full 52-test result is unchanged. 62 tests registered, no full 62-test run
claimed. No game executable/runtime changes. Decoding, mix bins, IRQ, lifecycle,
physical aliases, EEPROM, voice processing and fake XAudio2 contracts are covered.
Full GP/EP execution is absent in the runtime and remains a specific fidelity gap.
See AUDIO_COVERAGE.md. No new playthrough or physical audio-device test.

After 399998d: native 52/52 in 107.68 s. Actual crash writer's guard-page fixture
verifies fault/address/thread, integer registers, stack/instruction pointers and
module/thread streams in the dump. Focused retest passes after adding a real
unhandled-child mode. Launcher 7/7 includes that child returning 0xC0000005 with
dump, verified build/PDB archive, unchanged fixture and released lock. Archive
controls reject rebuilt binaries and distinguish missing/unknown symbols. No new
game run; old rare TLS cause remains unresolved. See CRASH_EVIDENCE.md.

After 0dfd54b: keyboard short-tap controls pass 309 assertions per corrected mode;
unchanged source fails 21 expected assertions, zero-minimum original passes.
Native 51/51 in 108.86 s includes original keyboard/frozen-map suites; launcher
helpers 4/4; 39 framework patches reproduce. Actual Windows input opens profiles,
selects/restores Crackhouse section 2, fires (008 -> 007), pauses/resumes and closes
normally. Exit 0, fixture unchanged, play saves reused, lock released, no game
process remains. No physical-controller, held-key movement or new FPS claim.

After cb483b9: function-boundary correction passes 157 disassembler tests, two
expected old-code failures, synthetic translated-native old/fixed controls and
an exact generated game error-path old/fixed probe. Supported full regeneration
changes four function bodies only; full native 47/47 in 90.14 s. All 38 patches
reproduce. Quiet checkpoint: 300 intervals at 33.48 fps, p95 33.21 ms, fresh scene
verified, exit 0, no faults, fixture unchanged. Actual launcher seed/reuse and
Alt+F4 close pass twice; no game process remains. Keyboard menu acceptance fails:
VK_RETURN arrives, but short taps do not advance the title. Offline timing
regression is the next gate; physical controller and audio fidelity unverified.

After 9f8e7b4: lit-skinning reuse passes hand-calculated colors for modes 0-6 and
3,584 ordinary/flipped-normal differential cases each (2,752,512 exact bytes each).
Both larger timing orders show ~10-12% lower skinned CPU transport cost. Native
47/47 in 91.84 s; 37 framework patches reproduce. Quiet unpaused integration:
300 intervals, 33.03 fps, p95 33.94 ms, expected scene, exit 0, no faults, fixture
unchanged. One earlier bounded continuation verifies movement/camera, reload and
scored kill; no new section/mission transition. Operator termination after 345.25 s,
not a crash; 337 audio reports show zero starvation/underruns/refused submits.
Updated executable receipt and launcher preflight pass.

After 8450ab7: checkpoint harness controls 5/5 including late USB-clock delivery;
launcher controls 4/4 (environment cleanup, verified seed, preserved later progress,
exclusive session), actual launcher preflight passes without creating play saves.
Delivered-input smoke shows ammo 008 -> 006, expected scene, 300 intervals, clean
exit and unchanged fixture. 118 audio reports show zero starvation/underruns/refused
submits; listening/reference fidelity unverified. Small movement/look response is
not quantified. First smoke rejected because its screenshot preceded firing.

After 24d09c0: CPU transport fixture passes 50,000-batch fixed/program rounds in
both comparison orders, identical fixed digest and validated raw handoffs.
Cached startup options reduce synthetic programmable median time ~89.85%; no
game-FPS gain inferred. Capture fallback and disabled near clipping pass;
full native 45/45 in 90.72 s. Quiet unpaused integration passes 300 intervals at
31.95 fps, mean 31.30 ms/p95 34.80 ms; fresh scene00004 viewed, exit 0, no strict
faults, unchanged fixture. Short idle-window evidence, not full gameplay acceptance.

2026-11-17 renderer follow-up: optional RenderDoc synthetic capture/replay matches
all 16,384 bytes. Actual checkpoint replay matches fresh scene00008 RGB. Shader
substitution matches all 1,228,800 target bytes while reducing GPU event durations
20.022272 -> 4.664320 ms. Identity/mutation fixture 1,960 cases passes with shortcut
enabled and disabled; full native 42/42 (92.21 s), checkpoint Python 4/4, RSP 5/5.
Quiet native pair passes at 21.09 -> 29.66 fps (+40.69%), same executable/sources,
expected fresh scenes and no faults. User MCPX/retail BIOS paused mapping and
unchanged hashes pass; original Xbox instruction execution remains untested.
Corrected unpaused idle check passes 300 intervals at 29.14 fps; scene00013 viewed.
Initial unpaused check rejected at scene gate. New completed-flip-only diagnostic
patch passes synthetic trigger/pixel/legacy behavior and affected fixtures 4/4;
full native 43/43 in 91.63 s. Final replay script/substitution again matches all
synthetic output bytes. No combat/audio/mission-completion claim.
Corrected unpaused profile completes 300 intervals cleanly, expected scene00003;
ordinary Map ~1.92 ms/frame. Remaining batch CPU work is an investigation target,
not a new optimization result.

2026-11-17 tool follow-up: direct Ghidra XBE import validates 36 sections and 152
kernel labels; broad analysis incomplete at 180 s. extract-xiso independently
matches 426 files and original ISO hash. XbSymbolDatabase cross-check finds and
helps correct one logical ABI order; SDK suite 4/4 (2.29 s), audit Python 4/4,
GDB transport Python 5/5. Actual xemu paused-reset register/memory probe passes;
Xbox boot/game reference remains untested. Database upstream validator reports
six errors even though CTest permits success. See XBOX_TOOL_EVALUATION.md.

| Area | Status | Evidence / next gate |
|---|---|---|
| ISO identity/hash | Tested and passing | iso_hash.json; certificate version and region recorded |
| Extraction integrity | Tested and passing | 426 files / 2,927,486,953 bytes matched ISO |
| XBE parsing | Tested and passing | xbe_parser.log; independent alternative parser accepts |
| Function discovery | Investigating | 11,150 vs 12,725 candidates; semantic coverage unverified |
| ABI recovery | Core SDK maps reviewed; execution incomplete | All 20 maps resolved; independent scanner agrees on 16 after one ordering correction, four absent; full HLE execution remains untested |
| C generation | Tested and passing | 11,152 emitted; incomplete instructions separately tracked |
| C++ raw generation | Tested and passing | separate probe with no HLE replacements |
| Native compilation | Tested and passing | native_rebuild.log; linked Windows probe |
| Alternative objects | Tested and passing | sdk_object_compile.json, 64/64; no runtime link |
| Guest entry execution | Tested and passing | native_startup.log, real entry/kernel activity |
| Full startup | Tested and passing | Apartment main menu reached through profile flow |
| Cache volume geometry | Tested and passing | eight helper assertions; guest cache check passes |
| Sign-flag join correction | Tested and passing | synthetic regression, 21 upstream tests, native loop cases; game advances |
| VPP inspector | Tested and passing | four synthetic tests; real archive 62 entries |
| Graphics initialization / legal splash | Tested and passing | first_flip00002.bmp visually verified; actual submitted semaphore releases |
| GPU DMA queue retention | Tested and passing | synthetic self-jump and 70,001-command resume; fails before fix, four native targets pass |
| Recorded pushbuffer fixups | Tested and passing | method 13 invokes original translated fixups; scene keeps presenting; five native tests pass |
| Main menu | Tested and passing | menu_frame00038.bmp, visually inspected |
| Virtual controller | Tested and passing | Start/A/d-pad through OHCI and translated USB driver in menus |
| Physical controller / keyboard | Not started | real-device and window input tests required |
| Intro video | Tested and passing | translated Bink playback, THQ frame visually inspected |
| Audio fidelity | Investigating | MCPX initializes; audible comparison not performed |
| Fixed-function skinning | Tested and passing | six native tests pass; skinning_frame00038.bmp visually confirms intact opening-scene characters |
| Integer blend fast path | Tested and passing | twelve native targets; exhaustive 67,108,864 channel cases and packed comparisons; game integration pending |
| Experimental D3D11 backend | Investigating | nineteen native targets pass; isolated GPU/state/query and 128 combiner differential checks; Crackhouse tutorial/movement captured; transfer/stencil/565/swizzle checks pass, alley about 10.8-11.3 fps after semaphore, vertex-reuse and transfer changes |
| Bounded hardware readback | Investigating | twenty native tests pass; 96 randomized synchronization sequences match full-surface guest-memory digest; game integration pending |
| Swizzled surface transfers | Tested and passing | 242 dimension/format cases, unaligned padded rows, independent address reference; hardware regressions pass |
| Vertex index reuse | Investigating | per-batch collisions, changed data/state and constant-write side effects pass with cache enabled/disabled; game reaches first held enemy |
| Cross-draw raster queue | Investigating | eleven native targets pass; synthetic workload about 2.1x faster; integration pending, opt-in only |
| Patch stack reproduction | Tested and passing | twenty-three patches; overlapping and CRLF prefix tests; unknown edits/wrong pin preserved |
| Raster worker accumulation | Tested and passing | ten native targets; overlap, row ownership, pool reuse and serial fallback; mission integration underway |
| Prepared texture layout | Tested and passing | scalar-reference layouts plus five decoder shapes and live texel rewrites; native integration underway |
| Software GPU fast paths | Tested and passing | nine native targets; scalar-reference addressing/combiner comparisons; intact presented Crackhouse frames; performance still inadequate |
| Level loading / combat | Investigating | Crackhouse basement/first-floor traversal, interrogations, quick kills, shotgun pickup/firing and multiple scored firearm kills verified; death return screen reached but subsequent native crash; section-2 checkpoint and restart verified in lookup_control |
| Controller feedback ordering | Investigating | eight native tests pass including DPC/IRQ ordering; gated integration progresses without previous wait so far |
| Interrogations / executions | Investigating | grab, selection, pressure meter, successful alley/basement choke interrogations, knockout, quick kill and failure penalty verified; special executions unverified |
| Save/load / mission transitions | Investigating | profile reload verified; section-2 transition and post-death checkpoint restart verified; earlier rare native TLS crash unresolved |
| Slaughter Mode | Tested and passing | Two activations render the scene and return to gameplay after dependent lookup/image-copy fixes; exact hardware fidelity unverified |
| Campaign completion | Not started | full campaign evidence required |
| Uncensored modifications | Investigating | static table/string leads only, no behavior tested |
| Windows gameplay compatibility | Investigating | main menu, interrogations and firearm combat verified; performance, fidelity and stability incomplete |
| Linux/SteamOS | Not started | native build and target-hardware tests required |

Valid states: Not started; Investigating; Implemented but untested; Tested and failing; Tested and passing; Blocked. OS exit code zero alone is never a gameplay pass. Evidence lives under private/test_evidence/.

| Dependent texture AR/GB | Pass: stages 1–3, all valid earlier inputs, channel order, method 0x1E78 forwarding; 20 native tests pass | Integration passes activation, scene rendering and return |

| XDK image copy | Tested and passing | rectangle offsets, pitches, bounds, preserved bytes, dispatch and hardware completion order; live Slaughter source-image correction verified |
| Texture descriptor lookup reuse | Tested and passing | queued texel changes, palette changes, stage changes and full-memory readback equivalence; reference/cached microbenchmark output matches; gameplay performance pending |
| Post-death sustained retry | Investigating | copy_control survives restart through double-door encounter until 3600-second watchdog; earlier TLS crash unresolved; section-2 checkpoint subsequently reached and restart verified in lookup_control |

| Crackhouse section 2 | Tested and passing | loading, retained score/ammunition, movement, door kicks, post-death checkpoint restart and scored firearm kill; mission remains incomplete |

| Bounded linear validation snapshots | Tested and passing | CPU writes outside partial clears; bounded/full readback/original snapshot full-memory equivalence; 2000-completion benchmark matches digest |
| Extended section-2 interactions | Investigating | window special kill, repeated Slaughter, normal interrogations and later stairs verified; first hostage rescue/talk, fire-escape climb and bunk-room marked interrogation verified; upper rescue, special interrogation and mission completion not verified |

| Persistent mission checkpoint | Tested and passing | fresh process loads section 2 at score 2276; subsequent final-gauntlet death and checkpoint restart succeed |
| Final Crackhouse gauntlet | Investigating | double doors and kitchen combat reached; normal gameplay death before Damage, mission incomplete |

| GPU callback span validation | Tested and passing | cross-page event records, guard restoration, no-access/unmap rejection, remap and reference benchmark; 21 native tests pass; live integration pending |

| Fixed checkpoint benchmark / graphics replay | See current entries below | benchmark implemented; raw graphics replay remains outstanding |
| XboxXBERecomp graphics feasibility re-audit | Investigating | Tenchu RFD primary sources inspected; same XDK 5849, different game/SDK pin; no functional Punisher prototype yet |

| Fixed checkpoint benchmark | Tested and passing | two 180-interval runs, visually reviewed paused section-2 scene, unchanged fixtures, no strict faults; median within 1%; three evidence-validation tests pass |
| XboxXBERecomp bounded graphics audit | Completed with migration blockers | mandatory data/ABI gaps and explicit pushbuffer omissions at local and RFD pins; no alternative-runtime boot claimed |
| Isolated SDK shader generator | Compile feasibility passing | Clang 19 build and three synthetic vs_5_0 compilations; GPU execution/equivalence not yet tested |
| Raw vertex / graphics replay | Partial; see current entries below | programmable vertex replay implemented; full draw/frame fixtures outstanding |

| Programmable vertex capture/replay | Tested and passing within stated scope | 32 vertices/four programs; both CPU references exact; hardware within tolerance, WARP exact after secondary-alpha adapter; private hashed fixtures |
| Capture protocol | Tested and passing | trigger gate, context-write exclusion, eight-record per-program bound, stored output integrity; 22 native tests pass |
| GPU vertex roundtrip | Tested and rejected for production | slower than CPU at all four tested batch sizes; resident-only timing promising but excludes transfers/drawing |
| Matched compiler experiment | Tested; no change promoted | identical outputs; MSVC at least as fast in both ordered runs |
| Complete draw/frame replay | Not started | programmable attribute records do not capture indices, fixed-function skinning, textures, clipping or raster output |

| Resident programmable drawing | Implemented; opt-in validation passing | GPU vertex execution and geometry clipping feed the existing pixel/depth path without vertex readback; unsupported states fall back to CPU |
| Resident clipping/depth | Tested and passing within synthetic scope | 16 clip scenarios, exact coverage / <=1-byte color difference; seven depth modes at three depths; AA, signed zero, nonfinite and varying W; indexed/nonindexed |
| Resident ownership/ordering | Tested and passing | borrowed-input edits, queued colors, guest texture replacement, strips/fans, current attributes, context/fog fallback and registration reset |
| Resident performance | Measured improvement; playable gate unmet | paired 12.37 -> 14.32 fps; final queue 15.01 fps, 66.50 ms median; paused checkpoint only, no faults/save mutation |
| Same-adapter vertex replay | Tested and passing | RTX 3070: 32 vertices/four programs, CPU exact, GPU within tolerance; max XY 0.000122 pixels, raw depth two units |

| OpenShao / Darkwatch / DefJam renderer review | Source inspection complete; runtime untested | Pinned revisions, SDK paths, sampling limitations, ownership/cache techniques and ordered experiments in RENDERER_REFERENCE_RESEARCH.md; no new game run or renderer test claimed |

| Texture/wait attribution | Implemented; checkpoint diagnostic captured | Separate comparison/decode/upload, target validation, readback copy/Map/transfer, query and completion counters; CPU wall scopes, not GPU timestamps |
| Offline mutation coverage | Passing synthetic renderer checks | 256-KiB localized edit, queued edits, palettes, same allocation, repeated stages, multiple/overlapping target completion and clean sync |
| Resource batching | Opt-in; no meaningful game gain established | Reference/optimized memory digests agree; same-executable quiet pair 14.198 -> 14.258 fps (0.43%); full texture checks and readback bytes essentially unchanged |

| Alias-aware image writes | Implemented for observed copy events | Tiled/contiguous canonical ranges, generations, conservative unknown handling; arbitrary CPU stores are still untracked |
| Ranged image-copy completion | Opt-in; offline equivalence passes | Actual mapped aliases; full 64-MiB final digest agrees with full completion; partial destination preservation and delayed disjoint targets |
| Range-copy checkpoint opportunity | Tested; no steady-state opportunity | One clean 180-interval profile; 320 image writes in reported loading/startup windows, zero dirty targets skipped; no timing pair repeated |

| CPU access across mapped aliases | Offline prototype passing | Read/write faults, private renderer view, GPU owner-thread service, 32x8 concurrent consumers, service failure and missing-alias negative control |
| Deferred CPU visibility | Synthetic GPU proof only | Actual completion every epoch; at 10% CPU access 200 -> 20 readbacks, at 100% no readbacks avoided; not linked into game |
| Live deferred semaphore readback | Not enabled | Requires complete contiguous alias/private-view API, coordinated consumer rearm, owner service and resource lifetime coverage; full reference behavior retained |

| Live deferred readback integration | Opt-in, integrated | Complete contiguous/tiled catalog, private view, concurrent revoke-before-validation, actual GPU event completion |
| Host access / retirement | Offline regression | Real pipe I/O across aliases, pre-creation exclusion, delayed retired-page fault retry and unrelated fault propagation |
| Quiet deferred checkpoint pair | Useful gain, not playable | Same executable: 14.0055 -> 15.8182 fps; 3.908 GB -> 221.184 MB readback / 180 intervals; reviewed fresh scene captures |

| Completion reuse | 28-test suite passing | 128 changing colors x16 syncs: 2048 ->128 actual event waits, 1920 safe reuses; each new draw invalidates completion |

| Texture write tracking | Offline passes; game opportunity rejected | Four-way 64-MiB digest, cross-page/aliased/palette/queued/concurrent writes; zero bytes skipped in diagnostic, no timing pair |

| Optimized gameplay build | Bounded checkpoint passes | /Od vs /O2 /Ob2: 180 intervals each, exit 0, unchanged saves, no strict faults; reviewed fresh scene00010 captures; CPU cost lower, FPS essentially unchanged |
| Ghidra SDK analysis | Executed | SDK converter 12,734 symbols; 20 private ABI exports; seven static caller/callee mappings, not an executed HLE integration |
| Benchmark artifact selection | Python checks pass | 4/4 checks; explicit executable path and optional SHA-validated build receipt |

| Reviewed SDK argument bridge | Pass | Actual generated 20 maps; four unused-slot traps; wrapper registers/stack cleanup; reverse call and count rejection |
| SDK graphics bindings | Static/compile pass | Zero missing required globals; default/FVF recovered with Ghidra; actual d3d8.cpp compiles, not linked or booted |
| SIMD skinning | Pass | Seven modes, positions/normals; 8192 benchmark exact cases plus 8192 wider finite differential cases; scalar fallback |
| SIMD native regressions | Pass | Rebuilt all fixtures, 28/28 in 37.52 s; benchmark/patch Python 8/8 |
| SIMD bounded integration | Pass, no paired speed claim | 180 intervals, exit 0, save unchanged, no strict faults; fresh scene00019 reviewed; diagnostic 16.50 fps |
| Recorded-command transport | Offline pass | Partial packets, budgets, calls/returns/jumps, explicit invalid/unsupported stops, 32-bit indices and owned raw state; historical first submission yields five strips |
| Original SDK fixup | Offline pass | Supported isolated generation; actual translated function on linked records, odd-byte copies, flags/registers and ordered callback; SDK 2/2 |
| Balanced host I/O leases | Synthetic pass; no game gain | Blocking pipe, overlapping aliases, pre-device lease and permanent pending fallback; native 29/29; no skipped bytes in checkpoint |
| Texture exclusion attribution | Opportunity rejected | Completed clean diagnostic, expected scene; 7096 host-excluded pages, zero active leases, all sampled bytes still host-rejected; no timing pair |
| Command delivery differential | Pass | Actual production pusher vs adapter, 128 streams plus long/mutable queues; all 287 historical method triples match |
| SDK wide geometry | Pass | Actual assembler; >65535, dense/sparse/converted, ten topologies, signed offsets, 16-bit API equivalence, recorded DRAW_ARRAYS |
| SDK queued geometry ownership | Pass | Guest/index mutation, assembler reuse, owner copy/move; geometry only, no complete draw/frame claim |
| Actual SDK D3D12 rendering | Synthetic pass | Hidden-window RTX 3070 Laptop GPU; clear, ordinary/wide decoded arrays, full 64x64 coverage, uploaded input ownership, real readback |
| SDK exact texture validation | Pass; reference fails | Same-frame hinted/unhinted writes, four-byte mutation outside all samples in 256-KiB texture, P8 palette-only edits; no full-game claim |
| SDK depth ordering | Synthetic pass | LESS near/far rejection and EQUAL color pass through real SDK depth buffer; broader clipping/precision pending |
| SDK combined probes | Pass | 4/4 in 2.29 s; actual D3D8 source recompiles; current native game renderer unchanged |
| Comparable renderer submission | Identical output; SDK slower | Shared 5120-draw/32-completion workload, exact 64-KiB texture, both orders; 16,384 output bytes match; synthetic timing only |
| Native upload ring | Correct offline, no speedup | Vertex/input/index wraps and caller mutation; five-way readback digest; 31/31 tests; 4494 -> 4 discards but 15.04 -> 16.01 ms; remains disabled |
| Offline completion queue | Correct fixtures; timing inconsistent | 257 ordered tickets, aliases, CPU access before wait, fallback and shutdown; 448/448 real events in workload; 32/32 suite; not integrated in game |
| Constant upload reuse | Targeted GPU pass; no speedup | Constants 0/191, queued mutation, shader/geometry changes; identical submission pixels but slower in both orders; disabled |
| Packed resident transport | Offline pass, synthetic gain | Sparse slots 0..15, shader stride changes, packed/ring combination, clipping/depth/mutation; 35/35 native tests |
| Packed captured vertices | Pass | 32 records/four programs; CPU exact, zero GPU mismatches at existing tolerance; no new game capture required |
| Resident transport benchmark | Identical pixels, useful gain | Both orders 13.78 -> 10.07 and 15.39 -> 10.34 ms; 512 draws/196608 unique vertices per frame; synthetic only |
| Packed checkpoint integration | Clean diagnostic, no paired gain | 180 intervals, exit 0, unchanged fixture, no faults; fresh expected scene00019 reviewed; 16.34 fps remains below target |
| Protection-call leases | 36/36 suite passing | Real query/protect results and failures, concurrent rearm, READONLY/NOACCESS preservation, five-way 64-MiB digest |
| Protection coverage diagnostic | Real coverage recovered | 180 intervals, exit 0, unchanged fixture, no faults, fresh expected scene; checks 482 MB vs prior ~43.3 GB; diagnostic 20.30 fps, quiet pair pending |
| Quiet protection-lease pair | Confirmed gain, below target | Identical executable/sources; 180 intervals each, clean fixtures/faults and reviewed scenes; 17.34 -> 21.23 fps (+22.43%); texture checks -98.89% |
| PC binary reference | Read-only analysis passed | Hash-gated Ghidra exports, D3D8 slot/argument checks, five binary hashes unchanged; PC installation not executed |
| Immutable geometry cache | 38/38 native suite passed | Exact unsampled vertex/index edits, caller ownership, queued eviction, packed layouts, clipping/depth; opt-in |
| Geometry cache submission | Both-order synthetic benefit | Identical 16,384 bytes; 14.20 -> 11.44 and 15.47 -> 11.58 ms; not game FPS |
| Geometry cache checkpoint | Clean diagnostic; no gain established | 180 intervals, exit 0, fixture unchanged, no faults, fresh scene00019 viewed; 19.57 fps and heavy key collision/eviction; no quiet pair |
| Geometry submission trace | Verified diagnostic | 4096 synthetic SHA pairs independently verified; 4 policy +4 benchmark Python tests; clean real trace with fresh scene00009 |
| Geometry policy replay | Traffic estimate only | 27 configurations on 877 real signatures; selected bounded policy 247.66 ->174.17 MB modeled uploads; not FPS |
| Revised geometry cache | Closed; no game gain | 38/38 tests including byte/entry pressure, exact offline pixels; clean 180-interval profile 19.37 fps, fresh scene00019 viewed; remains disabled |
| Flush/upload timing | Real bottleneck isolated | Two clean 180-interval diagnostics and fresh scenes; ordinary Map ~11.87 ms/frame, copy ~0.29 ms; CPU wall time, not GPU duration |
| Resident append comparison | Inconsistent | Same pixels, 14.09 ->12.51 then14.20 ->15.14 ms; no game run, remains disabled |
| Ordinary bind/size probes | No benefit | ~70-KiB uploads, exact pixels in both orders; unbinding and size buckets slower; 42/42 native regressions pass |
