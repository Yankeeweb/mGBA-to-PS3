# mGBA PS3 — RSX Smoke Test

Standalone diagnostic test for the next project milestone. It does not link or modify mGBA.

## What it checks

- Creates an RSX context using the pinned PSL1GHT SDK.
- Reads the active video mode and configures an XRGB display surface at that same resolution.
- Allocates and registers two RSX-local display buffers.
- Fills both buffers on the PPU with an eight-bar color pattern and black/white calibration bands.
- Queues the first VSYNC flip and waits for completion.
- Keeps the pattern visible until Cross is pressed or the system requests exit.

The test intentionally avoids shaders, textures, rsxkit, and mGBA. This isolates display initialization, display-buffer registration, CPU writes to RSX local memory, and scanout/flip.

## PS3 test

Install the generated PKG with HEN enabled and launch **mGBA PS3 RSX Smoke Test**. The expected visible result is eight vertical color bars (white, yellow, cyan, green, magenta, red, blue, black), with alternating black/white calibration stripes at the top and bottom. Press Cross to exit.

The log is written to:

\`/dev_hdd0/tmp/mgba_ps3_rsx_smoke.txt\`

Expected terminal stages:

\`\`\`text
STAGE=RSX_INIT_OK
STAGE=VIDEO_CONFIGURED
STAGE=DISPLAY_BUFFERS_OK
STAGE=FIRST_FLIP_DONE
STAGE=COLOR_PATTERN_PRESENTED
STAGE=RSX_FINISH_OK
\`\`\`

A successful CI build is not proof of video output. The milestone is accepted only after the user confirms the pattern is visible on the physical PS3 and supplies the log.

## Dependencies and provenance

Uses the RSX/video/pad APIs exposed by the pinned PSL1GHT SDK. The initialization and double-buffer/flip sequence follows the upstream \`samples/graphics/rsxtest\` sample, simplified to CPU-filled display buffers. No rsxkit code is copied or linked.
