/* SPDX-License-Identifier: MIT */
#include <io/pad.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/process.h>
#include <sysutil/sysutil.h>
#include <sysutil/video.h>
#include <unistd.h>
#include <rsxkit/rsxkit.h>

SYS_PROCESS_PARAM(1001, 0x100000);

#define W 240
#define H 160

static volatile int running = 1;
static uint16_t pixels[W * H];

static void sysutil_cb(u64 status, u64 param, void *userdata)
{
    (void)param;
    (void)userdata;
    if (status == SYSUTIL_EXIT_GAME) running = 0;
}

static void make_pattern(void)
{
    static const uint16_t bars[8] = {
        0x0000, /* black */
        0xF800, /* red */
        0x07E0, /* green */
        0x001F, /* blue */
        0xFFFF, /* white */
        0xFFE0, /* yellow */
        0x07FF, /* cyan */
        0xF81F  /* magenta */
    };
    unsigned x, y;
    for (y = 0; y < H; ++y) {
        for (x = 0; x < W; ++x) {
            uint16_t c;
            if (y < 80) {
                c = bars[x / 30];
            } else {
                unsigned v = ((x * 31u) / (W - 1u));
                c = (uint16_t)((v << 11) | (((v * 63u) / 31u) << 5) | v);
            }
            pixels[y * W + x] = c;
        }
    }
}

/* Prefer the mode already active in XMB; retain the usual fallbacks. */
static void make_video_config(rsxkit_config *cfg, int32_t modes[4])
{
    static const int32_t fallback[] = {
        VIDEO_RESOLUTION_720, VIDEO_RESOLUTION_1080,
        VIDEO_RESOLUTION_480, VIDEO_RESOLUTION_576
    };
    videoState state;
    uint32_t n = 0;

    memset(cfg, 0, sizeof(*cfg));
    if (videoGetState(VIDEO_PRIMARY, 0, &state) == 0 &&
        state.state == VIDEO_STATE_ENABLED) {
        int32_t active = state.displayMode.resolution;
        if (active == VIDEO_RESOLUTION_720 || active == VIDEO_RESOLUTION_1080 ||
            active == VIDEO_RESOLUTION_480 || active == VIDEO_RESOLUTION_576) {
            modes[n++] = active;
            printf("VIDEO_ACTIVE_MODE=%d\n", active);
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

static void log_video(const char *stage)
{
    videoState st;
    videoConfiguration cfg;
    if (videoGetState(VIDEO_PRIMARY, 0, &st) == 0)
        printf("VIDEO_%s state=%u resolution=%u aspect=%u scan=%u refresh=%u color=%u\n",
            stage, st.state, st.displayMode.resolution, st.displayMode.aspect,
            st.displayMode.scanMode, st.displayMode.refreshRates, st.colorSpace);
    if (videoGetConfiguration(VIDEO_PRIMARY, &cfg, NULL) == 0)
        printf("VIDEO_%s_CONFIG resolution=%u format=%u aspect=%u pitch=%u\n",
            stage, cfg.resolution, cfg.format, cfg.aspect, cfg.pitch);
}

int main(void)
{
    padInfo info;
    padData data;
    rsxkit_fb *fb;
    rsxkit_config video_cfg;
    int32_t video_modes[4];
    const rsxkit_view view = {
        RSXKIT_SCALE_INTEGER,
        RSXKIT_FILTER_NEAREST,
        3.0f / 2.0f
    };

    if (ioPadInit(7) != 0) {
        printf("PAD_INIT_FAILED\n");
        return 1;
    }
    sysUtilRegisterCallback(SYSUTIL_EVENT_SLOT0, sysutil_cb, NULL);

    log_video("BEFORE");
    make_video_config(&video_cfg, video_modes);
    int rc = rsxkit_init(&video_cfg);
    if (rc != RSXKIT_OK) {
        printf("RSXKIT_INIT_FAILED=%d\n", rc);
        ioPadEnd();
        return 2;
    }

    log_video("AFTER");
    const rsxkit_screen *screen = rsxkit_screen_info();
    if (screen)
        printf("VIDEO_SELECTED=%ux%u\n", screen->width, screen->height);

    fb = rsxkit_fb_create(W, H);
    if (!fb) {
        printf("RSXKIT_FB_CREATE_FAILED\n");
        rsxkit_shutdown();
        ioPadEnd();
        return 3;
    }

    make_pattern();
    rc = rsxkit_fb_upload(fb, pixels, W, H, W * sizeof(uint16_t), RSXKIT_RGB565);
    if (rc != RSXKIT_OK) {
        printf("RGB565_UPLOAD_FAILED=%d\n", rc);
        rsxkit_fb_destroy(fb);
        rsxkit_shutdown();
        ioPadEnd();
        return 4;
    }
    printf("RGB565_UPLOAD_OK: 240x160 pitch=480\n");

    while (running) {
        sysUtilCheckCallback();
        if (ioPadGetInfo(&info) == 0) {
            unsigned i;
            for (i = 0; i < MAX_PADS; ++i) {
                if (info.status[i] && ioPadGetData(i, &data) == 0) {
                    if (data.BTN_CROSS || data.BTN_CIRCLE) running = 0;
                    break;
                }
            }
        }
        if (!running) break;
        rsxkit_frame_begin(0x101010);
        rsxkit_fb_draw(fb, &view, NULL);
        rsxkit_frame_end();
    }

    rsxkit_fb_destroy(fb);
    rsxkit_shutdown();
    ioPadEnd();
    return 0;
}
