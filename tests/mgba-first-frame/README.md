# First frame test

Uses the existing ROM at `/dev_hdd0/ROMS/mgba_test.gba`. Initializes the GBA core, loads the ROM, assigns a 240x160 software video buffer, calls `runFrame` exactly once, retrieves the pixel buffer and writes a deterministic FNV-1a checksum to `/dev_hdd0/tmp/mgba_ps3_first_frame.txt`.

This test does not present pixels through RSX and does not test audio or input. A successful `RUN_FRAME_RETURNED` plus `FRAMEBUFFER_OK` and checksum demonstrates one emulated frame and a readable software framebuffer on the physical console. Inspect the PKG before installing. APPID: MGBA00005.
