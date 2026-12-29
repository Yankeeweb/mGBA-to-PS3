# Pokémon SaveBlock Validator V3 — 2026-12-30

## Purpose

Validate the documented Emerald IWRAM pointer slots directly for the exact BPES Rev. 0 ROM profile observed on the user's PS3. This replaces V2's broad scan of every aligned IWRAM word with a bounded, read-only inspection of three known global pointer slots.

## Exact ROM gate

The reader runs only when all values match:
- Game Code: `BPES`
- Revision: `0`
- ROM size: `16,777,216`
- SHA-1: `FE1558A3DCB0360AB558969E09B690888B846DD9`

A match identifies the tested ROM image; it does not independently prove that upstream symbol addresses are identical in every regional revision.

## Direct pointer slots

Based on the documented Pokémon Emerald IWRAM map and independent mGBA memory-reader tooling:
- `0x03005D8C`: `gSaveBlock1Ptr`
- `0x03005D90`: `gSaveBlock2Ptr`
- `0x03005D94`: `gPokemonStoragePtr`

These are read as little-endian 32-bit values from the IWRAM memory block at offsets relative to `0x03000000`. The PS3 PowerPC host's endianness is never used to interpret GBA bytes.

## Structure checks

SaveBlock1:
- expected structure size: `0x3D88`
- coordinates at `0x00`
- current location mapGroup/mapNum at `0x04`
- party count at `0x234`
- party data at `0x238`
- reports plausible coordinate/map ranges and party count 0..6.

SaveBlock2:
- expected structure size: `0xF2C`
- gender at `0x08`
- Pokédex structure at `0x18`
- owned flags at block offset `0x28`
- seen flags at block offset `0x5C`
- checks mode, National Dex magic, counts, and that owned flags are a subset of seen flags.

PokemonStorage:
- pointer must point into EWRAM and be word-aligned. V3 does not claim to validate the full storage structure.

The three pointers are also compared by their relative deltas. Since the engine adds a common random displacement to the three underlying objects, their pairwise differences should remain stable. This is a consistency check, not a proof of the symbol addresses by itself.

## Safety and performance

- Read-only; never writes emulator RAM.
- Called on the emulation thread at the existing 600-frame sampling interval.
- Reads only three pointer words and bounded fields from SaveBlock1/SaveBlock2.
- No generic IWRAM scan and no 64-candidate truncation.
- Preserves FAST + RSX GPU rendering, audio, input, and native game saving.
- Does not modify `main` branch or stable FAST+GPU application.

## Known limitations

The pointer-slot addresses are sourced from an Emerald USA/Europe memory map and independent Emerald automation tooling. BPES is gated by exact SHA-1, but runtime validation on that Spanish ROM remains necessary. Structure plausibility is not the same as symbol-level proof. The final confirmation should correlate map/coordinates/party count and Pokédex counts with the game state visible on the PS3.

## Unique build and log identity

- Branch: `experiment/pokemon-saveblock-validator-v3-20261230`
- APPID: `MGBA00022`
- Workflow and artifact names include the V3 identity and GitHub run ID.
- Each PS3 launch creates `mgba_ps3_pokemon_saveblock_validator_v3_20261230_<sysGetSystemTime>.txt`; no previous test log is overwritten.


## Research references

- `pret/pokeemerald/src/load_save.c`: IWRAM global pointer declarations and the common random displacement in `SetSaveBlocksPointers`.
- `pret/pokeemerald/include/global.h`: `struct Pokedex`, `struct SaveBlock2`, `struct SaveBlock1`, `struct WarpData`, and their field offsets.
- CodeGenerator's Emerald USA/Europe memory map: documents the three IWRAM slots at `0x03005D8C`, `0x03005D90`, and `0x03005D94`.
- continual-harness `pokemon_env/memory_reader.py`: independently uses the same SaveBlock1/SaveBlock2 pointer slots and offsets for Emerald.
- PokeDaisy development notes: explicitly list BPES/BPED/BPEF/BPEI revision 0 as European Emerald builds sharing English Emerald's RAM layout, and describe the byte-verified retail address mapping process.

The cross-project BPES statement is strong support for using the retail Emerald RAM layout on this exact Spanish release. The PS3 V3 runtime result remains the final validation for this emulator build and ROM image.

## Acceptance criteria

1. GitHub Actions build succeeds.
2. BPES exact ROM gate matches on the console.
3. All three pointer slots are read and point inside EWRAM.
4. SaveBlock1 and SaveBlock2 structural checks are plausible.
5. Pairwise pointer deltas remain stable during a sustained run.
6. The user can correlate reported location and party count with the visible game.
