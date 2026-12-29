# Pokémon RAM Reader V1 — plan de implementación

**Rama experimental:** `experiment/pokemon-ram-reader-v1`  
**Base congelada:** `feature/minimal-rom-browser-v1` @ `c062c6969b0fe1d1618697515fc9f0c069f288f4`  
**Fuente de frontend/emulador:** `tests/mgba-first-image/source/main.c` @ blob `d3a4315646f18a792cecaf929b1c69d718a0ed29`  
**Workflow de referencia:** `.github/workflows/mgba-rom-browser-v1.yml`  
**Build de referencia:** Actions run `51610213215` (conclusión `success`; artefacto `mgba-ps3-rom-browser-v1`).

## Objetivo

Agregar una capa de observación exclusiva para Pokémon Esmeralda que lea datos de la partida sin modificarlos. mGBA sigue siendo un emulador GBA universal: si la ROM no coincide con un perfil Pokémon compatible, el lector permanece desactivado.

## Regla de seguridad

- No escribir en RAM, registros, SaveBlock ni SRAM.
- No llamar funciones internas del juego.
- No cambiar el core, el framebuffer, el render RSX, audio, controles, sincronización ni guardado.
- La lectura ocurre en el mismo hilo que ejecuta `core->runFrame()`, después de que este retorna; nunca desde el hilo de UI/audio.
- El lector publica una copia pequeña e inmutable de los datos observados. La UI nunca conserva punteros a RAM del emulador.
- Si la identificación o una validación falla, el lector informa `UNSUPPORTED`/ `INVALID` y no intenta interpretar offsets.

## Fase 0 — proteger la base

Esta rama parte del commit que compila el navegador con las tres opciones `MGBA_AUDIO_FAST`, `MGBA_RSX_SCALE` y `MGBA_ROM_BROWSER`. La ejecución de Actions de referencia terminó correctamente. No se modifica `main` ni se integra esta rama automáticamente.

La prueba de rendimiento y la prueba visual en PS3 siguen siendo criterios independientes: un build exitoso no demuestra por sí solo que el PKG conserve 59,9 FPS o que se vea bien en la consola.

## Fase 1 — identificación y mapa de memoria

1. Leer el Game Code desde el header GBA (`0x080000AC..0x080000AF`) y la revisión (`0x080000BC`) mediante la API de bus de mGBA.
2. Registrar checksum/identificador de ROM disponible y construir una identidad compuesta: Game Code + revisión + hash/checksum verificado.
3. Consultar `core->listMemoryBlocks(core, &blocks)` y registrar para cada bloque: `id`, nombres, `start`, `end`, `size`, `flags`, `maxSegment` y `segmentStart`.
4. Obtener los bloques por su `id` real con `core->getMemoryBlock(core, id, &size)`. No asumir IDs, orden, punteros ni direcciones absolutas.
5. Verificar acceso de solo lectura a EWRAM/IWRAM y registrar muestras pequeñas en hexadecimal. No interpretar todavía offsets de SaveBlock.
6. Comparar la identidad y los metadatos con un perfil documentado de Pokémon Esmeralda. Si no coincide, detener el lector.

La API de mGBA fijada en el build expone `listMemoryBlocks`, `getMemoryBlock` y `rawRead8/16/32`. La firma observada de `rawRead8` incluye un parámetro `segment`; por eso no se usará con un segmento supuesto. Primero se enumeran y validan los descriptores reales.

## Fase 2 — validar zona actual

Solo después de validar la identidad exacta y el layout de SaveBlock, resolver los punteros reales de SaveBlock1/2. Los offsets de mapa son relativos al SaveBlock, no direcciones absolutas. El lector debe validar rangos y consistencia antes de publicar grupo/número de mapa.

## Fases posteriores

- Equipo: copiar los datos necesarios a un buffer temporal, descifrar una copia de BoxPokemon y validar checksum; nunca alterar RAM.
- Combate: detectar el estado real de selección de movimiento y calcular efectividad solo cuando corresponda y la especie rival ya esté registrada como vista.
- DexNav: usar snapshots; no hacer búsquedas, parseos grandes ni dibujo en la ruta crítica del core.

## Criterios de aceptación de V1

- Identifica Esmeralda por datos del header y una identidad de ROM verificable.
- Enumera EWRAM/IWRAM usando los descriptores proporcionados por mGBA.
- Demuestra lecturas repetibles sin escrituras.
- El juego sigue funcionando aunque el lector se desactive o falle.
- El PKG se compila desde esta rama sin tocar `main`.
- La prueba en PS3 confirma imagen, audio, controles y rendimiento comparables con la base FAST + GPU conocida.

## Estado

