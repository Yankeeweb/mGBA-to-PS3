# mGBA PS3 — Test 04: RSXKit XRGB8888 isolation

This is a diagnostic build, not a claim that the video path is fixed.

## Exact change from test 03

- Removes the incorrect red/blue channel-swap conversion used by the previous RGB565 experiment.
- First presents a diagnostic pattern written directly as known XRGB8888 values, bypassing mGBA and RGB565 conversion.
- Then expands each mGBA-native RGB565 game pixel on the CPU into a 32-bit `0x00RRGGBB` value.
- Uploads both buffers with `RSXKIT_XRGB8888`, whose expected PS3 byte layout is X, R, G, B.
- Keeps RSXKit's texture upload, blit, scaling, nearest filtering, active video mode, and frame loop otherwise unchanged.
- Does not call `videoConfigure` or request a new output resolution.

## Test identity

- Branch: `experiment/rsxkit-xrgb8888-isolation`
- PKG: `mgba_ps3_04_rsxkit_xrgb8888_isolation.gnpdrm.pkg`
- Content ID: `UP0001-MGBA00008_00-0000000000000000`
- Log: `/dev_hdd0/tmp/mgba_ps3_04_xrgb8888_isolation.txt`
- ROM: `/dev_hdd0/ROMS/mgba_test.gba` (the existing FFTA test ROM)

## Diagnostic sequence

The app first presents a direct XRGB8888 eight-bar pattern for 120 display frames, then starts FFTA. This separates RSXKit's XRGB8888 upload/draw path from the later mGBA RGB565-to-XRGB conversion. The relevant log stages are:

- `STAGE=XRGB8888_UPLOAD_OK`
- `STAGE=XRGB8888_DIRECT_PATTERN_PRESENTED`
- `STAGE=DIAGNOSTIC_PATTERN_COMPLETE`
- `STAGE=FIRST_GAME_FRAME_RETURNED`
- `STAGE=XRGB8888_UPLOAD_FAILED` (only on upload error)
- `STAGE=LOOP_EXITED`
- `STAGE=RSXKIT_SHUTDOWN_OK`

## How to interpret the hardware result

- Correct bars and correct FFTA image: the RGB565 texture path/remap was the failing component; next compare performance and audio separately.
- Incorrect bars: the failure is below mGBA's game renderer, in the upload/texture/blit/presentation path or its state.
- Correct bars but corrupted FFTA: inspect the core framebuffer stride/content and the transition from diagnostic buffer to live core output.

CI success proves build and packaging only. It does not prove correct output on the PS3.

## Controls retained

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

No audio or persistent save support is added in this test.
