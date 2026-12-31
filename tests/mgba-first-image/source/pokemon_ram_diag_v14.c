#include "pokemon_ram_diag_v14.h"
#include <stdio.h>
#include <string.h>

#define EWRAM_START 0x02000000u
#define EWRAM_SIZE  0x00040000u
#define IWRAM_START 0x03000000u
#define IWRAM_SIZE  0x00008000u

/* Emerald Rev 0 globals; all reads are bounded and read-only. */
#define V14_GOBJECT_EVENTS 0x02037350u
#define V14_OBJECT_COUNT 16u
#define V14_OBJECT_SIZE 0x24u
#define V14_GPLAYER_AVATAR (V14_GOBJECT_EVENTS + V14_OBJECT_COUNT * V14_OBJECT_SIZE)
#define V14_BATTLE_FLAGS 0x02022FECu
#define V14_BATTLERS_COUNT 0x0202406Cu
#define V14_PARTY_INDEXES 0x0202406Eu
#define V14_BATTLE_MONS 0x02024084u
#define V14_PARTY_COUNT 0x020244E9u
#define V14_PARTY 0x020244ECu

/* pret/pokeemerald include/main.h: gMain=0x030022C0, inBattle bit at +0x439. */
#define V14_GMAIN 0x030022C0u
#define V14_GMAIN_IN_BATTLE_OFFSET 0x439u
#define V14_GMAIN_IN_BATTLE_MASK 0x02u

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
#define POKEDEX_SPECIES_LIMIT 411u

static PokemonRamDiagV14LogFn s_log;
static const uint8_t *s_ewram, *s_iwram;
static size_t s_ewram_size, s_iwram_size;
static int s_ready;
static int s_have_battle_state;
static int s_last_in_battle;
static int s_seen_battle_entry;
static int s_seen_battle_exit;

static uint16_t le16(const uint8_t *p) {
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}
static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static void emit(const char *line) { if (s_log) s_log(line); }
static void number(const char *key, uint32_t value) {
    char line[144];
    (void)snprintf(line, sizeof(line), "%s=%u\n", key, (unsigned)value);
    emit(line);
}
static int range_ok(uint32_t address, uint32_t length) {
    if (address >= IWRAM_START && address <= IWRAM_START + IWRAM_SIZE)
        return length <= IWRAM_START + IWRAM_SIZE - address;
    if (address >= EWRAM_START && address <= EWRAM_START + EWRAM_SIZE)
        return length <= EWRAM_START + EWRAM_SIZE - address;
    return 0;
}
static const uint8_t *at(uint32_t address, uint32_t length) {
    if (!s_ready || !range_ok(address, length)) return NULL;
    /* IWRAM must be tested before EWRAM: 0x03xxxxxx also exceeds EWRAM_START. */
    if (address >= IWRAM_START && address < IWRAM_START + IWRAM_SIZE)
        return s_iwram + (address - IWRAM_START);
    if (address >= EWRAM_START && address < EWRAM_START + EWRAM_SIZE)
        return s_ewram + (address - EWRAM_START);
    return NULL;
}

