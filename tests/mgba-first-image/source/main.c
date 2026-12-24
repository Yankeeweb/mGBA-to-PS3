#include <mgba/core/core.h>
#include <mgba-util/audio-buffer.h>
#include <audio/audio.h>
#include <sys/event_queue.h>
#include <sys/thread.h>
#include <lv2/systime.h>
#include <mgba/internal/gba/input.h>
#include <mgba-util/vfs.h>
#include <fcntl.h>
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

#ifdef MGBA_RSX_SCALE
#define LOG_PATH "/dev_hdd0/tmp/mgba_ps3_save_persistence_test.txt"
#define BUILD_LABEL "MGBA-PS3-SAVE-PERSISTENCE-V1"
#elif defined(MGBA_AUDIO_FAST)
#define LOG_PATH "/dev_hdd0/tmp/mgba_ps3_audio_fast_test.txt"
#define BUILD_LABEL "MGBA-PS3-AUDIO-FAST"
#else
#define LOG_PATH "/dev_hdd0/tmp/mgba_ps3_audio_baseline_test.txt"
#define BUILD_LABEL "MGBA-PS3-AUDIO-BASELINE"
#endif
#define HOST_SIZE (16 * 1024 * 1024)
#define COMMAND_SIZE 0x80000
#define BUFFER_COUNT 2
#define LABEL_INDEX 255
#define WAIT_TIMEOUT_US 5000000
#define ROM_PATH "/dev_hdd0/ROMS/mgba_test.gba"
#define SAVE_PATH "/dev_hdd0/ROMS/mgba_test.sav"
#define SAVE_TEMP_PATH "/dev_hdd0/ROMS/mgba_test.sav.tmp"
#define GBA_WIDTH 240
#define GBA_HEIGHT 160
#define PS3_AUDIO_RATE 48000
#define AUDIO_CORE_BUFFER 512
#define AUDIO_QUEUE_FRAMES 16384
#define AUDIO_SCRATCH_FRAMES 4096
#define PERF_WINDOW_FRAMES 300u
static mColor framebuffer[GBA_WIDTH * GBA_HEIGHT];
static struct mCore *core;
static int rom_loaded;
static int save_loaded;

static s32 log_fd = -1;
static gcmContextData *context;
static void *host_addr;
static uint32_t *depth_buffer;
static uint32_t depth_offset;
static uint32_t depth_pitch;
static uint32_t width, height;
static volatile int running = 1;
static int pad_initialized;
/* PS3 audio port: 48 kHz, stereo, float32, 256-frame blocks. */
static audioPortConfig audio_config;
static u32 audio_port;
static float *audio_port_data;
static int audio_initialized;
static int audio_port_open;
static int audio_started;
static int audio_event_queue_created;
static int audio_event_queue_attached;
static int audio_worker_created;
static sys_event_queue_t audio_event_queue;
static sys_ipc_key_t audio_event_key;
static sys_ppu_thread_t audio_thread;
static volatile int audio_worker_running;
static volatile uint32_t audio_queue_read;
static volatile uint32_t audio_queue_write;
static struct mAVStream av_stream;
static int16_t audio_scratch[AUDIO_SCRATCH_FRAMES * 2];
static int16_t audio_queue[AUDIO_QUEUE_FRAMES * 2];
static uint32_t audio_source_rate = 32768;
#ifdef MGBA_AUDIO_FAST
static uint32_t audio_resample_phase;
#else
static uint64_t audio_source_index;
static uint64_t audio_next_output_num;
#endif
static uint64_t perf_audio_callback_us;
static uint32_t audio_callback_calls;
static int audio_have_previous;
static int16_t audio_previous_left;
static int16_t audio_previous_right;
static uint32_t audio_queue_dropped;
static uint32_t audio_underrun_frames;
static uint32_t audio_samples_queued;
static uint32_t audio_events_received;
static uint32_t audio_blocks_written;
static uint32_t audio_late_blocks;
static uint64_t perf_audio_fill_us;

static void record(const char *s);

typedef struct {
    uint64_t total_us;
    uint64_t max_us;
} perf_metric;
static perf_metric perf_input, perf_wait_flip, perf_core, perf_draw, perf_flip_submit, perf_frame;
static perf_metric perf_copy, perf_rsx_submit;
static uint64_t perf_window_start;
static uint32_t perf_window_frames;

