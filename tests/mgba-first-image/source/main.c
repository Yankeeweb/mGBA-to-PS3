#include <mgba/core/core.h>
#include <mgba/internal/gba/input.h>
#include <mgba-util/vfs.h>
#include <rsxkit/rsxkit.h>
#include <fcntl.h>
#include <lv2/sysfs.h>
#include <sysmodule/sysmodule.h>
#include <sysutil/video.h>
#include <sysutil/sysutil.h>
#include <io/pad.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define LOG_PATH "/dev_hdd0/tmp/mgba_ps3_04_xrgb8888_isolation.txt"
#define ROM_PATH "/dev_hdd0/ROMS/mgba_test.gba"
#define GBA_WIDTH 240
#define GBA_HEIGHT 160
#define FRAME_LOG_INTERVAL 600u

_Static_assert(sizeof(mColor) == 2, "mGBA must use 16-bit RGB565 pixels");

static mColor framebuffer[GBA_WIDTH * GBA_HEIGHT];
static uint32_t rsx_upload_framebuffer[GBA_WIDTH * GBA_HEIGHT];
static struct mCore *core;
static rsxkit_fb *display_fb;
static s32 log_fd = -1;
static volatile int running = 1;
static int rom_loaded;
static int pad_initialized;
static uint64_t frames_executed;

static void record(const char *s) {
    u64 written = 0, len = 0;
    const char *p = s;
    while (*p++) ++len;
    if (log_fd >= 0) (void)sysFsWrite(log_fd, s, len, &written);
}

static void log_number(const char *key, uint32_t value) {
    char line[96];
    (void)snprintf(line, sizeof(line), "%s=%u\n", key, value);
    record(line);
}

static void log_signed(const char *key, int32_t value) {
    char line[96];
    (void)snprintf(line, sizeof(line), "%s=%d\n", key, value);
    record(line);
}

static void sysutil_callback(u64 status, u64 param, void *userdata) {
    (void)param;
    (void)userdata;
    if (status == SYSUTIL_EXIT_GAME)
        running = 0;
}

/*
 * Keep the active XMB mode at the head of the preference list. The pinned
 * RSXKit patch used by this build preserves the exact active mode and does
 * not call videoConfigure during initialization.
 */
static void make_video_config(rsxkit_config *cfg, int32_t modes[4]) {
    static const int32_t fallback[] = {
        VIDEO_RESOLUTION_720, VIDEO_RESOLUTION_1080,
        VIDEO_RESOLUTION_480, VIDEO_RESOLUTION_576
    };
    videoState state;
    videoResolution active_resolution;
    int state_result;
    int resolution_result = -99;
    uint32_t n = 0;

    memset(cfg, 0, sizeof(*cfg));
    cfg->cmd_size = 0x80000;
    cfg->host_size = 16u * 1024u * 1024u;

    state_result = videoGetState(VIDEO_PRIMARY, 0, &state);
    log_signed("VIDEO_GET_STATE_RESULT", state_result);
    if (state_result == 0) {
        log_number("VIDEO_STATE_RAW", state.state);
        log_number("VIDEO_RESOLUTION_ID_RAW", state.displayMode.resolution);
        log_number("VIDEO_ASPECT_RAW", state.displayMode.aspect);
        resolution_result = videoGetResolution(state.displayMode.resolution, &active_resolution);
        log_signed("VIDEO_GET_RESOLUTION_RESULT", resolution_result);
        if (resolution_result == 0) {
            log_number("VIDEO_ACTIVE_WIDTH", active_resolution.width);
            log_number("VIDEO_ACTIVE_HEIGHT", active_resolution.height);
        }
    }
    /* The validated PSL1GHT videoTest path on this PS3 reports active as raw 0. */
    if (state_result == 0 && state.state == 0 && resolution_result == 0) {
        int32_t active = state.displayMode.resolution;
        if (active == VIDEO_RESOLUTION_720 || active == VIDEO_RESOLUTION_1080 ||
            active == VIDEO_RESOLUTION_480 || active == VIDEO_RESOLUTION_576) {
            modes[n++] = active;
            log_number("VIDEO_XMB_MODE", (uint32_t)active);
        }
    }

    for (uint32_t i = 0; i < sizeof(fallback) / sizeof(fallback[0]); ++i) {
        uint32_t j;
        for (j = 0; j < n; ++j)
            if (modes[j] == fallback[i])
                break;
        if (j == n)
            modes[n++] = fallback[i];
    }
    cfg->modes = modes;
    cfg->num_modes = n;
}

/*
 * Expand mGBA's native RGB565 pixels to the byte order documented by
 * RSXKIT_XRGB8888: X, R, G, B. On the PS3's big-endian PPU, storing
 * 0x00RRGGBB yields exactly those four bytes.
 */
