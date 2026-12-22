# RSXKit Test 05 — XRGB8888 without mGBA

This is a clean isolation test for the XRGB8888 texture upload/draw path.

## Why this test exists

Test 04 showed distorted direct XRGB8888 bars, but its program had already initialized mGBA, opened and loaded the ROM, and reset the core before drawing those bars. The bars bypassed mGBA's pixel conversion and game renderer, but did **not** bypass mGBA initialization or its memory allocations. Therefore Test 04 did not fully isolate RSXKit.

Test 05 removes mGBA completely. It keeps the same 240×160 framebuffer size, XRGB8888 pixel layout, RSXKit upload/draw API, integer scaling, nearest filtering, 3:2 aspect ratio, active-mode preference, and presentation loop.

## Test identity

- Branch: `experiment/rsxkit-xrgb8888-no-core`
- On-screen/app title: `RSXKit Test 05 XRGB8888 no core`
- PKG: `rsxkit_test05_xrgb8888_no_core.gnpdrm.pkg`
- Content ID: `UP0001-RSXK00003_00-0000000000000000`
- Log: `/dev_hdd0/tmp/rsxkit_test05_xrgb8888_no_core.txt`
- No ROM is opened; mGBA is not linked or initialized.

## Expected image

At 1080p: centered 1440×960 image, 6× integer scale. The top half has eight vertical bars in this order: black, red, green, blue, white, yellow, cyan, magenta. The lower half is a neutral grayscale ramp from black to white. At 720p the image is 960×640 (4×).

## Controls

- Cross or Circle: exit.
- XMB exit: sysutil callback.

## Interpretation

- If this XRGB8888 test is correct, but Test 04 is distorted, mGBA initialization or its allocations/state interaction becomes the leading suspect.
- If this XRGB8888 test is also distorted, the issue is isolated to the XRGB8888 format/upload/texture/blit path or RSXKit state, independent of mGBA.
- The already validated standalone RGB565 test remains the control case. It does not, by itself, prove XRGB8888 works.

The app preserves the current XMB mode preference and does not call `videoConfigure` itself. CI success proves build/packaging only; acceptance requires visual confirmation on the physical PS3.

## Log stages

`STAGE=MAIN_REACHED`, `STAGE=RSXKIT_INIT_OK`, `STAGE=RSXKIT_FB_CREATE_OK`, `STAGE=XRGB8888_UPLOAD_OK`, `STAGE=CONTINUOUS_PRESENTATION_STARTED`, `STAGE=EXIT_REQUESTED`, `STAGE=RSXKIT_SHUTDOWN_OK`.
