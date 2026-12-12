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
- Left and right are partly in opposite phase for sounds far to one side. That is the
  game's own crosstalk-cancelling DSP program: it happens between the DSP's input and
  its output, in stereo mode too (stereo_04). It is not changed.
- Linux (WSL, two-channel device): mixdown active in a live run; levels and clipping of
  the mixdown and the LFE filter (-6 dB at 120 Hz) checked numerically.
- Checked by measuring the recorded channels on a device with 8 channels, not by ear on
  a real 5.1 set.

Diagnostics: `PUNISHER_GP_BINS=1` logs every mix bin's level and the left/right
correlation each second; `RECOMP_AUDIO_WAV` writes a six-channel file in this mode.

## Open: what stereo leaves out

In stereo (the default) the runtime plays only mix bins 0 and 1, as xemu does. 3D sounds
are complete there, but 2D sounds (music, interface) also sit in the centre and back bins
(stereo_04). On the console the second DSP made the stereo signal, and may have mixed those
in, which would make 2D sounds louder against 3D ones than they are here. Not checked
against real hardware or that DSP's program; stereo is unchanged for now.
