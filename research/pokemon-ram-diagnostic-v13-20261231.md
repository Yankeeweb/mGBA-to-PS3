# Pokémon RAM Diagnostic V13 — 2026-12-31

## Purpose

V13 is an isolated experiment based on the V12 FAST + RSX GPU package. It preserves the V11 DexNav/save-block reader and adds a corrected read-only audit of Emerald object events and battle globals.

- APPID: `MGBA00031` (V12 remains `MGBA00030`)
- Renderer: FAST + RSX GPU (`MGBA_AUDIO_FAST`, `MGBA_RSX_SCALE`)
- ROM/save baseline: intentionally the same pair used for V11/V12:
  - `/dev_hdd0/ROMS/V11PRUEBA.gba`
  - `/dev_hdd0/ROMS/saves/HDD_V11PRUEBA.sav`
- Log path: `/dev_hdd0/tmp/mgba_ps3_pokemon_ram_diag_v13_20261231_<run-time>.txt`

The ROM/save selection is deliberate. Do not request a different ROM or save, and do not create or substitute a save copy for this controlled comparison.

## Corrections from V12

### Object events / player identity

The V12 probe treated offsets +0x0C/+0x0E as object coordinates; in the upstream Emerald `struct ObjectEvent` these are `initialCoords`. V13 records both initial coordinates (+0x0C) and current coordinates (+0x10), and reads the `isPlayer` bit from bit 0 of byte +0x02. It also checks the `gPlayerAvatar.objectEventId` candidate against the active object whose `isPlayer` bit is set.

The candidate `gPlayerAvatar` address is derived as `gObjectEvents + 16 * 0x24`. The code labels this address basis as a candidate, not linker-map-confirmed. Identity is promoted only if the referenced object is active, has `isPlayer=1`, and exactly one active object has that bit.

### BattlePokemon field offsets

V12 read HP/max HP at +0x2C/+0x2E. Upstream Emerald's `struct BattlePokemon` defines:
- species +0x00
- moves +0x0C
- types +0x21
- HP +0x28
- level +0x2A
- maxHP +0x2C
- personality +0x48
- OT ID +0x54
- structure size 0x58

V13 uses these offsets and validates species, level, HP <= maxHP, maxHP, types, and move IDs. It cross-checks battler 0's party index, PID, OTID, and level against the live party record. This can validate the candidate layout, but a plausible/stale RAM record is not automatically proof of an active battle. The log retains the explicit temporal-confirmation requirement.

## Read-only guarantees

- No emulated RAM writes.
- No save writes or save format changes by the diagnostic.
- No save states or cheats.
- No changes to the stable FAST + GPU rendering path.
- The native game save remains selected as the same controlled baseline. Normal in-game saving remains the game's own behavior.

## PS3 validation sequence

Use the same V11 ROM/save pair already selected. Boot into the overworld, walk a few tiles, enter a normal wild or trainer battle, let at least one turn resolve (damage/HP change), then exit the battle. The generated log should allow us to compare:

1. object-event current coordinates against player movement;
2. the unique `isPlayer` object against `gPlayerAvatar.objectEventId`;
3. battler 0 PID/OTID/level and party index against the selected live party;
4. battle candidate presence during combat and its disappearance after returning to the overworld.

Do not treat a successful GitHub build as PS3 validation.

## Upstream layout references

- `pret/pokeemerald/include/global.fieldmap.h`: `struct ObjectEvent` and `struct PlayerAvatar`.
- `pret/pokeemerald/include/pokemon.h`: `struct BattlePokemon`.
- `pret/pokeemerald/src/field_player_avatar.c`: declarations of `gObjectEvents` followed by `gPlayerAvatar`.
- `pret/pokeemerald/src/battle_main.c`: declarations of `gBattleTypeFlags`, `gBattlersCount`, `gBattlerPartyIndexes`, and `gBattleMons`.

The upstream layouts are the source for field offsets. Absolute addresses remain ROM-build-specific candidates and must be validated against the Emerald Rev 0 PS3 log.