static uint64_t perf_now_us(void) {
    return (uint64_t)sysGetSystemTime();
}

static void perf_add(perf_metric *metric, uint64_t elapsed) {
    metric->total_us += elapsed;
    if (elapsed > metric->max_us) metric->max_us = elapsed;
}

static void log_u64(const char *key, uint64_t value) {
    char line[112];
    (void)snprintf(line, sizeof(line), "%s=%llu\n", key,
                   (unsigned long long)value);
    record(line);
}

static void perf_log_metric(const char *name, const perf_metric *metric,
                            uint32_t count) {
    char key[80];
    if (!count) return;
    (void)snprintf(key, sizeof(key), "PERF_%s_AVG_US", name);
    log_u64(key, metric->total_us / count);
    (void)snprintf(key, sizeof(key), "PERF_%s_MAX_US", name);
    log_u64(key, metric->max_us);
}

/* Per-window audio deltas (identical in A and B). */
static void perf_log_audio(void) {
    static uint32_t last_underrun, last_dropped;
    uint32_t underrun = *(volatile uint32_t *)&audio_underrun_frames;
    uint32_t dropped = audio_queue_dropped;
    log_u64("PERF_AUDIO_UNDERRUN_FRAMES", underrun - last_underrun);
    log_u64("PERF_AUDIO_DROPPED", dropped - last_dropped);
    log_u64("PERF_AUDIO_QUEUE_FRAMES", audio_queue_write - audio_queue_read);
    last_underrun = underrun;
    last_dropped = dropped;
}

static void perf_log_window(void) {
    uint64_t now = perf_now_us();
    uint64_t elapsed = now - perf_window_start;
    if (!perf_window_frames || !elapsed) return;
    log_u64("PERF_WINDOW_FRAMES", perf_window_frames);
    log_u64("PERF_WINDOW_ELAPSED_US", elapsed);
    log_u64("PERF_EFFECTIVE_FPS_X1000",
            ((uint64_t)perf_window_frames * 1000000000ull) / elapsed);
    perf_log_metric("INPUT", &perf_input, perf_window_frames);
    perf_log_metric("WAIT_FLIP", &perf_wait_flip, perf_window_frames);
    perf_log_metric("CORE", &perf_core, perf_window_frames);
    perf_log_metric("DRAW", &perf_draw, perf_window_frames);
#ifdef MGBA_RSX_SCALE
    perf_log_metric("COPY", &perf_copy, perf_window_frames);
    perf_log_metric("RSX_SUBMIT", &perf_rsx_submit, perf_window_frames);
    memset(&perf_copy, 0, sizeof(perf_copy));
    memset(&perf_rsx_submit, 0, sizeof(perf_rsx_submit));
#endif
    perf_log_metric("FLIP_SUBMIT", &perf_flip_submit, perf_window_frames);
    perf_log_metric("FRAME_TOTAL", &perf_frame, perf_window_frames);
    perf_log_audio();
    record("PERF_WINDOW_END\n");
    memset(&perf_input, 0, sizeof(perf_input));
    memset(&perf_wait_flip, 0, sizeof(perf_wait_flip));
    memset(&perf_core, 0, sizeof(perf_core));
    memset(&perf_draw, 0, sizeof(perf_draw));
    memset(&perf_flip_submit, 0, sizeof(perf_flip_submit));
    memset(&perf_frame, 0, sizeof(perf_frame));
    perf_window_frames = 0;
    perf_window_start = now;
}

static uint32_t frames_presented;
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

static void audio_queue_push(int16_t left, int16_t right) {
    uint32_t write_index = audio_queue_write;
    uint32_t read_index = audio_queue_read;
    if ((uint32_t)(write_index - read_index) >= AUDIO_QUEUE_FRAMES) {
        ++audio_queue_dropped;
        return;
    }
    audio_queue[(write_index & (AUDIO_QUEUE_FRAMES - 1u)) * 2u] = left;
    audio_queue[(write_index & (AUDIO_QUEUE_FRAMES - 1u)) * 2u + 1u] = right;
    __sync_synchronize();
    audio_queue_write = write_index + 1u;
    ++audio_samples_queued;
}

