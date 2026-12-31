#include "pokemon_ram_diag_v13.h"
#include <stdio.h>
#include <string.h>

#define EWRAM_START 0x02000000u
#define EWRAM_SIZE  0x00040000u
#define IWRAM_START 0x03000000u
#define IWRAM_SIZE  0x00008000u

/* Emerald Rev 0 candidate globals, retained read-only and range checked. */
#define V13_GOBJECT_EVENTS 0x02037350u
#define V13_OBJECT_COUNT 16u
#define V13_OBJECT_SIZE 0x24u
#define V13_GPLAYER_AVATAR (V13_GOBJECT_EVENTS + V13_OBJECT_COUNT * V13_OBJECT_SIZE)
#define V13_BATTLE_FLAGS 0x02022FECu
#define V13_BATTLERS_COUNT 0x0202406Cu
#define V13_PARTY_INDEXES 0x0202406Eu
#define V13_BATTLE_MONS 0x02024084u
#define V13_PARTY_COUNT 0x020244E9u
#define V13_PARTY 0x020244ECu

#define BATTLE_MON_SIZE 0x58u
#define BATTLE_MON_SPECIES 0x00u
#define BATTLE_MON_MOVES 0x0Cu
#define BATTLE_MON_TYPES 0x21u
#define BATTLE_MON_HP 0x28u
#define BATTLE_MON_LEVEL 0x2Au
#define BATTLE_MON_MAX_HP 0x2Cu
#define BATTLE_MON_PERSONALITY 0x48u
#define BATTLE_MON_OTID 0x54u
#define PARTY_RECORD_SIZE 100u
#define BATTLE_MOVE_LIMIT 354u
#define POKEDEX_SPECIES_LIMIT 386u

static PokemonRamDiagV13LogFn s_log;
static const uint8_t *s_ewram, *s_iwram;
static size_t s_ewram_size, s_iwram_size;
static int s_ready;
static int s_seen_battle_candidate;
static int s_seen_battle_exit_after_candidate;

static uint16_t le16(const uint8_t *p) {
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}
static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static void emit(const char *line) { if (s_log) s_log(line); }
static void number(const char *key, uint32_t value) {
    char line[128];
    (void)snprintf(line, sizeof(line), "%s=%u\n", key, (unsigned)value);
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
    if (address >= EWRAM_START) return s_ewram + (address - EWRAM_START);
    return s_iwram + (address - IWRAM_START);
}

static void sample_objects(void) {
    const uint8_t *objects = at(V13_GOBJECT_EVENTS, V13_OBJECT_COUNT * V13_OBJECT_SIZE);
    const uint8_t *avatar = at(V13_GPLAYER_AVATAR, 8u);
    unsigned i, active = 0, players = 0;
    unsigned avatar_id = 0xFFFFFFFFu;
    char line[192];
    if (!objects) { emit("V13_OBJECT_EVENTS=OUT_OF_RANGE\n"); return; }

    emit("V13_OBJECT_LAYOUT=POKEEMERALD_OBJECTEVENT_0x24_CANDIDATE\n");
    for (i = 0; i < V13_OBJECT_COUNT; ++i) {
        const uint8_t *o = objects + i * V13_OBJECT_SIZE;
        unsigned is_active = o[0] & 1u;
        unsigned is_player = (o[2] & 1u);
        if (!is_active) continue;
        ++active;
        if (is_player) ++players;
        (void)snprintf(line, sizeof(line),
            "V13_OBJECT_SLOT=%u,ACTIVE=%u,IS_PLAYER=%u,LOCAL_ID=%u,MAP_NUM=%u,MAP_GROUP=%u,INITIAL_X=%d,INITIAL_Y=%d,CURRENT_X=%d,CURRENT_Y=%d\n",
            i, is_active, is_player, (unsigned)o[8], (unsigned)o[9],
            (unsigned)o[10], (int16_t)le16(o + 0x0C),
            (int16_t)le16(o + 0x0E), (int16_t)le16(o + 0x10),
            (int16_t)le16(o + 0x12));
        emit(line);
    }
    number("V13_OBJECT_ACTIVE_COUNT", active);
    number("V13_OBJECT_IS_PLAYER_COUNT", players);

    if (!avatar) {
        emit("V13_PLAYER_AVATAR_CANDIDATE=OUT_OF_RANGE\n");
        return;
    }
    avatar_id = avatar[5];
    number("V13_PLAYER_AVATAR_FLAGS_RAW", avatar[0]);
    number("V13_PLAYER_AVATAR_OBJECT_EVENT_ID_RAW", avatar_id);
    if (avatar_id >= V13_OBJECT_COUNT) {
        emit("V13_PLAYER_AVATAR_STATUS=OBJECT_EVENT_ID_OUT_OF_RANGE\n");
        return;
    }
    {
        const uint8_t *o = objects + avatar_id * V13_OBJECT_SIZE;
        unsigned is_active = o[0] & 1u;
        unsigned is_player = o[2] & 1u;
        (void)snprintf(line, sizeof(line),
            "V13_PLAYER_AVATAR_REFERENCED_OBJECT_ACTIVE=%u\nV13_PLAYER_AVATAR_REFERENCED_OBJECT_IS_PLAYER=%u\nV13_PLAYER_AVATAR_REFERENCED_OBJECT_CURRENT_X=%d\nV13_PLAYER_AVATAR_REFERENCED_OBJECT_CURRENT_Y=%d\n",
            is_active, is_player, (int16_t)le16(o + 0x10),
            (int16_t)le16(o + 0x12));
        emit(line);
        if (is_active && is_player && players == 1u)
            emit("V13_PLAYER_OBJECT_IDENTITY=CONSISTENT_AVATAR_INDEX_AND_UNIQUE_ISPLAYER_FLAG\n");
        else
            emit("V13_PLAYER_OBJECT_IDENTITY=NOT_VALIDATED\n");
    }
    emit("V13_PLAYER_AVATAR_ADDRESS_BASIS=GOBJECTEVENTS_PLUS_16_TIMES_0x24_CANDIDATE_NOT_LINKER_MAP_CONFIRMED\n");
}

