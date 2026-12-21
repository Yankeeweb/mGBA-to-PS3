#include <lv2/sysfs.h>
#include <sysmodule/sysmodule.h>
#include <sysutil/video.h>
#include <sysutil/sysutil.h>
#include <io/pad.h>
#include <rsx/rsx.h>
#include <malloc.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define LOG_PATH "/dev_hdd0/tmp/mgba_ps3_rsx_smoke.txt"
#define HOST_ADDR_ALIGNMENT (1024 * 1024)
#define HOSTBUFFER_SIZE (16 * 1024 * 1024)
#define COMMAND_BUFFER_SIZE 0x80000
#define FRAME_BUFFER_COUNT 2

static s32 log_fd = -1;
static gcmContextData *context = NULL;
static u32 *color_buffer[FRAME_BUFFER_COUNT];
static u32 color_offset[FRAME_BUFFER_COUNT];
static u32 display_width, display_height, color_pitch;
static volatile int running = 1;

static void record(const char *s) {
    u64 written = 0, len = 0;
    const char *p = s;
    while (*p++) ++len;
    if (log_fd >= 0) (void)sysFsWrite(log_fd, s, len, &written);
}

static void sysutil_callback(u64 status, u64 param, void *userdata) {
    (void)param;
    (void)userdata;
    if (status == SYSUTIL_EXIT_GAME) running = 0;
}

static void fill_pattern(u32 *buffer) {
    static const u32 colors[8] = {
        0x00FFFFFF, 0x00FFFF00, 0x0000FFFF, 0x0000FF00,
        0x00FF00FF, 0x00FF0000, 0x000000FF, 0x00000000
    };
    u32 x, y;
    for (y = 0; y < display_height; ++y) {
        u32 *row = (u32 *)((u8 *)buffer + y * color_pitch);
        for (x = 0; x < display_width; ++x) {
            u32 bar = (x * 8u) / display_width;
            u32 color = colors[bar];
            if (y < display_height / 8 || y >= display_height * 7 / 8)
                color = ((x / 32u) & 1u) ? 0x00FFFFFF : 0x00000000;
            row[x] = color;
        }
    }
}

static int init_video(void) {
    videoState state;
    videoResolution resolution;
    videoConfiguration config, current_config;
    if (videoGetState(VIDEO_PRIMARY, 0, &state) != 0) {
        record("STAGE=VIDEO_STATE_FAILED\n");
        return 1;
    }
    if (state.displayMode.resolution == VIDEO_RESOLUTION_UNDEFINED ||
        videoGetResolution(state.displayMode.resolution, &resolution) != 0) {
        record("STAGE=VIDEO_RESOLUTION_FAILED\n");
        return 2;
    }
    if (videoGetConfiguration(VIDEO_PRIMARY, &current_config, NULL) != 0 ||
        current_config.pitch < (u32)resolution.width * 4u) {
        record("STAGE=VIDEO_CONFIGURATION_READ_FAILED\n");
        return 3;
    }
    config = current_config;
    config.resolution = state.displayMode.resolution;
    config.format = VIDEO_BUFFER_FORMAT_XRGB;
    config.aspect = state.displayMode.aspect;
    if (videoConfigure(VIDEO_PRIMARY, &config, NULL, 0) != 0) {
        record("STAGE=VIDEO_CONFIGURE_FAILED\n");
        return 3;
    }
    display_width = resolution.width;
    display_height = resolution.height;
    color_pitch = config.pitch;
    record("STAGE=VIDEO_CONFIGURED\n");
    return 0;
}

int main(void) {
    void *host_addr;
    u32 i;
    padInfo padinfo;
    padData paddata;
    char line[96];

    s32 module_result = sysModuleLoad(SYSMODULE_FS);
    if (module_result != SYSMODULE_OK && module_result != SYSMODULE_ERR_DUPLICATE)
        return 10;
    if (sysFsOpen(LOG_PATH, SYS_O_WRONLY | SYS_O_CREAT | SYS_O_TRUNC,
                  &log_fd, 0, 0) != 0)
        return 11;

    record("MGBA-PS3-RSX-SMOKE\nSTAGE=MAIN_REACHED\n");
    host_addr = memalign(HOST_ADDR_ALIGNMENT, HOSTBUFFER_SIZE);
    if (!host_addr) {
        record("STAGE=HOST_BUFFER_FAILED\n");
        return 12;
    }

    rsxInit(&context, COMMAND_BUFFER_SIZE, HOSTBUFFER_SIZE, host_addr);
    if (!context) {
        record("STAGE=RSX_INIT_FAILED\n");
        free(host_addr);
        return 13;
    }
    record("STAGE=RSX_INIT_OK\n");

    if (init_video() != 0) {
        rsxFinish(context, 1);
        free(host_addr);
        return 14;
    }

    gcmSetFlipMode(GCM_FLIP_VSYNC);
    for (i = 0; i < FRAME_BUFFER_COUNT; ++i) {
        color_buffer[i] = (u32 *)rsxMemalign(64, display_height * color_pitch);
        if (!color_buffer[i] ||
            rsxAddressToOffset(color_buffer[i], &color_offset[i]) != 0) {
            record("STAGE=DISPLAY_BUFFER_FAILED\n");
            return 15;
        }
        if (gcmSetDisplayBuffer(i, color_offset[i], color_pitch,
                                display_width, display_height) != 0) {
            record("STAGE=DISPLAY_BUFFER_REGISTER_FAILED\n");
            return 16;
        }
        fill_pattern(color_buffer[i]);
    }
    record("STAGE=DISPLAY_BUFFERS_OK\n");
    (void)snprintf(line, sizeof(line), "DISPLAY_SIZE=%ux%u\n",
                   display_width, display_height);
    record(line);
    (void)snprintf(line, sizeof(line), "DISPLAY_PITCH=%u\\n", color_pitch);
    record(line);
    (void)snprintf(line, sizeof(line), "DISPLAY_PITCH=%u\n", color_pitch);
    record(line);

    ioPadInit(7);
    sysUtilRegisterCallback(0, sysutil_callback, NULL);
    gcmResetFlipStatus();
    if (gcmSetFlip(context, 0) != 0) {
        record("STAGE=FIRST_FLIP_FAILED\n");
        return 17;
    }
    rsxFlushBuffer(context);
    gcmSetWaitFlip(context);
    record("STAGE=FIRST_FLIP_DONE\n");
    record("STAGE=COLOR_PATTERN_PRESENTED\n");

    running = 1;
    while (running) {
        sysUtilCheckCallback();
        if (ioPadGetInfo(&padinfo) == 0) {
            for (i = 0; i < MAX_PADS; ++i) {
                if (padinfo.status[i]) {
                    if (ioPadGetData(i, &paddata) == 0 && paddata.BTN_CROSS)
                        running = 0;
                    break;
                }
            }
        }
        usleep(16000);
    }

    record("STAGE=EXIT_REQUESTED\n");
    gcmSetWaitFlip(context);
    rsxFinish(context, 1);
    record("STAGE=RSX_FINISH_OK\n");
    ioPadEnd();
    if (log_fd >= 0) {
        (void)sysFsClose(log_fd);
        log_fd = -1;
    }
    free(host_addr);
    return 0;
}
