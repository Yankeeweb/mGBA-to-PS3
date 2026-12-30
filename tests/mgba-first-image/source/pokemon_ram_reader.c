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
static int s_target_profile_validated;

static void emit(const char *line) {
    if (s_log) s_log(line);
}

static void emit_u32(const char *key, uint32_t value) {
    char line[112];
    (void)snprintf(line, sizeof(line), "%s=%u\n", key, (unsigned)value);
    emit(line);
}

static int emit_rom_identity(struct mCore *core) {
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
        return 0;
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
    {
        static const uint8_t expected_sha1[20] = {
            0xFE, 0x15, 0x58, 0xA3, 0xDC, 0xB0, 0x36, 0x0A, 0xB5, 0x58,
            0x96, 0x9E, 0x09, 0xB6, 0x90, 0x88, 0x8B, 0x84, 0x6D, 0xD9
        };
        return memcmp(digest, expected_sha1, sizeof(expected_sha1)) == 0;
    }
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

    emit("POKEMON_SAVEBLOCK_CANDIDATE_READER_V2\n");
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
    s_target_profile_validated =
        code[0] == 'B' && code[1] == 'P' && code[2] == 'E' && code[3] == 'S' &&
        revision == 0 && core->romSize && core->romSize(core) == 16777216u &&
        emit_rom_identity(core);
    emit(s_target_profile_validated
         ? "ROM_PROFILE=BPES_REV0_SHA1_CAPTURE_MATCH\n"
         : "ROM_PROFILE=UNVALIDATED_NO_POINTER_SCAN\n");
    if (!s_target_profile_validated) {
        emit("RAM_READER_STATUS=DISABLED_PROFILE_MISMATCH\n");
        return;
    }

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



/* BPES/BPEE/BPED/BPEF/BPEI retail Emerald share this RAM layout. */
#define IWRAM_SAVE1_PTR_SLOT 0x03005D8Cu
#define IWRAM_SAVE2_PTR_SLOT 0x03005D90u
#define IWRAM_STORAGE_PTR_SLOT 0x03005D94u
#define SAVE1_SIZE 0x3D88u
#define SAVE2_SIZE 0x0F2Cu
#define POKEDEX_FLAG_BYTES 52u
#define POKEDEX_SPECIES_LIMIT 386u

static uint32_t s_previous_delta_12;
static uint32_t s_previous_delta_13;
static int s_have_previous_deltas;

static uint16_t read_le16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t read_le32(const uint8_t *p) {
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static int pointer_has_range(uint32_t address, uint32_t bytes) {
    uint32_t end = GBA_EWRAM_START + 0x40000u;
    return address >= GBA_EWRAM_START &&
           address <= end &&
           (address & 3u) == 0 &&
           bytes <= end - address;
}

static unsigned count_bits(const uint8_t *data, size_t length) {
    unsigned count = 0;
    size_t i;
    for (i = 0; i < length; ++i) {
        uint8_t v = data[i];
        while (v) {
            count += v & 1u;
            v >>= 1;
        }
    }
    return count;
}

static int owned_is_subset_of_seen(const uint8_t *owned,
                                   const uint8_t *seen,
                                   size_t length) {
    size_t i;
    for (i = 0; i < length; ++i) {
        if ((owned[i] & (uint8_t)~seen[i]) != 0) return 0;
    }
    return 1;
}

static void emit_hex32(const char *key, uint32_t value) {
    char line[112];
    (void)snprintf(line, sizeof(line), "%s=0x%08X\n",
                   key, (unsigned)value);
    emit(line);
}

static void validate_saveblock1(const uint8_t *ewram, uint32_t address) {
    uint32_t offset = address - GBA_EWRAM_START;
    const uint8_t *save = ewram + offset;
    int16_t x = (int16_t)read_le16(save + 0x00);
    int16_t y = (int16_t)read_le16(save + 0x02);
    int map_group = (int8_t)save[0x04];
    int map_num = (int8_t)save[0x05];
    unsigned party_count = save[0x234];
    int coords_ok = x >= -512 && x <= 512 && y >= -512 && y <= 512;
    int map_ok = map_group >= 0 && map_group <= 127 &&
                 map_num >= 0 && map_num <= 127;
    int party_ok = party_count <= 6;
    char line[128];

    (void)snprintf(line, sizeof(line), "SAVE1_POS_X=%d\n", x); emit(line);
    (void)snprintf(line, sizeof(line), "SAVE1_POS_Y=%d\n", y); emit(line);
    (void)snprintf(line, sizeof(line), "SAVE1_MAP_GROUP=%d\n", map_group); emit(line);
    (void)snprintf(line, sizeof(line), "SAVE1_MAP_NUM=%d\n", map_num); emit(line);
    (void)snprintf(line, sizeof(line), "SAVE1_PARTY_COUNT=%u\n", party_count); emit(line);
    emit(coords_ok ? "SAVE1_COORDS_CHECK=PLAUSIBLE\n"
                   : "SAVE1_COORDS_CHECK=OUT_OF_EXPECTED_RANGE\n");
    emit(map_ok ? "SAVE1_MAP_CHECK=PLAUSIBLE\n"
                : "SAVE1_MAP_CHECK=OUT_OF_EXPECTED_RANGE\n");
    emit(party_ok ? "SAVE1_PARTY_COUNT_CHECK=VALID\n"
                  : "SAVE1_PARTY_COUNT_CHECK=INVALID\n");
    emit(coords_ok && map_ok && party_ok
         ? "SAVE1_STRUCTURE_CHECK=PLAUSIBLE\n"
         : "SAVE1_STRUCTURE_CHECK=FAILED\n");
}

static void validate_saveblock2(const uint8_t *ewram, uint32_t address) {
    uint32_t offset = address - GBA_EWRAM_START;
    const uint8_t *save = ewram + offset;
    const uint8_t *pokedex = save + 0x18;
    const uint8_t *owned = pokedex + 0x10;
    const uint8_t *seen = pokedex + 0x44;
    unsigned owned_count = count_bits(owned, POKEDEX_FLAG_BYTES);
    unsigned seen_count = count_bits(seen, POKEDEX_FLAG_BYTES);
    unsigned mode = pokedex[0x01];
    unsigned national_magic = pokedex[0x02];
    unsigned gender = save[0x08];
    int dex_header_ok = mode <= 1 &&
        (national_magic == 0 || national_magic == 0xDA);
    int dex_counts_ok = owned_count <= POKEDEX_SPECIES_LIMIT &&
        seen_count <= POKEDEX_SPECIES_LIMIT &&
        owned_count <= seen_count;
    int dex_subset_ok = owned_is_subset_of_seen(
        owned, seen, POKEDEX_FLAG_BYTES);
    int gender_ok = gender <= 1;
    char line[128];

    (void)snprintf(line, sizeof(line), "SAVE2_PLAYER_GENDER=%u\n", gender); emit(line);
    (void)snprintf(line, sizeof(line), "SAVE2_DEX_MODE=%u\n", mode); emit(line);
    (void)snprintf(line, sizeof(line), "SAVE2_NATIONAL_MAGIC=0x%02X\n",
                   national_magic); emit(line);
    (void)snprintf(line, sizeof(line), "SAVE2_DEX_OWNED_COUNT=%u\n",
                   owned_count); emit(line);
    (void)snprintf(line, sizeof(line), "SAVE2_DEX_SEEN_COUNT=%u\n",
                   seen_count); emit(line);
    emit(gender_ok ? "SAVE2_GENDER_CHECK=VALID\n"
                   : "SAVE2_GENDER_CHECK=INVALID\n");
    emit(dex_header_ok ? "SAVE2_DEX_HEADER_CHECK=PLAUSIBLE\n"
                       : "SAVE2_DEX_HEADER_CHECK=FAILED\n");
    emit(dex_counts_ok ? "SAVE2_DEX_COUNTS_CHECK=PLAUSIBLE\n"
                       : "SAVE2_DEX_COUNTS_CHECK=FAILED\n");
    emit(dex_subset_ok ? "SAVE2_OWNED_SUBSET_SEEN_CHECK=VALID\n"
                       : "SAVE2_OWNED_SUBSET_SEEN_CHECK=FAILED\n");
    emit(gender_ok && dex_header_ok && dex_counts_ok && dex_subset_ok
         ? "SAVE2_STRUCTURE_CHECK=PLAUSIBLE\n"
         : "SAVE2_STRUCTURE_CHECK=FAILED\n");
}


#define PARTY_COUNT_OFFSET 0x234u
#define PARTY_DATA_OFFSET  0x238u
#define PARTY_RECORD_SIZE  100u
#define PARTY_BOX_DATA_OFFSET 0x20u
#define PARTY_SUBSTRUCTURE_SIZE 12u

static uint32_t s_last_party_hash;
static int s_have_party_hash;

static void decode_party_record(const uint8_t *record, unsigned slot) {
    static const char *orders[24] = {
        "GAEM", "GAME", "GEAM", "GEMA", "GMAE", "GMEA",
        "AGEM", "AGME", "AEGM", "AEMG", "AMGE", "AMEG",
        "EGAM", "EGMA", "EAGM", "EAMG", "EMGA", "EMAG",
        "MGAE", "MGEA", "MAGE", "MAEG", "MEGA", "MEAG"
    };
    uint8_t decrypted[48];
    const uint8_t *logical[4] = { NULL, NULL, NULL, NULL };
    const char *order;
    uint32_t personality = read_le32(record + 0x00);
    uint32_t ot_id = read_le32(record + 0x04);
    uint32_t key = personality ^ ot_id;
    uint16_t stored_checksum = read_le16(record + 0x1C);
    uint32_t sum = 0;
    uint16_t species = 0, moves[4] = {0, 0, 0, 0};
    unsigned i;
    char line[160];
    uint32_t hash = 2166136261u;

    for (i = 0; i < 48u; i += 4u) {
        uint32_t word = read_le32(record + PARTY_BOX_DATA_OFFSET + i) ^ key;
        decrypted[i + 0u] = (uint8_t)word;
        decrypted[i + 1u] = (uint8_t)(word >> 8);
        decrypted[i + 2u] = (uint8_t)(word >> 16);
        decrypted[i + 3u] = (uint8_t)(word >> 24);
    }
    order = orders[personality % 24u];
    for (i = 0; i < 4u; ++i) {
        unsigned logical_index = order[i] == 'G' ? 0u :
                                 order[i] == 'A' ? 1u :
                                 order[i] == 'E' ? 2u : 3u;
        logical[logical_index] = decrypted + i * PARTY_SUBSTRUCTURE_SIZE;
    }
    for (i = 0; i < 48u; i += 2u) sum += read_le16(decrypted + i);
    sum &= 0xFFFFu;

    if (logical[0]) species = read_le16(logical[0] + 0x00);
    if (logical[1]) {
        for (i = 0; i < 4u; ++i) moves[i] = read_le16(logical[1] + i * 2u);
    }
    for (i = 0; i < PARTY_RECORD_SIZE; ++i) {
        hash ^= record[i];
        hash *= 16777619u;
    }

    (void)snprintf(line, sizeof(line), "PARTY_SLOT=%u\n", slot + 1u); emit(line);
    (void)snprintf(line, sizeof(line), "PARTY_PID=0x%08X\n", (unsigned)personality); emit(line);
    (void)snprintf(line, sizeof(line), "PARTY_OTID=0x%08X\n", (unsigned)ot_id); emit(line);
    (void)snprintf(line, sizeof(line), "PARTY_SPECIES=%u\n", (unsigned)species); emit(line);
    (void)snprintf(line, sizeof(line), "PARTY_LEVEL=%u\n", (unsigned)record[0x54]); emit(line);
    (void)snprintf(line, sizeof(line), "PARTY_MOVE_1=%u\nPARTY_MOVE_2=%u\nPARTY_MOVE_3=%u\nPARTY_MOVE_4=%u\n",
                   (unsigned)moves[0], (unsigned)moves[1],
                   (unsigned)moves[2], (unsigned)moves[3]); emit(line);
    (void)snprintf(line, sizeof(line), "PARTY_CHECKSUM_STORED=0x%04X\n",
                   (unsigned)stored_checksum); emit(line);
    (void)snprintf(line, sizeof(line), "PARTY_CHECKSUM_CALCULATED=0x%04X\n",
                   (unsigned)sum); emit(line);
    emit(sum == stored_checksum ? "PARTY_CHECKSUM=VALID\n"
                                : "PARTY_CHECKSUM=INVALID\n");
    (void)snprintf(line, sizeof(line), "PARTY_RECORD_FNV1A=0x%08X\n",
                   (unsigned)hash); emit(line);
}

static void inspect_party(const uint8_t *ewram, uint32_t save1_address) {
    uint32_t offset = save1_address - GBA_EWRAM_START;
    const uint8_t *save = ewram + offset;
    unsigned count = save[PARTY_COUNT_OFFSET];
    unsigned slot;
    uint32_t hash = 2166136261u;
    char line[96];

    if (count > 6u || PARTY_DATA_OFFSET + count * PARTY_RECORD_SIZE > SAVE1_SIZE) {
        emit("PARTY_READ_STATUS=INVALID_COUNT_OR_RANGE\n");
        return;
    }
    for (slot = 0; slot < count; ++slot) {
        const uint8_t *record = save + PARTY_DATA_OFFSET + slot * PARTY_RECORD_SIZE;
        unsigned i;
        for (i = 0; i < PARTY_RECORD_SIZE; ++i) {
            hash ^= record[i];
            hash *= 16777619u;
        }
    }
    if (!s_have_party_hash || hash != s_last_party_hash) {
        (void)snprintf(line, sizeof(line), "PARTY_COUNT=%u\n", count); emit(line);
        emit("PARTY_RECORD_FORMAT=GEN3_100_BYTE_PARTY\n");
        for (slot = 0; slot < count; ++slot) {
            decode_party_record(save + PARTY_DATA_OFFSET + slot * PARTY_RECORD_SIZE, slot);
        }
        s_last_party_hash = hash;
        s_have_party_hash = 1;
    }
    emit("PARTY_READ_STATUS=READ_ONLY_DECODE_COMPLETE\n");
}

static void inspect_saveblock_pointers(uint32_t frame) {
    size_t iwram_size = 0, ewram_size = 0;
    const uint8_t *iwram;
    const uint8_t *ewram;
    uint32_t slot1 = IWRAM_SAVE1_PTR_SLOT - GBA_IWRAM_START;
    uint32_t slot2 = IWRAM_SAVE2_PTR_SLOT - GBA_IWRAM_START;
    uint32_t slot3 = IWRAM_STORAGE_PTR_SLOT - GBA_IWRAM_START;
    uint32_t ptr1, ptr2, ptr3;
    int valid1, valid2, valid3;
    char line[160];

    if (!s_core || !s_iwram.found || !s_ewram.found) return;
    iwram = (const uint8_t *)s_core->getMemoryBlock(
        s_core, s_iwram.id, &iwram_size);
    ewram = (const uint8_t *)s_core->getMemoryBlock(
        s_core, s_ewram.id, &ewram_size);
    if (!iwram || !ewram || iwram_size != 0x8000u ||
        ewram_size != 0x40000u || iwram_size < slot3 + 4u) {
        emit("SAVE_POINTER_READ_STATUS=MEMORY_UNAVAILABLE\n");
        return;
    }

    ptr1 = read_le32(iwram + slot1);
    ptr2 = read_le32(iwram + slot2);
    ptr3 = read_le32(iwram + slot3);
    valid1 = pointer_has_range(ptr1, SAVE1_SIZE);
    valid2 = pointer_has_range(ptr2, SAVE2_SIZE);
    valid3 = pointer_has_range(ptr3, 4u);

    (void)snprintf(line, sizeof(line), "SAVE_POINTER_SAMPLE_FRAME=%u\n",
                   (unsigned)frame); emit(line);
    emit_hex32("G_SAVE_BLOCK1_PTR_SLOT", IWRAM_SAVE1_PTR_SLOT);
    emit_hex32("G_SAVE_BLOCK1_PTR", ptr1);
    emit_hex32("G_SAVE_BLOCK2_PTR_SLOT", IWRAM_SAVE2_PTR_SLOT);
    emit_hex32("G_SAVE_BLOCK2_PTR", ptr2);
    emit_hex32("G_POKEMON_STORAGE_PTR_SLOT", IWRAM_STORAGE_PTR_SLOT);
    emit_hex32("G_POKEMON_STORAGE_PTR", ptr3);

    emit(valid1 ? "SAVE1_POINTER_RANGE=VALID\n"
                : "SAVE1_POINTER_RANGE=INVALID\n");
    emit(valid2 ? "SAVE2_POINTER_RANGE=VALID\n"
                : "SAVE2_POINTER_RANGE=INVALID\n");
    emit(valid3 ? "STORAGE_POINTER_RANGE=VALID\n"
                : "STORAGE_POINTER_RANGE=INVALID\n");

    if (valid1) {
        (void)snprintf(line, sizeof(line), "SAVE1_EWRAM_OFFSET=0x%05X\n",
                       (unsigned)(ptr1 - GBA_EWRAM_START)); emit(line);
        validate_saveblock1(ewram, ptr1);
        inspect_party(ewram, ptr1);
    }
    if (valid2) {
        (void)snprintf(line, sizeof(line), "SAVE2_EWRAM_OFFSET=0x%05X\n",
                       (unsigned)(ptr2 - GBA_EWRAM_START)); emit(line);
        validate_saveblock2(ewram, ptr2);
    }
    if (valid3) {
        (void)snprintf(line, sizeof(line), "STORAGE_EWRAM_OFFSET=0x%05X\n",
                       (unsigned)(ptr3 - GBA_EWRAM_START)); emit(line);
    }

    if (valid1 && valid2 && valid3) {
        uint32_t delta12 = ptr2 - ptr1;
        uint32_t delta13 = ptr3 - ptr1;
        (void)snprintf(line, sizeof(line), "SAVE_POINTER_DELTA_2_MINUS_1=0x%08X\n",
                       (unsigned)delta12); emit(line);
        (void)snprintf(line, sizeof(line), "SAVE_POINTER_DELTA_3_MINUS_1=0x%08X\n",
                       (unsigned)delta13); emit(line);
        if (!s_have_previous_deltas) {
            s_previous_delta_12 = delta12;
            s_previous_delta_13 = delta13;
            s_have_previous_deltas = 1;
            emit("SAVE_POINTER_RELATION=BASELINE_CAPTURED\n");
        } else if (delta12 == s_previous_delta_12 &&
                   delta13 == s_previous_delta_13) {
            emit("SAVE_POINTER_RELATION=STABLE\n");
        } else {
            emit("SAVE_POINTER_RELATION=CHANGED\n");
            s_previous_delta_12 = delta12;
            s_previous_delta_13 = delta13;
        }
    } else {
        emit("SAVE_POINTER_RELATION=NOT_EVALUATED\n");
    }

    emit(valid1 && valid2 && valid3
         ? "SAVE_POINTER_READ_STATUS=ALL_THREE_IN_EWRAM\n"
         : "SAVE_POINTER_READ_STATUS=ONE_OR_MORE_INVALID\n");
}


#if defined(MGBA_POKEMON_BATTLE_SCAN_V6) || defined(MGBA_POKEMON_BATTLE_SCAN_V7) || defined(MGBA_POKEMON_BATTLE_LAYOUT_AUDIT_V8) || defined(MGBA_POKEMON_BATTLE_LAYOUT_AUDIT_V9)
/* Pokémon Emerald's BattlePokemon layout, verified against pret/pokeemerald
 * include/pokemon.h. Scan only for a live battler-0 record whose PID, OTID,
 * and species match a checksum-valid party record. This avoids fixed EWRAM
 * addresses and does not write to emulated memory. */
#define BATTLE_MON_SIZE 0x58u
#define BATTLE_MON_SPECIES 0x00u
#define BATTLE_MON_MOVES 0x0Cu
#define BATTLE_MON_HP 0x28u
#define BATTLE_MON_LEVEL 0x2Au
#define BATTLE_MON_MAX_HP 0x2Cu
#define BATTLE_MON_TYPES 0x21u
#define BATTLE_MON_PERSONALITY 0x48u
#define BATTLE_MON_OTID 0x54u
#define BATTLE_MOVE_LIMIT 354u

static int battle_mon_plausible(const uint8_t *mon) {
    unsigned species = read_le16(mon + BATTLE_MON_SPECIES);
    unsigned hp = read_le16(mon + BATTLE_MON_HP);
    unsigned max_hp = read_le16(mon + BATTLE_MON_MAX_HP);
    unsigned level = mon[BATTLE_MON_LEVEL];
    unsigned i;
    if (species == 0 || species > POKEDEX_SPECIES_LIMIT ||
        level == 0 || level > 100 || max_hp == 0 || max_hp > 999 ||
        hp > max_hp || mon[BATTLE_MON_TYPES] > 17 ||
        mon[BATTLE_MON_TYPES + 1u] > 17) return 0;
    for (i = 0; i < 4u; ++i) {
        if (read_le16(mon + BATTLE_MON_MOVES + i * 2u) > BATTLE_MOVE_LIMIT)
            return 0;
    }
    return 1;
}

#if defined(MGBA_POKEMON_BATTLE_SCAN_V7) || defined(MGBA_POKEMON_BATTLE_LAYOUT_AUDIT_V8) || defined(MGBA_POKEMON_BATTLE_LAYOUT_AUDIT_V9)
static uint32_t s_battle_encounter_sequence;
static uint32_t s_last_opponent_pid;
static uint32_t s_last_opponent_otid;
static uint16_t s_last_opponent_species;
static int s_have_last_opponent;
#endif

static int party_identity_matches_battle_mon(const uint8_t *record,
                                             const uint8_t *battle_mon) {
    static const char orders[24][5] = {
        "GAEM", "GAME", "GEAM", "GEMA", "GMAE", "GMEA",
        "AGEM", "AGME", "AEGM", "AEMG", "AMGE", "AMEG",
        "EGAM", "EGMA", "EAGM", "EAMG", "EMGA", "EMAG",
        "MGAE", "MGEA", "MAGE", "MAEG", "MEGA", "MEAG"
    };
    uint32_t personality = read_le32(record);
    uint32_t ot_id = read_le32(record + 4u);
    uint32_t key = personality ^ ot_id;
    uint8_t decrypted[48];
    const uint8_t *growth = NULL;
    uint32_t checksum = 0;
    unsigned i;
    uint16_t species;

    if (personality != read_le32(battle_mon + BATTLE_MON_PERSONALITY) ||
        ot_id != read_le32(battle_mon + BATTLE_MON_OTID) ||
        record[0x54] != battle_mon[BATTLE_MON_LEVEL]) return 0;

    for (i = 0; i < 48u; i += 4u) {
        uint32_t word = read_le32(record + PARTY_BOX_DATA_OFFSET + i) ^ key;
        decrypted[i] = (uint8_t)word;
        decrypted[i + 1u] = (uint8_t)(word >> 8);
        decrypted[i + 2u] = (uint8_t)(word >> 16);
        decrypted[i + 3u] = (uint8_t)(word >> 24);
    }
    for (i = 0; i < 48u; i += 2u) checksum += read_le16(decrypted + i);
    checksum &= 0xFFFFu;
    if (checksum != read_le16(record + 0x1Cu)) return 0;

    for (i = 0; i < 4u; ++i) {
        const char order = orders[personality % 24u][i];
        if (order == 'G') growth = decrypted + i * PARTY_SUBSTRUCTURE_SIZE;
    }
    if (!growth) return 0;
    species = read_le16(growth);
    return species != 0 && species == read_le16(battle_mon + BATTLE_MON_SPECIES);
}

static void emit_battle_record_hex(const char *name, const uint8_t *mon) {
    char line[240];
    size_t used = 0;
    unsigned i;
    int written = snprintf(line, sizeof(line), "%s=", name);
    if (written < 0) return;
    used = (size_t)written;
    for (i = 0; i < BATTLE_MON_SIZE && used + 2u < sizeof(line); ++i) {
        written = snprintf(line + used, sizeof(line) - used, "%02X",
                           (unsigned)mon[i]);
        if (written != 2) return;
        used += 2u;
    }
    if (used + 1u < sizeof(line)) {
        line[used++] = '\n';
        line[used] = '\0';
        emit(line);
    }
}

static void inspect_live_battle(uint32_t frame, const uint8_t *ewram,
                                uint32_t save1_address) {
    const uint8_t *save = ewram + (save1_address - GBA_EWRAM_START);
    unsigned party_count = save[PARTY_COUNT_OFFSET];
    uint32_t candidate_offset = 0;
    unsigned candidates = 0;
    uint32_t offset;
    const uint8_t *found_player = NULL;
    const uint8_t *found_opponent = NULL;
    unsigned matched_party_slot = party_count;
    unsigned candidate_party_slot = party_count;
    char line[160];

    (void)snprintf(line, sizeof(line), "BATTLE_SAMPLE_FRAME=%u\n",
                   (unsigned)frame); emit(line);
    if (party_count == 0 || party_count > 6u) {
        emit("BATTLE_SCAN_STATUS=INVALID_PARTY_COUNT\n");
        return;
    }

    /* A single wild battle uses battler 0 for the player and battler 1
     * immediately after it. Match battler 0 against any party member so
     * party order changes do not invalidate the identification. */
    for (offset = 0; offset + (2u * BATTLE_MON_SIZE) <= 0x40000u;
         offset += 4u) {
        const uint8_t *player = ewram + offset;
        const uint8_t *opponent = player + BATTLE_MON_SIZE;
        unsigned slot;
        int player_match = 0;

        if (!battle_mon_plausible(player)) continue;
        for (slot = 0; slot < party_count; ++slot) {
            const uint8_t *record = save + PARTY_DATA_OFFSET +
                                    slot * PARTY_RECORD_SIZE;
            if (party_identity_matches_battle_mon(record, player)) {
                player_match = 1;
                matched_party_slot = slot;
                break;
            }
        }
        if (!player_match || !battle_mon_plausible(opponent)) continue;

        ++candidates;
        if (candidates == 1u) {
            candidate_offset = offset;
            found_player = player;
            found_opponent = opponent;
            candidate_party_slot = matched_party_slot;
        }
        if (candidates > 8u) break;
    }

    (void)snprintf(line, sizeof(line), "BATTLE_PLAYER_MATCH_CANDIDATES=%u\n",
                   candidates); emit(line);
    if (candidates == 0u) {
        emit("BATTLE_SCAN_STATUS=NO_ACTIVE_PLAYER_BATTLER_MATCH\n");
        return;
    }
    if (candidates != 1u) {
        emit("BATTLE_SCAN_STATUS=AMBIGUOUS_PLAYER_BATTLER_MATCH\n");
        return;
    }

    (void)snprintf(line, sizeof(line), "BATTLE_GBA_EWRAM_OFFSET=0x%05X\n",
                   (unsigned)candidate_offset); emit(line);
    (void)snprintf(line, sizeof(line),
        "BATTLE_PLAYER_SPECIES=%u\nBATTLE_PLAYER_LEVEL=%u\n"
        "BATTLE_PLAYER_PID=0x%08X\nBATTLE_PLAYER_OTID=0x%08X\n",
        (unsigned)read_le16(found_player + BATTLE_MON_SPECIES),
        (unsigned)found_player[BATTLE_MON_LEVEL],
        (unsigned)read_le32(found_player + BATTLE_MON_PERSONALITY),
        (unsigned)read_le32(found_player + BATTLE_MON_OTID)); emit(line);
    (void)snprintf(line, sizeof(line),
        "BATTLE_OPPONENT_SPECIES=%u\nBATTLE_OPPONENT_LEVEL=%u\n"
        "BATTLE_OPPONENT_HP=%u\nBATTLE_OPPONENT_MAX_HP=%u\n"
        "BATTLE_OPPONENT_TYPE_1=%u\nBATTLE_OPPONENT_TYPE_2=%u\n",
        (unsigned)read_le16(found_opponent + BATTLE_MON_SPECIES),
        (unsigned)found_opponent[BATTLE_MON_LEVEL],
        (unsigned)read_le16(found_opponent + BATTLE_MON_HP),
        (unsigned)read_le16(found_opponent + BATTLE_MON_MAX_HP),
        (unsigned)found_opponent[BATTLE_MON_TYPES],
        (unsigned)found_opponent[BATTLE_MON_TYPES + 1u]); emit(line);
    (void)snprintf(line, sizeof(line),
        "BATTLE_OPPONENT_MOVE_1=%u\nBATTLE_OPPONENT_MOVE_2=%u\n"
        "BATTLE_OPPONENT_MOVE_3=%u\nBATTLE_OPPONENT_MOVE_4=%u\n",
        (unsigned)read_le16(found_opponent + BATTLE_MON_MOVES),
        (unsigned)read_le16(found_opponent + BATTLE_MON_MOVES + 2u),
        (unsigned)read_le16(found_opponent + BATTLE_MON_MOVES + 4u),
        (unsigned)read_le16(found_opponent + BATTLE_MON_MOVES + 6u)); emit(line);
    emit("BATTLE_PLAYER_STRUCTURE_CHECK=PLAUSIBLE\n");
    emit("BATTLE_OPPONENT_STRUCTURE_CHECK=PLAUSIBLE\n");
    emit("BATTLE_PAIR_STATUS=PLAUSIBLE_ADJACENT_RECORD_ONLY\n");
    emit("BATTLE_GLOBALS_VALIDATION=NOT_AVAILABLE_IN_THIS_BUILD\n");
    emit("BATTLE_PARTY_SLOT_SOURCE=UNIQUE_CANDIDATE_ONLY\\n");
    emit_battle_record_hex("BATTLE_PLAYER_RAW_88_BYTES", found_player);
    emit_battle_record_hex("BATTLE_OPPONENT_RAW_88_BYTES", found_opponent);
#if defined(MGBA_POKEMON_BATTLE_SCAN_V7) || defined(MGBA_POKEMON_BATTLE_LAYOUT_AUDIT_V8) || defined(MGBA_POKEMON_BATTLE_LAYOUT_AUDIT_V9)
    {
        uint32_t opponent_pid = read_le32(found_opponent + BATTLE_MON_PERSONALITY);
        uint32_t opponent_otid = read_le32(found_opponent + BATTLE_MON_OTID);
        uint16_t opponent_species = read_le16(found_opponent + BATTLE_MON_SPECIES);
        uint16_t opponent_hp = read_le16(found_opponent + BATTLE_MON_HP);
        int is_new = !s_have_last_opponent ||
            opponent_pid != s_last_opponent_pid ||
            opponent_otid != s_last_opponent_otid ||
            opponent_species != s_last_opponent_species;
        (void)snprintf(line, sizeof(line),
            "BATTLE_PLAYER_PARTY_SLOT=%u\n"
            "BATTLE_OPPONENT_PID=0x%08X\n"
            "BATTLE_OPPONENT_OTID=0x%08X\n",
            candidate_party_slot + 1u, (unsigned)opponent_pid,
            (unsigned)opponent_otid);
        emit(line);
        if (opponent_hp > 0u) {
            if (is_new) {
                ++s_battle_encounter_sequence;
                s_last_opponent_pid = opponent_pid;
                s_last_opponent_otid = opponent_otid;
                s_last_opponent_species = opponent_species;
                s_have_last_opponent = 1;
                emit("BATTLE_ENCOUNTER_EVENT=NEW_OPPONENT_IDENTITY\n");
            } else {
                emit("BATTLE_ENCOUNTER_EVENT=SAME_OPPONENT_CONTINUES\n");
            }
        } else {
            emit("BATTLE_ENCOUNTER_EVENT=FAINTED_OR_STALE_DATA\n");
        }
        (void)snprintf(line, sizeof(line),
            "BATTLE_ENCOUNTER_SEQUENCE=%u\n",
            (unsigned)s_battle_encounter_sequence);
        emit(line);
    }
#endif
#if defined(MGBA_POKEMON_BATTLE_LAYOUT_AUDIT_V8) || defined(MGBA_POKEMON_BATTLE_LAYOUT_AUDIT_V9)
    emit("BATTLE_SCAN_STATUS=UNIQUE_PLAYER_MATCH_WITH_ADJACENT_PLAUSIBLE_RECORD\n");
#else
    emit("BATTLE_SCAN_STATUS=UNIQUE_PLAYER_AND_OPPONENT_MATCH\\n");
#endif
}
#endif

void pokemon_ram_reader_sample(uint32_t frame) {
    if (!s_is_emerald_family || !s_target_profile_validated ||
        !s_ewram.found || !s_iwram.found) return;
    emit_u32("RAM_SAMPLE_FRAME", frame);
    inspect_saveblock_pointers(frame);
#if defined(MGBA_POKEMON_BATTLE_SCAN_V6) || defined(MGBA_POKEMON_BATTLE_SCAN_V7) || defined(MGBA_POKEMON_BATTLE_LAYOUT_AUDIT_V8) || defined(MGBA_POKEMON_BATTLE_LAYOUT_AUDIT_V9)
    {
        size_t ewram_size = 0;
        const uint8_t *ewram = (const uint8_t *)s_core->getMemoryBlock(
            s_core, s_ewram.id, &ewram_size);
        size_t iwram_size = 0;
        const uint8_t *iwram = (const uint8_t *)s_core->getMemoryBlock(
            s_core, s_iwram.id, &iwram_size);
        if (ewram && iwram_size == 0x8000u && ewram_size == 0x40000u) {
            uint32_t ptr1 = read_le32(iwram +
                (IWRAM_SAVE1_PTR_SLOT - GBA_IWRAM_START));
            if (pointer_has_range(ptr1, SAVE1_SIZE))
                inspect_live_battle(frame, ewram, ptr1);
            else
                emit("BATTLE_SCAN_STATUS=SAVE1_POINTER_INVALID\n");
        } else {
            emit("BATTLE_SCAN_STATUS=MEMORY_UNAVAILABLE\n");
        }
    }
#endif
}
