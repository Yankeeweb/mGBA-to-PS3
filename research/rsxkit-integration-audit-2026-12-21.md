# RSX integration audit: rsxkit and next experiment

**Date:** 2026-12-21  
**Project:** mGBA-to-PS3  
**Research branch:** `research/unified-ecosystem-audit-2026-12-21`

## Executive decision

Do not integrate rsxkit into the emulator yet. First install and visually validate the author's standalone demo on the target PS3 Super Slim + HEN. The existing mGBA RSX V3 log proves RSX initialization, HDMI detection, 1080p mode availability, display-buffer registration and a completed flip; it does **not** prove that the test pattern was visible. rsxkit is a useful candidate, not a proven fix for our current black-screen issue.

## Exact upstream state

Repository: https://github.com/ricowp81/rsxkit  
License: MIT.  
Tagged release: v0.1.0, tag object `6a1533e15ebd41cc9fff2e3afb30e664aa679d15`, tagged commit `0235a022752111862f038e7d40146e088f85b681`.  
Current main observed: `23f352420fc8b6c99c0bcd5bf8bb6393fc5df319` (2026-11-02).  
The repository README calls the API v0.1.0 and says it works on real hardware but may change before 1.0. Pin an exact commit/tag; do not track main automatically.

### Available release artifacts

- Demo PKG: https://github.com/ricowp81/rsxkit/releases/download/v0.1.0/rsxkit-demo-v0.1.0.pkg
  - SHA-256: `a46fd451cefa6e107dd9064adcd41f2a8fb411fcf8f7a9a73ae1fdef4d51107b`
  - Size: 168,368 bytes.
  - APPID: `RSXK00001`.
- PSL1GHT library/header ZIP: https://github.com/ricowp81/rsxkit/releases/download/v0.1.0/rsxkit-v0.1.0-psl1ght.zip
  - SHA-256: `5191761b79ff651d5a2ae6dbf25123abe56fa370583258a8398a2d4a04e60cf2`
  - Size: 96,464 bytes.

These are upstream release artifacts, not builds made by this repository. Their hashes are release metadata from GitHub.

## What the source actually provides

Relevant public API in `include/rsxkit/rsxkit.h`:

- `rsxkit_init()`, `rsxkit_shutdown()`: owns RSX and video initialization/cleanup.
- `rsxkit_frame_begin()`, `rsxkit_frame_end()`: frame lifecycle and VSYNC flip.
- `rsxkit_fb_create(max_width, max_height)`: allocates double copies of a texture; up to four framebuffers.
- `rsxkit_fb_upload(fb, pixels, width, height, pitch, format)`: uploads CPU pixels to an RSX texture.
- `rsxkit_fb_draw(fb, view, rect)`: draws/scales the texture.
- Pixel formats include `RSXKIT_RGB565`, `RSXKIT_RGBA5551`, `RSXKIT_XRGB1555`, and 32-bit formats.
- Scaling: fit, integer, stretch. Filters: nearest and linear.

The source documentation explicitly says the RSX converts/reorders source pixel formats and these pixels do not pass through the PPE for conversion. This is relevant to mGBA's RGB565 framebuffer (240×160).

### Important nuance: this is not zero-copy

`rsxkit_fb_upload` copies the source image from main memory into RSX texture storage, using a double-buffered texture. It avoids CPU expansion of 240×160 into a 1080p framebuffer, but it still requires an upload and synchronization. We must measure the upload cost, draw/flip wait, and total frame time. Do not describe this as zero-copy.

The library API states all calls must be made from one thread. Its README says there are no allocations after `rsxkit_init` and `rsxkit_fb_create`; create the framebuffer once, outside the game loop.

## Build and integration constraints

The library Makefile compiles all `src/*.c` and all shader files. It requires PSL1GHT tools `ppu-gcc`, `ppu-ar`, `bin2s`, and `cgcomp` with NVIDIA Cg Toolkit for precompiled shaders. The minimal 2D framebuffer API may not logically need every advanced 3D/post-processing module, but the stock Makefile currently builds them all. Do not assume a Cg-free build works without creating and validating a minimal source subset or build option.

The example Makefile links `librsxkit.a` before PSL1GHT libraries:
`-lrsx -lgcm_sys -lio -lsysutil -lrt -llv2 -lm`.

