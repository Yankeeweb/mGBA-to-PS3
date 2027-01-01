# mGBA-to-PS3 — Pokémon RAM Diagnostic V14

Date: 2026-12-31  
Branch: `experiment/pokemon-ram-diagnostic-v14-20261231`  
Base: V13 commit `ffd3642eb080bf4b56554172a6bdf434fb4862eb`  
Target APPID: `MGBA00032`

## Purpose

V14 is a read-only follow-up to the console-tested V13 diagnostic. It preserves the FAST + RSX GPU renderer, the V11 world reader, the existing ROM browser, controls, and audio path. It keeps the same console test ROM/save pair:

- `/dev_hdd0/ROMS/V11PRUEBA.gba`
- `/dev_hdd0/ROMS/saves/HDD_V11PRUEBA.sav`

It does not write emulated RAM, alter native save data, add save states, or add cheats.

## Changes

1. **IWRAM mapping fix.** V13's address helper tested `address >= 0x02000000` before distinguishing IWRAM, so `0x03xxxxxx` addresses were incorrectly mapped into the EWRAM host pointer. V14 checks the IWRAM interval first, then EWRAM, and rejects addresses outside the validated block lengths.
2. **Battle lifecycle.** V14 reads the `gMain.inBattle` bit independently of the battle-mon buffers. The reference Emerald `struct Main` places `inBattle` at byte offset `0x439`; the known symbol address is `gMain = 0x030022C0`, making the candidate byte address `0x030026F9`. Bit 1 is the `inBattle` bit (bit 0 is `oamLoadDisabled`). This symbol address is a reference-derived candidate for the BPES Rev0 ROM and must be confirmed by the new console log.
3. **Stale battler RAM.** When `gMain.inBattle == 0`, V14 reports outside-battle state and does not treat residual `gBattlersCount`, flags, or `gBattleMons` contents as an active battle. It records observed entry/exit transitions.
4. **Species range.** The diagnostic accepts species IDs through 411, rather than stopping at 386.
5. **Separate timing.** The V11 DexNav/world reader and V14 battle/object sampler each emit their own duration. Existing 300-frame performance windows remain separate, so their frame/FPS and audio metrics can be compared against the reader timings.

## Expected console checks

- Start outside battle: `V14_GMAIN_IN_BATTLE=0` and `V14_BATTLE_ACTIVE_STATUS=NOT_IN_BATTLE_GMAIN_CONFIRMED`.
- Enter a wild battle: `V14_GMAIN_IN_BATTLE=1`, then player battler PID/OTID/level should match the live party and the opponent structure should be plausible.
- Exit the battle: `V14_GMAIN_IN_BATTLE=0` and a `V14_BATTLE_TRANSITION=EXITED_AT_FRAME_...` record should appear, even if stale battler count/flags remain nonzero.
- Confirm both `DEXNAV_WORLD_READER_SAMPLE_DURATION_US` and `RAM_DIAGNOSTIC_V14_SAMPLE_DURATION_US` appear, alongside the existing performance windows.

## References

- `pret/pokeemerald/include/main.h`: `struct Main`, including `inBattle` at `0x439`.
- `pret/pokeemerald/src/battle_main.c`: sets `gMain.inBattle = TRUE` when battle starts and clears it when battle ends.
- Emerald symbol reference: `gMain` at `0x030022C0` (symbol table documented in the reverse-engineering reference below).
- Damien Brebion, “Créer un Bot pour des jeux Pokémons” (2023), which reproduces the Emerald `gMain` symbol and explains the `struct Main` offset convention: https://damienbrebion.com/blogs/creer-un-bot-pokemon/

## Validation status

- **GitHub Actions build:** passed. Run `53055902274`, commit `cdec4d4a150bfa405d48867fb50a3d0dd70ef15c`.
- **Artifact:** `mgba-ps3-pokemon-ram-diagnostic-v14-53055902274`, artifact ID `18367472804`, ZIP SHA-256 `59ec86034d7dee62019920c2230a6c485e97442ff95ee4c925a8a01450e8324c`.
- **Package identity:** both generated PKGs contain content ID `UP0001-MGBA00032_00-0000000000000000`.
- **Console validation:** pending. The `gMain` address/bit mapping and battle entry/exit behavior must be confirmed using the V14 log from the PS3. A successful build does not establish those runtime results.
