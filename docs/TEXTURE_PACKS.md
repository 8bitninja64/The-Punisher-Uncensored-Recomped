# HD texture packs — 2026-12-10 (GitHub issue #1)

Replace any game texture with a higher-resolution DDS file, on Windows and Linux (one
renderer, src/renderer/d3d11_renderer.cpp; pack code src/renderer/texture_pack.h).

## For players

- Pack files go in `mods/textures/` in the game folder (subfolders allowed); read at start.
- `python scripts/play_native.py --dump-textures` (Linux: `play_native_linux.py`) writes
  each texture the game shows, once, to `mods/texture_dump/<w>x<h>_<hash>.dds` (32-bit BGRA).
- A replacement keeps the 16-hex-digit hash at the end of its name (any prefix), has the
  same shape as the original (any multiple of its size) and is a DDS: 32-bit with alpha,
  BC1-BC5 or BC7, mipmaps optional (used when present). `mods/textures/README.txt`
  ships in the packages with these steps.

## How it works

- The key is a 64-bit hash of the guest texture bytes as uploaded (swizzled/compressed
  as on the Xbox), the palette for paletted formats, width, height and format; pinned by
  a fixed reference value in tests/test_texture_pack.cpp so both platforms name the same
  files.
- It is computed only when a texture's guest data changes (the renderer already compares
  guest bytes before re-decoding), and only when a pack folder holds files or dumping is
  on. With neither, the texture path is unchanged.
- A replacement is loaded once, then uploaded instead of the decoded guest image; the
  D3D texture takes the replacement's size, format and mips. Sampling is size-independent
  (normalised coordinates; linear textures scale by the guest size in the constants), so
  nothing else changes. Samplers now allow every mip level (`MaxLOD`); guest textures
  have one, so this changes nothing for them.
- Never replaced or dumped: cube maps, textures sampled from render targets, and
  contents that change in three or more back-to-back updates under half a second apart
  (movie frames).

## Verification

- tests/test_texture_pack.cpp (ctest `texture_pack`, Windows and Linux): hash stability
  (pinned value), names, dump/load round trip, BC1 chains (truncated chains keep whole
  levels), rejected files, folder lookup, single dump per hash.
- In game (texture_pack_01/02): a dump run of the Crackhouse wrote 260 textures (36 MB);
  a pack made from them (half 2x BGRA tinted green, half 4x BC1 with mip chains tinted
  magenta) was loaded (260 replacements) and visibly used in gameplay, 0 faults
  (compare.png).

## Limits

- No PNG: DDS only, no new dependency. GIMP, Paint.NET, texconv and most upscaling
  tools read and write DDS.
- Only one dump per hash per run; a texture whose contents change (animated) gets one
  file per distinct image until the movie guard applies.
