# In-game F1 menu — 2026-11-26

> 2026-12-10: the same settings are also in the game's own menu, Options > Recomp Options (docs/RECOMP_OPTIONS.md). Both use one backend, src/ui/recomp_settings.c; this overlay stays as the developer/debug fallback.

Press **F1** in the game window to open or close the menu. While it is open, key presses and the mouse go to the menu; key releases still reach the game, so nothing stays held.

| Item | What it does |
|---|---|
| **Uncensored** (checkbox, or **U** while the menu is open) | One switch, **on by default**. On: full-colour environmental kills, plus the restored blood tables (gore patch rails and piano, and the historical Xbox patch punch/face-smash blood). Off: the retail censored presentation. The black-and-white filter changes at once, because it is the game's own flag byte 0x0038E3C8, written the way the game's debug command does. The blood tables and the `+Pal` effects change from the next level load, because the game reads its tables then. |
| Display | Fullscreen toggle (same as F11 / Alt+Enter); current window size. |
| Performance | Window refresh rate and interval graph. This is not the game's frame rate. |
| Controls | Connected XInput pads and the main keyboard keys. |

A small "F1: menu (Uncensored on/off)" hint shows for the first 12 seconds. The toggle starts from what the game is actually doing: off when launched with `--retail` or `PUNISHER_ENV_KILL_COLOR=0`. The choice lasts for the session only; the launcher defaults apply at the next start. `PUNISHER_F1_MENU=0` disables the menu.

## Implementation

- **UI:** `src/ui/f1_menu.cpp`, using Dear ImGui 1.91.0 (`external/imgui`, pinned in dependencies.json, MIT; notice in `third_party/imgui-LICENSE`) with its Win32 and DX11 backends. CMake target `punisher_imgui`. `scripts/setup_from_iso.py` clones the pin.
- **Framework hook:** patch 50z `fb-overlay-hooks`. It adds `g_fb_overlay_init`, `g_fb_overlay_draw` and `g_fb_overlay_wndproc` (all NULL by default) to the D3D11 presenter (`gpu_present.c`) and the window procedure (`fb_present.c`). WM_CLOSE and WM_DESTROY are never offered to the overlay. The GDI present path (`RECOMP_D3D_PRESENT=0`) has no menu.
- **Toggle API:** `punisher_env_kill_color_set/live/available` arms only after the boot check saw the retail byte. `punisher_asset_overlay_set_active/installed` makes the redirect hook pass paths through while off.
- **Install:** the generated host calls `punisher_f1_menu_install()` (scripts/prepare_native_probe.py). `tools/uncensor_candidate/build_native.py` adds the same wndproc hunk to the archived playable presenter.
- **Linux:** `platform/linux/f1_menu_sdl.cpp` draws the same shared UI with ImGui's SDL2 + SDL_Renderer backends through framework patch 51z (`fb-sdl-overlay-hooks`), with the same F1/U and press/release rules. F11 and Alt+Enter toggle fullscreen there too.

## Verification

`tools/uncensor_candidate/f1_menu_check.py` on the normal executable passed every gate (`private/test_evidence/f1_menu_01/run4`):
- the hint is captured at startup;
- F1 opens the menu with Uncensored ticked;
- U flips it, which is logged (`[UNCENSOR] F1 menu: uncensored off`), and the live guest byte goes 0 → 1;
- F1 closes the menu and the game continues;
- no fault lines, and the fixture is unchanged.

Earlier runs (run, run2) found that keyboard focus did not reach the checkbox, which led to the U hotkey. Mouse use was not automated.

## Controller menu (2026-11-29)

The menu now follows the Tenchu Z recomp's layout and controller handling:
- **Layout.** Sections on the left (Game, Display, Graphics, Cheats,
  Performance, Controls, About) and options on the right, with a red/steel header.
  The footer shows button hints and has Resume and Quit game; Quit asks for
  confirmation.
- **Fonts.** Segoe UI is rasterized at 40 px and scaled to the window, falling back
  to Noto/DejaVu on Linux, then to ImGui's own font.