static int battle_mon_plausible(const uint8_t *m) {
    unsigned species = le16(m + BATTLE_MON_SPECIES);
    unsigned hp = le16(m + BATTLE_MON_HP);
    unsigned max_hp = le16(m + BATTLE_MON_MAX_HP);
    unsigned level = m[BATTLE_MON_LEVEL];
    unsigned i;
    if (species == 0 || species > POKEDEX_SPECIES_LIMIT ||
        level == 0 || level > 100 || max_hp == 0 || max_hp > 999 ||
        hp > max_hp || m[BATTLE_MON_TYPES] > 17 ||
        m[BATTLE_MON_TYPES + 1u] > 17) return 0;
    for (i = 0; i < 4u; ++i)
        if (le16(m + BATTLE_MON_MOVES + i * 2u) > BATTLE_MOVE_LIMIT)
            return 0;
    return 1;
}

static void sample_battle(void) {
    const uint8_t *flags_p = at(V13_BATTLE_FLAGS, 4u);
    const uint8_t *count_p = at(V13_BATTLERS_COUNT, 1u);
    const uint8_t *indexes, *mons, *party_count_p, *party;
    uint32_t flags;
    unsigned count, party_count, i;
    int all_plausible = 1, player_matches_party = 0;
    char line[224];

    if (!flags_p || !count_p) {
        emit("V13_BATTLE_GLOBALS=OUT_OF_RANGE\n");
        return;
    }
    flags = le32(flags_p);
    count = *count_p;
    number("V13_BATTLE_TYPE_FLAGS", flags);
    number("V13_BATTLERS_COUNT", count);

    indexes = at(V13_PARTY_INDEXES, 8u);
    party_count_p = at(V13_PARTY_COUNT, 1u);
    if (!indexes || !party_count_p) {
        emit("V13_BATTLE_CROSSCHECK=PARTY_METADATA_UNAVAILABLE\n");
        return;
    }
    party_count = *party_count_p;
    number("V13_BATTLE_PLAYER_PARTY_COUNT", party_count);
    if (count != 2u && count != 4u) {
        emit("V13_BATTLE_GLOBALS_STATUS=INVALID_OR_INACTIVE_BATTLER_COUNT\n");
        if (s_seen_battle_candidate) {
            s_seen_battle_exit_after_candidate = 1;
            emit("V13_BATTLE_TRANSITION=NON_BATTLE_STATE_AFTER_VALID_CANDIDATE\n");
        }
        return;
    }
    if (flags == 0u || party_count == 0u || party_count > 6u) {
        emit("V13_BATTLE_GLOBALS_STATUS=INCONSISTENT_FLAGS_OR_PARTY_COUNT\n");
        return;
    }
    mons = at(V13_BATTLE_MONS, count * BATTLE_MON_SIZE);
    party = at(V13_PARTY, party_count * PARTY_RECORD_SIZE);
    if (!mons || !party) {
        emit("V13_BATTLE_GLOBALS_STATUS=DATA_OUT_OF_RANGE\n");
        return;
    }

    for (i = 0; i < count; ++i) {
        const uint8_t *m = mons + i * BATTLE_MON_SIZE;
        unsigned party_index = le16(indexes + i * 2u);
        unsigned plausible = battle_mon_plausible(m);
        (void)snprintf(line, sizeof(line),
            "V13_BATTLER=%u,SPECIES=%u,LEVEL=%u,HP=%u,MAX_HP=%u,TYPE1=%u,TYPE2=%u,PARTY_INDEX=%u,PID=%08X,OTID=%08X,PLAUSIBLE=%u\n",
            i, (unsigned)le16(m + BATTLE_MON_SPECIES),
            (unsigned)m[BATTLE_MON_LEVEL],
            (unsigned)le16(m + BATTLE_MON_HP),
            (unsigned)le16(m + BATTLE_MON_MAX_HP),
            (unsigned)m[BATTLE_MON_TYPES],
            (unsigned)m[BATTLE_MON_TYPES + 1u], party_index,
            (unsigned)le32(m + BATTLE_MON_PERSONALITY),
            (unsigned)le32(m + BATTLE_MON_OTID), plausible);
        emit(line);
        if (!plausible) all_plausible = 0;
        if (i == 0u && party_index < party_count) {
            const uint8_t *record = party + party_index * PARTY_RECORD_SIZE;
            uint32_t battle_pid = le32(m + BATTLE_MON_PERSONALITY);
            uint32_t battle_otid = le32(m + BATTLE_MON_OTID);
            unsigned pid_match = battle_pid == le32(record);
            unsigned otid_match = battle_otid == le32(record + 4u);
            unsigned level_match = m[BATTLE_MON_LEVEL] == record[0x54u];
            (void)snprintf(line, sizeof(line),
                "V13_PLAYER_BATTLER_PARTY_SLOT=%u\nV13_PLAYER_BATTLER_PID_MATCH=%u\nV13_PLAYER_BATTLER_OTID_MATCH=%u\nV13_PLAYER_BATTLER_LEVEL_MATCH=%u\n",
                party_index + 1u, pid_match, otid_match, level_match);
            emit(line);
            player_matches_party = pid_match && otid_match && level_match;
        } else if (i == 0u) {
            emit("V13_PLAYER_BATTLER_PARTY_INDEX=OUT_OF_RANGE\n");
        }
    }
    if (!all_plausible) {
        emit("V13_BATTLE_GLOBALS_STATUS=STRUCTURE_VALIDATION_FAILED\n");
        return;
    }
    if (!player_matches_party) {
        emit("V13_BATTLE_GLOBALS_STATUS=PLAYER_BATTLER_DOES_NOT_MATCH_LIVE_PARTY\n");
        return;
    }
    s_seen_battle_candidate = 1;
    emit("V13_BATTLE_GLOBALS_STATUS=PLAYER_BATTLER_MATCHES_LIVE_PARTY_AND_LAYOUT_INVARIANTS\n");
    emit("V13_BATTLE_ACTIVE_STATUS=PLAUSIBLE_CANDIDATE_TEMPORAL_ENTRY_EXIT_CONFIRMATION_REQUIRED\n");
    if (s_seen_battle_exit_after_candidate)
        emit("V13_BATTLE_TRANSITION=VALID_CANDIDATE_AND_LATER_NON_BATTLE_STATE_OBSERVED\n");
}

