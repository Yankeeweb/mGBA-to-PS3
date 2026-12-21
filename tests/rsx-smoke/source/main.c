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
#define GCM_LABEL_INDEX 255
#define RSX_LABEL_TIMEOUT_US 5000000

static s32 log_fd = -1;
static gcmContextData *context = NULL;
static void *host_addr = NULL;
static u32 *color_buffer[FRAME_BUFFER_COUNT];
static u32 color_offset[FRAME_BUFFER_COUNT];
static u32 display_width, display_height, color_pitch;
static volatile int running = 1;
static int pad_initialized = 0;

static void record(const char *s) {
    u64 written = 0, len = 0;
    const char *p = s;
    while (*p++) ++len;
    if (log_fd >= 0) (void)sysFsWrite(log_fd, s, len, &written);
}

static void log_number(const char *key, u32 value) {
    char line[96];
    (void)snprintf(line, sizeof(line), "%s=%u\n", key, value);
    record(line);
}

static void sysutil_callback(u64 status, u64 param, void *userdata) {
    (void)param;
    (void)userdata;
    if (status == SYSUTIL_EXIT_GAME) running = 0;
}

/* Match the wait-for-idle label sequence used by PSL1GHT videoTest. */
static int wait_rsx_idle(void) {
    const u32 first_label = 1;
    const u32 finish_label = 2;
    u32 elapsed = 0;

    rsxSetWriteBackendLabel(context, GCM_LABEL_INDEX, first_label);
    rsxSetWaitLabel(context, GCM_LABEL_INDEX, first_label);
    rsxSetWriteBackendLabel(context, GCM_LABEL_INDEX, finish_label);
    rsxFlushBuffer(context);

    while (*(volatile u32 *)gcmGetLabelAddress(GCM_LABEL_INDEX) != finish_label) {
        if (elapsed >= RSX_LABEL_TIMEOUT_US) {
            record("STAGE=RSX_IDLE_TIMEOUT\n");
            return 1;
        }
        usleep(30);
        elapsed += 30;
    }
    record("STAGE=RSX_IDLE_OK\n");
    return 0;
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

/* Extra telemetry: V2 did not record which output/device or raw state it saw. */
static void log_video_device(void) {
    s32 count = videoGetNumberOfDevice(VIDEO_PRIMARY);
    log_number("VIDEO_DEVICE_COUNT", count < 0 ? 0u : (u32)count);
    if (count > 0) {
        videoDeviceInfo info;
        memset(&info, 0, sizeof(info));
        if (videoGetDeviceInfo(VIDEO_PRIMARY, 0, &info) == 0) {
            log_number("VIDEO_PORT_TYPE", info.portType);
            log_number("VIDEO_DEVICE_STATE", info.state);
            log_number("VIDEO_DEVICE_COLOR_SPACE", info.colorSpace);
            log_number("VIDEO_AVAILABLE_MODE_COUNT", info.availableModeCount);
        } else {
            record("STAGE=VIDEO_DEVICE_INFO_FAILED\n");
        }
    }
}

static int init_video(void) {
    videoState state, verified_state;
    videoResolution resolution;
    videoConfiguration config, verified_config;
    s32 availability;

    if (videoGetState(VIDEO_PRIMARY, 0, &state) != 0) {
        record("STAGE=VIDEO_STATE_FAILED\n");
        return 1;
    }

    log_video_device();
    log_number("VIDEO_STATE_RAW", state.state);
    log_number("VIDEO_COLOR_SPACE_RAW", state.colorSpace);
    log_number("VIDEO_RESOLUTION_ID", state.displayMode.resolution);
    log_number("VIDEO_SCAN_MODE", state.displayMode.scanMode);
    log_number("VIDEO_ASPECT", state.displayMode.aspect);
    log_number("VIDEO_REFRESH_RATES", state.displayMode.refreshRates);

    /*
     * Preserve the same state interpretation used by the upstream videoTest
     * sample. The raw value is logged because the header's enum names and the
     * sample's check/comment are inconsistent and need hardware evidence.
     */
    if (state.state != 0) {
        record("STAGE=VIDEO_STATE_REJECTED_BY_SAMPLE_CHECK\n");
        return 2;
    }
    if (state.displayMode.resolution == VIDEO_RESOLUTION_UNDEFINED ||
        videoGetResolution(state.displayMode.resolution, &resolution) != 0) {
        record("STAGE=VIDEO_RESOLUTION_FAILED\n");
        return 3;
    }

    availability = videoGetResolutionAvailability(
        VIDEO_PRIMARY, state.displayMode.resolution, state.displayMode.aspect, 0);
    log_number("VIDEO_CURRENT_MODE_AVAILABLE", availability < 0 ? 0u : (u32)availability);

    memset(&config, 0, sizeof(config));
    config.resolution = state.displayMode.resolution;
    config.format = VIDEO_BUFFER_FORMAT_XRGB;
    config.aspect = state.displayMode.aspect;
    config.pitch = (u32)resolution.width * sizeof(u32);

    if ((config.pitch & 63u) != 0) {
        record("STAGE=VIDEO_PITCH_ALIGNMENT_FAILED\n");
        return 4;
    }
    if (wait_rsx_idle() != 0)
        return 5;
    if (videoConfigure(VIDEO_PRIMARY, &config, NULL, 0) != 0) {
        record("STAGE=VIDEO_CONFIGURE_FAILED\n");
        return 6;
    }
    if (videoGetState(VIDEO_PRIMARY, 0, &verified_state) != 0 ||
        videoGetConfiguration(VIDEO_PRIMARY, &verified_config, NULL) != 0) {
        record("STAGE=VIDEO_VERIFY_FAILED\n");
        return 7;
    }

    log_number("VIDEO_STATE_AFTER_CONFIG", verified_state.state);
    log_number("VIDEO_CONFIG_RESOLUTION", verified_config.resolution);
    log_number("VIDEO_CONFIG_FORMAT", verified_config.format);
    log_number("VIDEO_CONFIG_PITCH", verified_config.pitch);

    if (verified_config.format != VIDEO_BUFFER_FORMAT_XRGB ||
        verified_config.pitch != config.pitch) {
        record("STAGE=VIDEO_VERIFY_MISMATCH\n");
        return 8;
    }

    display_width = resolution.width;
    display_height = resolution.height;
    color_pitch = config.pitch;
    record("STAGE=VIDEO_CONFIGURED\n");
    log_number("DISPLAY_WIDTH", display_width);
    log_number("DISPLAY_HEIGHT", display_height);
    log_number("DISPLAY_PITCH", color_pitch);
    return 0;
}

/* Same basic return/flush/wait sequence as PSL1GHT videoTest's flip(). */
static int present_buffer(u32 buffer_id) {
    if (gcmSetFlip(context, buffer_id) != 0) {
        record("STAGE=FLIP_SUBMIT_FAILED\n");
        return 1;
    }
    rsxFlushBuffer(context);
    gcmSetWaitFlip(context);
    return 0;
}

static int wait_flip_status(void) {
    u32 elapsed = 0;
    while (gcmGetFlipStatus() != 0) {
        if (elapsed >= RSX_LABEL_TIMEOUT_US) {
            record("STAGE=FLIP_WAIT_TIMEOUT\n");
            return 1;
        }
        usleep(200);
        elapsed += 200;
    }
    gcmResetFlipStatus();
    record("STAGE=FLIP_STATUS_IDLE\n");
    return 0;
}

static void cleanup(void) {
    u32 i;
    for (i = 0; i < FRAME_BUFFER_COUNT; ++i) {
        if (color_buffer[i]) {
            rsxFree(color_buffer[i]);
            color_buffer[i] = NULL;
        }
    }
    if (context) {
        rsxFinish(context, 1);
        context = NULL;
        record("STAGE=RSX_FINISH_OK\n");
    }
    if (host_addr) {
        free(host_addr);
        host_addr = NULL;
    }
    if (pad_initialized) {
        ioPadEnd();
        pad_initialized = 0;
    }
    if (log_fd >= 0) {
        (void)sysFsClose(log_fd);
        log_fd = -1;
    }
}

int main(void) {
    u32 i;
    padInfo padinfo;
    padData paddata;
    s32 module_result;

    module_result = sysModuleLoad(SYSMODULE_FS);
    if (module_result != SYSMODULE_OK && module_result != SYSMODULE_ERR_DUPLICATE)
        return 10;
    if (sysFsOpen(LOG_PATH, SYS_O_WRONLY | SYS_O_CREAT | SYS_O_TRUNC,
                  &log_fd, 0, 0) != 0)
        return 11;

    record("MGBA-PS3-RSX-SMOKE-V3\nSTAGE=MAIN_REACHED\n");
    host_addr = memalign(HOST_ADDR_ALIGNMENT, HOSTBUFFER_SIZE);
    if (!host_addr) {
        record("STAGE=HOST_BUFFER_FAILED\n");
        cleanup();
        return 12;
    }

    rsxInit(&context, COMMAND_BUFFER_SIZE, HOSTBUFFER_SIZE, host_addr);
    if (!context) {
        record("STAGE=RSX_INIT_FAILED\n");
        cleanup();
        return 13;
    }
    record("STAGE=RSX_INIT_OK\n");

    if (init_video() != 0) {
        cleanup();
        return 14;
    }

    gcmSetFlipMode(GCM_FLIP_VSYNC);
    gcmResetFlipStatus();

    for (i = 0; i < FRAME_BUFFER_COUNT; ++i) {
        color_buffer[i] = (u32 *)rsxMemalign(64, display_height * color_pitch);
        if (!color_buffer[i]) {
            record("STAGE=DISPLAY_BUFFER_ALLOC_FAILED\n");
            cleanup();
            return 15;
        }
        if (rsxAddressToOffset(color_buffer[i], &color_offset[i]) != 0) {
            record("STAGE=DISPLAY_BUFFER_OFFSET_FAILED\n");
            cleanup();
            return 16;
        }
        if (gcmSetDisplayBuffer(i, color_offset[i], color_pitch,
                                display_width, display_height) != 0) {
            record("STAGE=DISPLAY_BUFFER_REGISTER_FAILED\n");
            cleanup();
            return 17;
        }
        fill_pattern(color_buffer[i]);
    }
    record("STAGE=DISPLAY_BUFFERS_OK\n");

    ioPadInit(7);
    pad_initialized = 1;
    sysUtilRegisterCallback(0, sysutil_callback, NULL);

    /* Upstream videoTest initially flips buffer MAX_BUFFERS - 1 (buffer 1). */
    if (present_buffer(FRAME_BUFFER_COUNT - 1) != 0) {
        cleanup();
        return 18;
    }
    record("STAGE=FIRST_FLIP_SUBMITTED\n");
    if (wait_flip_status() != 0) {
        cleanup();
        return 19;
    }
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
    cleanup();
    return 0;
}
