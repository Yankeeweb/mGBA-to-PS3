#include <mgba/core/core.h>
#include <mgba/internal/gba/input.h>
#include <mgba-util/vfs.h>
#include <fcntl.h>
#include <lv2/sysfs.h>
#include <lv2/systime.h>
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

#define LOG_PATH "/dev_hdd0/tmp/mgba_ps3_first_image.txt"
#define HOST_SIZE (16 * 1024 * 1024)
#define COMMAND_SIZE 0x80000
#define BUFFER_COUNT 2
#define LABEL_INDEX 255
#define WAIT_TIMEOUT_US 5000000
#define ROM_PATH "/dev_hdd0/ROMS/mgba_test.gba"
#define GBA_WIDTH 240
#define GBA_HEIGHT 160
static mColor framebuffer[GBA_WIDTH * GBA_HEIGHT];
static struct mCore *core;
static int rom_loaded;

static s32 log_fd = -1;
static gcmContextData *context;
static void *host_addr;
static uint32_t *depth_buffer;
static uint32_t depth_offset;
static uint32_t depth_pitch;
static uint32_t width, height;
static volatile int running = 1;
static int pad_initialized;
static uint32_t frames_presented;
typedef struct { uint64_t sum, max; } PerfMetric;
static PerfMetric perf_core, perf_draw, perf_wait, perf_flip;
static uint64_t perf_window_start;
static uint32_t perf_window_frames;
static struct {
    uint32_t *ptr;
    uint32_t offset;
    uint32_t id;
} buffers[BUFFER_COUNT];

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

static uint64_t now_us(void) {
    return (uint64_t)sysGetSystemTime();
}

static void perf_add(PerfMetric *metric, uint64_t elapsed) {
    metric->sum += elapsed;
    if (elapsed > metric->max) metric->max = elapsed;
}

static void log_u64(const char *key, uint64_t value) {
    char line[112];
    (void)snprintf(line, sizeof(line), "%s=%llu\n", key,
                   (unsigned long long)value);
    record(line);
}

static void perf_report(void) {
    uint64_t elapsed = now_us() - perf_window_start;
    uint64_t n = perf_window_frames ? perf_window_frames : 1;
    uint64_t measured = perf_core.sum + perf_draw.sum +
                        perf_wait.sum + perf_flip.sum;
    uint64_t other = elapsed > measured ? elapsed - measured : 0;
    log_u64("PERF_FRAMES", perf_window_frames);
    log_u64("PERF_WINDOW_US", elapsed);
    log_u64("PERF_FPS_X100", elapsed ?
            ((uint64_t)perf_window_frames * 100000000ULL) / elapsed : 0);
    log_u64("CORE_AVG_US", perf_core.sum / n);
    log_u64("CORE_MAX_US", perf_core.max);
    log_u64("DRAW_AVG_US", perf_draw.sum / n);
    log_u64("DRAW_MAX_US", perf_draw.max);
    log_u64("WAIT_AVG_US", perf_wait.sum / n);
    log_u64("WAIT_MAX_US", perf_wait.max);
    log_u64("FLIP_AVG_US", perf_flip.sum / n);
    log_u64("FLIP_MAX_US", perf_flip.max);
    log_u64("OTHER_AVG_US", other / n);
    memset(&perf_core, 0, sizeof(perf_core));
    memset(&perf_draw, 0, sizeof(perf_draw));
    memset(&perf_wait, 0, sizeof(perf_wait));
    memset(&perf_flip, 0, sizeof(perf_flip));
    perf_window_frames = 0;
    perf_window_start = now_us();
}

static void sysutil_callback(u64 status, u64 param, void *userdata) {
    (void)param;
    (void)userdata;
    if (status == SYSUTIL_EXIT_GAME) running = 0;
}

static int wait_rsx_idle(void) {
    const uint32_t first = 1, finish = 2;
    uint32_t elapsed = 0;
    rsxSetWriteBackendLabel(context, LABEL_INDEX, first);
    rsxSetWaitLabel(context, LABEL_INDEX, first);
    rsxSetWriteBackendLabel(context, LABEL_INDEX, finish);
    rsxFlushBuffer(context);
    while (*(volatile uint32_t *)gcmGetLabelAddress(LABEL_INDEX) != finish) {
        if (elapsed >= WAIT_TIMEOUT_US) {
            record("STAGE=RSX_IDLE_TIMEOUT\n");
            return 1;
        }
        usleep(30);
        elapsed += 30;
    }
    record("STAGE=RSX_IDLE_OK\n");
    return 0;
}

