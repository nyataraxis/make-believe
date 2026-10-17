# First hardware diagnostic results

On 2026-10-17 the user ran the Zig-built `morph_stream.exe` with the AT2020USB-X capture endpoint and the VB-Audio `CABLE Input` render endpoint. Both endpoints had previously enumerated as 48 kHz float. The executable used the source from commit `91cca99`; subsequent changes add optional output recording and more detailed counters.

These are user-supplied console results. The user did not record or listen to `CABLE Output`, so they establish that the executable opened the endpoints and transferred frames, but do not establish audible output, voice quality, or independent virtual-cable reception.

| Run | Pitch / formant ratios | Output underrun frames | Capture discontinuity flags | Startup silence frames | Reported DSP delay |
| --- | --- | ---: | ---: | ---: | ---: |
| 10 seconds | 1.0 / 1.0 | 512 | 2 | 10,176 | 44 ms |
| 20 seconds | 1.5 / 1.1 | 0 | 1 | 20,736 | 52.875 ms |

Both runs reported zero input overflow, nonfinite input/output samples, and limited input/output samples. The first run's missing 512 output frames represent approximately 10.67 ms at 48 kHz; their location within the run was not recorded. Startup silence represents initial zero-filled output, not an end-to-end latency measurement. The requested duration includes thread and device initialization, so frame counts need not equal the requested seconds multiplied by 48,000.

The original discontinuity counter combines first-packet and subsequent flags. Microsoft's [buffer flag documentation](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/ne-audioclient-_audclnt_bufferflags) says a discontinuity may reflect a stream transition or timing glitch. These totals do not tell us when the flags occurred or whether there was an audible interruption. The updated executable preserves the total while reporting first-packet flags separately, and reports the first and last output-underrun times relative to render startup.

## Original console output

```text
captured_frames=469440 rendered_frames=478656 processed_blocks=915 input_overflow_frames=0 output_underrun_frames=512 startup_silence_frames=10176 capture_discontinuities=2 nonfinite_input_samples=0 limited_input_samples=0 nonfinite_output_samples=0 limited_output_samples=0 algorithmic_delay_ms=44
captured_frames=936960 rendered_frames=956736 processed_blocks=1829 input_overflow_frames=0 output_underrun_frames=0 startup_silence_frames=20736 capture_discontinuities=1 nonfinite_input_samples=0 limited_input_samples=0 nonfinite_output_samples=0 limited_output_samples=0 algorithmic_delay_ms=52.875
```

## Remaining checks

- Use the optional `--record` argument and listen to the processed output WAV for intelligibility, pitch stability, consonants, clicks, and vowel quality.
- Repeat for 60 seconds and inspect the new first-packet, later-discontinuity, and underrun timing counters.
- Independently confirm a receiving application's microphone gets `CABLE Output`; the internal WAV contains the mono samples submitted to WASAPI, not a separate capture of the cable.
- Measure physical loopback latency and implement the longer reliability diagnostic needed for the 30-minute gate. The reported DSP delay excludes device and cable buffering.
