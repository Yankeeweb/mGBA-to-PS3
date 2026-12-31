#ifndef MGBA_PS3_POKEMON_RAM_DIAG_V14_H
#define MGBA_PS3_POKEMON_RAM_DIAG_V14_H
#include <stdint.h>
#include <mgba/core/core.h>
typedef void (*PokemonRamDiagV14LogFn)(const char *line);
void pokemon_ram_diag_v14_init(struct mCore *core, PokemonRamDiagV14LogFn log_fn);
void pokemon_ram_diag_v14_sample(uint32_t frame);
#endif
