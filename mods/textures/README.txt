HD texture packs
================

Put texture pack files in this folder (subfolders are fine). The game uses
them the next time it starts.

Each file replaces one game texture. Its name ends with the texture's
16-digit code, for example:

    hud_ammo_3f2a9c0d11e4b7a8.dds
    256x256_3f2a9c0d11e4b7a8.dds

Making a pack
-------------
1. Start the game with texture dumping on:
       python scripts/play_native.py --dump-textures
   (Linux: python3 scripts/play_native_linux.py --dump-textures)
   Play through the parts you want to improve. Each texture the game shows
   is written once to mods/texture_dump as a .dds file.
2. Edit or upscale the images. Keep the file name (at least its 16-digit
   code). The new image must have the same shape (a 128x64 texture can
   become 512x256, not 512x512).
3. Save as DDS: 32-bit with alpha (A8R8G8B8 / B8G8R8A8), or compressed BC1
   (DXT1), BC2 (DXT3), BC3 (DXT5), BC4, BC5 or BC7. Mipmaps are used if the
   file has them (recommended). Compressed sizes must be multiples of 4.
4. Copy the files here.

The log reports how many replacements were found, and why a file was skipped.
Movies and images the game draws itself are never dumped or replaced.
