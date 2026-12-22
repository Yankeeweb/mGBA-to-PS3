#!/usr/bin/env python3
"""Keep RSXKit's upstream 4-Bpp-aligned texture pitch for the RGB565 A/B test.

The standalone RGB565 RSXKit test was physically validated with this layout:
240 pixels * 4 bytes, aligned to 64 = 1024-byte texture pitch.
RGB565 still uploads 480 useful bytes per row; the remaining bytes are padding.
This deliberately avoids changing texture stride while testing the live frontend.
"""
from pathlib import Path

p = Path("rsxkit/src/fb.c")
s = p.read_text()

# Refuse to continue if upstream RSXKit changes: this control must be exact.
if s.count("\tu32 max_w, max_h, pitch;") != 1:
    raise SystemExit("Unexpected RSXKit framebuffer structure; refusing pitch-control build")
if s.count("\t\tfb->pitch = (max_width * 4 + 63) & ~63u;") != 1:
    raise SystemExit("Unexpected RSXKit allocation pitch; refusing pitch-control build")
if "alloc_pitch" in s:
    raise SystemExit("Format-aware pitch patch is unexpectedly present in upstream source")

print("Keeping upstream RSXKit pitch: RGB565 rows use 1024-byte texture stride")
