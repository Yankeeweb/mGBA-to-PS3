# ROM Browser V1 — CI build validation

**Date:** 2026-12-24  
**Branch:** `feature/minimal-rom-browser-v1`  
**Workflow:** https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/51602911004  
**Result:** successful CI build  
**Built commit:** `3f210e3d0d86fcb38956a1cd8f1ee6a169c2808e`  
**Current branch head at validation:** `e4d2804b0afb3c8261ed772325b1354b851b0e1a`

## Source identity

The `tests/mgba-first-image/source/main.c` blob at the build commit and current branch head is identical: `c98f0901911e7d2df1890b9b7dc9dc15160d32ac`. The three commits after the build changed only README, ROADMAP and the Pokémon Box bezel study.

The build starts from the existing FAST + GPU candidate base (`75189f8b8ae52859b4ff7d7ade7d370a93ec2b8e`) and adds the ROM browser. Workflow flags explicitly include `MGBA_AUDIO_FAST`, `MGBA_RSX_SCALE` and `MGBA_ROM_BROWSER`.

## Artifact contents

Artifact name: `mgba-ps3-rom-browser-v1`  
Artifact ID: `17776015453`  
APPID: `MGBA00016`

- `mgba_ps3_rom_browser_v1.elf` — 2,073,760 bytes; ELF64 PowerPC64 big-endian, ABI V1.
- `mgba_ps3_rom_browser_v1.self` — 385,600 bytes.
- `mgba_ps3_rom_browser_v1.pkg` — 401,392 bytes.
- `mgba_ps3_rom_browser_v1.gnpdrm.pkg` — 401,392 bytes.

SHA-256:
- Standard PKG: `e6d854dc619aa895b128ac68ec45395035415e8f4f29bb55f551f502229369f3`
- GNPDRM PKG: `3b1c5964bb6fe7f32690b1d3c161f8c5c4cce7c5b5631a3168453a0b74f39f69`
- ELF: `42d64019819a6bd00769dec5d358c2846fb65ff22bee25c4111067120b528179`

## Implemented in this build

- Scan `/dev_hdd0/ROMS/`.
- Scan optional `/dev_usb000/ROMS/` through `/dev_usb007/ROMS/`.
- List up to 96 uncompressed `.gba` files and show source.
- D-pad Up/Down navigation; X launches.
- Start+Select exits from menu or gameplay.
- Derive a save path under `/dev_hdd0/ROMS/saves/` using source identifier and sanitized ROM basename.
- Preserve FAST audio and RSX/GPU scaling compile paths.

## Important limitations

- CI success proves compilation and packaging only. No physical PS3 test has been performed for this build.
- Save persistence is **not validated**. The current code still calls libc `rename()` when committing the temporary save. The earlier PS3 persistence test failed at `STAGE=SAVE_RENAME_FAILED`. Do not rely on this package to preserve progress.
- USB enumeration, menu rendering, ROM launch, and audio/video behavior all need confirmation on the user's PS3.
- Pokémon Box-inspired bezel is not included; it remains a separate feature after browser validation.

## Physical test sequence

1. Keep the previously working build installed/available; this package uses a separate APPID.
2. Install the ROM Browser V1 PKG with HEN enabled.
3. Confirm the menu appears on TV and lists the ROMs in `/dev_hdd0/ROMS/`.
4. Navigate with Up/Down and launch FFTA with X.
5. Confirm the game image, controls, sound and Start+Select exit.
6. If a USB device with a `ROMS` directory is connected, confirm its entries appear with the correct USB source.
7. Do not use important progress until a separate save-persistence fix is tested.