static void sample_objects(void) {
    const uint8_t *objects = at(V14_GOBJECT_EVENTS, V14_OBJECT_COUNT * V14_OBJECT_SIZE);
    const uint8_t *avatar = at(V14_GPLAYER_AVATAR, 8u);
    unsigned i, active = 0, players = 0;
    unsigned avatar_id;
    char line[208];
    if (!objects) { emit("V14_OBJECT_EVENTS=OUT_OF_RANGE\n"); return; }
    emit("V14_OBJECT_LAYOUT=POKEEMERALD_OBJECTEVENT_0x24_CANDIDATE\n");
    for (i = 0; i < V14_OBJECT_COUNT; ++i) {
        const uint8_t *o = objects + i * V14_OBJECT_SIZE;
        unsigned is_active = o[0] & 1u;
        unsigned is_player = o[2] & 1u;
        if (!is_active) continue;
        ++active;
        if (is_player) ++players;
        (void)snprintf(line, sizeof(line),
            "V14_OBJECT_SLOT=%u,ACTIVE=%u,IS_PLAYER=%u,LOCAL_ID=%u,MAP_NUM=%u,MAP_GROUP=%u,INITIAL_X=%d,INITIAL_Y=%d,CURRENT_X=%d,CURRENT_Y=%d\n",
            i, is_active, is_player, (unsigned)o[8], (unsigned)o[9],
            (unsigned)o[10], (int16_t)le16(o + 0x0C),
            (int16_t)le16(o + 0x0E), (int16_t)le16(o + 0x10),
            (int16_t)le16(o + 0x12));
        emit(line);
    }
    number("V14_OBJECT_ACTIVE_COUNT", active);
    number("V14_OBJECT_IS_PLAYER_COUNT", players);
    if (!avatar) { emit("V14_PLAYER_AVATAR_CANDIDATE=OUT_OF_RANGE\n"); return; }
    avatar_id = avatar[5];
    number("V14_PLAYER_AVATAR_FLAGS_RAW", avatar[0]);
    number("V14_PLAYER_AVATAR_OBJECT_EVENT_ID_RAW", avatar_id);
    if (avatar_id >= V14_OBJECT_COUNT) {
        emit("V14_PLAYER_AVATAR_STATUS=OBJECT_EVENT_ID_OUT_OF_RANGE\n");
        return;
    }
    {
        const uint8_t *o = objects + avatar_id * V14_OBJECT_SIZE;
        unsigned is_active = o[0] & 1u;
        unsigned is_player = o[2] & 1u;
        (void)snprintf(line, sizeof(line),
            "V14_PLAYER_AVATAR_REFERENCED_OBJECT_ACTIVE=%u\nV14_PLAYER_AVATAR_REFERENCED_OBJECT_IS_PLAYER=%u\nV14_PLAYER_AVATAR_REFERENCED_OBJECT_CURRENT_X=%d\nV14_PLAYER_AVATAR_REFERENCED_OBJECT_CURRENT_Y=%d\n",
            is_active, is_player, (int16_t)le16(o + 0x10),
            (int16_t)le16(o + 0x12));
        emit(line);
        if (is_active && is_player && players == 1u)
            emit("V14_PLAYER_OBJECT_IDENTITY=CONSISTENT_AVATAR_INDEX_AND_UNIQUE_ISPLAYER_FLAG\n");
        else
            emit("V14_PLAYER_OBJECT_IDENTITY=NOT_VALIDATED\n");
    }
    emit("V14_PLAYER_AVATAR_ADDRESS_BASIS=GOBJECTEVENTS_PLUS_16_TIMES_0x24_CANDIDATE_NOT_LINKER_MAP_CONFIRMED\n");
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

static int read_in_battle(unsigned *raw_byte) {
    const uint8_t *gmain = at(V14_GMAIN, V14_GMAIN_IN_BATTLE_OFFSET + 1u);
    if (!gmain) return -1;
    *raw_byte = gmain[V14_GMAIN_IN_BATTLE_OFFSET];
    return ((*raw_byte & V14_GMAIN_IN_BATTLE_MASK) != 0u) ? 1 : 0;
}

static void sample_battle(uint32_t frame) {
    const uint8_t *flags_p = at(V14_BATTLE_FLAGS, 4u);
    const uint8_t *count_p = at(V14_BATTLERS_COUNT, 1u);
    const uint8_t *indexes, *mons, *party_count_p, *party;
    unsigned gmain_byte = 0;
    int in_battle = read_in_battle(&gmain_byte);
    uint32_t flags;
    unsigned count, party_count, i;
    int all_plausible = 1, player_matches_party = 0;
    char line[240];

    if (in_battle < 0) {
        emit("V14_GMAIN_IN_BATTLE=UNAVAILABLE_IWRAM_READ_FAILED\n");
        emit("V14_BATTLE_ACTIVE_STATUS=NOT_CONFIRMED\n");
        return;
    }
    number("V14_GMAIN_IN_BATTLE_RAW_BYTE", gmain_byte);
    number("V14_GMAIN_IN_BATTLE", (unsigned)in_battle);
    if (!s_have_battle_state) {
        s_have_battle_state = 1;
        s_last_in_battle = in_battle;
        emit(in_battle ? "V14_BATTLE_TRANSITION=IN_BATTLE_AT_FIRST_SAMPLE\n"
                       : "V14_BATTLE_STATE=OUTSIDE_BATTLE_AT_FIRST_SAMPLE\n");
    } else if (in_battle != s_last_in_battle) {
        if (in_battle) {
            s_seen_battle_entry = 1;
            (void)snprintf(line, sizeof(line),
                "V14_BATTLE_TRANSITION=ENTERED_AT_FRAME_%u\n", (unsigned)frame);
        } else {
            s_seen_battle_exit = 1;
            (void)snprintf(line, sizeof(line),
                "V14_BATTLE_TRANSITION=EXITED_AT_FRAME_%u\n", (unsigned)frame);
        }
        emit(line);
        s_last_in_battle = in_battle;
    } else {
        emit(in_battle ? "V14_BATTLE_STATE=IN_BATTLE_STABLE\n"
                       : "V14_BATTLE_STATE=OUTSIDE_BATTLE_STABLE\n");
    }

    if (!in_battle) {
        emit("V14_BATTLE_ACTIVE_STATUS=NOT_IN_BATTLE_GMAIN_CONFIRMED\n");
        if (s_seen_battle_entry && s_seen_battle_exit)
            emit("V14_BATTLE_LIFECYCLE=ENTRY_AND_EXIT_CONFIRMED_BY_GMAIN\n");
        return;
    }

    if (!flags_p || !count_p) {
        emit("V14_BATTLE_GLOBALS=OUT_OF_RANGE\n");
        emit("V14_BATTLE_ACTIVE_STATUS=GMAIN_ACTIVE_BATTLE_GLOBALS_UNAVAILABLE\n");
        return;
    }
    flags = le32(flags_p);
    count = *count_p;
    number("V14_BATTLE_TYPE_FLAGS", flags);
    number("V14_BATTLERS_COUNT", count);
    indexes = at(V14_PARTY_INDEXES, 8u);
    party_count_p = at(V14_PARTY_COUNT, 1u);
    if (!indexes || !party_count_p) {
        emit("V14_BATTLE_CROSSCHECK=PARTY_METADATA_UNAVAILABLE\n");
        return;
    }
    party_count = *party_count_p;
    number("V14_BATTLE_PLAYER_PARTY_COUNT", party_count);
    if ((count != 2u && count != 4u) || flags == 0u ||
        party_count == 0u || party_count > 6u) {
        emit("V14_BATTLE_GLOBALS_STATUS=INCONSISTENT_WITH_GMAIN_IN_BATTLE\n");
        emit("V14_BATTLE_ACTIVE_STATUS=GMAIN_ACTIVE_BUT_BATTLE_LAYOUT_UNVALIDATED\n");
        return;
    }
    mons = at(V14_BATTLE_MONS, count * BATTLE_MON_SIZE);
    party = at(V14_PARTY, party_count * PARTY_RECORD_SIZE);
    if (!mons || !party) {
        emit("V14_BATTLE_GLOBALS_STATUS=DATA_OUT_OF_RANGE\n");
        return;
    }
    for (i = 0; i < count; ++i) {
        const uint8_t *m = mons + i * BATTLE_MON_SIZE;
        unsigned party_index = le16(indexes + i * 2u);
        unsigned plausible = battle_mon_plausible(m);
        (void)snprintf(line, sizeof(line),
            "V14_BATTLER=%u,SPECIES=%u,LEVEL=%u,HP=%u,MAX_HP=%u,TYPE1=%u,TYPE2=%u,PARTY_INDEX=%u,PID=%08X,OTID=%08X,PLAUSIBLE=%u\n",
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
                "V14_PLAYER_BATTLER_PARTY_SLOT=%u\nV14_PLAYER_BATTLER_PID_MATCH=%u\nV14_PLAYER_BATTLER_OTID_MATCH=%u\nV14_PLAYER_BATTLER_LEVEL_MATCH=%u\n",
                party_index + 1u, pid_match, otid_match, level_match);
            emit(line);
            player_matches_party = pid_match && otid_match && level_match;
        } else if (i == 0u) {
            emit("V14_PLAYER_BATTLER_PARTY_INDEX=OUT_OF_RANGE\n");
        }
    }
    if (!all_plausible) {
        emit("V14_BATTLE_GLOBALS_STATUS=STRUCTURE_VALIDATION_FAILED\n");
        emit("V14_BATTLE_ACTIVE_STATUS=GMAIN_ACTIVE_BUT_BATTLER_DATA_INVALID\n");
        return;
    }
    if (!player_matches_party) {
        emit("V14_BATTLE_GLOBALS_STATUS=PLAYER_BATTLER_DOES_NOT_MATCH_LIVE_PARTY\n");
        emit("V14_BATTLE_ACTIVE_STATUS=GMAIN_ACTIVE_BUT_PLAYER_MATCH_FAILED\n");
        return;
    }
    emit("V14_BATTLE_GLOBALS_STATUS=PLAYER_BATTLER_MATCHES_LIVE_PARTY_AND_LAYOUT_INVARIANTS\n");
    emit("V14_BATTLE_ACTIVE_STATUS=ACTIVE_CONFIRMED_GMAIN_AND_PLAYER_MATCH\n");
    if (s_seen_battle_entry && s_seen_battle_exit)
        emit("V14_BATTLE_LIFECYCLE=ENTRY_AND_EXIT_CONFIRMED_BY_GMAIN\n");
}

