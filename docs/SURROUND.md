# 5.1 surround sound — 2026-12-12 (GitHub issue #4)

The game has its own 5.1 mix, the one the Xbox sent out as Dolby Digital. The
Surround Sound option plays it on 5.1 or 7.1 speakers. Off by default; it applies at
the next start, because the game sets its sound up once.

Turn it on in Options > Recomp Options, in the F1 menu, in RecompLauncher, with
`surround=1` in settings.ini, or with `--surround` (`--stereo` turns it off for one run).

## How it works

- The game asks the console for its audio setting (`ExQueryNonVolatileSetting` 9,
  XC_AUDIO). The runtime answered "stereo"; with `RECOMP_AUDIO_SURROUND=1` it answers
  0x00010002, surround with Dolby Digital on.
- The game and its DirectSound then route by themselves: music to the front and back
  pairs, 3D sounds through their own front and back channels, dialogue and effects to
  the centre, and everything to the LFE.
- The audio DSP (GP) renders the channels in mix bins 0-5: front left, front right,
  centre, LFE, back left, back right. On the console the second DSP encoded them to
  Dolby Digital; here they go to the sound device as six PCM channels.
- The LFE is low-passed at 120 Hz (4th order), since the encoder kept only the bass.
- Windows: XAudio2 opens the device with its own channel count; six channels are sent
  if it has at least six. Linux: the same through SDL2. A device with fewer channels
  gets a stereo mixdown (centre and back at -3 dB, no LFE).
- Windows must have the speakers set up as 5.1 or 7.1 (Sound settings).
- Needs the audio DSP, so `--legacy-audio` stays stereo.

Framework patch `...-surround-output.patch`.

## Evidence (private/test_evidence/surround_01..05)

- Gameplay with the camera turning while firing: sounds move from the front pair to the
  back pair and the back left and right differ (surround_03, surround_04).
- Left and right were strongly in opposite phase, and these notes first blamed the game's
  crosstalk-cancelling DSP program. That was wrong: see the next section.
- Linux (WSL, two-channel device): mixdown active in a live run; levels and clipping of
  the mixdown and the LFE filter (-6 dB at 120 Hz) checked numerically.
- Checked by measuring the recorded channels on a device with 8 channels, not by ear on
  a real 5.1 set.

## Muffled, hollow sound (2026-12-14, GitHub issue #4)

A player with a real 5.1 set reported "everyone is in a tin can". The levels were right,
the sound was not. The APU code (from xemu) read the HRTF filter taps of 3D sounds as
two's complement / 128; the console reads them as sign-magnitude minifloats (40h is 1/16,
not 1/2). Every 3D sound (speech, shots, steps) went through a scrambled filter, and its
output also fed the centre, LFE and reverb. Measurements on a retail console by raddad772
for xemu PR 3105 (open; github.com/xemu-project/xemu/pull/3105) give the right values.
Framework patch `...-console-voice-filters.patch` takes over from it:

- HRTF taps decoded as minifloats and not normalised; taps and delay move to a new value
  within one frame (they took about 100 samples per e-fold); a 3D sound is mono;
- only routes 0-3 carry the two filtered ears. Centre, LFE and reverb get the sound itself;
- the HRTF submixes use their bin's headroom, not the HRTF headroom register;
- voice low-pass without the input scaling and waveshaping; parametric EQ; I3DL2
  low-passes (occlusion);
- 8-point Lagrange resampling instead of linear, which dulled 22 kHz speech.

Not taken over: exact attenuation curve, envelope timing, LFOs and multipass headroom.
`src/audio_hrtf.h` (SIMD) still equals the scalar code exactly (audio_hrtf_exact).

Same route before and after, gameplay (tin_surround/tin_stereo, hw_surround/hw_stereo):

| | Before | After |
|---|---|---|
| Left/right ear correlation at the DSP input, loud moments | -0.57 | +0.4 to +0.7 |
| Front left/right correlation at the output | -0.65 to -0.9 | +0.37 to +0.82 |
| Front, share of 0.2-3 kHz against the bass | about -13 dB | about -8 dB |
| Front, share of 3-8 kHz | about -27 dB | about -16 dB |

The fix applies to stereo too. Measured, not heard on a real 5.1 set here.

Diagnostics: `PUNISHER_GP_BINS=1` logs every mix bin's level and the left/right
correlation each second; `RECOMP_AUDIO_WAV` writes a six-channel file in this mode.

## Open: what stereo leaves out

In stereo (the default) the runtime plays only mix bins 0 and 1, as xemu does. 3D sounds
are complete there, but 2D sounds (music, interface) also sit in the centre and back bins
(stereo_04). On the console the second DSP made the stereo signal, and may have mixed those
in, which would make 2D sounds louder against 3D ones than they are here. Not checked
against real hardware or that DSP's program; stereo is unchanged for now.
