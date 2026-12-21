# rsxkit RGB565 framebuffer smoke test

Standalone PS3HEN test for rsxkit v0.1.0 2D framebuffer path.

## What it validates

- Initializes and owns the RSX through rsxkit (no raw PSL1GHT RSX calls).
- Allocates a 240×160 framebuffer.
- Uploads RGB565 pixels with a 480-byte source pitch.
- Draws with integer scaling, nearest filtering, and 3:2 aspect ratio.
- Shows eight color bars in the upper half and an RGB565 grayscale ramp in the lower half.

The pattern is deliberately synthetic: it separates pixel-format and presentation problems from mGBA core behavior.

## Controls

- Cross or Circle: exit.
- XMB exit: handled through the sysutil callback.

## Expected image at 1080p

A centered 1440×960 image (6× integer scale), with black/clear borders around it. The top half should show, from left to right: black, red, green, blue, white, yellow, cyan, magenta. The lower half should show a neutral grayscale ramp from black to white.

At 720p the integer scale is 4× (960×640).

## Build

The GitHub Actions workflow pins PS3DEV, PSL1GHT, and rsxkit v0.1.0. rsxkit's own Makefile requires cgcomp and bin2s; the workflow checks for both before building.

## Interpretation

A successful build is not a hardware result. On the PS3, check:
1. All eight bars appear in the expected order and colors.
2. The grayscale ramp is monotonic and neutral (no red/blue/green tint).
3. No corruption, flicker, or black frame occurs during a several-minute run.
4. Exit works with Cross/Circle and the XMB.

This test does not yet run mGBA. If it passes, the next branch can connect core->setVideoBuffer() output directly to rsxkit_fb_upload(..., RSXKIT_RGB565) and compare frame timing with the existing CPU blitter.

## Upstream and license

Uses upstream rsxkit v0.1.0, MIT licensed. The test frontend in this directory is project code.
