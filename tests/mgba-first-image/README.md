# mGBA PS3 audio + controller — audio/core cost diagnostic V1

This diagnostic is based on the existing audio + controller integration and the PPU-overlap frame loop. It changes measurement only; it does not intentionally change the video path, audio resampler, audio queue policy, controller mapping, core timing policy, or RSX presentation.

## Hardware-visible behavior retained

- Same GBA ROM path: `/dev_hdd0/ROMS/mgba_test.gba`.
- Same RSX buffers, XRGB presentation and frame scaling.
- Same DualShock 3 mapping: Cross=A, Circle=B, D-pad, L1=L, R1=R.
- Same Start+Select exit chord.
- Same mGBA audio callback, linear resampler, PS3 audio port, notification event queue and worker.

## New per-window measurements

The log remains at `/dev_hdd0/tmp/mgba_ps3_audio_pad_test.txt`.

- `PERF_AUDIO_CALLBACK_CALLS`: callback invocations during the window.
- `PERF_AUDIO_CALLBACK_AVG_US` / `PERF_AUDIO_CALLBACK_MAX_US`: callback time, including buffer drain and resampling.
- `PERF_AUDIO_WORKER_EVENTS`: audio events serviced during the window.
- `PERF_AUDIO_WORKER_AVG_US`: worker processing time per serviced event, including block fill.
- `PERF_AUDIO_WORKER_MAX_US_TOTAL`: maximum worker processing interval observed since startup.
- `PERF_AUDIO_QUEUE_AVG_FRAMES`, `PERF_AUDIO_QUEUE_MIN_FRAMES`, `PERF_AUDIO_QUEUE_MAX_FRAMES`: queue occupancy sampled after each mGBA audio callback.
- `PERF_AUDIO_UNDERRUN_FRAMES`: underrun frames added during the current performance window.

Existing `PERF_CORE_AVG_US`, `PERF_DRAW_AVG_US`, `PERF_WAIT_FLIP_AVG_US`, frame rate and total-frame timings remain in place.

## Interpretation cautions

- Callback time is included within `core->runFrame()`; do not add callback time to core time as if it were independent.
- Worker time is asynchronous and is not equivalent to total CPU utilization.
- Queue occupancy is sampled at callback completion, not continuously.
- Queue extrema are per-window; worker maximum is cumulative.
- An underrun counter is a count of audio frames filled with silence, not a direct measurement of audible dropout duration.
- A successful build or plausible log is not proof of correct video/audio behavior on a physical PS3.

## Test protocol

Use the same FFTA test scene and same console configuration as the preceding run. Let the game run long enough to produce at least 20 complete 300-frame windows. Do not change display settings, controller activity, or game scene during comparison.

The diagnostic does not disable audio. A separate audio-off baseline should only be prepared as a distinct experimental build after this instrumented run is analyzed, so the audible build remains intact.

## Validation status

This is an experimental diagnostic candidate. CI must pass and the resulting PKG must be inspected before installation. Physical validation of image, sound, controls and sustained speed remains required.
