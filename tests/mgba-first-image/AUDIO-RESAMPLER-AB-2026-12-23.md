# Audio resampler A/B hardware test — 2026-12-23

This is an isolated experimental branch. It does not replace the last visually working build or the stable video path.

## Why two packages

Both packages use the same mGBA core revision, RSX presentation loop, RGB565-to-XRGB8888 scaling path, DualShock 3 mapping, PS3 audio port, event-queue worker, queue sizes, and buffer scheduling. The only intended runtime difference is the sample-rate conversion algorithm.

| Package | Resampler | Runtime log |
|---|---|---|
| `mgba_ps3_audio_baseline.pkg` | Existing 64-bit timeline interpolation | `/dev_hdd0/tmp/mgba_ps3_audio_baseline_test.txt` |
| `mgba_ps3_audio_fast.pkg` | 32-bit Q15 phase-accumulator interpolation | `/dev_hdd0/tmp/mgba_ps3_audio_fast_test.txt` |

The GNPDRM variants have matching names with `.gnpdrm.pkg`.

## What changed in the optimized candidate

The baseline computes a 64-bit source timeline and performs signed 64-bit division for every generated output sample. The candidate instead maintains a bounded phase accumulator and computes a Q15 interpolation fraction using a constant 32-bit divisor. It preserves linear interpolation and the 32,768 Hz to 48,000 Hz conversion target.

Both versions record total time spent inside mGBA's audio callback and callback count. This is diagnostic overhead and should be interpreted alongside the frame timing, not alone.

## Controlled PS3 test

1. Keep the same FFTA ROM at `/dev_hdd0/ROMS/mgba_test.gba`.
2. Install and run the baseline package first; test the same game scene for the same duration.
3. Retrieve its baseline log over FTP.
4. Exit, then install and run the fixed-point package; repeat the identical scene and duration.
5. Retrieve its fast log.
6. Compare sustained FPS, CORE average/max, DRAW average/max, WAIT_FLIP, audio callback time, queue drops, underruns, and—most importantly—actual sound and image quality on the TV.

Controller mapping remains Cross=A, Circle=B, Start+Select=exit.

## Acceptance rule

A faster log is not sufficient. The optimized build is only a candidate if the user confirms that FFTA remains visually correct, audio is audible without crackling or drift, controls work, and speed improves or remains stable over a sustained session. Do not promote either package to the stable branch based on CI success alone.
