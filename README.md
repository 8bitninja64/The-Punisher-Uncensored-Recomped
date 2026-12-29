# The Punisher (2005) UNCENSORED: native PC port for Windows and Linux

<a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

[**Join 8bitninja64 on Discord**](https://discord.gg/sQuA4pDQE3)

The Xbox version of The Punisher, statically recompiled to run natively on Windows and Linux,
**uncensored by default**. The retail game turns its most brutal interrogation kills black and
white, cuts the camera away from the victim and strips out blood. This port restores all of it.
It also runs at a locked 60 fps in native 16:9.

## Uncensored by default

- **Full-colour kills.** No black-and-white filter on interrogation and environmental kills. This
  uses the game's own censorship flag, which also switches the colour-only kill effects back on:
  blood hits and the turret, gate, toilet, jeep, forklift and casket kills.
- **The camera stays on the kill.** Retail cuts away to a camera that frames Frank's head while
  the victim drops out of shot. All 58 of those cuts are removed. Confirmed in play at the Chop
  Shop grinder.
- **Blood restored:**
  - the punch and face-smash interrogation blood listed by the historical Xbox "Punisher
    Uncensored Patch" v2.0, rebuilt from blood data the retail tables already define but switch off;
  - blood deaths on the six rail kills and the piano-lid hit, from the PC gore patch.
- **Nothing invented.** Every change is backed by the game's own data or the historical patches
  ([details and sources](docs/UNCENSORED_DEFAULT.md)). The uncensored tables are built from your
  own disc; no third-party patch files are needed.
- **One switch.** Turn it off in game with F1 → Uncensored (or U), or start with `--retail` for
  the original censored game.

Not every kill in the game has been watched yet; please report one that still looks censored.

## Status

- Plays from the main menu through gameplay; all 16 missions load and play.
- Locked 60 fps by default, with 120 fps or uncapped in the F1 menu (docs/LOCKED_60.md).
- Same features and settings on Windows and Linux.
- Not yet played through end to end by a person.

This is a static recompilation. XboxRecomp supplies the native runtime, and the project's D3D11
renderer reuses verified XboxXBERecomp shader generation; Linux runs the same renderer through
DXVK. See [progress](docs/PROGRESS.md), [build instructions](docs/BUILD_INSTRUCTIONS.md) and
[test matrix](docs/TEST_MATRIX.md).

## Playing from a release package

The release packages contain no game code or data. The first start builds the game from your
own disc image and takes about 10 minutes, once.

- **Windows:** unzip `Punisher-windows-x64.zip` anywhere you can write to, then run
  `Punisher.cmd`. Pick your `Punisher, The (USA).iso` when asked, or pass
  `--iso "PATH"`. No Python, Visual Studio or other tools are needed: the package
  carries Python 3.12 with capstone and the Zig compiler. You need Windows 10/11 64-bit with
  a Direct3D 11 GPU.
- **Linux and Steam Deck:** run `tar xf Punisher-linux-x64.tar.xz`, then
  `Punisher/Punisher.sh`. Pick the disc in the file chooser (zenity or kdialog), or pass
  `--iso PATH`. It needs `python3` (3.10 or newer), which desktop distributions and SteamOS
  include, plus glibc 2.35 or newer and a Vulkan driver. The package carries DXVK, vkd3d-shader,
  SDL2, capstone and Zig.

The game, its saves and the built module stay inside the unpacked folder.

**RecompLauncher:** the release carries a `recomplauncher.json`, so
[RecompLauncher](https://recomplauncher.com) can set the game up for you: pick your disc image,
it is checked against the Redump USA dump, the game is built from it without a window, and Play
starts it. Its settings page has Uncensored, aspect ratio, internal resolution, frame rate and surround sound.
See [docs/RECOMPLAUNCHER.md](docs/RECOMPLAUNCHER.md).

Making the packages: on Windows, run `python scripts/package_release.py` after building
the runtime. For Linux, build the runtime in an Ubuntu 22.04 container
(`platform/linux/tools/build_linux_release.sh`, see its header), then run
`python3 scripts/package_release_linux.py --build DIR`. Both scripts refuse to package
anything derived from the game.

## Build it from your disc

You need your own copy of the game: the USA Xbox disc image, `Punisher, The (USA).iso`. The repository holds no game data. One command builds everything from the disc. It is safe to re-run; finished steps are skipped.

**Windows** (Git, CMake, Python 3.12 and Visual Studio 2022 with "Desktop development with C++"):

```powershell
py -3.12 -m pip install capstone==5.0.7
py -3.12 scripts/setup_from_iso.py --iso "D:\path\to\Punisher, The (USA).iso"
py -3.12 scripts/play_native.py
```

**Linux** (setup prints the exact package command for your distribution if anything is missing):

```sh
python3 -m pip install capstone==5.0.7   # in a venv if your distribution requires one
python3 scripts/setup_from_iso.py --iso "/path/to/Punisher, The (USA).iso"
python3 scripts/play_native_linux.py
```

Setup checks the disc, downloads only pinned, hash-checked open-source dependencies, generates and compiles the game code, and builds the audio JIT and the uncensor tables. On Windows, faster GP-JIT audio also needs MSYS2's gcc (`winget install MSYS2.MSYS2`, then `pacman -S --needed mingw-w64-x86_64-gcc` in the MSYS2 MINGW64 shell). Without it the game plays with the slower audio interpreter, and setup says so. Everything else is automatic.

## Play

```powershell
python scripts/play_native.py --check
python scripts/play_native.py
python scripts/play_native.py --render-scale 3   # 1920x1440 internal, about 4-5% slower at 2x
```

Defaults: what the launcher turns on, and how to turn it off.

| Feature | Rollback | Details |
|---|---|---|
| Uncensored (full-colour kills, kill camera stays on the victim, restored blood) | `--retail`, or F1 then U in game | docs/UNCENSORED_DEFAULT.md |
| Locked 60 fps (F1 → Graphics → Frame rate: 60 / 120 / uncapped) | `--fps-cap 0` | docs/LOCKED_60.md |
| Native 16:9, the game's own anamorphic widescreen projection | `--aspect-4x3`, or F1 then W in game | docs/WIDESCREEN.md |
| GPU frame hand-off to the window | `--cpu-present` | docs/GPU_PRESENT.md |
| Asynchronous GPU completion | `--sync-semaphore` / `--sync-fence` | docs/ASYNC_SEMAPHORE.md |
| D3D11 submit thread | `--single-submit` | docs/SUBMIT_THREAD.md |
| (Experimental, opt-in `--guest-vsync-off`: the game's own vsync switch off, about 9% faster, froze once in a playtest) | default keeps the switch | docs/GUEST_VSYNC.md |
| Exact faster per-draw decode (about 10% in the checkpoint, about 6% more in active play at level 2) | `--decode-reference`, or `--decode-level1` | docs/DECODE_FAST.md |
| Shader bytecode cache: no HLSL compiles after the first start | `--no-shader-cache` | docs/SHADER_CACHE.md |

F1 opens the in-game menu:
- Uncensored toggle (U);
- Cheats: the developers' own switches for invulnerability, infinite Slaughter Mode and unlimited environmental kills, all off at start (docs/CHEATS.md);
- Display: widescreen toggle (W), fullscreen;
- Performance;
- Controls.

F11 or Alt+Enter toggles fullscreen.

The launcher plays from the persistent profile under `private/play` and never modifies the original saves or the benchmark fixture. Close the game window to end the session. Controllers (XInput/SDL) are supported. Keyboard fallback:
- Enter = Start;
- Z/X/C/V = A/B/X/Y;
- WASD = movement, IJKL = camera;
- 1/3 = triggers;
- arrow keys = D-pad.

## License

This project is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 2 of the License, or (at your option) any later version (GPL-2.0-or-later). The full text is in [LICENSE](LICENSE). It is distributed WITHOUT ANY WARRANTY; see the license for details.

The license covers this project's own code only. The game itself, its data and the code generated from it are not covered and are not part of this repository. Third-party components keep their own licenses: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

No commercial game files or generated proprietary code belong in this repository. Supply your own game. The existing PC installation is preserved as a possible behavioral reference, not used as the port's executable. Original inputs remain unchanged.

Resume with: “Continue The Punisher recompilation project from the latest documented checkpoint.” Session rules are in [CLAUDE.md](CLAUDE.md).
