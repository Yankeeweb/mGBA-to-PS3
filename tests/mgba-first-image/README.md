# mGBA PS3 audio + controller integration test

This test line combines the PS3 RSX/GPU presentation path, DualShock 3 input and mGBA audio output. The FAST + GPU candidate is the current comparison baseline; do not replace the visible GPU video path with CPU blitting.

## Controller mapping

| PS3 controller | GBA |
|---|---|
| Cross | A |
| Circle | B |
| Select | Select |
| Start | Start |
| D-pad | D-pad |
| L1 | L |
| R1 | R |
| Start + Select together | Exit emulator |

## Audio path

- mGBA sends stereo signed 16-bit samples through `mAVStream.postAudioBuffer`.
- The frontend drains the core audio buffer and resamples from the GBA rate (normally 32,768 Hz) to 48,000 Hz.
- The PS3 audio notification event queue drives a dedicated PPU audio worker.
- The worker uses the playback counter mechanism verified by the standalone audible Tone Diagnostic V1.
- A producer/consumer ring queue transfers samples from the mGBA callback to the audio worker.
- If audio initialization fails, video and controller input should continue silently.

## Hardware observations

- The standalone tone diagnostic was audible on the user's PS3.
- The integrated mGBA audio path subsequently produced audible game sound.
- The user still reports slow overall gameplay. Audible output is not proof of correct synchronization or full-speed emulation.
- FAST + GPU and VIDEO-B GPU test logs showed approximately 59.9 presentation FPS. This must not be treated as proof of 100% GBA emulation speed.
- FAST + GPU wrote 79,092 audio blocks in the measured TXT. Preserve that corrected count in comparisons.

## Next measurements

Record, for equal-duration runs and the same game scene:
- Core frames/cycles and elapsed wall-clock time.
- Presentation FPS and flip wait separately.
- Audio queue occupancy (minimum/maximum/average).
- Samples produced, consumed, dropped, and underrun frames.
- Audible clicks, gaps, latency, and subjective gameplay speed.

Do not introduce adaptive rate control until these measurements are available. Any rate-control experiment must use a separate branch/build and preserve the current known-visible video path.

Log for the earlier integrated audio test: `/dev_hdd0/tmp/mgba_ps3_audio_pad_test.txt`.
