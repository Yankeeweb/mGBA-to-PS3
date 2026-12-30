# Pokémon Emerald DexNav V11: berry layout and read-only status semantics

Date: 2026-12-30

## Scope

V11 is a diagnostic correction on top of the FAST + RSX GPU V10 build. It keeps the same ROM, the same game-native save path, the same frontend, video, audio, controls, party reader, and V9 battle-candidate audit. It does not create a new game, write emulated RAM, edit a save, or export/rename a diagnostic save copy.

## Berry-tree record stride

V10 used a six-byte stride when indexing `SaveBlock1.berryTrees`. That was incorrect for the retail Emerald target layout.

The upstream `pret/pokeemerald` sources provide these cross-checks:

- `include/global.h` places `berryTrees` at SaveBlock1 offset `0x169C`.
- The next SaveBlock1 field, `secretBases`, begins at `0x1A9C`.
- `BERRY_TREES_COUNT` is 128.
- Therefore the reserved berry-tree array span is `0x1A9C - 0x169C = 0x400`, and the stride is `0x400 / 128 = 8` bytes.
- `include/global.berry.h` defines the logical fields: berry, stage/stopGrowth bitfields, minutesUntilNextStage, berryYield, and regrowth/water bitfields.
- The upstream Makefile uses `-mabi=apcs-gnu` for the ARM build. The structure's ABI alignment accounts for the eight-byte array element stride despite six bytes of declared fields.
- `include/constants/berry.h` explicitly describes the berry-tree constants as indexes into `berryTrees`; Route 102 uses IDs 1 and 2, Route 104 uses IDs 3, 4, 8–13, 75, and 76.

V11 therefore uses:
```c
#define SAVE1_BERRY_TREES_OFFSET 0x169Cu
#define BERRY_TREE_RECORD_SIZE 8u
offset = SAVE1_BERRY_TREES_OFFSET + (uint32_t)tree_id * BERRY_TREE_RECORD_SIZE;
```

The field offsets remain:
- byte 0: berry
- byte 1: stage (bits 0–6), stopGrowth (bit 7)
- bytes 2–3: minutesUntilNextStage, little-endian
- byte 4: berryYield
- byte 5: regrowthCount (low nibble), watered flags (high nibble)
- bytes 6–7: ABI padding; included in the raw eight-byte diagnostic record

V11 logs the raw record bytes and a conservative basic range check so the next PS3 result can confirm the correction without modifying the save.

## Trainer and item status wording

V10 called a trainer or item `MAP_ACTIVE` merely because the player's saved map matched its map. That does not prove that an object event is spawned, visible, or currently interactable.

V11 replaces that wording with `ON_CURRENT_MAP` and keeps the event flag separate:
- Trainer: `DEFEATED`, `NOT_DEFEATED_ON_CURRENT_MAP`, `NOT_DEFEATED_OFF_CURRENT_MAP`, or `DEFEAT_FLAG_UNAVAILABLE`.
- Item: `COLLECTED`, `NOT_COLLECTED`, or `COLLECTION_FLAG_UNAVAILABLE`.
- Object-event presence and hidden-item discovery are explicitly marked as not exposed by these SaveBlock1 flags. A hidden item's uncollected flag is not evidence that the player has discovered it.

This is intentionally conservative: the reader reports what the saved map and event flags prove, not an invented live-world state.

## Save handling

The auxiliary save snapshot/export routine was removed from this diagnostic build, including its temporary path, verification copy, and `rename()`. The normal mGBA save file path and native core save mechanism remain in place. No temporary diagnostic .sav is created, and no original save is renamed or replaced by this removed code.

The user's existing game-native save is the same save used across the prior test runs; V11 must continue that same-save sequence.

## V11 acceptance checks

1. Workflow builds the FAST + RSX GPU target and emits uniquely named artifacts.
2. Runtime log filename includes the V11 identifier and timestamp.
3. Source contains no `save_snapshot`, `current_save_temp_path`, or diagnostic `rename()`.
4. Berry-tree stride is eight bytes and every emitted record includes its raw eight bytes.
5. Trainer/item fields no longer claim map presence equals object activation.
6. No writes to emulated game RAM or native save data are introduced.

## Upstream references

- `include/global.h`: https://github.com/pret/pokeemerald/blob/master/include/global.h
- `include/global.berry.h`: https://github.com/pret/pokeemerald/blob/master/include/global.berry.h
- `include/constants/berry.h`: https://github.com/pret/pokeemerald/blob/master/include/constants/berry.h
- `Makefile` (ARM ABI flags): https://github.com/pret/pokeemerald/blob/master/Makefile
