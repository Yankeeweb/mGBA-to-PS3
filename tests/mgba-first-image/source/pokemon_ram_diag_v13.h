#ifndef MGBA_PS3_POKEMON_RAM_DIAG_V13_H
#define MGBA_PS3_POKEMON_RAM_DIAG_V13_H
#include <stdint.h>
#include <mgba/core/core.h>
typedef void (*PokemonRamDiagV13LogFn)(const char *line);
void pokemon_ram_diag_v13_init(struct mCore *core, PokemonRamDiagV13LogFn log_fn);
void pokemon_ram_diag_v13_sample(uint32_t frame);
#endif