static int audio_queue_pop(int16_t *left, int16_t *right) {
    uint32_t read_index = audio_queue_read;
    uint32_t write_index;
    __sync_synchronize();
    write_index = audio_queue_write;
    if (read_index == write_index) return 0;
    *left = audio_queue[(read_index & (AUDIO_QUEUE_FRAMES - 1u)) * 2u];
    *right = audio_queue[(read_index & (AUDIO_QUEUE_FRAMES - 1u)) * 2u + 1u];
    __sync_synchronize();
    audio_queue_read = read_index + 1u;
    return 1;
}

static void audio_resampler_reset(void) {
#ifdef MGBA_AUDIO_FAST
    audio_resample_phase = audio_source_rate;
#else
    audio_source_index = 0;
    audio_next_output_num = audio_source_rate;
#endif
    audio_have_previous = 0;
}

static void audio_resample_sample(int16_t left, int16_t right) {
    if (!audio_source_rate) return;
    if (!audio_have_previous) {
        audio_previous_left = left;
        audio_previous_right = right;
        audio_have_previous = 1;
        audio_queue_push(left, right);
        return;
    }

#ifdef MGBA_AUDIO_FAST
    /*
     * Fixed-point phase accumulator. The baseline uses 64-bit timeline
     * arithmetic and signed 64-bit division for every output sample.
     * Here phase stays in [0, PS3_AUDIO_RATE] for each interpolation;
     * the compiler can strength-reduce the constant 32-bit division.
     */
    while (audio_resample_phase <= PS3_AUDIO_RATE) {
        uint32_t fraction_q15 =
            (audio_resample_phase << 15) / PS3_AUDIO_RATE;
        int32_t delta_left = (int32_t)left - (int32_t)audio_previous_left;
        int32_t delta_right = (int32_t)right - (int32_t)audio_previous_right;
        int32_t out_left = (int32_t)audio_previous_left +
            ((delta_left * (int32_t)fraction_q15) >> 15);
        int32_t out_right = (int32_t)audio_previous_right +
            ((delta_right * (int32_t)fraction_q15) >> 15);
        audio_queue_push((int16_t)out_left, (int16_t)out_right);
        audio_resample_phase += audio_source_rate;
    }
    audio_resample_phase -= PS3_AUDIO_RATE;
#else
    {
        uint64_t lower = audio_source_index * (uint64_t)PS3_AUDIO_RATE;
        uint64_t upper = (audio_source_index + 1u) * (uint64_t)PS3_AUDIO_RATE;
        while (audio_next_output_num <= upper) {
            uint64_t fraction = audio_next_output_num - lower;
            int32_t out_left = audio_previous_left +
                (int32_t)(((int64_t)(left - audio_previous_left) * (int64_t)fraction) / PS3_AUDIO_RATE);
            int32_t out_right = audio_previous_right +
                (int32_t)(((int64_t)(right - audio_previous_right) * (int64_t)fraction) / PS3_AUDIO_RATE);
            audio_queue_push((int16_t)out_left, (int16_t)out_right);
            audio_next_output_num += audio_source_rate;
        }
        ++audio_source_index;
    }
#endif
    audio_previous_left = left;
    audio_previous_right = right;
}

static void audio_rate_changed(struct mAVStream *stream, unsigned rate) {
    (void)stream;
    if (rate) {
        audio_source_rate = rate;
        audio_resampler_reset();
    }
}

static void audio_post_buffer(struct mAVStream *stream, struct mAudioBuffer *buffer) {
    size_t available, produced, i;
    uint64_t callback_start = perf_now_us();
    (void)stream;
    available = mAudioBufferAvailable(buffer);
    if (available > AUDIO_SCRATCH_FRAMES) available = AUDIO_SCRATCH_FRAMES;
    if (available) {
        produced = mAudioBufferRead(buffer, audio_scratch, available);
        for (i = 0; i < produced; ++i) {
            audio_resample_sample(audio_scratch[i * 2u], audio_scratch[i * 2u + 1u]);
        }
    }
    perf_audio_callback_us += perf_now_us() - callback_start;
    ++audio_callback_calls;
}

static void audio_shutdown(void);

static void audio_fill_block(u32 block_index) {
    float *destination = audio_port_data +
        block_index * AUDIO_BLOCK_SAMPLES * AUDIO_PORT_2CH;
    unsigned i;
    for (i = 0; i < AUDIO_BLOCK_SAMPLES; ++i) {
        int16_t left = 0, right = 0;
        if (!audio_queue_pop(&left, &right))
            ++audio_underrun_frames;
        destination[i * 2u] = (float)left / 32768.0f;
        destination[i * 2u + 1u] = (float)right / 32768.0f;
    }
}

