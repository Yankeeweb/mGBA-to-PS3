#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../mgba-first-image/source/frontend_rom_id.h"

int main(void) {
    unsigned char rom[0xC0];
    frontend_gba_header header;
    static const unsigned char crc_fixture[] = "123456789";
    memset(rom, 0, sizeof rom);
    memcpy(rom + 0xA0, "POKEMON EMER", 12);
    memcpy(rom + 0xAC, "BPEE", 4);
    memcpy(rom + 0xB0, "01", 2);
    rom[0xBC] = 2;

    assert(!frontend_gba_header_parse(rom, 0xBF, &header));
    assert(frontend_gba_header_parse(rom, sizeof rom, &header));
    assert(strcmp(header.header_title, "POKEMON EMER") == 0);
    assert(strcmp(header.game_code, "BPEE") == 0);
    assert(strcmp(header.maker_code, "01") == 0);
    assert(header.version == 2);

    memset(rom + 0xA0, ' ', 12);
    memcpy(rom + 0xA0, "TEST", 4);
    assert(frontend_gba_header_parse(rom, sizeof rom, &header));
    assert(strcmp(header.header_title, "TEST") == 0);

    assert(frontend_crc32(crc_fixture, sizeof crc_fixture - 1u) == 0xCBF43926u);
    puts("frontend GBA header + CRC32 identification tests: PASS");
    return 0;
}
