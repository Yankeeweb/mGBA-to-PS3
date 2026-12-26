#ifndef MGBA_PS3_FRONTEND_UNICODE_H
#define MGBA_PS3_FRONTEND_UNICODE_H

#include <stddef.h>
#include <stdint.h>

/*
 * Strict UTF-8 decoder for frontend display/search code.
 * Invalid input consumes exactly one byte and returns U+FFFD, allowing callers
 * to recover without losing the following valid characters.
 */
static inline uint32_t frontend_utf8_next(const unsigned char **cursor) {
    const unsigned char *p = *cursor;
    uint32_t cp;
    unsigned need;

    if (!p || !*p) return 0;
    if (p[0] < 0x80u) {
        *cursor = p + 1;
        return p[0];
    }

    if (p[0] >= 0xC2u && p[0] <= 0xDFu) {
        need = 2;
        cp = (uint32_t)(p[0] & 0x1Fu);
    } else if (p[0] >= 0xE0u && p[0] <= 0xEFu) {
        need = 3;
        cp = (uint32_t)(p[0] & 0x0Fu);
    } else if (p[0] >= 0xF0u && p[0] <= 0xF4u) {
        need = 4;
        cp = (uint32_t)(p[0] & 0x07u);
    } else {
        *cursor = p + 1;
        return 0xFFFDu;
    }

    {
        unsigned i;
        for (i = 1; i < need; ++i) {
            if (!p[i] || (p[i] & 0xC0u) != 0x80u) {
                *cursor = p + 1;
                return 0xFFFDu;
            }
            cp = (cp << 6) | (uint32_t)(p[i] & 0x3Fu);
        }
    }

    /* Reject overlong forms, UTF-16 surrogates, and values above U+10FFFF. */
    if ((need == 2 && cp < 0x80u) ||
        (need == 3 && cp < 0x800u) ||
        (need == 4 && cp < 0x10000u) ||
        (cp >= 0xD800u && cp <= 0xDFFFu) ||
        cp > 0x10FFFFu) {
        *cursor = p + 1;
        return 0xFFFDu;
    }

    *cursor = p + need;
    return cp;
}

static inline int frontend_unicode_is_japanese(uint32_t cp) {
    return (cp >= 0x3000u && cp <= 0x303Fu) || /* CJK punctuation */
           (cp >= 0x3040u && cp <= 0x309Fu) || /* Hiragana */
           (cp >= 0x30A0u && cp <= 0x30FFu) || /* Katakana */
           (cp >= 0x31F0u && cp <= 0x31FFu) || /* Katakana extensions */
           (cp >= 0x3400u && cp <= 0x4DBFu) || /* CJK Extension A */
           (cp >= 0x4E00u && cp <= 0x9FFFu) || /* CJK Unified */
           (cp >= 0xF900u && cp <= 0xFAFFu) || /* CJK compatibility */
           (cp >= 0xFF01u && cp <= 0xFF60u) || /* Full-width forms */
           (cp >= 0xFF66u && cp <= 0xFF9Fu) || /* Half-width Katakana */
           cp == 0x30FCu || cp == 0x30FBu;
}

#endif
