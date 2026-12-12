# Options > Recomp Options — 2026-12-10

The recompilation's settings live inside the game's own Options menu, drawn and driven
by the game's own menu code. They are reachable from the Apartment menu (Options) and from
the in-game pause menu (In-Game Menu > Options). The F1 overlay stays as a
developer/debug fallback; both show and change the same values.

| Row | Values | Applies |
|---|---|---|
| Uncensored | On / Off | Kill colour at once; restored blood tables from the next level load. "(ON RESTART)" when the run started without the blood overlay. |
| Aspect Ratio | 4:3 / 16:9 / 21:9 / 32:9 | At once. |
| Fullscreen | On / Off | At once, by the window presenter; "(N/A)" where the presenter cannot report it. Not saved (window state). |
| Frame Rate | 60 FPS / 120 FPS / Uncapped | At the game thread's next frame. |
| Render Scale | 1X-4X | Next start ("(2X RESTART)" until then). |
| Surround Sound | On / Off | Next start (docs/SURROUND.md). |
| Cheats → | subpage: Invulnerable, Infinite Slaughter Mode, Unlimited Env Kills, Unlimited Ammo, Unlock All Missions | At once; cheats are never saved. |
| Restore Default Settings | the game's own confirm box | Uncensored, 16:9, 60 fps, 1x, stereo, cheats off. |

Controls are the game's: D-pad/stick up and down, left/right or A to change a value
(A TOGGLE), A on Cheats / Unlock / Restore (A ACCEPT), B back (Cheats → Recomp Options →
Options). Keyboard (the launcher's keyboard-as-controller map): arrows move and change
values, Z is A, X is B, Enter is Start. Sounds are the game's.

Saved values go to the profile's `settings.ini` (`uncensored=`, `widescreen=`, `fps_cap=`,
`render_scale=`, `surround=`), the same file the F1 menu and RecompLauncher use. Both launchers read
them at start; `--retail` and `--aspect-4x3` on the command line still win.
`PUNISHER_RECOMP_OPTIONS=0` leaves the game's menu untouched.

## How it works (src/patches/recomp_options.inc)

No new screen is built. The game's own **Game Settings** screen (state 0xC: label list,
"(VALUE)" list, title, A/B prompts, Restore Default Settings confirm box) is reused while
a flag is set. Wrappers on six generated functions, shared by Windows and Linux through
`shared_hooks.inc`:

| Function | Role | Wrapper |
|---|---|---|
| 0x000BE750 | Options: enter | Before the original: the list model (0xC167E0, count +0x14, `char**` items +0x24) gets a fifth item in a guest copy of its array. After: the list height (widget +0x38) and the in-game paper behind it (`op_menu_bg` widget 0x393B60, height +0x38) grow by one row (+0x5C row height). Puts Game Settings back. |
| 0x000BE5D0 | Options: input (pad, screen) | A on row 4: the game's select sound, flag on, open state 0xC the way the game's own switch does (0x000C3210: eax screen, edx state, esi 0, one pushed in-game flag). |
| 0x000BB960 | Game Settings: enter | With the flag: save and replace the title slot (screen +0x84), both list models' count/items, widen the value list (+0x34), enable row 0 (in-game the game greys difficulty through the label model's enabled bytes, +0x30). |
| 0x000BB260 | value refresh (vtable method 10) | With the flag: our value texts and the A prompt (Toggle / Accept), then the original's tail call 0x000C2280. |
| 0x000BB350 | Game Settings: input | With the flag: Back on the Cheats page returns to page 0; the Restore row runs as the game's row 6 (its confirm box); setting rows run the original with the selected row forced to 0 and the profile pointer (0x38E3CC) on a scratch copy whose difficulty is 1: the original's left (→0) or right/A (→2) says which way to step, and the original plays its own sounds. The real profile is never touched. |
| 0x000BB220 | confirm-box "yes" callback | With the flag: recomp defaults instead of the game's. |

Text is written into one guest block from `xbox_HeapAlloc` (64-byte strings, their
`char*` slots and the item arrays). The game's font has capitals only and the value list
adds the parentheses, so texts are written in mixed case without them.

## Backend (src/ui/recomp_settings.c)

One owner for every value, used by this page and the F1 overlay: get/set/step, value
texts, availability, "needs restart", defaults, settings.ini read/write, a spinlocked
fullscreen request that the presenter thread carries out (`f1_menu_ui_service`, which also
reports the window state: Windows `WS_POPUP`, Linux `SDL_WINDOW_FULLSCREEN_DESKTOP`), and
the unlock-all request. Unit test: `tests/test_recomp_settings.c` (ctest `recomp_settings`).

## Verification (2026-12-10)

Driven with `tools/menu_probe/drive.py` (scripted pad, PrintWindow screenshots, guest
memory reads), evidence private/test_evidence/recomp_options_02..05:
- Apartment > Options shows five rows; Recomp Options opens with the game's title, rows,
  values and prompts.
- Frame Rate right/left/A: `[FRAME CAP] 120 fps`, back to 60, uncapped, 60; settings.ini
  follows. Render Scale shows "(2X RESTART)" and saves. Widescreen off from the pause
  menu changes the picture to 4:3 at once and saves `widescreen=0`.
- Cheats page: Invulnerable on/off logged; Back returns to the Cheats row, Back again to
  Options; Game Settings afterwards is the game's own (title, 7 rows, Normal difficulty).
- Restore Default Settings: the game's "Confirm Defaults" box; Yes restores ours only.
- Pause menu: In-Game Menu > Options shows five rows on a five-row paper; Recomp Options
  works there, row 0 enabled.
- Windows ctest 108/108; launcher tests 46/46.

- Keyboard only (key messages posted to the window): Enter opens the pause menu, arrows
  and Z reach Recomp Options, Right/Left change Frame Rate (logged), X leaves.

- Linux (WSL, DXVK on lavapipe, fresh clone at this branch): build clean, ctest 39/39; a
  scripted run reached Recomp Options, Frame Rate 60 -> 120 -> 60 applied (`[FRAME CAP]`) and
  saved, Back closed it; no faults (evidence recomp_options_linux_01).

Not verified live: Fullscreen (test runs stay windowed; the hand-off is unit-tested).

## Reusable lessons

- Reuse an existing settings screen of the game rather than building one: swap its list
  models and title while a flag is set and restore them on the way out.
- To learn which way the player moved a value without decoding input, run the game's own
  handler on a scratch copy of the data it edits, with the cursor on a known three-way row.
- A list that clips to its height, and any panel behind it, must grow when a row is added;
  check whether those sizes are reset from a layout on each entry before adding to them.
