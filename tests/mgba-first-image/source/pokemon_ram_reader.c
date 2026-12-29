#include "pokemon_ram_reader.h"

#include <mgba/core/interface.h>
#include <stdio.h>
#include <string.h>

#define GBA_ROM_HEADER_GAME_CODE 0x080000ACu
#define GBA_ROM_HEADER_REVISION  0x080000BCu
#define GBA_EWRAM_START          0x02000000u
#define GBA_IWRAM_START          0x03000000u
#define RAM_SAMPLE_BYTES         16u

struct RamBlockRef {
    size_t id;
    uint32_t expected_start;
    uint32_t expected_size;
    int found;
};

static struct mCore *s_core;
static PokemonRamReaderLogFn s_log;
static struct RamBlockRef s_ewram;
static struct RamBlockRef s_iwram;
static int s_is_emerald_family;

static void emit(const char *line) {
    if (s_log) s_log(line);
}

static void emit_u32(const char *key, uint32_t value) {
    char line[112];
    (void)snprintf(line, sizeof(line), "%s=%u\n", key, (unsigned)value);
    emit(line);
}

static void emit_rom_identity(struct mCore *core) {
    uint8_t digest[20];
    char hex[41];
    char line[80];
    size_t i;

    if (core->romSize) {
        (void)snprintf(line, sizeof(line), "ROM_SIZE_BYTES=%u\n",
                       (unsigned)core->romSize(core));
        emit(line);
    } else {
        emit("ROM_SIZE_BYTES=UNAVAILABLE\n");
    }

    if (!core->checksum) {
        emit("ROM_SHA1=UNAVAILABLE\n");
        return;
    }

    /* One-time identity calculation during initialization, never in runFrame. */
    memset(digest, 0, sizeof(digest));
    core->checksum(core, digest, mCHECKSUM_SHA1);
    for (i = 0; i < sizeof(digest); ++i) {
        (void)snprintf(hex + i * 2u, sizeof(hex) - i * 2u, "%02X",
                       (unsigned)digest[i]);
    }
    hex[40] = '\0';
    (void)snprintf(line, sizeof(line), "ROM_SHA1=%s\n", hex);
    emit(line);
}

static void emit_block(const char *name, const struct mCoreMemoryBlock *block,
                       const struct RamBlockRef *ref, struct mCore *core) {
    size_t actual_size = 0;
    const uint8_t *memory;
    char line[160];

    (void)snprintf(line, sizeof(line), "RAM_%s_DESCRIPTOR_ID=%u\n",
                   name, (unsigned)block->id);
    emit(line);
    (void)snprintf(line, sizeof(line), "RAM_%s_START=0x%08X\n",
                   name, (unsigned)block->start);
    emit(line);
    (void)snprintf(line, sizeof(line), "RAM_%s_END=0x%08X\n",
                   name, (unsigned)block->end);
    emit(line);
    (void)snprintf(line, sizeof(line), "RAM_%s_DESCRIPTOR_SIZE=%u\n",
                   name, (unsigned)block->size);
    emit(line);
    (void)snprintf(line, sizeof(line), "RAM_%s_FLAGS=0x%08X\n",
                   name, (unsigned)block->flags);
    emit(line);

    if (!(block->flags & mCORE_MEMORY_READ)) {
        (void)snprintf(line, sizeof(line), "RAM_%s_READABLE=0\n", name);
        emit(line);
        return;
    }

    memory = (const uint8_t *)core->getMemoryBlock(core, ref->id, &actual_size);
    if (!memory || actual_size != ref->expected_size ||
        block->size != ref->expected_size ||
        block->start != ref->expected_start ||
        block->end - block->start != block->size) {
        (void)snprintf(line, sizeof(line),
                       "RAM_%s_ACCESS=VALIDATION_FAILED\n", name);
        emit(line);
        return;
    }

    (void)snprintf(line, sizeof(line),
                   "RAM_%s_ACCESS=READ_ONLY_POINTER_OK\n", name);
    emit(line);
    (void)snprintf(line, sizeof(line), "RAM_%s_ACTUAL_SIZE=%u\n",
                   name, (unsigned)actual_size);
    emit(line);
}