- [x] Rama experimental creada desde el commit de referencia del navegador FAST + GPU.
- [x] Fuente base identificada; contiene frontend, audio FAST y ruta RSX GPU.
- [x] Workflow de referencia identificado y build exitoso consultado.
- [x] Firmas de la API de bloques de memoria verificadas en el commit fijado de mGBA.
- [x] Implementar módulo lector independiente: `pokemon_ram_reader.c/.h`.
- [ ] Compilar PKG de diagnóstico (workflow creado; ejecución todavía no confirmada).
- [ ] Probar en PS3 y revisar log.
- [ ] Validar mapa de Esmeralda con SaveBlock real.


## Implementación V1 en la rama

- `pokemon_ram_reader_init()` lee Game Code y revisión con `busRead8`.
- Solo habilita el diagnóstico si el Game Code pertenece a la familia `BPE*` (Pokémon Esmeralda). Esto no equivale a validar una ROM exacta: el hash y el perfil regional/revisión siguen pendientes.
- Enumera los descriptores con `listMemoryBlocks` y localiza EWRAM/IWRAM por el inicio de región descrito por mGBA.
- Llama `getMemoryBlock` con el ID del descriptor y comprueba tamaño, inicio, fin y permisos de lectura.
- Copia únicamente 16 bytes de cada bloque para producir una muestra hexadecimal y FNV-1a. No conserva los punteros ni escribe en memoria.
- Vuelve a muestrear en el hilo de emulación cada 600 frames.
- Si la ROM no es de la familia Emerald o falta una API/bloque, el módulo se desactiva sin interferir con la emulación.

## Pendiente de verificación

La implementación ya está en la rama, pero todavía no se ha confirmado una ejecución del workflow ni una compilación PPU. La enumeración y las lecturas en consola permanecen sin probar. El módulo no interpreta todavía SaveBlock1/2 ni publica datos de partida.

## Siguiente diagnóstico: identidad exacta y punteros dinámicos

La ejecución en PS3 confirmó que mGBA entrega bloques EWRAM/IWRAM legibles. La muestra V1 de 16 bytes solo demuestra acceso; no identifica SaveBlocks.

Contraste de código de referencia realizado el 2026-12-28 con pret/pokeemerald:
- src/load_save.c declara gSaveBlock1Ptr y gSaveBlock2Ptr como COMMON_DATA (IWRAM).
- SetSaveBlocksPointers() calcula un desplazamiento variable dentro de SAVEBLOCK_MOVE_RANGE (128 bytes) y asigna los punteros a los bloques EWRAM. No se deben usar direcciones absolutas fijas para SaveBlock1/2.
- include/global.h confirma los offsets relativos del perfil de referencia: posición SaveBlock1+0x00; location +0x04 (mapGroup y mapNum son sus dos primeros bytes); party count +0x234; party +0x238; Pokédex owned SaveBlock2+0x28; Pokédex seen SaveBlock2+0x5C.
- El Makefile de pret genera el archivo .sym mediante make syms; ese archivo deriva de la tabla de símbolos del ELF y permite localizar las variables COMMON_DATA. La dirección de esos símbolos solo será válida para una ROM cuyo código coincida con el build de referencia.

La ROM probada por el usuario informa BPES, revisión 0. Eso no basta para asumir que coincide con el ejecutable de referencia de pret. En particular, el nombre de archivo “Spain” no demuestra por sí solo que sea una compilación oficial o idéntica en código a la ROM inglesa de referencia.

### Cambio diagnóstico V1.1

En el commit 41d4b8fc915f02fed6b175fd53a7735298e91557, pokemon_ram_reader.c registra ahora:
- ROM_SIZE_BYTES
- ROM_SHA1

El SHA-1 se calcula una sola vez durante la inicialización con mCore::checksum; no se calcula en el bucle por frame. No se ha cambiado el core, la ruta GPU, el audio, los controles ni el guardado.

### Próximo criterio de avance

1. Compilar e instalar esta revisión diagnóstica en la rama experimental.
2. Obtener el ROM_SHA1 real de la ROM BPES Rev 0 del usuario.
3. Compararlo con un build de referencia verificable y decidir si se puede reutilizar el mapa de símbolos.
4. Generar/consultar el .sym y resolver las direcciones de gSaveBlock1Ptr y gSaveBlock2Ptr.
5. Leer ambos punteros como enteros little-endian desde IWRAM, validar que apunten dentro de EWRAM y que los rangos completos de SaveBlock1/2 quepan en el bloque.
6. Solo entonces leer posición, mapa y Pokédex; añadir equipo después, con descifrado de una copia temporal y validación del checksum.

**No implementado todavía:** lectura de los punteros, lectura de SaveBlocks, interpretación de datos de partida o perfil exacto para BPES. La revisión V1.1 solo incorpora el identificador SHA-1 para resolver esa compatibilidad sin adivinar.
