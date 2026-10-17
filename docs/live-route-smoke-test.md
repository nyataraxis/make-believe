# First hardware diagnostic results

On 2026-10-17 the user ran the Zig-built `morph_stream.exe` with the AT2020USB-X capture endpoint and the VB-Audio `CABLE Input` render endpoint. Both endpoints had previously enumerated as 48 kHz float. The executable used the source from commit `91cca99`; subsequent changes add optional output recording and more detailed counters.

The first two runs are user-supplied console results without an accompanying recording. A subsequent run with the output-recording option is documented below. Independent reception through `CABLE Output` remains unverified.

| Run | Pitch / formant ratios | Output underrun frames | Capture discontinuity flags | Startup silence frames | Reported DSP delay |
| --- | --- | ---: | ---: | ---: | ---: |
| 10 seconds | 1.0 / 1.0 | 512 | 2 | 10,176 | 44 ms |
| 20 seconds | 1.5 / 1.1 | 0 | 1 | 20,736 | 52.875 ms |
| 20 seconds, recorded | 1.5 / 1.1 | 0 | 1, first packet only | 29,376 | 52.875 ms |

Both runs reported zero input overflow, nonfinite input/output samples, and limited input/output samples. The first run's missing 512 output frames represent approximately 10.67 ms at 48 kHz; their location within the run was not recorded. Startup silence represents initial zero-filled output, not an end-to-end latency measurement. The requested duration includes thread and device initialization, so frame counts need not equal the requested seconds multiplied by 48,000.

The original discontinuity counter combines first-packet and subsequent flags. Microsoft's [buffer flag documentation](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/ne-audioclient-_audclnt_bufferflags) says a discontinuity may reflect a stream transition or timing glitch. These totals do not tell us when the flags occurred or whether there was an audible interruption. The updated executable preserves the total while reporting first-packet flags separately, and reports the first and last output-underrun times relative to render startup.

## Original console output

```text
captured_frames=469440 rendered_frames=478656 processed_blocks=915 input_overflow_frames=0 output_underrun_frames=512 startup_silence_frames=10176 capture_discontinuities=2 nonfinite_input_samples=0 limited_input_samples=0 nonfinite_output_samples=0 limited_output_samples=0 algorithmic_delay_ms=44
captured_frames=936960 rendered_frames=956736 processed_blocks=1829 input_overflow_frames=0 output_underrun_frames=0 startup_silence_frames=20736 capture_discontinuities=1 nonfinite_input_samples=0 limited_input_samples=0 nonfinite_output_samples=0 limited_output_samples=0 algorithmic_delay_ms=52.875
```

## Remaining checks

- Record a paired dry/processed utterance using `--record-input` and `--record`, then compare formant and backend/window settings using that same source recording. The user's first listening report below identifies mechanical pitch quality as an open issue.
- Repeat for 60 seconds and inspect the new first-packet, later-discontinuity, and underrun timing counters.
- Independently confirm a receiving application's microphone gets `CABLE Output`; the internal WAV contains the mono samples submitted to WASAPI, not a separate capture of the cable.
- Measure physical loopback latency and implement the longer reliability diagnostic needed for the 30-minute gate. The reported DSP delay excludes device and cable buffering.

## First recorded output and listening result

The user ran commit `5cfb5e8` with the optional recording flag. All rendered frames were saved, with zero recording drops, output underruns, input overflow, nonfinite samples, or sample limiting. The single capture discontinuity was on the first packet; no later discontinuities were reported. This locates the flag without establishing that it was harmless.

```text
captured_frames=928800 rendered_frames=956736 processed_blocks=1813 input_overflow_frames=0 output_underrun_frames=0 startup_silence_frames=29376 capture_discontinuities=1 nonfinite_input_samples=0 limited_input_samples=0 nonfinite_output_samples=0 limited_output_samples=0 algorithmic_delay_ms=52.875 first_packet_capture_discontinuities=1 later_capture_discontinuities=0 output_underrun_events=0 first_output_underrun_ms=-1 last_output_underrun_ms=-1 recorded_frames=956736 recording_dropped_frames=0
```

The local `outputs/live-test-01.wav` was decoded independently: mono 48 kHz PCM16, 956,736 frames, 19.932 seconds, 1,913,516 bytes. Its SHA-256 is `e3e087494226300dcab6881b91cecec422d496bcd8613ac1b77981620e0464c1`. Sample peak is 0.41113 and whole-file RMS is 0.04487. These measurements validate file integrity and levels, not subjective quality.

User listening report: the recording sounded okay overall, but the pitch sounded very mechanical. No source/target calibration or quality acceptance is implied. The tested `--fixed 1.5 1.1` path bypasses pitch tracking and quantile mapping, applies the same ratios throughout speech, and has no note quantization. The current diagnostic does not provide a separate protected unvoiced/dry path. The processed recording alone cannot isolate which processing stage produced the reported artifact; optional dry capture was added to support controlled comparisons.
