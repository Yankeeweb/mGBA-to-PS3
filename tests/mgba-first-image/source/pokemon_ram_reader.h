#ifndef MGBA_PS3_POKEMON_RAM_READER_H
#define MGBA_PS3_POKEMON_RAM_READER_H

#include <stdint.h>
#include <mgba/core/core.h>

typedef void (*PokemonRamReaderLogFn)(const char *line);

/* Diagnostic-only, read-only RAM inspection. Call on the emulation thread. */
void pokemon_ram_reader_init(struct mCore *core, PokemonRamReaderLogFn log_fn);
void pokemon_ram_reader_sample(uint32_t frame);

#endif
