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
- [x] Compilar PKG de diagnóstico V1; workflow completado correctamente.
- [x] Probar en PS3 y revisar log: BPES Rev 0, EWRAM/IWRAM enumeradas y legibles.
- [ ] Obtener identidad exacta de ROM mediante la compilación V1.1; validar mapa de Esmeralda con SaveBlock real.


## Implementación V1 en la rama

- `pokemon_ram_reader_init()` lee Game Code y revisión con `busRead8`.
- Solo habilita el diagnóstico si el Game Code pertenece a la familia `BPE*` (Pokémon Esmeralda). Esto no equivale a validar una ROM exacta: el hash y el perfil regional/revisión siguen pendientes.
- Enumera los descriptores con `listMemoryBlocks` y localiza EWRAM/IWRAM por el inicio de región descrito por mGBA.
- Llama `getMemoryBlock` con el ID del descriptor y comprueba tamaño, inicio, fin y permisos de lectura.
- Copia únicamente 16 bytes de cada bloque para producir una muestra hexadecimal y FNV-1a. No conserva los punteros ni escribe en memoria.
- Vuelve a muestrear en el hilo de emulación cada 600 frames.
- Si la ROM no es de la familia Emerald o falta una API/bloque, el módulo se desactiva sin interferir con la emulación.

## Pendiente de verificación

La implementación V1 se compiló y ejecutó en PS3 real. El log confirma Game Code BPES, revisión 0, acceso de lectura validado a EWRAM e IWRAM y muestras repetibles de 16 bytes. El registro cubrió 16.753 fotogramas durante aproximadamente 4 min 40 s, con presentación mayormente cercana a 59,9 FPS. Estas muestras no interpretan SaveBlock1/2 ni publican datos de partida.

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


## Estado actualizado — 2026-12-28

### V1: build y ejecución en consola confirmados

- Workflow Actions run: [52408397027](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/52408397027), conclusión `success`.
- La prueba real en PS3 identificó `ROM_GAME_CODE=BPES`, `ROM_REVISION=0`, familia Emerald.
- mGBA enumeró 12 bloques y validó punteros de lectura para EWRAM (`0x02000000`, 256 KiB) e IWRAM (`0x03000000`, 32 KiB).
- El muestreo V1 lee solo los primeros 16 bytes de cada bloque. Los hashes observados prueban acceso y variación de memoria, no la ubicación ni el contenido de los SaveBlocks.
- Rendimiento del registro: 16.753 frames en aproximadamente 279,5 s; la mayoría de ventanas se mantuvo alrededor de 59,3–59,9 FPS. La prueba no demuestra por sí sola velocidad interna GBA exacta.
- No se modificaron RAM, guardado, core, framebuffer, RSX, audio ni controles.

### V1.1: captura de identidad exacta compilada

Commit: [41d4b8f](https://github.com/Yankeeweb/mGBA-to-PS3/commit/41d4b8fc915f02fed6b175fd53a7735298e91557).

- Añade `ROM_SIZE_BYTES` y `ROM_SHA1` mediante `mCore::romSize` y `mCore::checksum`.
- El cálculo ocurre una sola vez durante la inicialización, después de cargar la ROM y antes del bucle de `runFrame`.
- Workflow [52416758406](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/52416758406): `success`.
- Artefacto: `mgba-ps3-pokemon-ram-reader-v1`, ID `18102200189`, SHA-256 `dcd3adff60830c7aba3a6b8c9aa2372b09b172ac21672e2023dea8dd8801d597`.
- **Pendiente:** ejecutar V1.1 en PS3 y recuperar `ROM_SIZE_BYTES` y `ROM_SHA1`. El log V1 anterior no contiene todavía ese SHA-1.

### Advertencia de compatibilidad regional

El Makefile actual de `pret/pokeemerald` declara como configuración de referencia `GAME_CODE=BPEE`, `REVISION=0`. La ROM del usuario informa `BPES`, revisión 0. Por tanto, no se debe aplicar el mapa de símbolos BPEE a BPES por semejanza de familia o región. Primero hay que obtener el SHA-1 y establecer una correspondencia verificable.

En el código de referencia, `gSaveBlock1Ptr` y `gSaveBlock2Ptr` son variables `COMMON_DATA`. `SetSaveBlocksPointers()` les asigna punteros EWRAM con un desplazamiento variable derivado del trainer ID y de `Random()`, limitado por `SAVEBLOCK_MOVE_RANGE=128`. El archivo `.sym` se genera mediante `make syms` a partir de la tabla de símbolos del ELF. Esas direcciones solo sirven para la ROM cuyo código coincide con ese ELF.

### Próximo paso

1. Ejecutar el PKG V1.1 generado por el workflow 52416758406.
2. Recuperar del log `ROM_GAME_CODE`, `ROM_REVISION`, `ROM_SIZE_BYTES` y `ROM_SHA1`.
3. Identificar el binario BPES exacto y determinar si hay símbolos compatibles o si hace falta un perfil específico.
4. Solo entonces resolver los dos punteros, leerlos como enteros little-endian desde IWRAM y validar que apuntan a rangos completos dentro de EWRAM.
5. Empezar por coordenadas y mapa; añadir equipo y Pokédex después de validar el layout.

La V1.1 todavía no ha sido probada en la consola. No se considera completada la lectura de datos de partida hasta que mapa/coordenadas se contrasten con el estado visible del juego.
