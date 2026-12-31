#include "pokemon_ram_diag_v12.h"
#include <stdio.h>
#include <string.h>

#define EWRAM_START 0x02000000u
#define EWRAM_SIZE  0x00040000u
#define IWRAM_START 0x03000000u
#define IWRAM_SIZE  0x00008000u
#define V12_GMAIN 0x030022C0u
#define V12_OBJECT_EVENTS 0x02037350u
#define V12_PARTY_COUNT 0x020244E9u
#define V12_PARTY 0x020244ECu
#define V12_BATTLE_FLAGS 0x02022FECu
#define V12_BATTLERS_COUNT 0x0202406Cu
#define V12_PARTY_INDEXES 0x0202406Eu
#define V12_BATTLE_MONS 0x02024084u
#define V12_BATTLE_OUTCOME 0x0202433Au
#define PARTY_RECORD_SIZE 100u
#define BATTLE_MON_SIZE 0x58u

static struct mCore *s_core;
static PokemonRamDiagV12LogFn s_log;
static const uint8_t *s_ewram, *s_iwram;
static size_t s_ewram_size, s_iwram_size;
static uint32_t s_ewram_id, s_iwram_id;
static int s_ready;

static uint16_t le16(const uint8_t *p) {
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}
static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static void emit(const char *line) { if (s_log) s_log(line); }
static void number(const char *key, uint32_t value) {
    char line[112];
    (void)snprintf(line, sizeof(line), "%s=%u\\n", key, (unsigned)value);
    emit(line);
}
static int range_ok(uint32_t address, uint32_t length) {
    if (address >= EWRAM_START && address <= EWRAM_START + EWRAM_SIZE)
        return length <= EWRAM_START + EWRAM_SIZE - address;
    if (address >= IWRAM_START && address <= IWRAM_START + IWRAM_SIZE)
        return length <= IWRAM_START + IWRAM_SIZE - address;
    return 0;
}
static const uint8_t *at(uint32_t address, uint32_t length) {
    if (!s_ready || !range_ok(address, length)) return NULL;
    if (address >= EWRAM_START)
        return s_ewram + (address - EWRAM_START);
    return s_iwram + (address - IWRAM_START);
}
static void sample_objects(void) {
    unsigned i, active = 0;
    char line[160];
    const uint8_t *objects = at(V12_OBJECT_EVENTS, 16u * 0x24u);
    if (!objects) { emit("V12_OBJECT_EVENTS=OUT_OF_RANGE\\n"); return; }
    emit("V12_OBJECT_EVENTS=READABLE_RAW_CANDIDATES\\n");
    for (i = 0; i < 16u; ++i) {
        const uint8_t *o = objects + i * 0x24u;
        if (!(o[0] & 1u)) continue;
        ++active;
        (void)snprintf(line, sizeof(line),
            "V12_OBJECT_SLOT=%u,ACTIVE=%u,LOCAL_ID=%u,MAP_NUM=%u,MAP_GROUP=%u,X=%d,Y=%d\\n",
            i, (unsigned)(o[0] & 1u), (unsigned)o[8], (unsigned)o[9],
            (unsigned)o[10], (int16_t)le16(o + 0x0C), (int16_t)le16(o + 0x0E));
        emit(line);
    }
    number("V12_OBJECT_ACTIVE_COUNT", active);
    emit("V12_PLAYER_OBJECT_IDENTITY=NOT_YET_VALIDATED\\n");
}
static void sample_party(void) {
    unsigned i, count;
    const uint8_t *p = at(V12_PARTY_COUNT, 1u);
    char line[160];
    if (!p) { emit("V12_LIVE_PARTY=OUT_OF_RANGE\\n"); return; }
    count = *p;
    number("V12_LIVE_PARTY_COUNT", count);
    if (count > 6u) { emit("V12_LIVE_PARTY_STATUS=INVALID_COUNT\\n"); return; }
    p = at(V12_PARTY, count * PARTY_RECORD_SIZE);
    if (!p && count) { emit("V12_LIVE_PARTY_STATUS=OUT_OF_RANGE\\n"); return; }
    for (i = 0; i < count; ++i) {
        const uint8_t *r = p + i * PARTY_RECORD_SIZE;
        uint32_t pid = le32(r);
        uint32_t otid = le32(r + 4);
        uint32_t hash = 2166136261u;
        unsigned j;
        for (j = 0; j < PARTY_RECORD_SIZE; ++j) {
            hash ^= r[j]; hash *= 16777619u;
        }
        (void)snprintf(line, sizeof(line),
            "V12_LIVE_PARTY_SLOT=%u,PID=%08X,OTID=%08X,RAW_FNV1A=%08X\\n",
            i + 1u, (unsigned)pid, (unsigned)otid, (unsigned)hash);
        emit(line);
    }
    emit("V12_LIVE_PARTY_STATUS=RAW_RECORDS_ONLY_SPECIES_NOT_DECODED\\n");
}
static void sample_battle(void) {
    const uint8_t *p;
    uint32_t flags;
    unsigned count, i;
    char line[160];
    p = at(V12_BATTLE_FLAGS, 4u);
    if (!p) { emit("V12_BATTLE_FLAGS=OUT_OF_RANGE\\n"); return; }
    flags = le32(p);
    p = at(V12_BATTLERS_COUNT, 1u);
    if (!p) { emit("V12_BATTLERS_COUNT=OUT_OF_RANGE\\n"); return; }
    count = *p;
    number("V12_BATTLE_TYPE_FLAGS", flags);
    number("V12_BATTLERS_COUNT", count);
    p = at(V12_BATTLE_OUTCOME, 1u);
    if (p) number("V12_BATTLE_OUTCOME_RAW", *p);
    p = at(V12_PARTY_INDEXES, 8u);
    if (p) {
        for (i = 0; i < 4u; ++i) {
            (void)snprintf(line, sizeof(line), "V12_BATTLER_PARTY_INDEX_%u=%u\\n",
                           i, (unsigned)le16(p + i * 2u));
            emit(line);
        }
    }
    if (count > 4u) { emit("V12_BATTLE_STATUS=INVALID_BATTLER_COUNT\\n"); return; }
    p = at(V12_BATTLE_MONS, count * BATTLE_MON_SIZE);
    if (!p && count) { emit("V12_BATTLE_MONS=OUT_OF_RANGE\\n"); return; }
    for (i = 0; i < count; ++i) {
        const uint8_t *m = p + i * BATTLE_MON_SIZE;
        (void)snprintf(line, sizeof(line),
            "V12_BATTLE_MON_SLOT=%u,RAW_SPECIES=%u,RAW_HP=%u,RAW_MAX_HP=%u\\n",
            i, (unsigned)le16(m), (unsigned)le16(m + 0x2C),
            (unsigned)le16(m + 0x2E));
        emit(line);
    }
    emit("V12_BATTLE_STATUS=RAW_LAYOUT_READ_ONLY_NOT_YET_SEMANTICALLY_VALIDATED\\n");
}
void pokemon_ram_diag_v12_init(struct mCore *core, PokemonRamDiagV12LogFn log_fn) {
    const struct mCoreMemoryBlock *blocks = NULL;
    size_t count, i;
    s_core = core; s_log = log_fn; s_ready = 0;
    s_ewram = s_iwram = NULL; s_ewram_size = s_iwram_size = 0;
    if (!core || !core->listMemoryBlocks || !core->getMemoryBlock) {
        emit("V12_RAM_DIAG=CORE_MEMORY_API_UNAVAILABLE\\n"); return;
    }
    count = core->listMemoryBlocks(core, &blocks);
    for (i = 0; blocks && i < count; ++i) {
        size_t actual = 0;
        const uint8_t *memory = (const uint8_t *)core->getMemoryBlock(core, blocks[i].id, &actual);
        if (!memory) continue;
        if (blocks[i].start == EWRAM_START && actual == EWRAM_SIZE &&
            blocks[i].size == EWRAM_SIZE) {
            s_ewram = memory; s_ewram_size = actual; s_ewram_id = blocks[i].id;
        } else if (blocks[i].start == IWRAM_START && actual == IWRAM_SIZE &&
                   blocks[i].size == IWRAM_SIZE) {
            s_iwram = memory; s_iwram_size = actual; s_iwram_id = blocks[i].id;
        }
    }
    s_ready = s_ewram && s_iwram && s_ewram_size == EWRAM_SIZE &&
              s_iwram_size == IWRAM_SIZE;
    emit(s_ready ? "V12_RAM_BLOCKS=VALIDATED_READ_ONLY_POINTERS\\n"
                 : "V12_RAM_BLOCKS=REQUIRED_BLOCK_MISSING_OR_SIZE_MISMATCH\\n");
    if (s_ready) {
        const uint8_t *g = at(V12_GMAIN, 0x43Au);
        if (g) {
            uint32_t cb2 = le32(g + 4u);
            number("V12_GMAIN_CALLBACK1_RAW", le32(g));
            number("V12_GMAIN_CALLBACK2_RAW", cb2);
            number("V12_GMAIN_VBLANK_COUNTER", le16(g + 0x438u));
            number("V12_GMAIN_IN_BATTLE_RAW", g[0x439u]);
            emit(cb2 >= 0x08000000u && cb2 < 0x0A000000u
                ? "V12_GMAIN_CALLBACK2_RANGE=ROM_POINTER\\n"
                : "V12_GMAIN_CALLBACK2_RANGE=NOT_ROM_POINTER\\n");
        } else emit("V12_GMAIN=OUT_OF_RANGE\\n");
        sample_objects(); sample_party(); sample_battle();
    }
}
void pokemon_ram_diag_v12_sample(uint32_t frame) {
    const uint8_t *g;
    char line[96];
    if (!s_ready) return;
    (void)snprintf(line, sizeof(line), "V12_SAMPLE_FRAME=%u\\n", (unsigned)frame);
    emit(line);
    g = at(V12_GMAIN, 0x43Au);
    if (g) {
        number("V12_GMAIN_CALLBACK2_RAW", le32(g + 4u));
        number("V12_GMAIN_VBLANK_COUNTER", le16(g + 0x438u));
        number("V12_GMAIN_IN_BATTLE_RAW", g[0x439u]);
    }
    sample_objects(); sample_party(); sample_battle();
}