### Ownership / conflict risk

rsxkit owns RSX initialization, video mode setup, display buffers, frame begin/end, and shutdown. Our current low-level RSX smoke code also owns those same resources. We must not initialize rsxkit on top of an already initialized raw RSX context or let both code paths configure/flip the same display buffers.

Correct integration shape:
1. Select one presentation backend at build time: existing raw RSX OR rsxkit.
2. Keep mGBA core lifecycle independent from the presentation backend.
3. For rsxkit backend, call `rsxkit_init` once, create a 240×160 framebuffer once, upload mGBA's RGB565 pixels each frame, draw with integer/fit + nearest, and call frame_end.
4. On exit, wait/finish as required and call rsxkit shutdown exactly once.
5. Preserve the CPU renderer as a fallback branch until the RSX backend is visually and temporally validated.

## First hardware experiment: upstream demo

Install the upstream demo PKG on the target PS3 HEN and confirm:
- The demo appears on XMB and launches.
- The spinning textured quad, colored triangle, translucent quad and text are visible.
- Square toggles the offscreen target without a black screen.
- Cross/Circle exits cleanly to XMB.

The source includes an optional auto-test triggered by the existence of `/dev_hdd0/rsxkit-demo.auto`; it checks selected pixels of its own back buffer and prints `RESULT rsxkit-demo: OK/FAIL`. This is useful, but a manual visual check remains necessary. Do not create the auto-test marker unless deliberately running that test.

This demo exercises RSX 3D drawing, textures, render targets and text. It does not directly prove the RGB565 240×160 framebuffer API path. If it passes, the next test should be a dedicated 2D RGB565 test built from the exact pinned library source/release.

## Proposed dedicated mGBA presentation test

Use a synthetic 240×160 RGB565 pattern first, then the actual mGBA buffer:
- 8 vertical color bars and black/white calibration edges.
- `rsxkit_fb_create(240,160)`.
- `rsxkit_fb_upload(..., 240,160, 480, RSXKIT_RGB565)`.
- `rsxkit_fb_draw` with `RSXKIT_SCALE_INTEGER` and `RSXKIT_FILTER_NEAREST`.
- Measure CPU time for upload, time in draw/frame end, wait/flip time, total frame duration, and missed VSYNCs.
- Check 1080p output layout: integer scaling of 240×160 at 1920×1080 cannot fill both dimensions with a single integer scale while preserving aspect ratio. The largest integer scale is 6× (1440×960), centered with borders. This matches the prior CPU renderer geometry.
- Verify byte order: mGBA's framebuffer format and the PS3 big-endian memory interpretation must match the rsxkit RGB565 format definition. Confirm with color bars before gameplay.

## Decision gates

1. **Demo invisible/black:** stop integration. Compare the demo's exact RSX/video initialization against our V3 diagnostics; no emulator integration.
2. **Demo visible, RGB565 test fails:** investigate framebuffer format, pitch, cache/DMA visibility and 2D texture upload; do not blame mGBA.
3. **RGB565 pattern visible:** integrate as a separate backend branch and compare with CPU renderer.
4. **Frame pacing improved but core still misses 60 Hz:** proceed to ps3gba JIT audit; keep renderer results isolated.
5. **RSX upload or wait dominates:** examine direct RSX texture mapping or ps3gba SPU renderer rather than micro-optimizing RGB conversion further.

## Sources

- rsxkit README: https://github.com/ricowp81/rsxkit/blob/main/README.md
- API header: https://github.com/ricowp81/rsxkit/blob/main/include/rsxkit/rsxkit.h
- Framebuffer implementation: https://github.com/ricowp81/rsxkit/blob/main/src/fb.c
- Video/frame implementation: https://github.com/ricowp81/rsxkit/blob/main/src/video.c
- Demo source: https://github.com/ricowp81/rsxkit/blob/main/examples/rsxkit-demo/main.c
- Release: https://github.com/ricowp81/rsxkit/releases/tag/v0.1.0
- Existing V3 hardware log in this repository: `testing/rsx-v3-hardware-result-2026-12-21.md`

**Acceptance rule:** no rsxkit integration is considered complete until the demo and RGB565 test are visibly confirmed on the target PS3 HEN and the new backend is compared against the preserved CPU baseline.