static uint32_t mgba_rgb565_to_xrgb8888(uint16_t pixel) {
    uint32_t r5 = (pixel >> 11) & 0x1Fu;
    uint32_t g6 = (pixel >> 5) & 0x3Fu;
    uint32_t b5 = pixel & 0x1Fu;
    uint32_t r8 = (r5 << 3) | (r5 >> 2);
    uint32_t g8 = (g6 << 2) | (g6 >> 4);
    uint32_t b8 = (b5 << 3) | (b5 >> 2);
    return (r8 << 16) | (g8 << 8) | b8;
}

static void convert_framebuffer_for_rsx(void) {
    for (uint32_t i = 0; i < GBA_WIDTH * GBA_HEIGHT; ++i)
        rsx_upload_framebuffer[i] =
            mgba_rgb565_to_xrgb8888((uint16_t)framebuffer[i]);
}

static void fill_xrgb8888_diagnostic(void) {
    /* Known XRGB8888 values: bypass mGBA and RGB565 conversion entirely. */
    static const uint32_t bars[8] = {
        0x00FFFFFF, 0x00FF0000, 0x0000FF00, 0x000000FF,
        0x00FFFF00, 0x0000FFFF, 0x00FF00FF, 0x00000000
    };
    for (uint32_t y = 0; y < GBA_HEIGHT; ++y) {
        for (uint32_t x = 0; x < GBA_WIDTH; ++x) {
            uint32_t bar = (x * 8u) / GBA_WIDTH;
            uint32_t pixel = bars[bar];
            if (y >= 48 && y < 112 && x >= 48 && x < 192 &&
                (((x / 4u) ^ (y / 4u)) & 1u))
                pixel = 0x007F7F7F;
            rsx_upload_framebuffer[y * GBA_WIDTH + x] = pixel;
        }
    }
}

static int init_core(void) {
    struct VFile *rom;
    unsigned width = 0, height = 0;

    core = mCoreCreate(mPLATFORM_GBA);
    if (!core) {
        record("STAGE=CORE_CREATE_FAILED\n");
        return 1;
    }
    mCoreInitConfig(core, "ps3");
    if (!core->init(core)) {
        record("STAGE=CORE_INIT_FAILED\n");
        return 2;
    }
    record("STAGE=CORE_INIT_OK\n");

    rom = VFileOpenFD(ROM_PATH, O_RDONLY);
    if (!rom) {
        record("STAGE=ROM_OPEN_FAILED\n");
        return 3;
    }
    if (!core->isROM(rom)) {
        record("STAGE=ROM_INVALID\n");
        rom->close(rom);
        return 4;
    }
    if (!core->loadROM(core, rom)) {
        record("STAGE=ROM_LOAD_FAILED\n");
        rom->close(rom);
        return 5;
    }
    rom_loaded = 1;
    record("STAGE=ROM_LOAD_OK\n");

    core->baseVideoSize(core, &width, &height);
    if (width != GBA_WIDTH || height != GBA_HEIGHT) {
        record("STAGE=VIDEO_SIZE_UNEXPECTED\n");
        return 6;
    }
    core->setVideoBuffer(core, framebuffer, GBA_WIDTH);
    core->reset(core);
    record("STAGE=CORE_RESET_OK\n");
    return 0;
}

/* Existing DualShock mapping is retained; this is not a new input layer. */
static uint32_t poll_gba_keys(void) {
    padInfo info;
    padData data;
    uint32_t keys = 0;

    if (ioPadGetInfo(&info) != 0)
        return 0;

    for (uint32_t i = 0; i < MAX_PADS; ++i) {
        if (!info.status[i])
            continue;
        if (ioPadGetData(i, &data) != 0)
            break;

        /* Start + Select remains the emulator exit shortcut. */
        if (data.BTN_START && data.BTN_SELECT) {
            running = 0;
            return 0;
        }

        if (data.BTN_CROSS)  keys |= 1u << GBA_KEY_A;
        if (data.BTN_CIRCLE) keys |= 1u << GBA_KEY_B;
        if (data.BTN_SELECT) keys |= 1u << GBA_KEY_SELECT;
        if (data.BTN_START)  keys |= 1u << GBA_KEY_START;
        if (data.BTN_RIGHT)  keys |= 1u << GBA_KEY_RIGHT;
        if (data.BTN_LEFT)   keys |= 1u << GBA_KEY_LEFT;
        if (data.BTN_UP)     keys |= 1u << GBA_KEY_UP;
        if (data.BTN_DOWN)   keys |= 1u << GBA_KEY_DOWN;
        if (data.BTN_R1)     keys |= 1u << GBA_KEY_R;
        if (data.BTN_L1)     keys |= 1u << GBA_KEY_L;
        break;
    }
    return keys;
}

static void cleanup(void) {
    if (core) {
        if (rom_loaded)
            core->unloadROM(core);
        core->deinit(core);
        core = NULL;
        rom_loaded = 0;
        record("STAGE=CORE_DEINIT_OK\n");
    }

    if (display_fb) {
        rsxkit_fb_destroy(display_fb);
        display_fb = NULL;
        record("STAGE=RSXKIT_FB_DESTROY_OK\n");
    }

    rsxkit_shutdown();
    record("STAGE=RSXKIT_SHUTDOWN_OK\n");

    if (pad_initialized) {
        ioPadEnd();
        pad_initialized = 0;
        record("STAGE=PAD_END_OK\n");
    }

    log_number("FRAMES_EXECUTED", (uint32_t)frames_executed);
    if (log_fd >= 0) {
        (void)sysFsClose(log_fd);
        log_fd = -1;
    }
}

