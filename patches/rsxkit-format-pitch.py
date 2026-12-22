#!/usr/bin/env python3
"""Fix RSXKit framebuffer row pitch for the actual uploaded pixel format."""
from pathlib import Path

p = Path("rsxkit/src/fb.c")
s = p.read_text()

old = """\tu32 max_w, max_h, pitch;
\tu8 *tex[2];"""
new = """\tu32 max_w, max_h, pitch, alloc_pitch;
\tu8 *tex[2];"""
if s.count(old) != 1:
    raise SystemExit("RSXKit fb struct layout changed; refusing unsafe patch")
s = s.replace(old, new, 1)

old = """\t\tfb->pitch = (max_width * 4 + 63) & ~63u;
\t\tfor (int s = 0; s < 2; s++) {
\t\t\tfb->tex[s] = rsxMemalign(TEX_ALIGN, fb->pitch * max_height);"""
new = """\t\t/* Reserve worst-case XRGB8888 capacity, but publish the active
\t\t * texture pitch per upload format (RGB565 must not inherit 4 Bpp). */
\t\tfb->alloc_pitch = (max_width * 4 + 63) & ~63u;
\t\tfb->pitch = fb->alloc_pitch;
\t\tfor (int s = 0; s < 2; s++) {
\t\t\tfb->tex[s] = rsxMemalign(TEX_ALIGN, fb->alloc_pitch * max_height);"""
if s.count(old) != 1:
    raise SystemExit("RSXKit framebuffer allocation block changed; refusing unsafe patch")
s = s.replace(old, new, 1)

old = """\tu32 row = width * formats[format].bpp;
\tfor (u32 y = 0; y < height; y++)
\t\tmemcpy(dst + y * fb->pitch, src + y * pitch, row);

\tfb->slot = s;"""
new = """\tu32 row = width * formats[format].bpp;
\tu32 active_pitch = (row + 63u) & ~63u;
\tif (active_pitch > fb->alloc_pitch)
\t\treturn RSXKIT_EARG;
\tfor (u32 y = 0; y < height; y++)
\t\tmemcpy(dst + y * active_pitch, src + y * pitch, row);

\tfb->pitch = active_pitch;
\tfb->slot = s;"""
if s.count(old) != 1:
    raise SystemExit("RSXKit framebuffer upload block changed; refusing unsafe patch")
s = s.replace(old, new, 1)

p.write_text(s)
print("RSXKit framebuffer pitch now matches uploaded pixel format and width")