static void audio_worker(void *arg) {
    volatile uint64_t *read_counter =
        (volatile uint64_t *)(uintptr_t)audio_config.readIndex;
    const u32 count = (u32)audio_config.numBlocks;
    uint64_t absolute_read = 0;
    uint64_t next_write = 1;
    uint32_t last_mod = 0;

    (void)arg;
    while (audio_worker_running) {
        sys_event_t event;
        s32 result = sysEventQueueReceive(audio_event_queue, &event, 100000);
        uint32_t current_mod;
        uint64_t delta;
        if (result != 0) continue;
        ++audio_events_received;

        current_mod = (uint32_t)(*read_counter % count);
        delta = (current_mod + count - last_mod) % count;
        absolute_read += delta;
        last_mod = current_mod;

        if (next_write <= absolute_read) {
            ++audio_late_blocks;
            next_write = absolute_read + 1u;
        }
        {
            uint64_t fill_start = perf_now_us();
            while (next_write <= absolute_read + 4u && audio_worker_running) {
                audio_fill_block((u32)(next_write % count));
                ++next_write;
                ++audio_blocks_written;
            }
            perf_audio_fill_us += perf_now_us() - fill_start;
        }
    }
    sysThreadExit(0);
}

static int audio_init_port(void) {
    audioPortParam params;
    int result;
    memset(&params, 0, sizeof(params));
    result = audioInit();
    if (result != 0) {
        record("STAGE=AUDIO_INIT_FAILED\n");
        return 1;
    }
    audio_initialized = 1;
    params.numChannels = AUDIO_PORT_2CH;
    params.numBlocks = AUDIO_BLOCK_8;
    params.attrib = AUDIO_PORT_INITLEVEL;
    params.level = 1.0f;
    result = audioPortOpen(&params, &audio_port);
    if (result != 0) {
        record("STAGE=AUDIO_PORT_OPEN_FAILED\n");
        audio_shutdown();
        return 2;
    }
    audio_port_open = 1;
    memset(&audio_config, 0, sizeof(audio_config));
    result = audioGetPortConfig(audio_port, &audio_config);
    if (result != 0 || audio_config.audioDataStart == 0 ||
        audio_config.readIndex == 0 ||
        audio_config.numBlocks != AUDIO_BLOCK_8 ||
        audio_config.channelCount != AUDIO_PORT_2CH) {
        record("STAGE=AUDIO_PORT_CONFIG_INVALID\n");
        audio_shutdown();
        return 3;
    }
    audio_port_data = (float *)(uintptr_t)audio_config.audioDataStart;
    memset(audio_port_data, 0,
           AUDIO_BLOCK_8 * AUDIO_BLOCK_SAMPLES * AUDIO_PORT_2CH * sizeof(float));

    result = audioCreateNotifyEventQueue(&audio_event_queue, &audio_event_key);
    if (result != 0) {
        record("STAGE=AUDIO_EVENT_QUEUE_CREATE_FAILED\n");
        audio_shutdown();
        return 4;
    }
    audio_event_queue_created = 1;
    result = audioSetNotifyEventQueue(audio_event_key);
    if (result != 0) {
        record("STAGE=AUDIO_EVENT_QUEUE_ATTACH_FAILED\n");
        audio_shutdown();
        return 5;
    }
    audio_event_queue_attached = 1;
    sysEventQueueDrain(audio_event_queue);
    record("STAGE=AUDIO_EVENT_QUEUE_READY\n");

    result = audioPortStart(audio_port);
    if (result != 0) {
        record("STAGE=AUDIO_PORT_START_FAILED\n");
        audio_shutdown();
        return 6;
    }
    audio_started = 1;
    record("STAGE=AUDIO_PORT_STARTED\n");

    audio_worker_running = 1;
    result = sysThreadCreate(&audio_thread, audio_worker, NULL, 100, 0x10000,
                             THREAD_JOINABLE, "mgba_audio_worker");
    if (result != 0) {
        audio_worker_running = 0;
        record("STAGE=AUDIO_WORKER_CREATE_FAILED\n");
        audio_shutdown();
        return 7;
    }
    audio_worker_created = 1;
    record("STAGE=AUDIO_WORKER_STARTED\n");
    return 0;
}

