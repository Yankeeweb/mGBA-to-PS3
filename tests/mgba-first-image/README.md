# mGBA + RSXKit live integration — Final Fantasy Tactics Advance test ROM

This branch joins the already validated mGBA GBA core path with the standalone RSXKit RGB565 presentation path. The user's actual hardware test ROM is **Final Fantasy Tactics Advance (FFTA)**. The path below is only its configured filename; it does not imply that the ROM is Pokémon or another title.

## What this candidate does

- Initializes the pinned mGBA GBA core and loads `/dev_hdd0/ROMS/mgba_test.gba` (the file contains the user's FFTA ROM).
- Runs the emulated GBA frame loop continuously.
- Sends mGBA's native 240×160 RGB565 framebuffer directly to `rsxkit_fb_upload`; no CPU RGB565-to-XRGB8888 expansion is performed in the frontend.
- Applies a local RSXKit patch that gives the uploaded texture a row pitch aligned to its actual format (RGB565: 512 bytes for 240 pixels), while reserving enough memory for the library's maximum 32-bit format.
- Presents with RSXKit using nearest-neighbour integer scaling and a 3:2 GBA display aspect.
- Retains the existing DualShock 3 mapping and Start+Select exit chord.
- Services the PS3 system utility callback and returns through the normal application shutdown path.

## Existing controller mapping (retained)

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

The mapping is passed to mGBA through `core->setKeys(core, keys)`. It was already present in the prior controller-input branch; this integration reuses it rather than adding a second input implementation.

## Video-mode preservation

The build pins RSXKit v0.1.0 and applies `patches/rsxkit-preserve-video.py`. That patch initializes RSXKit from the currently active PS3 video mode and avoids calling `videoConfigure` during initialization. This is the behavior exercised by the standalone RGB565 test that the user confirmed:
- the pattern appeared,
- the XMB resolution did not change,
- the application returned normally to the XMB.

## Build and hardware status

The integration workflow is `.github/workflows/mgba-rsxkit-live-ppu.yml`.

A successful CI build will prove compilation, linking, and packaging only. The integrated PKG still requires a separate PS3 HEN test. In particular, the following are not yet claimed as hardware-validated by this branch:
- visible mGBA game image through RSXKit,
- sustained frame pacing,
- controller behavior in the integrated build,
- clean exit after a sustained gameplay session.

## Test setup

Place an uncompressed GBA ROM at:

`/dev_hdd0/ROMS/mgba_test.gba`

Log:

`/dev_hdd0/tmp/mgba_ps3_first_image.txt`

Important log stages:
- `STAGE=RSXKIT_INIT_OK`
- `STAGE=RSXKIT_FB_CREATE_OK`
- `STAGE=CORE_INIT_OK`
- `STAGE=ROM_LOAD_OK`
- `STAGE=PAD_INIT_OK`
- `STAGE=FIRST_GAME_FRAME_RETURNED`
- `STAGE=RGB565_UPLOAD_OK`
- `STAGE=RGB565_DIAGNOSTIC_PATTERN_PRESENTED`
- `STAGE=LOOP_EXITED`
- `STAGE=RSXKIT_SHUTDOWN_OK`

No audio or persistent save support is added in this step.
