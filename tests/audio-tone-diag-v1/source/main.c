#include <audio/audio.h>
#include <sys/event_queue.h>
#include <sys/thread.h>
#include <sys/systime.h>
#include <lv2/sysfs.h>
#include <sysmodule/sysmodule.h>
#include <malloc.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define LOG_PATH "/dev_hdd0/tmp/mgba_audio_tone_diag_v1.txt"
#define RATE 48000.0
#define FREQUENCY 440.0
#define AMPLITUDE 0.20f
#define LEAD_BLOCKS 4u
#define TEST_SECONDS 12u

static s32 log_fd = -1;
static audioPortConfig config;
static u32 port;
static sys_event_queue_t event_queue;
static sys_ipc_key_t event_key;
static sys_ppu_thread_t audio_thread;
static volatile int running;
static volatile u32 blocks_written;
static volatile u32 events_received;
static volatile u32 late_blocks;

static void log_line(const char *s) {
    u64 written = 0;
    if (log_fd >= 0) (void)sysFsWrite(log_fd, s, strlen(s), &written);
}
static void log_u32(const char *name, u32 value) {
    char line[96];
    snprintf(line, sizeof(line), "%s=%u\n", name, value);
    log_line(line);
}
static void log_hex(const char *name, u32 value) {
    char line[96];
    snprintf(line, sizeof(line), "%s=0x%08X\n", name, value);
    log_line(line);
}
static float *block_ptr(u32 block) {
    return (float *)(uintptr_t)config.audioDataStart +
        (size_t)block * AUDIO_BLOCK_SAMPLES * AUDIO_PORT_2CH;
}
static void fill_tone_block(u32 block, double *phase) {
    float *out = block_ptr(block);
    const double step = 6.2831853071795864769 * FREQUENCY / RATE;
    unsigned i;
    for (i = 0; i < AUDIO_BLOCK_SAMPLES; ++i) {
        float sample = (float)(sin(*phase) * AMPLITUDE);
        out[i * 2] = sample;
        out[i * 2 + 1] = sample;
        *phase += step;
        if (*phase >= 6.2831853071795864769)
            *phase -= 6.2831853071795864769;
    }
}
static void audio_worker(void *arg) {
    (void)arg;
    /* PSL1GHT ports used by PPSSPP/Salsa64 treat this u32 as the address
       of the server-owned 64-bit read counter. Record both representations. */
    volatile uint64_t *read_counter =
        (volatile uint64_t *)(uintptr_t)config.readIndex;
    const u32 count = (u32)config.numBlocks;
    uint64_t absolute_read = 0;
    uint64_t next_write = 1;
    uint32_t last_mod = 0;
    double phase = 0.0;

    while (running) {
        sys_event_t event;
        s32 rc = sysEventQueueReceive(event_queue, &event, 100000);
        uint32_t current_mod;
        uint64_t delta;
        if (rc != 0) continue;
        ++events_received;

        current_mod = (uint32_t)(*read_counter % count);
        delta = (current_mod + count - last_mod) % count;
        absolute_read += delta;
        last_mod = current_mod;

        if (next_write <= absolute_read) {
            ++late_blocks;
            next_write = absolute_read + 1;
        }
        while (next_write <= absolute_read + LEAD_BLOCKS && running) {
            fill_tone_block((u32)(next_write % count), &phase);
            ++next_write;
            ++blocks_written;
        }
    }
    sysThreadExit(0);
}

