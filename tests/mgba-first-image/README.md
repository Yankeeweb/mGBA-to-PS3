# First image integration (experimental)
Based on the hardware-validated video control. See ../videotest-control/HARDWARE-RESULT-2026-12-21.md.
Loads /dev_hdd0/ROMS/mgba_test.gba using the first-frame core path. Runs frames and converts RGB565 to XRGB8888, centered at integer scale (6x at 1080p). No audio or gameplay input yet. Cross or 600 iterations exits; not a timed 10-second guarantee.
Log: /dev_hdd0/tmp/mgba_ps3_first_image.txt.
Not yet tested on hardware. A successful build is not proof of visible output. Check ROM_LOAD_OK, CORE_RESET_OK, FIRST_FRAME_RETURNED, AUTO_TIMEOUT_EXIT and RSX_FINISH_OK. Preserve the control test unchanged. Package signatures require separate verification.
