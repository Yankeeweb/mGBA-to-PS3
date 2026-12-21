# mGBA PS3 — RSX Smoke Test

Standalone diagnostic test for the video-output milestone. It does not link or modify mGBA.

## Hardware result so far

The first PKG (workflow run 50805034253) initialized RSX, configured video, registered two display buffers, submitted a flip and reached its exit/finish log stages. On the user's physical PS3 Super Slim, however, the screen remained black from launch and the console became unresponsive until reboot. Therefore the first test is **not accepted as a working display test**.

## Changes in V2

V2 is a corrective diagnostic, not a claim that the issue is solved:

- Follows the upstream PSL1GHT `samples/graphics/videoTest` ordering: create RSX context, read and validate active video state, wait for RSX idle using backend labels, then configure video.
- Uses a tightly packed XRGB pitch of `resolution.width * sizeof(u32)`, as in the upstream sample. At 1920 pixels this is 7680 bytes, not 8192.
- Verifies the display remains enabled and reads back the configured video format and pitch.
- Checks the return values from display-buffer registration and the first flip.
- Adds a timeout to the RSX-idle label wait.
- Frees RSX buffers before finishing the RSX context.
- Logs each validation stage separately.

## What it checks

- Creates an RSX context using the pinned PSL1GHT SDK.
- Reads the active video mode and configures an XRGB display surface at that same resolution.
- Allocates and registers two RSX-local display buffers.
- Fills both buffers on the PPU with an eight-bar color pattern and black/white calibration bands.
- Queues the first VSYNC flip and waits for completion.
- Keeps the pattern visible until Cross is pressed or the system requests exit.

The test intentionally avoids shaders, textures, rsxkit, and mGBA. It isolates display initialization, display-buffer registration, CPU writes to RSX local memory, and scanout/flip.

## PS3 test

V2's CI build and package inspection passed in [workflow run 50809093551](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/50809093551). The PKG is 52,080 bytes; SHA-256: `b7f2d8dc04e8e2eba0b4028cd9734f17ebdfbb0798f14926104295a15fe36dc5`. This still does not establish that it works on physical hardware. If you choose to test it, install with HEN enabled and launch **mGBA PS3 RSX Smoke Test V2**. The expected visible result is eight vertical color bars (white, yellow, cyan, green, magenta, red, blue, black), with alternating black/white calibration stripes at the top and bottom. Press Cross to exit.

The log is written to:

`/dev_hdd0/tmp/mgba_ps3_rsx_smoke.txt`

Important stages include:

```text
STAGE=RSX_INIT_OK
STAGE=RSX_IDLE_OK
STAGE=VIDEO_CONFIGURED
DISPLAY_PITCH=7680
STAGE=DISPLAY_BUFFERS_OK
STAGE=FIRST_FLIP_DONE
STAGE=COLOR_PATTERN_PRESENTED
STAGE=RSX_FINISH_OK
```

A successful CI build or a `COLOR_PATTERN_PRESENTED` log is not proof of video output. The milestone is accepted only after the user confirms the pattern is visible on the physical PS3 and supplies the log.

## Dependencies and provenance

Uses RSX/video/pad APIs exposed by the pinned PSL1GHT SDK. Initialization and double-buffer/flip ordering are based on upstream `samples/graphics/videoTest` and `samples/graphics/rsxtest`. No rsxkit code is copied or linked.
