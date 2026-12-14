# Native audio output investigation

Update after f90a367: the C/JIT divergence below is resolved by the focused
conditional-execution correction documented in AUDIO_DSP_CONDITIONAL.md.
The image-alias fix and remaining output/performance gates still apply.

After checkpoint 8079933, the output gate exposed a real defect. Keep GP/JIT
opt-in; initialization equivalence alone is insufficient for audio acceptance.

## Verified boundaries

`xemu_processors_01` captures the original listener entry with read-only GDB
hardware breakpoints: GP reset is 3, EP reset is 0. The isolated reference exits
normally via QMP in 17.766 seconds. For this captured state, the pinned xemu
monitor uses the processed GP front pair. EP is not needed for this state;
later states and surround modes have not been checked.

`gp_native_output_01` drives the real native GP adapter, MMIO, physical resolver
and monitor with the retained complete-graph fixtures. Only the physical speaker
device is a recording sink. Both C and JIT match all 640,000 stereo sample frames
across impulse/noise runs. Each run submits 625 blocks of 256 frames, without
drops/duplication. Muting produces silence. Deliberately clearing the frame
before submission differs in 635,442 bytes, rejecting the broken-route control.

## Real output failure and localization

`gp_jit_host_output_01` records 20 seconds of native startup in 27.203 seconds,
without navigation. Of 1,920,000 channel samples, 901,470 hit a rail; the signal
develops a strong negative DC offset. XAudio2 refuses no blocks, reports five
underruns and one accounted 41.6-ms startup starvation. This is a failing audio
quality result, not speaker fidelity acceptance. Harness termination is expected.

The new optional `PUNISHER_GP_TRACE` recorder retains 3,000 active frames plus
MMIO, physical bus traffic, registers and float VP inputs (256-MiB hard cap).
It is off by default. `gp_trace_fixture_01` replays exact bus/output bytes with
both cores; their cycle counters differ, which is reported separately. Zeroed
input fails the bus-write comparison. Its original strict cycle-count failure
is retained; data equivalence must not be confused with cycle accounting.

`gp_clipping_trace_01` is a 66,886,416-byte real native stream. The JIT replays
all 671,592 records and 3,075,072 output words exactly. Its input is already
distorted: front-channel means -0.55335 and -0.76986; input rail counts match
the output counts. The C interpreter diverges at frame 279 on a scratch read:
it asks for physical 01aa3640 where JIT recorded 01aa3590, both 64 bytes.
This remains an unresolved dynamic-update equivalence gate. The C zero-input
control is inconclusive because its positive replay already fails. Do not
erase this failure or claim full native C/JIT equivalence from static fixtures.

`gp_voice_source_01` records samples before filtering. Voice 74 is unsigned
8-bit stereo at 44.1 kHz, source physical 00a8f340, resolver class `win`.
Its raw samples already have strong negative DC. Silent auxiliary voices
64-67 are zero. The defect is before GP effects and the host output route.

## Original comparison and proven alias fix

Focused read-only Ghidra exports are in private/analysis/audio_format_01..03
and movie_audio_01. Original normalization in `xemu_wave_format_01` also uses
8-bit stereo, so changing the format would be incorrect.

`xemu_movie_pcm_01` captures eight original unlocks, then exits via QMP in
21.875 seconds. The first 53,248-byte buffer contains only 0x80 (correct U8
silence). The next 53,248-byte decoded buffer has mean 127.54, no zero bytes,
and normal centered samples. Subsequent partial fills are also centered.

00a8f340 is in the XBE's writable .data/BSS range. Passive normalization and
unlock observers preserve original instructions, registers and stack. On exe
f4a442be65df780049499539686fb543808d1fc7c35b7c2acda0ece7cf4431a2,
native_movie_pcm_01 matches the original U8 format, all 53,248 silence bytes,
and all 89,792 captured decoded bytes exactly. The comparison joins different
partial-fill sizes and stops before a wrapped unlock; it does not assume the
wrapped second span has already been filled. The decoder is correct for this
captured prefix. The APU was reading the other, contiguous backing page.

The same exe and JIT DLL with the existing RECOMP_CONTIG_AVOID_IMAGE=1 option
(native_movie_pcm_avoid_01) changes the source classification from win to img.
CPU bytes still match the original exactly. Five seconds of host output change
from 69,659 clipped channel samples/480,000, mean -19,626.04, RMS 24,083.75,
to zero clipped samples, mean -119.50, RMS 1,193.05, peak 8,704. These are
startup samples with different host scheduling, not time-aligned output hashes.
This establishes the memory alias as the cause of the severe movie distortion.