/* Precompute RGB565 expansion so the per-frame blitter performs table
 * lookups rather than repeating bit extraction and channel expansion.
 */
static uint32_t rgb565_to_xrgb8888[65536];

static void init_rgb565_lut(void) {
    uint32_t v;
    for (v = 0; v < 65536u; ++v) {
        uint32_t r = (v >> 11) & 31u;
        uint32_t g = (v >> 5) & 63u;
        uint32_t b = v & 31u;
        rgb565_to_xrgb8888[v] =
            (((r << 3) | (r >> 2)) << 16) |
            (((g << 2) | (g >> 4)) << 8) |
            ((b << 3) | (b >> 2));
    }
}

/* RGB565 mGBA pixels -> XRGB8888, nearest-neighbour integer scale.
 * Build one expanded source row and copy it to the scaled destination rows.
 * The letterbox is cleared once when each display buffer is allocated.
 */
static void draw_frame(uint32_t *ptr, uint32_t frame) {
    static uint32_t scaled_row[GBA_WIDTH * 16];
    uint32_t x, y, repeat, scale = width / GBA_WIDTH;
    uint32_t sy = height / GBA_HEIGHT, ox, oy, out_width;
    (void)frame;
    if (sy < scale) scale = sy;
    if (!scale || scale > 16) return;
    out_width = GBA_WIDTH * scale;
    ox = (width - out_width) / 2;
    oy = (height - GBA_HEIGHT * scale) / 2;

    for (y = 0; y < GBA_HEIGHT; ++y) {
        for (x = 0; x < GBA_WIDTH; ++x) {
            uint32_t v = (uint16_t)framebuffer[y * GBA_WIDTH + x];
            uint32_t c = rgb565_to_xrgb8888[v];
            uint32_t k;
            for (k = 0; k < scale; ++k) scaled_row[x * scale + k] = c;
        }
        for (repeat = 0; repeat < scale; ++repeat) {
            uint8_t *dst = (uint8_t *)ptr + (oy + y * scale + repeat) * depth_pitch + ox * sizeof(uint32_t);
            memcpy(dst, scaled_row, out_width * sizeof(uint32_t));
        }
    }
}

static int init_core(void) {
    struct VFile *rom;
    unsigned w = 0, h = 0;
    core = mCoreCreate(mPLATFORM_GBA);
    if (!core) { record("STAGE=CORE_CREATE_FAILED\n"); return 1; }
    mCoreInitConfig(core, "ps3");
    if (!core->init(core)) { record("STAGE=CORE_INIT_FAILED\n"); core = NULL; return 1; }
    record("STAGE=CORE_INIT_OK\n");
    rom = VFileOpenFD(ROM_PATH, O_RDONLY);
    if (!rom) { record("STAGE=ROM_OPEN_FAILED\n"); return 1; }
    if (!core->isROM(rom)) { record("STAGE=ROM_INVALID\n"); rom->close(rom); return 1; }
    if (!core->loadROM(core, rom)) { record("STAGE=ROM_LOAD_FAILED\n"); rom->close(rom); return 1; }
    rom_loaded = 1;
    record("STAGE=ROM_LOAD_OK\n");
    core->baseVideoSize(core, &w, &h);
    if (w != GBA_WIDTH || h != GBA_HEIGHT) { record("STAGE=VIDEO_SIZE_UNEXPECTED\n"); return 1; }
    init_rgb565_lut();
    core->setVideoBuffer(core, framebuffer, GBA_WIDTH);
    core->reset(core);
    record("STAGE=CORE_RESET_OK\n");
    return 0;
}