void pokemon_ram_diag_v13_init(struct mCore *core, PokemonRamDiagV13LogFn log_fn) {
    const struct mCoreMemoryBlock *blocks = NULL;
    size_t count, i;
    (void)core;
    s_log = log_fn;
    s_ready = 0;
    s_ewram = s_iwram = NULL;
    s_ewram_size = s_iwram_size = 0;
    if (!core || !core->listMemoryBlocks || !core->getMemoryBlock) {
        emit("V13_RAM_DIAG=CORE_MEMORY_API_UNAVAILABLE\n");
        return;
    }
    count = core->listMemoryBlocks(core, &blocks);
    for (i = 0; blocks && i < count; ++i) {
        size_t actual = 0;
        const uint8_t *memory = (const uint8_t *)core->getMemoryBlock(core, blocks[i].id, &actual);
        if (!memory) continue;
        if (blocks[i].start == EWRAM_START && actual == EWRAM_SIZE &&
            blocks[i].size == EWRAM_SIZE) {
            s_ewram = memory; s_ewram_size = actual;
        } else if (blocks[i].start == IWRAM_START && actual == IWRAM_SIZE &&
                   blocks[i].size == IWRAM_SIZE) {
            s_iwram = memory; s_iwram_size = actual;
        }
    }
    s_ready = s_ewram && s_iwram && s_ewram_size == EWRAM_SIZE &&
              s_iwram_size == IWRAM_SIZE;
    emit(s_ready ? "V13_RAM_BLOCKS=VALIDATED_READ_ONLY_POINTERS\n"
                 : "V13_RAM_BLOCKS=REQUIRED_BLOCK_MISSING_OR_SIZE_MISMATCH\n");
    if (s_ready) {
        sample_objects();
        sample_battle();
    }
}

void pokemon_ram_diag_v13_sample(uint32_t frame) {
    char line[96];
    if (!s_ready) return;
    (void)snprintf(line, sizeof(line), "V13_SAMPLE_FRAME=%u\n", (unsigned)frame);
    emit(line);
    sample_objects();
    sample_battle();
}
