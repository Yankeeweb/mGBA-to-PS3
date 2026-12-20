/*
 * Observable PPU smoke test. Kept separate from the original baseline.
 * Loads the filesystem module, then uses its LV2 sysFs interface.
 * No RSX, audio, pad, network, sysutil, mGBA or SPU initialization.
 */
#include <lv2/sysfs.h>
#include <sysmodule/sysmodule.h>

#define RESULT_PATH "/dev_hdd0/tmp/mgba_ps3_observable_smoke.txt"

static const char result_record[] =
    "MGBA-PS3-OBSERVABLE-SMOKE\n"
    "STAGE=MAIN_REACHED\n"
    "STAGE=SYSFS_WRITE_OK\n";

int main(void)
{
    s32 fd = -1;
    u64 written = 0;
    const u64 length = (u64)(sizeof(result_record) - 1);
    s32 result;

    result = sysModuleLoad(SYSMODULE_FS);
    if (result != SYSMODULE_OK && result != SYSMODULE_ERR_DUPLICATE)
        return 10;

    if (sysFsOpen(RESULT_PATH, SYS_O_WRONLY | SYS_O_CREAT | SYS_O_TRUNC,
                  &fd, 0, 0) != 0)
        return 1;

    if (sysFsWrite(fd, result_record, length, &written) != 0 ||
        written != length) {
        (void)sysFsClose(fd);
        return 2;
    }

    if (sysFsClose(fd) != 0)
        return 3;

    return 0;
}