static int init_video(void) {
    videoState state;
    videoResolution res;
    videoConfiguration config;
    if (videoGetState(VIDEO_PRIMARY, 0, &state) != 0) {
        record("STAGE=VIDEO_STATE_FAILED\n");
        return 1;
    }
    if (state.state != 0) {
        record("STAGE=VIDEO_STATE_REJECTED_BY_UPSTREAM_CHECK\n");
        return 2;
    }
    if (videoGetResolution(state.displayMode.resolution, &res) != 0) {
        record("STAGE=VIDEO_RESOLUTION_FAILED\n");
        return 3;
    }
    memset(&config, 0, sizeof(config));
    config.resolution = state.displayMode.resolution;
    config.format = VIDEO_BUFFER_FORMAT_XRGB;
    config.pitch = (uint32_t)res.width * sizeof(uint32_t);
    config.aspect = state.displayMode.aspect;
    if (wait_rsx_idle() != 0) return 4;
    if (videoConfigure(VIDEO_PRIMARY, &config, NULL, 0) != 0) {
        record("STAGE=VIDEO_CONFIGURE_FAILED\n");
        return 5;
    }
    if (videoGetState(VIDEO_PRIMARY, 0, &state) != 0) {
        record("STAGE=VIDEO_STATE_READBACK_FAILED\n");
        return 6;
    }
    width = res.width;
    height = res.height;
    depth_pitch = config.pitch;
    log_number("VIDEO_WIDTH", width);
    log_number("VIDEO_HEIGHT", height);
    log_number("VIDEO_PITCH", depth_pitch);
    record("STAGE=VIDEO_CONFIGURED\n");
    return 0;
}

static int make_buffer(uint32_t id) {
    uint32_t bytes = height * depth_pitch;
    buffers[id].ptr = (uint32_t *)rsxMemalign(64, bytes);
    if (!buffers[id].ptr) return 1;
    if (rsxAddressToOffset(buffers[id].ptr, &buffers[id].offset) != 0) return 2;
    if (gcmSetDisplayBuffer(id, buffers[id].offset, depth_pitch, width, height) != 0) return 3;
    buffers[id].id = id;
    /* Clear the letterbox once; subsequent frames update only the scaled GBA image. */
    memset(buffers[id].ptr, 0, bytes);
    draw_frame(buffers[id].ptr, 0);
    return 0;
}

static int flip_buffer(uint32_t id) {
    if (gcmSetFlip(context, id) != 0) {
        record("STAGE=FLIP_SUBMIT_FAILED\n");
        return 1;
    }
    rsxFlushBuffer(context);
    gcmSetWaitFlip(context);
    ++frames_presented;
    return 0;
}

static int wait_flip(void) {
    uint32_t elapsed = 0;
    while (gcmGetFlipStatus() != 0) {
        if (elapsed >= WAIT_TIMEOUT_US) {
            record("STAGE=FLIP_WAIT_TIMEOUT\n");
            return 1;
        }
        usleep(200);
        elapsed += 200;
    }
    gcmResetFlipStatus();
    return 0;
}