- **Controller.**
  - Back+Start, or Guide, opens and closes the menu, and F1 still works.
  - D-pad or left stick moves, A selects, B goes back to the section list, and
    LB/RB switch sections.
  - Any pad press shows the navigation highlight. ImGui 1.91.0 only activates
    where it is visible, so `NavDisableHighlight` is cleared, the same thing
    `SetNavCursorVisible` does in later ImGui.
- **The game does not see the menu's input** (`src/runtime/controller_sdl.c`):
  - while the menu is open, every pad reads as at rest for the game;
  - after it closes, each pad stays at rest for the game until its buttons are
    released, so the A that pressed Resume is not a game press;
  - Back+Start held together and Guide never reach the game;
  - the menu reads the physical pads through `punisher_controller_raw_state`.
- **The game keeps running** while the menu is open: it is not paused, unlike Tenchu Z.
- **Graphics: frame rate.** 60 fps (locked, the default), 120 fps or Uncapped. It changes
  at the game thread's next frame (`punisher_frame_cap_set`, src/patches/frame_cap.h) and is
  saved as `fps_cap=N` in `settings.ini`; both launchers use it at the next start when
  `--fps-cap` is not given (docs/LOCKED_60.md). The game's step never goes below 1/120 s,
  so above 120 fps it runs fast; the menu says so. Check:
  `tools/uncensor_candidate/fps_menu_check.py` (controller: 60 -> 120 -> uncapped -> 60,
  each logged by the limiter and saved; evidence fps_menu_01).
- **Graphics: resolution.** Internal resolution 1x–4x, with the real sizes for the aspect ratio (twice as wide at 32:9). The choice is written to `settings.ini` in the
  play profile (`PUNISHER_SETTINGS`), and `scripts/play_native.py` applies it at the next
  start when `--render-scale` is not given (docs/RENDER_SCALE.md).
- **Test hook.** `PUNISHER_MENU_PAD_LIVE=<file>` takes lines of `<hex XInput buttons> <ms>`,
  merged with the physical pads. The game's own scripted pad (`RECOMP_PAD_LIVE`)
  enters below the controller layer, so the menu never sees it.

Verification:
- `tools/uncensor_candidate/pad_menu_check.py` passes every gate
  (`private/test_evidence/pad_menu_02/pad`):
  - Back+Start opens the menu, A selects Game and A unticks Uncensored, so the guest
    byte goes 0 → 1;
  - B, RB and RB reach Graphics, and Back+Start closes the menu;
  - no fault lines, and the fixture is unchanged.
- f1_menu_check (keyboard), runtime_check_default and widescreen_check pass.
- ctest 107/107, launcher tests 37/37.

**Linux (2026-11-29): same controller menu.** `platform/linux/f1_menu_sdl.cpp`:
- reads the SDL controllers the framework opened (`platform/linux/pad_raw_sdl.h`) into
  `f1_menu_ui_pad`;
- has Quit, which pushes `SDL_QUIT`;
- applies the same ownership rule as Windows, `src/runtime/pad_menu_filter.h`, through
  framework patch `input-filter-hook` (`g_xbox_input_filter`, called in the POSIX
  `xbox_InputGetState` before the keyboard merge).

The scripted-pad test hook is in the shared menu code, so both hosts run the same test.
Graphics shows 1x only on Linux, because the GL renderer has no render scale yet (the
`F1MenuPlatform::render_scale` flag).

Verification:
- Linux `test_linux_controller` passes 24/24 with an SDL virtual pad. It covers the menu
  reader, the game seeing the pad at rest while the menu is open, the hold until release,
  and the Back+Start strip.
- Linux ctest 6/6.
- A live Linux run (`platform/linux/tools/run_timed.sh` with the new `pad` events) opened
  the menu by pad, unticked Uncensored, went back, switched to Graphics and closed, with
  0 fault lines (`private/test_evidence/linux_pad_menu_01/sheet.png`).
- Small windows: the footer buttons drop under the hints when they do not fit, and grey
  notes wrap.

**Linux D3D11 window presenter (2026-11-30).** With the Windows renderer on DXVK presenting
to the SDL window (docs/LINUX_DXVK.md), the menu draws through ImGui's DX11 backend, as on
Windows (`platform/linux/f1_menu_gpu.cpp`). The Graphics page offers render scale there.
The SDL_Renderer path (`--gdi-present`) keeps the SDL backends.