void pokemon_ram_diag_v14_init(struct mCore *core, PokemonRamDiagV14LogFn log_fn) {
    const struct mCoreMemoryBlock *blocks = NULL;
    size_t count, i;
    (void)core;
    s_log = log_fn;
    s_ready = 0;
    s_ewram = s_iwram = NULL;
    s_ewram_size = s_iwram_size = 0;
    s_have_battle_state = s_last_in_battle = 0;
    s_seen_battle_entry = s_seen_battle_exit = 0;
    if (!core || !core->listMemoryBlocks || !core->getMemoryBlock) {
        emit("V14_RAM_DIAG=CORE_MEMORY_API_UNAVAILABLE\n");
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
    emit(s_ready ? "V14_RAM_BLOCKS=VALIDATED_READ_ONLY_POINTERS\n"
                 : "V14_RAM_BLOCKS=REQUIRED_BLOCK_MISSING_OR_SIZE_MISMATCH\n");
    if (s_ready) {
        sample_objects();
        sample_battle(0u);
    }
}

void pokemon_ram_diag_v14_sample(uint32_t frame) {
    char line[96];
    if (!s_ready) return;
    (void)snprintf(line, sizeof(line), "V14_SAMPLE_FRAME=%u\n", (unsigned)frame);
    emit(line);
    sample_objects();
    sample_battle(frame);
}
