/* SPDX-License-Identifier: MIT */
/* Test 05: XRGB8888 RSXKit path without loading or initializing mGBA. */
#include <io/pad.h>
#include <lv2/sysfs.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/process.h>
#include <sysmodule/sysmodule.h>
#include <sysutil/sysutil.h>
#include <sysutil/video.h>
#include <unistd.h>
#include <rsxkit/rsxkit.h>

SYS_PROCESS_PARAM(1001, 0x100000);

#define W 240
#define H 160
#define LOG_PATH "/dev_hdd0/tmp/rsxkit_test05_xrgb8888_no_core.txt"

static volatile int running = 1;
static uint32_t pixels[W * H];
static rsxkit_fb *fb;
static s32 log_fd = -1;
static int pad_initialized;

static void record(const char *s)
{
    u64 written = 0, len = 0;
    const char *p = s;
    while (*p++) ++len;
    if (log_fd >= 0) (void)sysFsWrite(log_fd, s, len, &written);
}

static void log_number(const char *key, uint32_t value)
{
    char line[96];
    (void)snprintf(line, sizeof(line), "%s=%u\n", key, value);
    record(line);
}

static void sysutil_cb(u64 status, u64 param, void *userdata)
{
    (void)param;
    (void)userdata;
    if (status == SYSUTIL_EXIT_GAME) running = 0;
}

/* Preserve the active XMB mode using the same configuration path as Test 04. */
static void make_video_config(rsxkit_config *cfg, int32_t modes[4])
{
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
    {
        char line[96];
        (void)snprintf(line, sizeof(line), "VIDEO_GET_STATE_RESULT=%d\n", state_result);
        record(line);
    }
    if (state_result == 0) {
        log_number("VIDEO_STATE_RAW", state.state);
        log_number("VIDEO_RESOLUTION_ID_RAW", state.displayMode.resolution);
        log_number("VIDEO_ASPECT_RAW", state.displayMode.aspect);
        resolution_result = videoGetResolution(state.displayMode.resolution, &active_resolution);
        if (resolution_result == 0) {
            log_number("VIDEO_ACTIVE_WIDTH", active_resolution.width);
            log_number("VIDEO_ACTIVE_HEIGHT", active_resolution.height);
        }
    }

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

static void make_pattern(void)
{
    static const uint32_t bars[8] = {
        0x00000000, /* black */
        0x00FF0000, /* red */
        0x0000FF00, /* green */
        0x000000FF, /* blue */
        0x00FFFFFF, /* white */
        0x00FFFF00, /* yellow */
        0x0000FFFF, /* cyan */
        0x00FF00FF  /* magenta */
    };
    for (unsigned y = 0; y < H; ++y) {
        for (unsigned x = 0; x < W; ++x) {
            uint32_t c;
            if (y < 80) {
                c = bars[x / 30];
            } else {
                uint32_t v = (x * 255u) / (W - 1u);
                c = (v << 16) | (v << 8) | v;
            }
            pixels[y * W + x] = c;
        }
    }
}

static void cleanup(void)
{
    if (fb) {
        rsxkit_fb_destroy(fb);
        fb = NULL;
        record("STAGE=RSXKIT_FB_DESTROY_OK\n");
    }
    rsxkit_shutdown();
    record("STAGE=RSXKIT_SHUTDOWN_OK\n");
    if (pad_initialized) {
        ioPadEnd();
        pad_initialized = 0;
        record("STAGE=PAD_END_OK\n");
    }
    if (log_fd >= 0) {
        (void)sysFsClose(log_fd);
        log_fd = -1;
    }
}

int main(void)
{
    padInfo info;
    padData data;
    rsxkit_config video_cfg;
    int32_t video_modes[4];
    const rsxkit_view view = {
        RSXKIT_SCALE_INTEGER,
        RSXKIT_FILTER_NEAREST,
        3.0f / 2.0f
    };
    s32 module_result = sysModuleLoad(SYSMODULE_FS);
    if (module_result != SYSMODULE_OK && module_result != SYSMODULE_ERR_DUPLICATE)
        return 10;
    if (sysFsOpen(LOG_PATH, SYS_O_WRONLY | SYS_O_CREAT | SYS_O_TRUNC,
                  &log_fd, 0, 0) != 0)
        return 11;

    record("RSXKIT-TEST-05-XRGB8888-NO-CORE\nSTAGE=MAIN_REACHED\n");
    make_video_config(&video_cfg, video_modes);

    if (ioPadInit(7) != 0) {
        record("STAGE=PAD_INIT_FAILED\n");
        cleanup();
        return 12;
    }
    pad_initialized = 1;
    sysUtilRegisterCallback(SYSUTIL_EVENT_SLOT0, sysutil_cb, NULL);

    int rc = rsxkit_init(&video_cfg);
    if (rc != RSXKIT_OK) {
        char line[96];
        (void)snprintf(line, sizeof(line), "RSXKIT_INIT_ERROR=%d\n", rc);
        record("STAGE=RSXKIT_INIT_FAILED\n");
        record(line);
        cleanup();
        return 13;
    }
    record("STAGE=RSXKIT_INIT_OK\n");

    const rsxkit_screen *screen = rsxkit_screen_info();
    if (!screen || !screen->width || !screen->height) {
        record("STAGE=RSXKIT_SCREEN_INFO_FAILED\n");
        cleanup();
        return 14;
    }
    log_number("VIDEO_WIDTH", screen->width);
    log_number("VIDEO_HEIGHT", screen->height);

    fb = rsxkit_fb_create(W, H);
    if (!fb) {
        record("STAGE=RSXKIT_FB_CREATE_FAILED\n");
        cleanup();
        return 15;
    }
    record("STAGE=RSXKIT_FB_CREATE_OK\n");

    make_pattern();
    rc = rsxkit_fb_upload(fb, pixels, W, H, W * sizeof(uint32_t), RSXKIT_XRGB8888);
    if (rc != RSXKIT_OK) {
        char line[96];
        (void)snprintf(line, sizeof(line), "XRGB8888_UPLOAD_ERROR=%d\n", rc);
        record("STAGE=XRGB8888_UPLOAD_FAILED\n");
        record(line);
        cleanup();
        return 16;
    }
    record("STAGE=XRGB8888_UPLOAD_OK\n");

    running = 1;
    record("STAGE=CONTINUOUS_PRESENTATION_STARTED\n");
    while (running) {
        sysUtilCheckCallback();
        if (!running) break;
        if (ioPadGetInfo(&info) == 0) {
            for (unsigned i = 0; i < MAX_PADS; ++i) {
                if (info.status[i] && ioPadGetData(i, &data) == 0) {
                    if (data.BTN_CROSS || data.BTN_CIRCLE) running = 0;
                    break;
                }
            }
        }
        if (!running) break;
        if (!rsxkit_frame_ready()) {
            usleep(1000);
            continue;
        }
        rsxkit_frame_begin(0x000000);
        rsxkit_fb_draw(fb, &view, NULL);
        rsxkit_frame_end();
    }

    record("STAGE=EXIT_REQUESTED\n");
    cleanup();
    return 0;
}
