# Pokémon Box-inspired GBA bezel — technical study

**Status:** design study only; not implemented or validated on PS3.

## Reference behavior

Pokémon Box: Ruby & Sapphire's Adventure/TV mode presented a GBA game inside a GameCube-style television frame. The frame varied with the in-game trainer: a metallic red/blue Groudon–Kyogre motif for Brendan, and a gold frame with Hoenn starter silhouettes for May. The original mode was intended for Ruby and Sapphire; Emerald, FireRed and LeafGreen were not supported by that special TV mode.

This project can reproduce the *presentation concept* without reproducing Pokémon Box code or changing mGBA:
- GBA content remains 240×160 RGB565.
- The PS3 frontend draws a static full-screen bezel into each RSX back buffer.
- The existing RSX transfer-scale operation then writes the live GBA image into the bezel's aperture.
- The bezel is drawn once per buffer (or when the theme/resolution changes), not on every frame.
- The audio path and mGBA core remain independent of the bezel.

## Existing rendering path fit

The current GPU path copies the 240×160 framebuffer into a per-buffer RSX source allocation, then uses `rsxSetTransferScaleSurface` to scale it into the center of an XRGB8888 display buffer. The transfer destination is a sub-rectangle, leaving the surrounding pixels untouched. This makes a static bezel technically compatible: paint the border/background into the destination buffer first, then issue the existing GPU transfer into the aperture.

**Important:** do not change the source pitch, transfer format, interpolation, ratio calculation, double-buffer ownership, flip order, or audio worker while adding a bezel.

## Proposed layout

For 16:9 output:
- Keep the game viewport at 3:2 aspect ratio (240:160).
- Use a 4:3-style central aperture only if it matches the reference artwork; do not stretch GBA pixels.
- At 1920×1080, a 3:2 viewport can be 1440×960 (integer scale 6×), centered with 240 px side margins and 60 px top/bottom margins. A decorative bezel can occupy the outer canvas, with a clear aperture exactly matching the viewport.
- At other resolutions, compute the aperture from the actual video mode and preserve the 3:2 ratio. Never assume 1080p.

The current implementation scales to the largest integer fit and centers it. A bezel mode should deliberately use one integer step less than the maximum fit (minimum 2×), creating a proper frame aperture while keeping pixels sharp: 1080p uses 5× (1200×800), 720p uses 3× (720×480), and 480p uses 2× (480×320). Center that aperture inside a 4:3 panel. Keep the no-bezel mode on the current maximum-fit policy.

## Theme plan

1. **Ruby/Sapphire metallic** — original red/blue metallic gradients and angular panel details, inspired by the dual-version identity; avoid copying extracted game textures or logos.
2. **Hoenn gold** — original warm-gold frame with three small generic starter-element emblems; do not bake copyrighted character artwork into code.
3. **Minimal** — neutral dark frame, for non-Pokémon ROMs and performance baseline.

Theme choice should be a frontend setting, not inferred from ROM metadata or the trainer's gender. A later optional profile setting could choose a theme manually.

## Performance and memory

- Render the static bezel into both display buffers during initialization.
- The GPU transfer overwrites only the aperture; the bezel pixels remain unchanged.
- Avoid a full-screen CPU redraw or full-screen alpha blend every frame.
- If artwork is introduced later, convert it offline to the exact target pixel format and dimensions, then load it once. Validate memory alignment, pitch, color order and cache visibility before use.
- Keep the bezel disabled by default until the no-bezel build remains the comparison baseline.

## Acceptance tests

1. Verify the game image is centered and not stretched.
2. Verify bezel edges remain stable while the game moves.
3. Verify no color-channel distortion or tearing appears.
4. Compare 10-minute gameplay with bezel off/on; record core time, presented FPS, audio queue occupancy, drops and underruns.
5. Verify 720p and 1080p separately.
6. Confirm Start+Select exit and save behavior are unchanged.

## References

- Pokémon Box modes and TV mode: https://www.serebii.net/pokemon_box/modes.shtml
- Description of Adventure Mode and its two frame variants: https://pokemondungeon.com/pokemon-box-ruby-and-sapphire/
- Bulbapedia overview of the two borders: https://bulbapedia.bulbagarden.net/wiki/Pok%C3%A9mon_Box_RS
