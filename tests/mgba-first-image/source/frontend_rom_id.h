#ifndef MGBA_PS3_FRONTEND_ROM_ID_H
#define MGBA_PS3_FRONTEND_ROM_ID_H

#include <stddef.h>
#include <stdint.h>

#define FRONTEND_GBA_HEADER_OFFSET 0xA0u
#define FRONTEND_GBA_HEADER_END    0xC0u
#define FRONTEND_GBA_TITLE_LENGTH  12u
#define FRONTEND_GBA_CODE_LENGTH   4u
#define FRONTEND_GBA_MAKER_LENGTH  2u

typedef struct {
    char header_title[FRONTEND_GBA_TITLE_LENGTH + 1u];
    char game_code[FRONTEND_GBA_CODE_LENGTH + 1u];
    char maker_code[FRONTEND_GBA_MAKER_LENGTH + 1u];
    uint8_t version;
} frontend_gba_header;

/*
 * Read the standard GBA header fields from an in-memory ROM prefix.
 * The internal title/game code are legacy ASCII fields, not Japanese
 * display titles. This parser never changes the source ROM or its path.
 */
static inline int frontend_gba_header_parse(const unsigned char *rom,
                                             size_t size,
                                             frontend_gba_header *out) {
    size_t i, title_length = FRONTEND_GBA_TITLE_LENGTH;
    if (!rom || !out || size < FRONTEND_GBA_HEADER_END) return 0;

    for (i = 0; i < FRONTEND_GBA_TITLE_LENGTH; ++i) {
        unsigned char c = rom[FRONTEND_GBA_HEADER_OFFSET + i];
        if (c == 0) {
            title_length = i;
            break;
        }
        out->header_title[i] = (c >= 0x20u && c <= 0x7Eu) ? (char)c : '?';
    }
    while (title_length && out->header_title[title_length - 1u] == ' ')
        --title_length;
    out->header_title[title_length] = '\0';

    for (i = 0; i < FRONTEND_GBA_CODE_LENGTH; ++i) {
        unsigned char c = rom[0xACu + i];
        out->game_code[i] = (c >= 0x20u && c <= 0x7Eu) ? (char)c : '?';
    }
    out->game_code[FRONTEND_GBA_CODE_LENGTH] = '\0';

    for (i = 0; i < FRONTEND_GBA_MAKER_LENGTH; ++i) {
        unsigned char c = rom[0xB0u + i];
        out->maker_code[i] = (c >= 0x20u && c <= 0x7Eu) ? (char)c : '?';
    }
    out->maker_code[FRONTEND_GBA_MAKER_LENGTH] = '\0';
    out->version = rom[0xBCu];
    return 1;
}

/* Standard reflected CRC-32 (IEEE 802.3), suitable for ROM catalog keys. */
static inline uint32_t frontend_crc32_update(uint32_t state,
                                              const unsigned char *data,
                                              size_t size) {
    size_t i;
    if (!data && size) return state;
    for (i = 0; i < size; ++i) {
        unsigned bit;
        state ^= data[i];
        for (bit = 0; bit < 8; ++bit)
            state = (state >> 1) ^ (0xEDB88320u & (0u - (state & 1u)));
    }
    return state;
}

static inline uint32_t frontend_crc32(const unsigned char *data, size_t size) {
    return frontend_crc32_update(0xFFFFFFFFu, data, size) ^ 0xFFFFFFFFu;
}

#endif
