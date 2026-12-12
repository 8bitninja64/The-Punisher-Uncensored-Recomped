# Higher internal resolution — 2026-11-27

`scripts/play_native.py --render-scale N` (N = 2, 3 or 4; default 1) renders at N times
the guest resolution: 1280x960, 1920x1440 or 2560x1920. In widescreen, the presenter
shows that at 16:9. It requires the GPU frame hand-off (the default D3D11 presenter).

## How

`PUNISHER_RENDER_SCALE=N` (renderer):
- Colour and depth targets are created at N times their guest size. The D3D
  viewport and scissor are scaled. The shaders keep converting guest pixel
  coordinates with the logical size, so every draw path rasterises at the higher
  resolution unchanged: CPU vertices, resident programs and fixed-function
  batches.
- What the guest can observe stays in guest units:
  - a CPU readback of a target is the NxN box average, downsampled on the GPU
    (`blit_down`) into a native-size copy, then copied to staging;
  - CPU-written target content is uploaded at native size and point-upscaled
    (`blit_up`);
  - occlusion (zpass) counts are divided by N*N.
- Render targets used as textures are sampled through normalized coordinates on
  the scaled texture, so render-to-texture effects gain resolution too.
- The blit passes save and restore every pipeline state they touch.
- The hand-off ring is at the scaled size. Framework patch
  `...-scaled-handoff-frames.patch` (56z) lets the window accept an integer
  multiple of the guest frame; the aspect still comes from the guest frame.

- At 32:9 the width is scaled twice as much as the height (docs/WIDESCREEN.md).

Diagnostics: `PUNISHER_FRAME_DUMP` writes one hand-off frame at its rendered size.
`benchmark_checkpoint.py --frame-dump 0` writes the first measured frame, and
`--render-scale N` selects the scale.

## Evidence (private/test_evidence/render_scale_01, render_scale3_game_02)

- ctest 99/99 at the default scale.
- With PUNISHER_RENDER_SCALE=2, 28/29 renderer suites pass, including resource
  alias, deferred readback, completion, async releases and protection leases. The
  exception is the exact native fixed-function oracle (renderer_fixed_submission:
  4 channel differences in 2,996 pixels). Box-averaged edge pixels are expected to
  differ there; the scaled path is supersampled by design.
- Scale 3 in-game:
  - the gameplay frame dumped at 1920x1440 shows clean geometry edges and HUD text
    where native is blocky;
  - clean runs (render_scale3_01: 54.6 fps).
- Cost, quiet AB/BA declared first (rs_ab_result.json): scale 2 vs native with
  hand-off and widescreen, median mean 17.40 -> 18.17 ms (+4.4%). That is over the
  2% bound set for making it the default, so the default stays native.
- Not done: an in-game toggle (needs target recreation), and a separate horizontal
  scale for widescreen.

## 2026-11-29: menu setting and current cost

- **Setting.** F1 > Graphics chooses 1x–4x, saved to the profile's `settings.ini`. It applies
  at the next start; `--render-scale` on the command line overrides it.
- **Cost.** With the specialised pixel shaders (docs/PS_SPEC.md), the GPU is no longer
  the limit at 640×480, and single Chop Shop runs show little cost:
  - 1x about 14 ms, 2x 16.2 ms and 3x 13.7 ms (`rs2_01`, `rs3_01`, one run each);
  - a 3x run with a frame dump gave 13.9 ms.

  These are single runs, not an AB/BA, so the default stays 1x.
- **Image.** The 3x dump (`private/test_evidence/rs_frame_3.bmp`, 1920×1440) is sharp and
  correct.