static void audio_shutdown(void) {
    u64 thread_result = 0;
    if (audio_worker_created) {
        audio_worker_running = 0;
        (void)sysThreadJoin(audio_thread, &thread_result);
        audio_worker_created = 0;
        record("STAGE=AUDIO_WORKER_JOINED\n");
        log_u64("PERF_AUDIO_FILL_US_TOTAL", perf_audio_fill_us);
    }
    if (audio_started) {
        (void)audioPortStop(audio_port);
        audio_started = 0;
        record("STAGE=AUDIO_PORT_STOPPED\n");
    }
    if (audio_event_queue_attached) {
        (void)audioRemoveNotifyEventQueue(audio_event_key);
        audio_event_queue_attached = 0;
    }
    if (audio_event_queue_created) {
        (void)sysEventQueueDestroy(audio_event_queue, 0);
        audio_event_queue_created = 0;
    }
    if (audio_port_open) {
        (void)audioPortClose(audio_port);
        audio_port_open = 0;
    }
    if (audio_initialized) {
        (void)audioQuit();
        audio_initialized = 0;
    }
    log_u64("PERF_AUDIO_CALLBACK_US_TOTAL", perf_audio_callback_us);
    log_number("AUDIO_CALLBACK_CALLS", audio_callback_calls);
    log_number("AUDIO_EVENTS_RECEIVED", audio_events_received);
    log_number("AUDIO_BLOCKS_WRITTEN", audio_blocks_written);
    log_number("AUDIO_LATE_BLOCKS", audio_late_blocks);
    log_number("AUDIO_SAMPLES_QUEUED", audio_samples_queued);
    log_number("AUDIO_QUEUE_DROPPED", audio_queue_dropped);
    log_number("AUDIO_UNDERRUN_FRAMES", audio_underrun_frames);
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

/* RGB565 mGBA pixels -> XRGB8888, nearest-neighbour integer scale.
 * Center 1440x960 at 1080p; smaller modes use the largest fitting integer scale.
 */
/* Fast software fallback: expand each GBA source row once, then copy it
 * vertically. The letterbox area is cleared once when each RSX buffer is
 * allocated, so the frame loop never scans the full 1080p surface. */
#define MAX_INTEGER_SCALE 16u
static uint32_t rgb565_to_xrgb8888(uint16_t v) {
    uint32_t r = (v >> 11) & 31u;
    uint32_t g = (v >> 5) & 63u;
    uint32_t b = v & 31u;
    return (((r << 3) | (r >> 2)) << 16) |
           (((g << 2) | (g >> 4)) << 8) |
           ((b << 3) | (b >> 2));
}

static void draw_frame(uint32_t *ptr, uint32_t frame) {
    uint32_t x, y, dy, scale = width / GBA_WIDTH;
    uint32_t sy = height / GBA_HEIGHT, ox, oy;
    uint32_t scaled_row[GBA_WIDTH * MAX_INTEGER_SCALE];
    (void)frame;
    if (sy < scale) scale = sy;
    if (!scale || scale > MAX_INTEGER_SCALE) return;
    ox = (width - GBA_WIDTH * scale) / 2u;
    oy = (height - GBA_HEIGHT * scale) / 2u;

    for (y = 0; y < GBA_HEIGHT; ++y) {
        const mColor *source = &framebuffer[y * GBA_WIDTH];
        uint32_t *out = scaled_row;
        for (x = 0; x < GBA_WIDTH; ++x) {
            uint32_t color = rgb565_to_xrgb8888((uint16_t)source[x]);
            uint32_t repeat;
            for (repeat = 0; repeat < scale; ++repeat)
                *out++ = color;
        }
        for (dy = 0; dy < scale; ++dy) {
            uint32_t *destination = (uint32_t *)((uint8_t *)ptr +
                (oy + y * scale + dy) * depth_pitch) + ox;
            memcpy(destination, scaled_row,
                   GBA_WIDTH * scale * sizeof(uint32_t));
        }
    }
}

static uint32_t save_hash32(const uint8_t *data, size_t size) {
    uint32_t hash = 2166136261u;
    size_t i;
    for (i = 0; i < size; ++i) {
        hash = (hash ^ data[i]) * 16777619u;
    }
    return hash;
}

/* Export live save RAM to a temporary file, verify it, then atomically
 * replace the persistent .sav. Never truncate the file currently mmap'ed
 * by mGBA while the core is running. */
static int save_snapshot(void) {
    void *save_data = NULL;
    void *verify_data = NULL;
    size_t save_size;
    struct VFile *out;
    ssize_t written, read_back;

    if (!core || !rom_loaded || !save_loaded) return 0;
    save_size = core->savedataClone(core, &save_data);
    if (!save_size || !save_data) {
        record("STAGE=SAVE_NO_DATA_TO_EXPORT\n");
        return 0;
    }

    out = VFileOpenFD(SAVE_TEMP_PATH, O_CREAT | O_TRUNC | O_RDWR);
    if (!out) {
        free(save_data);
        record("STAGE=SAVE_TEMP_OPEN_FAILED\n");
        return 1;
    }
    written = out->write(out, save_data, save_size);
    if (written != (ssize_t)save_size || out->seek(out, 0, SEEK_SET) < 0) {
        out->close(out);
        free(save_data);
        record("STAGE=SAVE_TEMP_WRITE_FAILED\n");
        return 2;
    }

    verify_data = malloc(save_size);
    if (!verify_data) {
        out->close(out);
        free(save_data);
        record("STAGE=SAVE_VERIFY_ALLOC_FAILED\n");
        return 3;
    }
    read_back = out->read(out, verify_data, save_size);
    if (read_back != (ssize_t)save_size ||
        memcmp(save_data, verify_data, save_size) != 0) {
        out->close(out);
        free(verify_data);
        free(save_data);
        record("STAGE=SAVE_VERIFY_FAILED\n");
        return 4;
    }
    if (!out->sync(out, NULL, 0)) {
        out->close(out);
        free(verify_data);
        free(save_data);
        record("STAGE=SAVE_TEMP_SYNC_FAILED\\n");
        return 5;
    }
    out->close(out);
    free(verify_data);

    if (rename(SAVE_TEMP_PATH, SAVE_PATH) != 0) {
        free(save_data);
        record("STAGE=SAVE_RENAME_FAILED\n");
        return 5;
    }

    log_u64("SAVE_EXPORTED_SIZE", save_size);
    log_number("SAVE_EXPORTED_FNV1A", save_hash32((const uint8_t *)save_data, save_size));
    record("STAGE=SAVE_SNAPSHOT_OK\n");
    free(save_data);
    return 0;
}

static int init_core(void) {
    struct VFile *rom;
    unsigned w = 0, h = 0;
    core = mCoreCreate(mPLATFORM_GBA);
    if (!core) { record("STAGE=CORE_CREATE_FAILED\n"); return 1; }
    mCoreInitConfig(core, "ps3");
    if (!core->init(core)) { record("STAGE=CORE_INIT_FAILED\n"); core = NULL; return 1; }
    record("STAGE=CORE_INIT_OK\n");
    if (audio_started) {
        memset(&av_stream, 0, sizeof(av_stream));
        av_stream.audioRateChanged = audio_rate_changed;
        av_stream.postAudioBuffer = audio_post_buffer;
        core->setAVStream(core, &av_stream);
        core->setAudioBufferSize(core, AUDIO_CORE_BUFFER);
        audio_source_rate = core->audioSampleRate(core);
        audio_resampler_reset();
        log_number("AUDIO_SOURCE_RATE", audio_source_rate);
        record("STAGE=MGBA_AUDIO_CALLBACKS_CONNECTED\n");
    }
    rom = VFileOpenFD(ROM_PATH, O_RDONLY);
    if (!rom) { record("STAGE=ROM_OPEN_FAILED\n"); return 1; }
    if (!core->isROM(rom)) { record("STAGE=ROM_INVALID\n"); rom->close(rom); return 1; }
    if (!core->loadROM(core, rom)) { record("STAGE=ROM_LOAD_FAILED\n"); rom->close(rom); return 1; }
    rom_loaded = 1;
    record("STAGE=ROM_LOAD_OK\n");
    {
        struct VFile *save_vf = VFileOpenFD(SAVE_PATH, O_CREAT | O_RDWR);
        ssize_t existing_size;
        if (!save_vf) {
            record("STAGE=SAVE_FILE_OPEN_FAILED\n");
            return 1;
        }
        existing_size = save_vf->size(save_vf);
        if (existing_size < 0) {
            save_vf->close(save_vf);
            record("STAGE=SAVE_FILE_SIZE_FAILED\n");
            return 1;
        }
        log_u64("SAVE_FILE_SIZE_BEFORE_LOAD", (uint64_t)existing_size);
        if (!core->loadSave(core, save_vf)) {
            save_vf->close(save_vf);
            record("STAGE=SAVE_FILE_ATTACH_FAILED\n");
            return 1;
        }
        save_loaded = 1;
        record("STAGE=SAVE_FILE_ATTACHED\n");
    }
    core->baseVideoSize(core, &w, &h);
    if (w != GBA_WIDTH || h != GBA_HEIGHT) { record("STAGE=VIDEO_SIZE_UNEXPECTED\n"); return 1; }
    core->setVideoBuffer(core, framebuffer, GBA_WIDTH);
    core->reset(core);
    record("STAGE=CORE_RESET_OK\n");
    {
        char code[16] = "GAME_CODE=????\n";
        for (w = 0; w < 4; ++w)
            code[10 + w] = (char)core->busRead8(core, 0x080000ACu + w);
        record(code);
    }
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
    /* The border remains black for the lifetime of this fixed-mode buffer. */
    memset(buffers[id].ptr, 0, (size_t)height * depth_pitch);
    draw_frame(buffers[id].ptr, 0);
    return 0;
}

#ifdef MGBA_RSX_SCALE
/* RSX nearest-neighbour blit: 240x160 RGB565 -> XRGB8888 back buffer.
 * One source copy per back buffer, so a pending blit is never overwritten. */
_Static_assert(sizeof(mColor) == sizeof(uint16_t), "RGB565 framebuffer expected");
#define SRC_BYTES (GBA_WIDTH * GBA_HEIGHT * sizeof(uint16_t))
static uint16_t *src_buf[BUFFER_COUNT];
static uint32_t src_offset[BUFFER_COUNT];

static int make_source(uint32_t id) {
    src_buf[id] = (uint16_t *)rsxMemalign(64, SRC_BYTES);
    if (!src_buf[id]) return 1;
    return rsxAddressToOffset(src_buf[id], &src_offset[id]) != 0;
}

static void present_gpu(uint32_t id) {
    gcmTransferScale scale;
    gcmTransferSurface surface;
    uint32_t n = width / GBA_WIDTH, ny = height / GBA_HEIGHT;
    if (ny < n) n = ny;
    if (!n) return;

    uint64_t start = perf_now_us(), copied;
    memcpy(src_buf[id], framebuffer, SRC_BYTES);
    __sync_synchronize();
    copied = perf_now_us();
    perf_add(&perf_copy, copied - start);

    memset(&scale, 0, sizeof(scale));
    memset(&surface, 0, sizeof(surface));
    scale.conversion = GCM_TRANSFER_CONVERSION_TRUNCATE;
    scale.format = GCM_TRANSFER_SCALE_FORMAT_R5G6B5;
    scale.operation = GCM_TRANSFER_OPERATION_SRCCOPY;
    scale.outX = scale.clipX = (int16_t)((width - GBA_WIDTH * n) / 2u);
    scale.outY = scale.clipY = (int16_t)((height - GBA_HEIGHT * n) / 2u);
    scale.outW = scale.clipW = (uint16_t)(GBA_WIDTH * n);
    scale.outH = scale.clipH = (uint16_t)(GBA_HEIGHT * n);
    /* 12.20 step, rounded up so pixel edges do not fall one output pixel late. */
    scale.ratioX = scale.ratioY = (int32_t)(((1u << 20) + n - 1u) / n);
    scale.inW = GBA_WIDTH;
    scale.inH = GBA_HEIGHT;
    scale.pitch = GBA_WIDTH * sizeof(uint16_t);
    scale.origin = GCM_TRANSFER_ORIGIN_CORNER;
    scale.interp = GCM_TRANSFER_INTERPOLATOR_NEAREST;
    scale.offset = src_offset[id];

    surface.format = GCM_TRANSFER_SURFACE_FORMAT_A8R8G8B8;
    surface.pitch = (uint16_t)depth_pitch;
    surface.offset = buffers[id].offset;

    rsxSetTransferScaleMode(context, GCM_TRANSFER_LOCAL_TO_LOCAL, GCM_TRANSFER_SURFACE);
    rsxSetTransferScaleSurface(context, &scale, &surface);
    rsxFlushBuffer(context);
    perf_add(&perf_rsx_submit, perf_now_us() - copied);
}
#endif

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
    audio_shutdown();
    if (core && rom_loaded && save_loaded) (void)save_snapshot();
    if (core) {
        if (rom_loaded) core->unloadROM(core);
        core->deinit(core);
        core = NULL;
        record("STAGE=CORE_DEINIT_OK\n");
    }
    if (context) {
        (void)wait_flip();
    }
#ifdef MGBA_RSX_SCALE
    for (i = 0; i < BUFFER_COUNT; ++i) {
        if (src_buf[i]) {
            rsxFree(src_buf[i]);
            src_buf[i] = NULL;
        }
    }
#endif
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
    uint64_t frame_start, phase_start;
    s32 module_result = sysModuleLoad(SYSMODULE_FS);
    if (module_result != SYSMODULE_OK && module_result != SYSMODULE_ERR_DUPLICATE) return 10;
    if (sysFsOpen(LOG_PATH, SYS_O_WRONLY | SYS_O_CREAT | SYS_O_TRUNC, &log_fd, 0, 0) != 0) return 11;
    record(BUILD_LABEL "\nSTAGE=MAIN_REACHED\n");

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

    if (audio_init_port() != 0) {
        record("STAGE=AUDIO_UNAVAILABLE_CONTINUE_SILENT\n");
    }
    if (init_core() != 0) { cleanup(); return 18; }
    for (i = 0; i < BUFFER_COUNT; ++i) {
        if (make_buffer(i) != 0) {
            record("STAGE=DISPLAY_BUFFER_SETUP_FAILED\n"); cleanup(); return 16;
        }
    }
#ifdef MGBA_RSX_SCALE
    for (i = 0; i < BUFFER_COUNT; ++i) {
        if (make_source(i) != 0) {
            record("STAGE=GPU_SOURCE_SETUP_FAILED\n"); cleanup(); return 16;
        }
    }
    log_number("SRC_PITCH", GBA_WIDTH * sizeof(uint16_t));
    log_number("DST_PITCH", depth_pitch);
    record("SRC_FORMAT=R5G6B5\nDST_FORMAT=X8R8G8B8\n");
    record("STAGE=GPU_SCALE_READY\n");
#endif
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
    perf_window_start = perf_now_us();
    while (running) {
        frame_start = perf_now_us();
        keys = 0;
        sysUtilCheckCallback();
        if (ioPadGetInfo(&padinfo) == 0) {
            for (i = 0; i < MAX_PADS; ++i) {
                if (padinfo.status[i]) {
                    if (ioPadGetData(i, &paddata) == 0) {
                        /* Start + Select is the emulator exit chord; Cross remains GBA A. */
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
        perf_add(&perf_input, perf_now_us() - frame_start);
        core->setKeys(core, keys);
        phase_start = perf_now_us();
        if (wait_flip() != 0) break;
        perf_add(&perf_wait_flip, perf_now_us() - phase_start);
        phase_start = perf_now_us();
        core->runFrame(core);
        perf_add(&perf_core, perf_now_us() - phase_start);
        if (frame == 0) record("STAGE=FIRST_FRAME_RETURNED\n");
        phase_start = perf_now_us();
#ifdef MGBA_RSX_SCALE
        present_gpu(current);
#else
        draw_frame(buffers[current].ptr, frame);
#endif
        perf_add(&perf_draw, perf_now_us() - phase_start);
        phase_start = perf_now_us();
        if (flip_buffer(buffers[current].id) != 0) break;
        perf_add(&perf_flip_submit, perf_now_us() - phase_start);
        perf_add(&perf_frame, perf_now_us() - frame_start);
        ++perf_window_frames;
        current ^= 1u;
        ++frame;
        if ((frame % 600u) == 0) log_number("FRAMES_EXECUTED", frame);
        if (perf_window_frames >= PERF_WINDOW_FRAMES) perf_log_window();
    }
    if (perf_window_frames) perf_log_window();
    record("STAGE=LOOP_EXITED\n");
    cleanup();
    return 0;
}
