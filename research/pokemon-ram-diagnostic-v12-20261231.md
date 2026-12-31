# Pokémon RAM Diagnostic V12 — 2026-12-31

## Purpose
V12 is an independent PS3 test package based on the V11 FAST + RSX GPU build. It keeps the V11 DexNav/save-block reader and adds a separate read-only live-RAM diagnostic pass.

- APPID: `MGBA00030` (V11 remains `MGBA00029`)
- Renderer: FAST + RSX GPU (`MGBA_AUDIO_FAST`, `MGBA_RSX_SCALE`)
- Sampling cadence: V12 live-RAM pass every 300 emulated frames; inherited V11 world-reader pass every 600 frames.
- Log path: `/dev_hdd0/tmp/mgba_ps3_pokemon_ram_diag_v12_20261231_<run-time>.txt`

## Added live-RAM probes
- `gMain` candidate at IWRAM `0x030022C0`: callback pointers, VBlank counter, and raw in-battle byte.
- `gObjectEvents` candidate at EWRAM `0x02037350`: active object-event candidates and raw local/map/coordinate fields.
- `gPlayerParty` candidate at EWRAM `0x020244EC`, count at `0x020244E9`: raw 100-byte party record fingerprints and PID/OTID.
- Battle candidates: battle flags, battler count, party indexes, outcome byte, and raw battle-mon records.

## Evidence boundaries
The module validates EWRAM/IWRAM block descriptors and range-checks every requested read. It never writes emulator RAM. The object-event player identity, callback semantic identity, live party species decoding, and battle structure semantics are explicitly marked as not yet validated. A plausible raw value is not proof that a live battle is active. The first PS3 log must establish these candidates before any semantic interpretation is promoted.

## Safe PS3 test
Use a cloned save only:
- ROM: `/dev_hdd0/ROMS/V12PRUEBA.gba`
- Save: `/dev_hdd0/ROMS/saves/HDD_V12PRUEBA.sav`

Confirm the log's `SELECTED_ROM` and `SELECTED_SAVE` lines match these exact paths before proceeding. Do not select the original ROM/save pair for this diagnostic. The emulator opens the selected save read/write so normal in-game saves can modify the clone; avoid saving during the initial diagnostic run.

Test sequence: boot, remain stationary on Route 104, walk to change object/player coordinates, enter a normal trainer or wild battle, receive a turn of damage, then exit the battle. Capture the generated V12 log. Do not treat the build as PS3-validated until the log is reviewed.

## Build provenance
The workflow pins the same PS3DEV nightly, PSL1GHT commit, and mGBA commit used by V11. A successful GitHub Actions run proves compilation/package creation only; real-console behavior still requires the PS3 test above.
