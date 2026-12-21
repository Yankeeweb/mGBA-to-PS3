#include <lv2/sysfs.h>
#include <sysmodule/sysmodule.h>
#include <mgba/core/core.h>
#define RESULT_PATH "/dev_hdd0/tmp/mgba_ps3_core_init.txt"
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
    struct mCore *core = 0; unsigned w = 0, h = 0;
    s32 r = sysModuleLoad(SYSMODULE_FS);
    if (r != SYSMODULE_OK && r != SYSMODULE_ERR_DUPLICATE) return 10;
    if (sysFsOpen(RESULT_PATH, SYS_O_WRONLY | SYS_O_CREAT | SYS_O_TRUNC, &fd, 0, 0) != 0) return 11;
    record("MGBA-PS3-CORE-INIT\nSTAGE=MAIN_REACHED\n");
    core = mCoreCreate(mPLATFORM_GBA);
    if (!core) { record("STAGE=CORE_CREATE_FAILED\n"); return finish(1); }
    record("STAGE=CORE_CREATE_OK\n");
    mCoreInitConfig(core, "ps3");
    record("STAGE=CONFIG_INIT_OK\n");
    if (!core->init(core)) {
        record("STAGE=CORE_INIT_FAILED\n");
        /* The pinned init failure path may already release partial allocations. */
        return finish(2);
    }
    record("STAGE=CORE_INIT_OK\n");
    core->baseVideoSize(core, &w, &h);
    if (w == 240 && h == 160) record("STAGE=BASE_VIDEO_SIZE_240X160\n");
    else record("STAGE=BASE_VIDEO_SIZE_UNEXPECTED\n");
    core->deinit(core);
    record("STAGE=CORE_DEINIT_OK\n");
    return finish(0);
}
