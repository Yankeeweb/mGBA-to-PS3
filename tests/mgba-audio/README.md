# mGBA PS3 audio integration test

This is an isolated audio-enabled frontend build based on the preserved first-image integration commit. It does not modify the stable reference branch.

## Audio path

- mGBA GBA core produces stereo signed 16-bit samples through its `mAVStream.postAudioBuffer` callback.
- The frontend drains the core's `mAudioBuffer` after each generated audio batch.
- A lightweight linear resampler converts the core rate (normally 32,768 Hz) to the PS3 audio port rate (48,000 Hz).
- Samples are queued in a bounded PPU-side ring buffer.
- PSL1GHT audio outputs stereo float32 samples in 256-frame blocks through an 8-block audio port.
- The frontend polls the audio port read index and fills only blocks that are not currently being consumed.
- The audio port is stopped and closed during normal cleanup.

## Build and package

The dedicated workflow is `.github/workflows/mgba-audio-ppu.yml`; it builds a separately named PKG (`MGBA00008`) so the stable first-image package remains untouched.

## Hardware test

1. Install the generated PKG on a PS3HEN console.
2. Place a legally obtained GBA ROM at `/dev_hdd0/ROMS/mgba_test.gba`.
3. Launch **mGBA PS3 audio integration test**.
4. Listen for the game's music and sound effects while observing the video output.
5. Press Cross to exit, then inspect `/dev_hdd0/tmp/mgba_ps3_audio_test.txt`.

Important log fields:
- `STAGE=AUDIO_PORT_STARTED`
- `STAGE=MGBA_AUDIO_CALLBACKS_CONNECTED`
- `AUDIO_SOURCE_RATE`
- `AUDIO_SAMPLES_QUEUED`
- `AUDIO_QUEUE_DROPPED`
- `AUDIO_UNDERRUN_FRAMES`

A successful build or log is not proof of audible sound. The feature is only hardware-validated after listening on the PS3. The first implementation uses polling and linear resampling; timing quality and underruns must be assessed on hardware.
