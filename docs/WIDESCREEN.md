# Native 16:9 widescreen — 2026-11-27

Default in the normal launcher (`scripts/play_native.py`); `--aspect-4x3` gives the
original 4:3 picture. No candidate build; it is in the normal executable.

## How the game does widescreen

The Xbox version ships anamorphic 16:9 (Metacritic lists "480p Widescreen"). In the
supplied XBE (hash-gated, 890b2343...):

- `sub_00176ED0` builds the D3D present parameters. Its call to `XGetVideoFlags`
  (`sub_001C9C18`, the only caller) checks the console's widescreen video setting
  and the debug-console byte "widescreen" at `0x0038EAA8` (retail .data value 1;
  registration `0x0028F320`, toggle handler `0x0016F8D0`).
- With both set it stores `aspect = width/height * 0.5625` (`0x003817D4`); without
  them, `* 0.75` (`0x00381694`). The value goes into the float at `0x00BA7B9C`, and
  sets `D3DPRESENTFLAG_WIDESCREEN`.
- `0x00BA7B9C` has one reader: the projection setup at `0x00172384`. Nothing else
  (HUD, menus) changes, so 2D is drawn the same and appears stretched on a 16:9
  display, as on a console.

## What we do

- Reporting the widescreen setting through the emulated EEPROM
  (XC_VIDEO_FLAGS_WIDESCREEN) was tried first. The game then stalls in XDK D3D
  device setup, with no pushbuffer submitted (widescreen_check_01 and
  ws_flag_only_01, 160 s watchdog). On a console, the D3D widescreen flag only
  selects the TV encoder's anamorphic output. This path was reverted.
- `src/patches/widescreen/widescreen.c` (PUNISHER_WIDESCREEN=1) instead applies
  the game's own widescreen value:
  - Whenever the float holds the game's 4:3 result for the current size (computed
    with the same float operations), the hook writes the widescreen result.
  - It respects the debug byte and the size bounds.
  - It runs on software method 5, a few times per frame, so a device reset's
    recomputation is caught at once.
  - Windows (`src/probe_graphics.c`) and Linux (`platform/linux/probe_graphics_posix.c`)
    share it.
- Framework patch `...-display-aspect.patch` (54z) adds `RECOMP_DISPLAY_ASPECT=W:H`
  (`src/video/display_aspect.h`). The D3D11 and GDI presenters letterbox to that
  shape, the window opens at it, and the SDL presenter uses it as its logical
  size. Unset, nothing changes.
- The launcher sets both when the receipt records patch 54z and the current
  widescreen hook and probe_graphics sources (`widescreen_capability`).
  `benchmark_checkpoint.py --widescreen` selects both for a run.
  `--normal-engine` timing runs stay 4:3, so they remain comparable with earlier
  evidence.

## Evidence (private/test_evidence/widescreen_01 and the runs named below)

- Guest frame: the 3D scene is horizontally compressed (wider view), and the HUD is
  unchanged (widescreen_check_01 scene00005 vs quiet_ab_1_ref).
- Window capture (window_16x9.bmp, 853x480): correct proportions.
- Run widescreen_check_01: clean, 55.1 fps in the checkpoint.
- Tests:
  - ctest 99/99, including the new widescreen_hook (mode parsing, writes only over
    the game's own 4:3 value, debug switch, bounds, recomputation at another size);
  - launcher/benchmark/patch-stack unittest 47/47.
- f1_menu_check (widescreen_f1_menu_01: menu drawn on the 16:9 window) and
  runtime_check_default (widescreen_runtime_default_01) pass with widescreen on.
- Not yet done:
  - a Linux build of this change;
  - pillarboxed 2D (HUD, menus and FMV are stretched, as in the game's own
    widescreen mode);
  - an F1 menu toggle.

## Live toggle (F1 menu > Display, hotkey W while the menu is open)

`f1_menu_ui_toggle_widescreen()` (shared by Windows and Linux) switches two things at
once:
- The hook's mode (`punisher_widescreen_set`). Off puts the game's own 4:3 value
  back, but only where this hook's widescreen value is in place; it never touches
  a value the hook did not write.
- RECOMP_DISPLAY_ASPECT. The presenters read it every frame, so the picture goes
  from 16:9 to a pillarboxed 4:3 in the same window, and back.

`tools/uncensor_candidate/widescreen_check.py` (widescreen_toggle_check_01) passes all
8 gates:
- the aspect float reads 0.75 by default (the game's widescreen value), 1.0 after
  F1+W (its 4:3 value), and 0.75 again after W;
- both toggles are logged;
- 4 window captures, the first two reviewed: 16:9 fill vs pillarboxed 4:3;
- no faults, and the fixture is unchanged.

Also: ctest 104/104 (widescreen_hook covers off-restoration), and f1_menu_check passes.

## Ultrawide (2026-12-10, GitHub issue #3)

The setting is an aspect ratio: `widescreen=0` 4:3, `1` 16:9, `2` 21:9, `3` 32:9 in
settings.ini; `PUNISHER_WIDESCREEN` takes `1`/`16:9`, `21:9`, `32:9`. The hook writes
`width/height * factor` with factor 0.75, 0.5625, 27/64 or 9/32 (the game's own formula
with the display's height/width), only over the game's 4:3 value or a value of its own
for the current size, so modes change live. `RECOMP_DISPLAY_ASPECT` follows: 16:9, 64:27
(2560x1080, about 3440x1440) or 32:9 (5120x1440, 3840x1080). Launchers: `--aspect
4:3|16:9|21:9|32:9`; `--aspect-4x3` still works.

### Field of view and interface (2026-12-12, GitHub issue #5)

The first version only changed the aspect value. The game keeps the horizontal angle and
derives the vertical one from it, so 32:9 showed half the height of 16:9, zoomed in, and
the HUD and text were stretched. `src/patches/ultrawide.inc` fixes both, for 21:9 and 32:9
only; 16:9 and 4:3 are the game's own, unchanged:

- The horizontal field of view of every full-width camera is widened, so the vertical view
  is the 16:9 one and the extra width is extra view. Culling follows; level of detail
  keeps the 16:9 distances.
- The HUD, menus and text keep their original 4:3 shape, in the middle of the screen.
  Clip rectangles (lists, gauges) move with them. Full-width pictures (fades, menu
  backgrounds, the War Zone map and its inset) still fill the screen, so they stretch.
- At 32:9 the renderer draws twice the width for each Render Scale step (4x is
  5120x1920), which keeps the narrower text sharp. This is set at start: after switching
  to 32:9 in the menu it applies from the next start. `PUNISHER_RENDER_WIDE=0` turns it off.
- `PUNISHER_ULTRAWIDE_FOV=0` and `PUNISHER_ULTRAWIDE_HUD=0` restore the old picture.
- F1 > Graphics lists the real sizes (5120 x 1920 for 4x at 32:9) and the size running
  now. After switching to 32:9 in the menu it and Recomp Options say that a restart is needed.

Action camera (2026-12-14, issue #5, cam_32): checked in a grab, a choke interrogation, a
quick kill and the window special interrogation. The close-ups are the game's: it moves the
camera in and narrows the angle from 60 to 45 degrees for the special interrogation. The
same paused moment at 32:9 and 16:9 has the same height and framing; 32:9 adds picture at
both sides. Nothing was changed.

Evidence ultrawide_04: menus, pause menu, Recomp Options, gameplay at 32:9 and a live
change to 21:9. Only the Crackhouse mission was played in ultrawide.

A window wider than the desktop is shrunk to fit with its shape (framework patch
window-fit-desktop). Evidence ultrawide_02.