Patch 42 adds strict mode 2 to the existing exclusion policy: allocator range
exhaustion refuses instead of falling back into the image. Exact-address
ordinal-166 requests also pass through the checked allocator in strict mode.
The project initializes mode 2 unless explicitly overridden. Modes 0/1 retain
their previous overlap/preference behavior for controls. No APU resolver
priority, sample format, original decoder or DSP instruction is changed.

The synthetic audio_image_policy_0/1/2 tests reproduce the old overlap, verify
strict refusal under constrained physical ranges, preserve image bytes and
window metadata, cover exact-address bridge requests, and verify free/reuse.
All three pass, together with the existing heap alias and graphics tests.
The initial fixture mistakenly omitted the game's heap-reclamation setting;
its free/reuse failures are retained in image_tests.log, corrected in
image_tests_02.log. No runtime change was made to satisfy that fixture error.

Strict-build exe: 494c572e0af7da6388748d51561ec57082d472928704394824172def5cbe6d3a.
Build receipt/logs: audio_image_native_build_01. The first sandboxed MSBuild
attempt stalled before compiling and was stopped; build_02.log records the
successful normal-permission build. Python debugger/patch/benchmark/launcher
checks: 28/28. Full native regression: 72/72 in 110.40 seconds.

native_movie_pcm_strict_01 records 20 seconds in 27.5 seconds. The same 89,792
decoded bytes match xemu. Output mean is -99.48, RMS 4,843.09; the first 19
seconds have no rail samples, with 3,140 in the final second (0.164% overall).
The former severe DC/clipping defect is removed; the final transient is not
yet compared to original output. Host accounting reports no refused blocks,
one underrun and one 53.4-ms startup starvation. No speaker-fidelity claim.

gp_strict_replay_01 replays all 662,542 records and 3,129,344 output words with
JIT exactly, including 3,000 active frames. VP input and GP output have zero
rails in that trace. C still diverges at frame 368: physical read 01aa3060
versus recorded 01aa2fb0, 64 bytes. Zero input fails JIT at frame 732; C's
negative control is explicitly inconclusive because its positive replay fails.

audio_image_unpaused_01 completes 300 stationary Crackhouse intervals, exit 0,
123.344 seconds, no faults, unchanged fixture. scene00002.bmp was inspected:
expected unpaused room, Frank, score 0002276 and pistol 008. Acceptance is in
visual_acceptance.json; the original benchmark report is unchanged. FPS is
23.4355, mean 42.6703 ms, p95 50.5427 ms. This is below the earlier different
build's 27.1028 fps; do not claim a speed improvement or a causal same-build
comparison. Contiguous peak 46,008 KiB, high-water 64,300 KiB, no refusals.
The strict allocation gate preserves this scene but has limited pool headroom.

The separate live C/JIT scratch-address difference was subsequently resolved;
see AUDIO_DSP_CONDITIONAL.md. GP/JIT remains opt-in pending wider output
acceptance. Fixing the PCM alias and interpreter instruction does not establish
full audio fidelity or campaign stability. Attribute remaining performance
with measurements; do not infer a new bottleneck from the FPS number alone.

Current tested diagnostic exe before PCM observers:
`c7c61a8e325b3c6c33d786b0561696481126b2648ca56f5e148a25dade2c3886`.
Three GP runtime/mapping tests pass, and 12 read-only debugger tests pass.
The preceding complete native regression was 69/69; no new FPS/playthrough.

## Mono menus and gameplay (2026-12-10, GitHub issue #4)

Captures (RECOMP_AUDIO_WAV) showed stereo intro movies, then L == R bit-identical from the
menus on. Every 3D voice uses HRTF. Framework patch hrtf-stereo fixes three defects
inherited from xemu's VP:
- the game writes symmetric HRTF entries at start, then rewrites them about 13,000 times,
  mostly asymmetric with ITD +/-5. A voice took its entry only at setup. Entries now carry
  a generation; a voice re-applies its entry when the handle or generation changes;
- hrtf_filter_set_target_params stopped at the first unity/zero coefficient (`break`),
  dropping the right ear (now `continue`);
- the game routes the HRTF submixes to 6, 8, 7, 9 (XTLK front-left, back-left,
  front-right, back-right): slots 0-1 are the left ear, 2-3 the right. The VP fed slots
  L,R,L,R, mixing both ears into every speaker.
Result (audio_stereo_14): intro unchanged, centred menu music L == R (expected), gameplay
L/R correlation 0.49-0.94, 0 faults. The apu_vp test now uses DirectSound's routing.
2026-12-14: the HRTF taps themselves were decoded wrongly until then; see docs/SURROUND.md.
