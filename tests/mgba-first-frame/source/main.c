#include <lv2/sysfs.h>
#include <sysmodule/sysmodule.h>
#include <mgba/core/core.h>
#include <mgba-util/vfs.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>

#define LOG_PATH "/dev_hdd0/tmp/mgba_ps3_first_frame.txt"
#define ROM_PATH "/dev_hdd0/ROMS/mgba_test.gba"
#define GBA_WIDTH 240
#define GBA_HEIGHT 160

static s32 fd = -1;
static mColor framebuffer[GBA_WIDTH * GBA_HEIGHT];

static void record(const char *s) {
    u64 n = 0, len = 0;
    const char *p = s;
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
    const void *pixels = 0;
    size_t stride = 0;
    unsigned width = 0, height = 0;
    uint32_t checksum = 2166136261u;
    char line[96];
    unsigned x, y;
    s32 r = sysModuleLoad(SYSMODULE_FS);
    if (r != SYSMODULE_OK && r != SYSMODULE_ERR_DUPLICATE) return 10;
    if (sysFsOpen(LOG_PATH, SYS_O_WRONLY | SYS_O_CREAT | SYS_O_TRUNC, &fd, 0, 0) != 0) return 11;

    record("MGBA-PS3-FIRST-FRAME\nSTAGE=MAIN_REACHED\n");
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

    core->baseVideoSize(core, &width, &height);
    if (width != GBA_WIDTH || height != GBA_HEIGHT) {
        record("STAGE=VIDEO_SIZE_UNEXPECTED\n");
        core->unloadROM(core); core->deinit(core); return finish(6);
    }
    core->setVideoBuffer(core, framebuffer, GBA_WIDTH);
    record("STAGE=VIDEO_BUFFER_SET\n");

    core->reset(core);
    record("STAGE=CORE_RESET_OK\n");

    core->runFrame(core);
    record("STAGE=RUN_FRAME_RETURNED\n");
    core->getPixels(core, &pixels, &stride);
    if (!pixels || stride < GBA_WIDTH) {
        record("STAGE=FRAMEBUFFER_INVALID\n");
        core->unloadROM(core); core->deinit(core); return finish(7);
    }
    record("STAGE=FRAMEBUFFER_OK\n");

    for (y = 0; y < GBA_HEIGHT; ++y) {
        const mColor *row = (const mColor *)pixels + y * stride;
        for (x = 0; x < GBA_WIDTH; ++x) {
            checksum ^= (uint32_t)row[x];
            checksum *= 16777619u;
        }
    }
    (void)snprintf(line, sizeof(line), "FRAME_COUNTER=%u\n", core->frameCounter(core));
    record(line);
    (void)snprintf(line, sizeof(line), "FRAMEBUFFER_STRIDE=%u\n", (unsigned)stride);
    record(line);
    (void)snprintf(line, sizeof(line), "FRAMEBUFFER_FNV1A=%08X\n", (unsigned)checksum);
    record(line);
    record("STAGE=FRAME_CHECKSUM_OK\n");

    core->unloadROM(core);
    record("STAGE=ROM_UNLOAD_OK\n");
    core->deinit(core);
    record("STAGE=CORE_DEINIT_OK\n");
    return finish(0);
}
