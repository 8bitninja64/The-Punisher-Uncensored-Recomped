# Windows controller support

The native runtime already supports Windows XInput. The SDL backend adds mapped
Bluetooth/HID/DirectInput controllers, including the connected **8BitDo Ultimate
2 Wireless** (VID 2DC8, PID 6012, SDL GUID
`030092e2c82d00001260000000000000`). Bluetooth pairing alone did not make this
device available through XInput. Do not require users to change transport when
the host can read their device.

## Current playable candidate

Run from the project root:

```powershell
python private/test_evidence/frame_pacing_event_01/play_candidate.py
```

This now uses the frame-pacing candidate with the same controller backend.
See FRAME_PACING.md for the new executable and preserved237ef36e rollback.
The controller-qualified original uses the faster raw-program renderer. It reuses `private/play/raw_candidate_1097/saves`; it does not overwrite
the normal profile or benchmark fixtures. The original normal executable remains
unchanged. Original controller-qualified237ef36e SHA-256:
`237ef36eaf54bcceb3b32074936507ac4c831c25cb55d7b2abcef6ba0b5638bd`.

Its live log confirms `port 1: 8BitDo Ultimate 2`. The user subsequently
confirmed that the game plays well with this controller. Uneven frame pacing
was reported separately and is tracked in FRAME_PACING.md. This device/mapping reports no rumble. Some mappings expose
digital triggers rather than analog pressure. Neither universal controller
compatibility nor a new performance result is claimed.

## Implementation and reproduction

- `src/runtime/controller_sdl.c` translates SDL canonical controls into the
  existing XInput-shaped state; the existing Xbox mapping and USB encoding stay
  intact. The reviewed SDK patch redirects its three host entry points.
- One worker owns SDL initialization, pumping, discovery, sampling and rumble.
  It waits 4ms between samples (Windows scheduling may extend this), scans for
  new devices every 250ms, and retains assigned ports across other devices'
  disconnects. Game polls only copy a locked snapshot. SDL covers XInput devices
  too, so the same device is not simultaneously added by two backend paths.
- The backend is opt-in through `PUNISHER_SDL_CONTROLLERS=1`. The launcher enables
  it only when source/patch receipt and staged dependency hashes match.
  `--xinput-only` retains native XInput. Missing/incompatible SDL logs a warning
  and falls back to native XInput; unsupported rumble returns an error.
- SDL is loaded by absolute path with restricted dependency lookup, without
  installing drivers or virtual-controller software. Dependency bytes, license
  and provenance are recorded under `third_party/controllers/`.
- Stage the already installed, hash-pinned DLL with
  `python scripts/stage_controllers.py <executable-directory>`. The script also
  stages mappings and licenses and refuses to replace different dependency bytes.
- Reproduce isolated tests with CMake source `tools/controller_probe`, then
  stage dependencies in its `RelWithDebInfo` directory. Run `check.py <directory>
  --output <report.json>`; modes `--chain`, `--disabled`, `--missing-library`, and
  `--physical` cover actual USB encoding, fallback and a bounded 12-second probe.

## Verification and limitations

Evidence: `private/test_evidence/controller_sdl_01/qualification.json`.
76 adapter checks and106 actual Xbox USB-chain checks pass, covering buttons,
axis endpoints/neutral/inversion, trigger scaling, stable packets, four ports,
disconnect/reconnect, invalid arguments, unsupported rumble and joined shutdown.
Separate missing-library/disabled tests verify native fallback. Five existing
input CTests and15 launcher tests pass. A launcher regression initially exposed
a missing-source receipt check; it was corrected and the complete15-test suite
rerun successfully. The prior95-test qualification belongs to normal9070, not
this candidate.

SDL built-in mappings plus the vendored SDL_GameControllerDB broaden controller
coverage. An unknown device still needs an appropriate mapping; silently guessing
buttons is not a compatibility fix. The database contains the exact Windows
Ultimate2 mapping, including digital trigger bindings. Custom SDL mappings can
be supplied through SDL's `SDL_GAMECONTROLLERCONFIG` mechanism; physical control
and reconnect verification remain necessary for newly added devices.

References: [SDL2 controller updates](https://wiki.libsdl.org/SDL2/SDL_GameControllerUpdate),
[SDL2 source](https://github.com/libsdl-org/SDL/tree/release-2.32.10),
[mapping database](https://github.com/mdqinc/SDL_GameControllerDB).

## Raw-input pads (2026-12-10, GitHub issue #4)

SDL 2.32 on Windows adds Xbox One/Series pads, and virtual pads from DS4Windows or Steam,
through raw input: WM_INPUT_DEVICE_CHANGE / WM_INPUT on a hidden window that its thread
must pump. The controller worker only called SDL_PumpEvents, so these pads never appeared
(a native DualSense over HIDAPI did). controller_sdl.c now sets `SDL_JOYSTICK_THREAD=1`
and pumps the worker's messages too. Probe checks pass; no physical Xbox or DualSense pad
has been tested here.
