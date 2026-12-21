# Upstream videoTest control experiment

This is a separate control build, not a replacement for RSX V3 and not an mGBA frontend.

It follows the upstream PSL1GHT `samples/graphics/videoTest` display path:
- read the current mode and configure XRGB using `width * 4`;
- initialize VSYNC and flip status;
- allocate/register two display buffers with IDs 0 and 1;
- submit buffer 1 first;
- alternate buffers continuously, waiting for the previous flip before drawing into the next buffer;
- use CPU-written color bars only (no shaders, textures, mGBA, or rsxkit).

The test adds a 600-frame automatic exit (approximately 10 seconds at 60 Hz), Cross-button exit, and a sysutil exit callback. It writes its log to:

`/dev_hdd0/tmp/mgba_ps3_videotest_control.txt`

The test is useful because it isolates the specific difference between V3's one-shot presentation and the upstream sample's sustained double-buffer loop. A successful build does not prove that the image is visible. Accept the RSX milestone only after visual confirmation on the physical PS3.

Source reference: https://github.com/ps3dev/PSL1GHT/tree/89e42a743c40e42d0aa236f50445901b38e8d52d/samples/graphics/videoTest
