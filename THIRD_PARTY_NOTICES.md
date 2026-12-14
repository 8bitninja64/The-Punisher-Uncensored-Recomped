# Third-party components and licenses

This repository contains no game data and no translated game code. Players build the game
code from their own disc (`scripts/setup_from_iso.py`). The components below are compiled
into, linked with or fetched for the native build on Windows and Linux.

Audited 2026-11-30 from `dependencies.json`, `cmake/`, `platform/linux/CMakeLists.txt`,
`platform/linux/tools/setup_dxvk_deps.sh` and the source headers.

## Project license: GPL-2.0-or-later (chosen 2026-11-30)

The project's own code is licensed under the GNU General Public License, version 2 or
(at your option) any later version; the text is in `LICENSE`. This matches what the build
requires: the executable links
GPL-2.0-or-later code: the xemu GP DSP interpreter (`cmake/AudioGp.cmake`) and the GP
glue (`src/audio_gp_runtime.c`, `src/audio_gp_api.c`, `src/audio_gp_transport.c`). The
combined program can therefore only be distributed under GPL-compatible terms.
- The MIT, zlib and LGPL components below are compatible with GPL-2.0.
- Apache-2.0 is compatible with GPL-3.0 but not with GPL-2.0-only. "Or later" leaves both
  open.
- The Apache-2.0 parts are the Vulkan headers (build only) and OpenSSL libcrypto (a Linux
  system library, used through the system-library provision).
- Have this point checked before a Linux binary release that bundles OpenSSL.

No release or public repository has been made.

## Compiled into the executable

| Component | License | Where | Notice |
|---|---|---|---|
| xboxrecomp (sp00nznet), pinned in `dependencies.json` | MIT | `external/xboxrecomp`, plus reviewed patches in `patches/xboxrecomp` | `third_party/xboxrecomp-LICENSE` |
| xemu-derived APU/NV2A files inside xboxrecomp | LGPL-2.1-or-later | listed in `external/xboxrecomp/NOTICE` | `third_party/xemu-COPYING.LIB` |
| Console voice filters, after xemu PR 3105 by raddad772 (HRTF taps, filters, resampler) | LGPL-2.0-or-later | framework patch `...-console-voice-filters.patch` (`apu_vp.c`, `apu_state.h`) | `third_party/xemu-COPYING.LIB` |
| xemu GP DSP interpreter (unchanged donor files) and the GP glue | GPL-2.0-or-later | `external/xemu-reference/hw/xbox/mcpx/apu/dsp`; `src/audio_gp_*.c` | `third_party/xemu-COPYING`, `third_party/xemu-LICENSE` |
| `src/audio_hrtf.h` (from xboxrecomp's xemu-adapted `apu_state.h`) | LGPL-2.0-or-later | `src/` | `third_party/xemu-COPYING.LIB` |
| XboxXBERecomp shader generation (TGP482) | MIT | reused renderer code | `third_party/XboxXBERecomp-LICENSE` |
| Dear ImGui (F1 menu) | MIT | `external/imgui` | `third_party/imgui-LICENSE` |
| RenderDoc application API header (diagnostics only) | MIT | `third_party/renderdoc/renderdoc_app.h` | in the header |
| `platform/linux/d3dcompile_vkd3d.cpp` | same author as this project (from the Tenchu Z recomp) | Linux only | none needed |

## Linked or loaded at run time

| Component | License | Platform | How it is obtained |
|---|---|---|---|
| dsp56300 v0.1.3 (GP-JIT audio) | MIT, plus the notices in `dsp56300-THIRDPARTY-emu` | both | official release archive, hash-pinned in `dependencies.json`; built into `punisher_gp_jit.dll` / `.so` |
| SDL2 2.32.10 | zlib | both (Windows: staged DLL, hash in `third_party/controllers/provenance.json`; Linux: system library) | `third_party/controllers/SDL-LICENSE.txt` |
| SDL_GameControllerDB | zlib | both | `third_party/controllers/DB-LICENSE.txt` |
| DXVK-native 3.1.1 (D3D11 on Vulkan) | zlib | Linux | built by `setup_dxvk_deps.sh` from the pinned tag; shared libraries |
| vkd3d-shader 1.19 (HLSL compiler), with `platform/linux/patches/vkd3d-clipdistance.patch` | LGPL-2.1-or-later | Linux | built from the hash-pinned source tarball; linked as a shared library, and the patch is in this repository |
| Vulkan-Headers / SPIRV-Headers 1.3.290 | Apache-2.0 / MIT-style (Khronos) | Linux, build only | hash-pinned tarballs |
| OpenSSL libcrypto (shader cache SHA-256) | Apache-2.0 | Linux | system library |
| libepoxy (OpenGL fallback) | MIT | Linux | system library |
| d3dcompiler_47, D3D11, DXGI, XInput | Microsoft system components | Windows | the operating system |

## Reference only (not linked)

`external/` also holds reference checkouts used for reading and comparison: the xemu
reference tree outside the DSP donor files, BLACK-XBERecomp, SCDA-XBERecomp, doaxvb-re,
DefJamFFNY-recomp, burnout3, ghidra-xbe, XbSymbolDatabase, extract-xiso and fatx. Their
code is not compiled into the game. External folders are git-ignored, and each pin is
recorded in `dependencies.json`.

## Before any binary release

- Ship the license texts above beside the binaries. For Linux, that includes
  `build/linux-deps/dxvk/LICENSE` and `build/linux-deps/vkd3d/COPYING`, which
  `setup_dxvk_deps.sh` copies from the pinned sources.
- Offer the corresponding source, including the xemu donor files and the vkd3d patch, as
  the GPL and LGPL require.
- Never ship game data, the XBE, generated code or the uncensor overlay. Each player builds
  these from their own disc.
