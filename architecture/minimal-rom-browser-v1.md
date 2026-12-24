# Minimal ROM browser V1

**Branch:** `feature/minimal-rom-browser-v1`  
**Status:** implementation plan; no PS3 package validated yet.

## Goal

Replace the hard-coded `mgba_test.gba` startup path with a small controller-operated ROM picker while preserving the tested FAST audio and RSX/GPU video path.

## Sources

Scan these directories when present:
- `/dev_hdd0/ROMS/` (primary)
- `/dev_usb000/ROMS/` through `/dev_usb007/ROMS/` (optional USB sources)

V1 accepts uncompressed `.gba` files only. Skip directories, dotfiles, invalid entries and unsupported extensions. Show each entry's basename and source (HDD / USB port). A missing USB directory is normal and must not fail startup.

## Controls

- D-pad Up/Down: move selection.
- X: launch selected ROM.
- Start+Select: exit the application.
- The menu must debounce button presses so one held direction does not scroll uncontrollably.
- Keep the existing in-game mapping unchanged.

## Lifecycle

1. Initialize RSX/video and the audio output path once.
2. Scan ROM sources and render the menu using the existing display buffers.
3. On X, retain the selected full ROM path and derive a unique internal save path.
4. Initialize mGBA with that selected path and connect the existing audio stream.
5. Run the existing frame/input/present loop without changing its GPU transfer settings.
6. On exit, export the selected ROM's save only through the existing candidate mechanism; report persistence as unvalidated until a real console test succeeds.

The first version should not unload/reload a running core. Selection happens before core initialization, so there is no risky live core swap. Returning to the browser after gameplay is deferred.

## Save naming

Never point two ROMs at the same `.sav`. The intended location is `/dev_hdd0/ROMS/saves/`, with a filename containing both source identifier and sanitized ROM basename (for example `HDD_Pokemon_Emerald.sav` or `USB000_Pokemon_Emerald.sav`). Create/check the directory and handle failure explicitly. Do not silently fall back to a shared save.

## Build invariants

- Compile with both `-DMGBA_AUDIO_FAST` and `-DMGBA_RSX_SCALE`.
- Preserve `present_gpu()`, per-buffer source allocations, RGB565 input, XRGB8888 output, transfer rectangle and double-buffer/flip order.
- Preserve the audio worker, resampler and callback connection.
- Keep the branch isolated from stable/main.
- Use a distinct title, APPID, log path and artifact name for the browser package.
- Do not include a bezel in the first browser package; test ROM selection first, then layer the bezel as a separate feature.

## Acceptance checklist

- [ ] HDD scan lists valid GBA ROMs.
- [ ] Missing USB ports do not stop startup.
- [ ] A connected USB ROM is listed with the correct source.
- [ ] Long filenames are safely truncated for display but full paths remain intact.
- [ ] X launches the selected ROM.
- [ ] Two ROMs with the same basename from different sources receive different save paths.
- [ ] Existing in-game controls and Start+Select exit remain unchanged.
- [ ] CI produces a separate PKG.
- [ ] User confirms visible menu, ROM launch, audio and video on physical PS3.
