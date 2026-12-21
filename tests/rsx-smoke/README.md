# mGBA PS3 — RSX Smoke Test

Standalone diagnostic test for the video-output milestone. It does not link or modify mGBA.

## Hardware result so far

V1 and V2 both reached their RSX/video/flip log stages on the user's physical PS3 Super Slim, but the user confirmed a black screen for both. V1 also left the console unresponsive until reboot. Neither version is accepted as a working display test. Do not repeat either PKG.

## V3 changes

V3 is a diagnostic revision, not a claim that HDMI output is fixed:

- Adds telemetry for the raw videoState.state, color space, resolution ID, scan mode, aspect, refresh-rate flags, connected video-device count, port type, device state, and available-mode count.
- Records the video configuration readback separately from the raw video state.
- Records the current mode's videoGetResolutionAvailability result.
- Uses the upstream videoTest first-flip convention: submit buffer 1 first, flush, wait for the flip status to become idle, then reset flip status.
- Adds a timeout around flip-status waiting.
- Fixes the V2 cleanup log terminator so RSX_FINISH_OK is written as a real newline.

### Important unresolved SDK ambiguity

The pinned PSL1GHT video.h declares VIDEO_STATE_DISABLED as 0 and VIDEO_STATE_ENABLED as 1. However, the upstream samples/graphics/videoTest/source/rsxutil.c checks if (state.state != 0) goto error immediately after a comment saying “Make sure display is enabled.” V3 preserves the sample's actual check to avoid an unverified behavioral change, but logs the raw value and device state so the next hardware result can resolve the discrepancy. This is a diagnostic uncertainty, not a confirmed root cause.

## What it checks

- Creates an RSX context using the pinned PSL1GHT SDK.
- Reads and logs active video/device information.
- Configures an XRGB buffer at the current resolution.
- Allocates and registers two RSX-local display buffers.
- Fills both buffers on the PPU with eight vertical color bars and black/white calibration bands.
- Submits the first flip using the same buffer-1-first convention as upstream videoTest.
- Waits for flip status and keeps the pattern visible until Cross is pressed or the system requests exit.

The test intentionally avoids shaders, textures, rsxkit, and mGBA. It isolates display initialization, display-buffer registration, CPU writes to RSX local memory, and scanout/flip.

## PS3 test

V3 CI build passed and the user inspected a V3 PKG with PkgLens. Its structure checks passed, but Header SHA-1, CMAC, and ECDSA checks failed; the screenshot does not identify which of the two same-size PKGs was inspected. See [the V3 PkgLens report](../../testing/pkg-integrity-analysis-2026-12-21-rsx-v3.md). Do not describe the package as cryptographically authenticated. A successful CI build, successful installation, or COLOR_PATTERN_PRESENTED log is not proof of video output. The milestone is accepted only after the user confirms the pattern is visible on the physical PS3 and supplies the log.

The log is written to:

/dev_hdd0/tmp/mgba_ps3_rsx_smoke.txt

V3 adds these diagnostic fields:

    VIDEO_DEVICE_COUNT=
    VIDEO_PORT_TYPE=
    VIDEO_DEVICE_STATE=
    VIDEO_STATE_RAW=
    VIDEO_RESOLUTION_ID=
    VIDEO_SCAN_MODE=
    VIDEO_ASPECT=
    VIDEO_REFRESH_RATES=
    VIDEO_CURRENT_MODE_AVAILABLE=
    VIDEO_STATE_AFTER_CONFIG=
    VIDEO_CONFIG_RESOLUTION=
    VIDEO_CONFIG_FORMAT=
    VIDEO_CONFIG_PITCH=
    STAGE=FIRST_FLIP_SUBMITTED
    STAGE=FLIP_STATUS_IDLE
    STAGE=COLOR_PATTERN_PRESENTED
    STAGE=RSX_FINISH_OK

## Dependencies and provenance

Uses RSX/video/pad APIs exposed by the pinned PSL1GHT SDK. Initialization, buffer registration, and flip ordering are compared against upstream samples/graphics/videoTest and samples/graphics/rsxtest. No rsxkit code is copied or linked.