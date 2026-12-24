# mGBA PS3 persistent GBA save test — V1

This is an isolated candidate on `feature/persistent-gba-save-v1`. It does not modify `main` or replace the visually working FAST + RSX GPU path.

## What this build adds

- Opens `/dev_hdd0/ROMS/mgba_test.sav` after loading the ROM and attaches it through mGBA's `core->loadSave` VFS API.
- Uses mGBA's native save-type detection, so SRAM, Flash and EEPROM remain the core's responsibility.
- On exit, asks mGBA for a copy of its live save RAM with `core->savedataClone`.
- Writes that copy to `mgba_test.sav.tmp`, reads it back and compares the bytes, fsyncs it, then atomically renames it over `mgba_test.sav`.
- Keeps the currently mapped save file open until the core unloads; it never truncates the mapped `.sav` in place.
- Logs the save file size at startup, the exported size and FNV-1a checksum, and explicit success/failure stages.

## Preserved paths

The candidate is built with both `MGBA_AUDIO_FAST` and `MGBA_RSX_SCALE`. It retains the FAST resampler and the RSX transfer-scale GPU presentation patch. It does not include the unfinished adaptive audio-rate controller.

ROM: `/dev_hdd0/ROMS/mgba_test.gba`

Persistent save: `/dev_hdd0/ROMS/mgba_test.sav`

Temporary export: `/dev_hdd0/ROMS/mgba_test.sav.tmp`

Log: `/dev_hdd0/tmp/mgba_ps3_save_persistence_test.txt`

## Hardware validation procedure

1. Build and inspect the PKG; do not treat CI success as proof that saving works.
2. On the PS3, launch the test with the existing FFTA ROM.
3. Start a new game and progress until FFTA allows an in-game save. Use the game's own save command and wait for its confirmation.
4. Exit with Start + Select. Retrieve the log and `mgba_test.sav` over FTP. The log should contain `STAGE=SAVE_FILE_ATTACHED`, a nonzero `SAVE_EXPORTED_SIZE`, and `STAGE=SAVE_SNAPSHOT_OK`. The file must be nonzero.
5. Relaunch the same PKG. `SAVE_FILE_SIZE_BEFORE_LOAD` should now be nonzero. Continue the game and verify the saved progress appears.
6. Exit again and compare the saved file size/checksum.

A zero-byte save file before the first in-game save is expected. `SAVE_NO_DATA_TO_EXPORT` before FFTA has created save data is not a successful save test.

## Acceptance rule

Only a real PS3 restart/relaunch followed by successful continuation proves persistence. Compilation, file creation, nonzero size, checksums, and log markers are diagnostic evidence, not by themselves proof that FFTA can restore the saved game.
