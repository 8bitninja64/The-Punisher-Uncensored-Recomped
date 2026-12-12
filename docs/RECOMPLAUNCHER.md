# RecompLauncher support

`recomplauncher.json` at the repository root describes the game to
[RecompLauncher](https://recomplauncher.com), following its
[ADD-SUPPORT.md](https://github.com/elripalda/RecompLauncher/blob/main/docs/ADD-SUPPORT.md) and
DEVELOPERS.md. `git archive HEAD` puts it at the top of both release packages, next to
`Punisher.cmd` and `Punisher.sh`, and both packaging scripts refuse to finish without it.

## What it declares

| Part | Value |
| --- | --- |
| Player's copy | Input `game`: an Xbox disc image (`.iso`, `.xiso`), checked for `default.xbe` on its XDVDFS. `dumps` holds the Redump USA disc ([41851](http://redump.org/disc/41851/): 7,825,162,240 bytes, CRC32 `c98cc0f4`), which matches the project's own ISO. |
| Setup step | `Punisher.cmd` / `Punisher.sh` `--prepare --iso=<disc>`: `scripts/first_start.py` `prepare()`, the same build as the first start (`scripts/make_module.py`) without any window or prompt. Done marker: `private/prepare.done`. |
| Play | `Punisher.cmd` (Windows) or `Punisher.sh` (Linux), no arguments: the module is already built. |
| Settings | `private/play/settings.ini` (shared by the F1 menu and Options > Recomp Options): `uncensored` 1/0, `widescreen` 0-3 (4:3, 16:9, 21:9, 32:9), `render_scale` 1-4, `fps_cap` 60/120/0 and `surround` 0/1. `--retail` and `--aspect-4x3` on the command line still win. |
| Saves | `private/play/saves` and `private/play/settings.ini` |
| Folders | Logs (`private/play/logs`), with Open Logs Folder; Clear Shader Cache empties `private/play/shader_cache`. |
| System | Windows 10, Direct3D 11 feature level 11_0 (Shader Model 5); Linux glibc 2.35, Vulkan 1.3 (DXVK). |

## The setup step

`--prepare` is only used by the launcher. Without it the launchers behave exactly as before.

- It prints `progress <0-1> <text>` lines (UTF-8): disc check, unpack and verify, translation,
  compile (`n of N` units, read from the compile log), the uncensor tables.
- **Already built:** when `punisher_game.dll` / `.so` has a receipt from `make_module.py` for this
  release (its `project_commit` is the package's `PACKAGED.json` commit and its generator patch
  hashes match), the extracted `default.xbe` is the supported one and the uncensor overlay is
  current, it prints `progress 1 Already built` and exits 0 without reading the disc.
- **New release:** the old module, its receipt and the translated code are removed and rebuilt
  with the new generator; a stale overlay is rebuilt too. The extracted disc is re-verified, not
  re-extracted.
- **Wrong disc:** `wrong-input game <reason>` and a non-zero exit, so the launcher reopens the
  disc row.
- **Cut short:** the run writes `private/prepare.running` first and removes it last. A later run
  that finds it deletes everything a half-finished build could leave (the extracted disc, the
  translated code, the overlay, the objects, the module) and starts clean. Saves are never
  touched. `private/prepare.done` is removed before a build starts and written only after it
  succeeds.
- Zig's caches go to `{data}/cache` through `prepare.env` (`ZIG_GLOBAL_CACHE_DIR`,
  `ZIG_LOCAL_CACHE_DIR`), so nothing is written outside the game's folder.
- `Punisher.cmd` no longer pauses on an error when `RECOMPLAUNCHER` is set.

The game has no self-updater or update check, so there is nothing to turn off.

## Where the game writes

Everything stays inside the unpacked folder (`{install}`): `private/` (extracted disc, translated
code, uncensor overlay, profile with saves, settings, logs and shader cache, `disc.json`),
`build/module_obj/`, the module beside the runtime, and Python's `__pycache__` folders. None of
these are files a release ships, so an update keeps them. The Linux release is a tarball (no
AppImage), so its paths are the same as on Windows.

Not moved to `{data}` (`RECOMPLAUNCHER_DATA`) yet: the project keeps one `private/` folder for all
of it. Moving it is a larger change (every script that names `private/`), left for later.