int main(void) {
    audioPortParam params;
    s32 rc;
    u64 thread_result = 0;
    char line[128];

    s32 module_result = sysModuleLoad(SYSMODULE_FS);
    if (module_result != SYSMODULE_OK && module_result != SYSMODULE_ERR_DUPLICATE)
        return 1;
    if (sysFsOpen(LOG_PATH, SYS_O_WRONLY | SYS_O_CREAT | SYS_O_TRUNC,
                  &log_fd, 0, 0) != 0) return 2;
    log_line("MGBA-AUDIO-PS3-TONE-DIAG-V1\nSTAGE=MAIN_REACHED\n");

    memset(&params, 0, sizeof(params));
    params.numChannels = AUDIO_PORT_2CH;
    params.numBlocks = AUDIO_BLOCK_8;
    params.attrib = AUDIO_PORT_INITLEVEL;
    params.level = 1.0f;

    rc = audioInit();
    snprintf(line, sizeof(line), "AUDIO_INIT_RESULT=%d\n", rc); log_line(line);
    if (rc != 0) goto done;
    log_line("STAGE=AUDIO_INIT_OK\n");

    rc = audioPortOpen(&params, &port);
    snprintf(line, sizeof(line), "AUDIO_PORT_OPEN_RESULT=%d\n", rc); log_line(line);
    if (rc != 0) { audioQuit(); goto done; }
    log_line("STAGE=AUDIO_PORT_OPEN_OK\n");

    memset(&config, 0, sizeof(config));
    rc = audioGetPortConfig(port, &config);
    snprintf(line, sizeof(line), "AUDIO_GET_CONFIG_RESULT=%d\n", rc); log_line(line);
    if (rc != 0) { audioPortClose(port); audioQuit(); goto done; }

    log_u32("AUDIO_CHANNELS", (u32)config.channelCount);
    log_u32("AUDIO_BLOCKS", (u32)config.numBlocks);
    log_u32("AUDIO_PORT_SIZE", config.portSize);
    log_hex("READINDEX_FIELD_RAW", config.readIndex);
    log_hex("AUDIO_DATA_START", config.audioDataStart);
    if (!config.readIndex || !config.audioDataStart ||
        config.channelCount != AUDIO_PORT_2CH ||
        config.numBlocks != AUDIO_BLOCK_8) {
        log_line("STAGE=AUDIO_CONFIG_INVALID\n");
        audioPortClose(port); audioQuit(); goto done;
    }

    memset((void *)(uintptr_t)config.audioDataStart, 0, config.portSize);
    rc = audioCreateNotifyEventQueue(&event_queue, &event_key);
    snprintf(line, sizeof(line), "CREATE_EVENT_QUEUE_RESULT=%d\n", rc); log_line(line);
    if (rc != 0) { audioPortClose(port); audioQuit(); goto done; }
    rc = audioSetNotifyEventQueue(event_key);
    snprintf(line, sizeof(line), "SET_EVENT_QUEUE_RESULT=%d\n", rc); log_line(line);
    if (rc != 0) {
        sysEventQueueDestroy(event_queue, 0);
        audioPortClose(port); audioQuit(); goto done;
    }
    sysEventQueueDrain(event_queue);
    log_line("STAGE=EVENT_QUEUE_READY\n");

    rc = audioPortStart(port);
    snprintf(line, sizeof(line), "AUDIO_PORT_START_RESULT=%d\n", rc); log_line(line);
    if (rc != 0) {
        audioRemoveNotifyEventQueue(event_key);
        sysEventQueueDestroy(event_queue, 0);
        audioPortClose(port); audioQuit(); goto done;
    }
    log_line("STAGE=AUDIO_PORT_STARTED\n");

    running = 1;
    rc = sysThreadCreate(&audio_thread, audio_worker, NULL, 100, 0x10000,
                         THREAD_JOINABLE, "mgba_tone_audio");
    snprintf(line, sizeof(line), "THREAD_CREATE_RESULT=%d\n", rc); log_line(line);
    if (rc != 0) {
        running = 0;
        audioPortStop(port);
        audioRemoveNotifyEventQueue(event_key);
        sysEventQueueDestroy(event_queue, 0);
        audioPortClose(port); audioQuit(); goto done;
    }
    log_line("STAGE=AUDIO_WORKER_STARTED\n");
    sleep(TEST_SECONDS);
    running = 0;
    (void)sysThreadJoin(audio_thread, &thread_result);
    log_line("STAGE=AUDIO_WORKER_JOINED\n");

    log_u32("EVENTS_RECEIVED", events_received);
    log_u32("BLOCKS_WRITTEN", blocks_written);
    log_u32("LATE_BLOCKS", late_blocks);
    log_line("STAGE=AUDIO_PORT_STOPPING\n");
    (void)audioPortStop(port);
    (void)audioRemoveNotifyEventQueue(event_key);
    (void)audioPortClose(port);
    (void)sysEventQueueDestroy(event_queue, 0);
    (void)audioQuit();
    log_line("STAGE=AUDIO_SHUTDOWN_OK\n");

done:
    if (log_fd >= 0) {
        log_line("STAGE=TEST_FINISHED\n");
        sysFsClose(log_fd);
        log_fd = -1;
    }
    return 0;
}