static void cleanup(void) {
    uint32_t i;
    if (core) {
        if (rom_loaded) core->unloadROM(core);
        core->deinit(core);
        core = NULL;
        record("STAGE=CORE_DEINIT_OK\n");
    }
    if (context) {
        (void)wait_flip();
    }
    /* Matches upstream videoTest teardown: release display allocations, then RSX. */
    for (i = 0; i < BUFFER_COUNT; ++i) {
        if (buffers[i].ptr) {
            rsxFree(buffers[i].ptr);
            buffers[i].ptr = NULL;
        }
    }
    if (depth_buffer) {
        rsxFree(depth_buffer);
        depth_buffer = NULL;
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
    log_number("FRAMES_SUBMITTED", frames_presented);
    if (log_fd >= 0) {
        (void)sysFsClose(log_fd);
        log_fd = -1;
    }
}

int main(void) {
    padInfo padinfo;
    padData paddata;
    uint32_t i, current = 0, frame = 0, keys;
    s32 module_result = sysModuleLoad(SYSMODULE_FS);
    if (module_result != SYSMODULE_OK && module_result != SYSMODULE_ERR_DUPLICATE) return 10;
    if (sysFsOpen(LOG_PATH, SYS_O_WRONLY | SYS_O_CREAT | SYS_O_TRUNC, &log_fd, 0, 0) != 0) return 11;
    record("MGBA-PS3-FIRST-IMAGE\nSTAGE=MAIN_REACHED\n");

    host_addr = memalign(1024 * 1024, HOST_SIZE);
    if (!host_addr) { record("STAGE=HOST_ALLOC_FAILED\n"); cleanup(); return 12; }
    rsxInit(&context, COMMAND_SIZE, HOST_SIZE, host_addr);
    if (!context) { record("STAGE=RSX_INIT_FAILED\n"); cleanup(); return 13; }
    record("STAGE=RSX_INIT_OK\n");

    if (init_video() != 0) { cleanup(); return 14; }
    gcmSetFlipMode(GCM_FLIP_VSYNC);
    depth_pitch = width * sizeof(uint32_t);
    depth_buffer = (uint32_t *)rsxMemalign(64, (height * depth_pitch) * 2u);
    if (!depth_buffer || rsxAddressToOffset(depth_buffer, &depth_offset) != 0) {
        record("STAGE=DEPTH_BUFFER_SETUP_FAILED\n"); cleanup(); return 15;
    }
    gcmResetFlipStatus();

    if (init_core() != 0) { cleanup(); return 18; }
    for (i = 0; i < BUFFER_COUNT; ++i) {
        if (make_buffer(i) != 0) {
            record("STAGE=DISPLAY_BUFFER_SETUP_FAILED\n"); cleanup(); return 16;
        }
    }
    record("STAGE=DISPLAY_BUFFERS_OK\n");

    if (ioPadInit(7) != 0) {
        record("STAGE=PAD_INIT_FAILED\n");
        cleanup();
        return 19;
    }
    pad_initialized = 1;
    record("STAGE=PAD_INIT_OK\n");
    sysUtilRegisterCallback(0, sysutil_callback, NULL);

    /* Same first-buffer convention and continuous two-buffer loop as PSL1GHT videoTest. */
    if (flip_buffer(BUFFER_COUNT - 1) != 0) { cleanup(); return 17; }
    record("STAGE=FIRST_FLIP_SUBMITTED\n");

    running = 1;
    record("STAGE=CONTINUOUS_LOOP_STARTED\n");
    while (running) {
        keys = 0;
        sysUtilCheckCallback();
        if (ioPadGetInfo(&padinfo) == 0) {
            for (i = 0; i < MAX_PADS; ++i) {
                if (padinfo.status[i]) {
                    if (ioPadGetData(i, &paddata) == 0) {
                        /* L3 + R3 is the emulator exit chord; Cross remains GBA A. */
                        if (paddata.BTN_START && paddata.BTN_SELECT) running = 0;
                        if (paddata.BTN_CROSS)    keys |= 1u << GBA_KEY_A;
                        if (paddata.BTN_CIRCLE)   keys |= 1u << GBA_KEY_B;
                        if (paddata.BTN_SELECT)   keys |= 1u << GBA_KEY_SELECT;
                        if (paddata.BTN_START)    keys |= 1u << GBA_KEY_START;
                        if (paddata.BTN_RIGHT)    keys |= 1u << GBA_KEY_RIGHT;
                        if (paddata.BTN_LEFT)     keys |= 1u << GBA_KEY_LEFT;
                        if (paddata.BTN_UP)       keys |= 1u << GBA_KEY_UP;
                        if (paddata.BTN_DOWN)     keys |= 1u << GBA_KEY_DOWN;
                        if (paddata.BTN_R1)       keys |= 1u << GBA_KEY_R;
                        if (paddata.BTN_L1)       keys |= 1u << GBA_KEY_L;
                    }
                    break;
                }
            }
        }
        if (!running) break;
        core->setKeys(core, keys);
        {
            uint64_t frame_start = now_us();
            uint64_t t0, t1;
            if (perf_window_frames == 0) perf_window_start = frame_start;

            t0 = now_us();
            if (wait_flip() != 0) break;
            t1 = now_us();
            perf_add(&perf_wait, t1 - t0);

            t0 = now_us();
            core->runFrame(core);
            t1 = now_us();
            perf_add(&perf_core, t1 - t0);
            if (frame == 0) record("STAGE=FIRST_FRAME_RETURNED\n");

            t0 = now_us();
            draw_frame(buffers[current].ptr, frame);
            t1 = now_us();
            perf_add(&perf_draw, t1 - t0);

            t0 = now_us();
            if (flip_buffer(buffers[current].id) != 0) break;
            t1 = now_us();
            perf_add(&perf_flip, t1 - t0);

            current ^= 1u;
            ++frame;
            ++perf_window_frames;
            if (perf_window_frames >= 300u) perf_report();
            if ((frame % 600u) == 0) log_number("FRAMES_EXECUTED", frame);
        }
    }
    record("STAGE=LOOP_EXITED\n");
    cleanup();
    return 0;
}