int main(void) {
    rsxkit_config video_cfg;
    int32_t video_modes[4];
    const rsxkit_view view = {
        RSXKIT_SCALE_INTEGER,
        RSXKIT_FILTER_NEAREST,
        3.0f / 2.0f
    };
    s32 module_result;

    module_result = sysModuleLoad(SYSMODULE_FS);
    if (module_result != SYSMODULE_OK && module_result != SYSMODULE_ERR_DUPLICATE)
        return 10;
    if (sysFsOpen(LOG_PATH, SYS_O_WRONLY | SYS_O_CREAT | SYS_O_TRUNC,
                  &log_fd, 0, 0) != 0)
        return 11;

    record("MGBA-PS3-RSXKIT-LIVE-DIAG\nROM_EXPECTED=FINAL_FANTASY_TACTICS_ADVANCE\nSTAGE=MAIN_REACHED\n");

    make_video_config(&video_cfg, video_modes);
    {
        int rsx_init_result = rsxkit_init(&video_cfg);
        if (rsx_init_result != RSXKIT_OK) {
            char line[96];
            (void)snprintf(line, sizeof(line), "RSXKIT_INIT_ERROR=%d\n", rsx_init_result);
            record("STAGE=RSXKIT_INIT_FAILED\n");
            record(line);
            cleanup();
            return 12;
        }
    }
    record("STAGE=RSXKIT_INIT_OK\n");

    {
        const rsxkit_screen *screen = rsxkit_screen_info();
        if (!screen || !screen->width || !screen->height) {
            record("STAGE=RSXKIT_SCREEN_INFO_FAILED\n");
            cleanup();
            return 13;
        }
        log_number("VIDEO_WIDTH", screen->width);
        log_number("VIDEO_HEIGHT", screen->height);
    }

    display_fb = rsxkit_fb_create(GBA_WIDTH, GBA_HEIGHT);
    if (!display_fb) {
        record("STAGE=RSXKIT_FB_CREATE_FAILED\n");
        cleanup();
        return 14;
    }
    record("STAGE=RSXKIT_FB_CREATE_OK\n");

    if (init_core() != 0) {
        cleanup();
        return 15;
    }

    if (ioPadInit(7) != 0) {
        record("STAGE=PAD_INIT_FAILED\n");
        cleanup();
        return 16;
    }
    pad_initialized = 1;
    record("STAGE=PAD_INIT_OK\n");
    sysUtilRegisterCallback(0, sysutil_callback, NULL);

    record("STAGE=CONTINUOUS_LOOP_STARTED\n");
    running = 1;
    while (running) {
        uint32_t keys;

        sysUtilCheckCallback();
        if (!running)
            break;

        keys = poll_gba_keys();
        if (!running)
            break;

        /*
         * Do not advance the emulated game faster than the display. While a
         * flip is pending, continue servicing system callbacks before the
         * next core frame is executed.
         */
        while (running && !rsxkit_frame_ready()) {
            sysUtilCheckCallback();
            if (!running)
                break;
            usleep(1000);
        }
        if (!running)
            break;

        if (frames_executed < 120) {
            if (frames_executed == 0) {
                fill_xrgb8888_diagnostic();
                record("STAGE=XRGB8888_DIRECT_PATTERN_READY\\n");
            }
        } else {
            core->setKeys(core, keys);
            core->runFrame(core);
            if (frames_executed == 120)
                record("STAGE=FIRST_GAME_FRAME_RETURNED\\n");
            convert_framebuffer_for_rsx();
        }

        rsxkit_frame_begin(0x000000);
        if (rsxkit_fb_upload(display_fb, rsx_upload_framebuffer, GBA_WIDTH, GBA_HEIGHT,
                             GBA_WIDTH * sizeof(uint32_t), RSXKIT_XRGB8888) != RSXKIT_OK) {
            record("STAGE=XRGB8888_UPLOAD_FAILED\n");
            break;
        }
        if (frames_executed == 0)
            record("STAGE=XRGB8888_UPLOAD_OK\n");

        rsxkit_fb_draw(display_fb, &view, NULL);
        rsxkit_frame_end();

        ++frames_executed;
        if (frames_executed == 1)
            record("STAGE=XRGB8888_DIAGNOSTIC_PATTERN_PRESENTED\n");
        if (frames_executed == 120)
            record("STAGE=DIAGNOSTIC_PATTERN_COMPLETE\n");
        if ((frames_executed % FRAME_LOG_INTERVAL) == 0)
            log_number("FRAMES_EXECUTED", (uint32_t)frames_executed);
    }

    record("STAGE=LOOP_EXITED\n");
    cleanup();
    return 0;
}
