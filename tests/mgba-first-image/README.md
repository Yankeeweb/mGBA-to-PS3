# mGBA PS3 audio + controller integration test — event queue V2

This candidate is based on feature/gba-pad-input-loop and adds the isolated PS3 audio output path from feature/audio-ps3-frontend. It keeps the existing RSX presentation and DualShock 3 input loop together in one package.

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

- mGBA sends stereo signed 16-bit samples through mAVStream.postAudioBuffer.
- The frontend drains mGBA's audio buffer after each audio batch.
- Linear resampling converts the core rate (normally 32,768 Hz) to 48,000 Hz.
- The PS3 audio notification event queue drives a dedicated PPU audio worker.
- The worker interprets `readIndex` as the address of the 64-bit playback counter, matching the separately audible Tone Diagnostic V1 path.
- Four 256-frame blocks are kept ahead of playback.
- A single-producer/single-consumer ring queue transfers resampled samples from the mGBA callback to the audio worker.
- The core audio rate (normally 32,768 Hz) is linearly resampled to 48,000 Hz.
- If audio initialization fails, video and controller input continue silently.

## Hardware test

This is an experimental V2 source candidate. The standalone PS3 tone test was heard on the console, but this integrated build still requires a successful CI build and direct hardware validation.

1. Use the same known test ROM at /dev_hdd0/ROMS/mgba_test.gba (Final Fantasy Tactics Advance).
2. Launch mGBA PS3 audio + controller test.
3. Use the DualShock 3 to move through the in-game language selection menu.
4. Listen for the menu selection/confirmation sound while confirming the image remains undistorted.
5. Exit with Start + Select.

Log: `/dev_hdd0/tmp/mgba_ps3_audio_pad_test.txt`.

Expected additional audio diagnostics: `AUDIO_EVENTS_RECEIVED`, `AUDIO_BLOCKS_WRITTEN`, `AUDIO_LATE_BLOCKS`, `AUDIO_SAMPLES_QUEUED`, `AUDIO_QUEUE_DROPPED`, and `AUDIO_UNDERRUN_FRAMES`.

Logs can confirm callbacks, port startup, and queued samples. Only direct listening on the PS3 can confirm audible sound.