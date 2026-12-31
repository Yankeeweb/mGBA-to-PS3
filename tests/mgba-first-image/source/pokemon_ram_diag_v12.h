#ifndef MGBA_PS3_POKEMON_RAM_DIAG_V12_H
#define MGBA_PS3_POKEMON_RAM_DIAG_V12_H
#include <stdint.h>
#include <mgba/core/core.h>
typedef void (*PokemonRamDiagV12LogFn)(const char *line);
void pokemon_ram_diag_v12_init(struct mCore *core, PokemonRamDiagV12LogFn log_fn);
void pokemon_ram_diag_v12_sample(uint32_t frame);
#endif