static void sample_one(const char *name, const struct RamBlockRef *ref) {
    size_t actual_size = 0;
    size_t i;
    uint32_t hash = 2166136261u;
    const uint8_t *memory;
    char line[160];
    char hex[RAM_SAMPLE_BYTES * 2u + 1u];

    if (!s_core || !ref->found) return;
    memory = (const uint8_t *)s_core->getMemoryBlock(s_core, ref->id,
                                                     &actual_size);
    if (!memory || actual_size != ref->expected_size ||
        actual_size < RAM_SAMPLE_BYTES) {
        (void)snprintf(line, sizeof(line), "RAM_%s_SAMPLE=UNAVAILABLE\n", name);
        emit(line);
        return;
    }

    /* Copy only 16 bytes; never retain or write through the emulator RAM pointer. */
    for (i = 0; i < RAM_SAMPLE_BYTES; ++i) {
        uint8_t value = memory[i];
        hash ^= value;
        hash *= 16777619u;
        (void)snprintf(hex + i * 2u, sizeof(hex) - i * 2u, "%02X",
                       (unsigned)value);
    }
    hex[sizeof(hex) - 1u] = '\0';
    (void)snprintf(line, sizeof(line), "RAM_%s_SAMPLE16=%s\n", name, hex);
    emit(line);
    (void)snprintf(line, sizeof(line), "RAM_%s_SAMPLE_FNV1A=%08X\n",
                   name, (unsigned)hash);
    emit(line);
}

void pokemon_ram_reader_init(struct mCore *core, PokemonRamReaderLogFn log_fn) {
    const struct mCoreMemoryBlock *blocks = NULL;
    size_t count, i;
    uint8_t code[4];
    uint8_t revision;
    char line[128];

    s_core = core;
    s_log = log_fn;
    memset(&s_ewram, 0, sizeof(s_ewram));
    memset(&s_iwram, 0, sizeof(s_iwram));
    s_ewram.expected_start = GBA_EWRAM_START;
    s_ewram.expected_size = 0x40000u;
    s_iwram.expected_start = GBA_IWRAM_START;
    s_iwram.expected_size = 0x8000u;
    s_is_emerald_family = 0;

    emit("POKEMON_RAM_READER_V1\n");
    if (!core || !core->busRead8 || !core->listMemoryBlocks ||
        !core->getMemoryBlock) {
        emit("RAM_READER_STATUS=CORE_API_UNAVAILABLE\n");
        return;
    }

    for (i = 0; i < 4; ++i) {
        code[i] = (uint8_t)core->busRead8(core, GBA_ROM_HEADER_GAME_CODE + (uint32_t)i);
    }
    revision = (uint8_t)core->busRead8(core, GBA_ROM_HEADER_REVISION);

    (void)snprintf(line, sizeof(line), "ROM_GAME_CODE=%c%c%c%c\n",
                   code[0], code[1], code[2], code[3]);
    emit(line);
    emit_u32("ROM_REVISION", revision);

    /* BPE* is the Pokémon Emerald game-code family, not an exact ROM profile. */
    s_is_emerald_family = code[0] == 'B' && code[1] == 'P' &&
                          code[2] == 'E';
    emit(s_is_emerald_family
         ? "ROM_FAMILY=POKEMON_EMERALD\n"
         : "ROM_FAMILY=NOT_POKEMON_EMERALD\n");
    if (!s_is_emerald_family) {
        emit("RAM_READER_STATUS=DISABLED_UNSUPPORTED_ROM\n");
        return;
    }
    emit_rom_identity(core);
    emit("ROM_PROFILE=IDENTITY_CAPTURED_PROFILE_NOT_VALIDATED\n");

    count = core->listMemoryBlocks(core, &blocks);
    if (!blocks || !count) {
        emit("RAM_READER_STATUS=MEMORY_BLOCK_LIST_UNAVAILABLE\n");
        return;
    }
    emit_u32("RAM_MEMORY_BLOCK_COUNT", (uint32_t)count);

    for (i = 0; i < count; ++i) {
        const struct mCoreMemoryBlock *block = &blocks[i];
        if (block->start == GBA_EWRAM_START) {
            s_ewram.id = block->id;
            s_ewram.found = 1;
            emit_block("EWRAM", block, &s_ewram, core);
        } else if (block->start == GBA_IWRAM_START) {
            s_iwram.id = block->id;
            s_iwram.found = 1;
            emit_block("IWRAM", block, &s_iwram, core);
        }
    }

    emit(s_ewram.found ? "RAM_EWRAM_DESCRIPTOR=FOUND\n"
                       : "RAM_EWRAM_DESCRIPTOR=MISSING\n");
    emit(s_iwram.found ? "RAM_IWRAM_DESCRIPTOR=FOUND\n"
                       : "RAM_IWRAM_DESCRIPTOR=MISSING\n");

    if (s_ewram.found && s_iwram.found) {
        emit("RAM_READER_STATUS=MEMORY_BLOCKS_ENUMERATED\n");
        sample_one("EWRAM", &s_ewram);
        sample_one("IWRAM", &s_iwram);
    } else {
        emit("RAM_READER_STATUS=REQUIRED_BLOCK_MISSING\n");
    }
}

void pokemon_ram_reader_sample(uint32_t frame) {
    if (!s_is_emerald_family || !s_ewram.found || !s_iwram.found) return;
    emit_u32("RAM_SAMPLE_FRAME", frame);
    sample_one("EWRAM", &s_ewram);
    sample_one("IWRAM", &s_iwram);
}
