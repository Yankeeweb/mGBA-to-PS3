# ROM load test

Place a legally obtained uncompressed GBA ROM at `/dev_hdd0/ROMS/mgba_test.gba`. Run on HEN and inspect `/dev_hdd0/tmp/mgba_ps3_rom_load.txt`. No frame execution or video yet. Inspect PKG before installing. Expected stages: CORE_INIT_OK, ROM_OPEN_OK, ROM_VALID, ROM_LOAD_OK, ROM_UNLOAD_OK, CORE_DEINIT_OK. Application ID MGBA00004.
