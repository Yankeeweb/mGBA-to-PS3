#include <lv2/sysfs.h>
#include <sysmodule/sysmodule.h>
#include <mgba/core/core.h>
#include <mgba-util/vfs.h>
#include <fcntl.h>
#include <stdio.h>
#define LOG_PATH "/dev_hdd0/tmp/mgba_ps3_rom_load.txt"
#define ROM_PATH "/dev_hdd0/ROMS/mgba_test.gba"
static s32 fd = -1;
static void record(const char *s) {
    u64 n = 0, len = 0; const char *p = s;
    while (*p++) ++len;
    if (fd >= 0) (void)sysFsWrite(fd, s, len, &n);
}
static int finish(int rc) {
    if (fd >= 0) { (void)sysFsClose(fd); fd = -1; }
    return rc;
}
int main(void) {
    struct mCore *core = 0;
    struct VFile *rom = 0;
    s32 r = sysModuleLoad(SYSMODULE_FS);
    if (r != SYSMODULE_OK && r != SYSMODULE_ERR_DUPLICATE) return 10;
    if (sysFsOpen(LOG_PATH, SYS_O_WRONLY | SYS_O_CREAT | SYS_O_TRUNC, &fd, 0, 0) != 0) return 11;
    record("MGBA-PS3-ROM-LOAD\nSTAGE=MAIN_REACHED\n");
    core = mCoreCreate(mPLATFORM_GBA);
    if (!core) { record("STAGE=CORE_CREATE_FAILED\n"); return finish(1); }
    mCoreInitConfig(core, "ps3");
    if (!core->init(core)) { record("STAGE=CORE_INIT_FAILED\n"); return finish(2); }
    record("STAGE=CORE_INIT_OK\n");
    rom = VFileOpenFD(ROM_PATH, O_RDONLY);
    if (!rom) { record("STAGE=ROM_OPEN_FAILED\n"); core->deinit(core); return finish(3); }
    record("STAGE=ROM_OPEN_OK\n");
    if (!core->isROM(rom)) {
        record("STAGE=ROM_INVALID\n"); rom->close(rom); core->deinit(core); return finish(4);
    }
    record("STAGE=ROM_VALID\n");
    if (!core->loadROM(core, rom)) {
        record("STAGE=ROM_LOAD_FAILED\n"); rom->close(rom); core->deinit(core); return finish(5);
    }
    record("STAGE=ROM_LOAD_OK\n");
    core->unloadROM(core);
    record("STAGE=ROM_UNLOAD_OK\n");
    core->deinit(core);
    record("STAGE=CORE_DEINIT_OK\n");
    return finish(0);
}
