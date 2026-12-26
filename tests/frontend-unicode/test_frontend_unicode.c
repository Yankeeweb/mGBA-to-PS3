#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../mgba-first-image/source/frontend_unicode.h"

static void expect_sequence(const unsigned char *text,
                            const uint32_t *expected, unsigned count) {
    const unsigned char *p = text;
    unsigned i;
    for (i = 0; i < count; ++i) assert(frontend_utf8_next(&p) == expected[i]);
    assert(*p == 0);
}

/*
 * Synthetic ROM-name fixtures. These are display/decoder tests only:
 * no ROM contents are needed and no emulator is launched.
 */
static void expect_valid_name(const char *name) {
    const unsigned char *p = (const unsigned char *)name;
    unsigned japanese = 0;
    while (*p) {
        uint32_t cp = frontend_utf8_next(&p);
        assert(cp != 0xFFFDu);
        japanese += (unsigned)frontend_unicode_is_japanese(cp);
    }
    assert(japanese > 0);
}

int main(void) {
    static const unsigned char spanish[] = "Pokémon ñ ¿Qué?";
    static const uint32_t spanish_cp[] = {
        'P','o','k',0x00E9,'m','o','n',' ',0x00F1,' ',0x00BF,'Q','u',0x00E9,'?'
    };
    static const unsigned char japanese[] =
        "ポケットモンスター エメラルド";
    static const uint32_t japanese_cp[] = {
        0x30DD,0x30B1,0x30C3,0x30C8,0x30E2,0x30F3,0x30B9,0x30BF,0x30FC,
        ' ',0x30A8,0x30E1,0x30E9,0x30EB,0x30C9
    };
    static const unsigned char supplementary[] = "\xF0\x9F\x98\x80";
    static const uint32_t supplementary_cp[] = {0x1F600};
    static const unsigned char invalid_overlong[] = {0xC0,0xAF,0};
    static const unsigned char invalid_continuation[] = {0xE3,0x28,0xA1,0};
    static const unsigned char invalid_surrogate[] = {0xED,0xA0,0x80,0};
    static const unsigned char invalid_too_high[] = {0xF4,0x90,0x80,0x80,0};
    static const unsigned char truncated[] = {0xE3,0x81,0};
    static const char *const rom_names[] = {
        "ポケットモンスター エメラルド.gba",
        "ポケモン.gba",
        "ファイナルファンタジータクティクスアドバンス.gba",
        "星のカービィ.gba",
        "日本語タイトル「テスト」！.gba"
    };
    const unsigned char *p;
    unsigned i;

    expect_sequence(spanish, spanish_cp,
                    (unsigned)(sizeof(spanish_cp)/sizeof(spanish_cp[0])));
    expect_sequence(japanese, japanese_cp,
                    (unsigned)(sizeof(japanese_cp)/sizeof(japanese_cp[0])));
    expect_sequence(supplementary, supplementary_cp, 1);

    for (i = 0; i < sizeof(rom_names)/sizeof(rom_names[0]); ++i) {
        char preserved[160];
        (void)snprintf(preserved, sizeof preserved, "%s", rom_names[i]);
        expect_valid_name(rom_names[i]);
        assert(strcmp(preserved, rom_names[i]) == 0);
    }

    p = invalid_overlong;
    assert(frontend_utf8_next(&p) == 0xFFFDu && p == invalid_overlong + 1);
    assert(frontend_utf8_next(&p) == 0xFFFDu && p == invalid_overlong + 2);

    p = invalid_continuation;
    assert(frontend_utf8_next(&p) == 0xFFFDu && p == invalid_continuation + 1);
    assert(frontend_utf8_next(&p) == '(' && p == invalid_continuation + 2);
    assert(frontend_utf8_next(&p) == 0xFFFDu && p == invalid_continuation + 3);

    p = invalid_surrogate;
    assert(frontend_utf8_next(&p) == 0xFFFDu && p == invalid_surrogate + 1);

    p = invalid_too_high;
    assert(frontend_utf8_next(&p) == 0xFFFDu && p == invalid_too_high + 1);

    p = truncated;
    assert(frontend_utf8_next(&p) == 0xFFFDu && p == truncated + 1);
    assert(frontend_utf8_next(&p) == 0xFFFDu && p == truncated + 2);

    assert(frontend_unicode_is_japanese(0x30DD));
    assert(frontend_unicode_is_japanese(0x4E00));
    assert(frontend_unicode_is_japanese(0x300C));
    puts("frontend Unicode decoder + synthetic ROM-name tests: PASS");
    return 0;
}
