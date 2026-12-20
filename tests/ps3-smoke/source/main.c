/*
 * Toolchain smoke test: this intentionally does not initialize RSX, audio,
 * networking, mGBA, or the SPU renderer. A successful link proves only that
 * the PPU compiler, PSL1GHT headers/libraries, and linker can produce an ELF.
 */
#include <stdint.h>

volatile uint32_t mgba_ps3_smoke_marker = 0x4D474241u;

int main(void)
{
    mgba_ps3_smoke_marker ^= 0x505333u;
    return 0;
}
