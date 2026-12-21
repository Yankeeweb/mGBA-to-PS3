# PS3 hardware validation: video control
Date: 2026-12-21. PS3 Super Slim, HEN 3.6.0, firmware 4.93.
The user installed the standard PKG and saw vertical color bars, then returned automatically to XMB. This is a physical observation, not an inference from a log.

## Exact device log
```
MGBA-PS3-UPSTREAM-VIDEOTEST-CONTROL
STAGE=MAIN_REACHED
STAGE=RSX_INIT_OK
STAGE=RSX_IDLE_OK
VIDEO_WIDTH=1920
VIDEO_HEIGHT=1080
VIDEO_PITCH=7680
STAGE=VIDEO_CONFIGURED
STAGE=DISPLAY_BUFFERS_OK
STAGE=FIRST_FLIP_SUBMITTED
STAGE=AUTO_TIMEOUT_EXIT
STAGE=RSX_FINISH_OK
FRAMES_SUBMITTED=601
```

## Scope
Control artifact: mgba-ps3-videotest-control, run 50848846567.
Visible output and automatic exit confirmed. 601 submissions include the initial flip, not a measurement of displayed frames or FPS. No mGBA, audio, input gameplay or sustained emulation validated by this test.
PkgLens reported SHA-1, CMAC and ECDSA FAIL for the standard package; it nevertheless installed and ran on this HEN setup. Cryptographic validity remains unresolved; do not infer validity from execution.

## Next integration
Preserve this control unchanged. Start from its graphics path, add mGBA core, load /dev_hdd0/ROMS/mgba_test.gba, copy framebuffer to display buffer. Keep automatic exit and log. First target visible GBA image; audio and input deferred. Previous V1/V2/V3 black-screen tests are not known-good graphics baselines.
