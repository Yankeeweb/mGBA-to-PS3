# Auditoría de integración del core mGBA en PPU — 2026-12-20

## Alcance

Auditoría de código fuente de `Khoxle21/ps3gba` y del submódulo mGBA fijado en `52de910807c0178d6cfb088aa350952569e8f08f`. No se ejecutó una compilación nueva en esta auditoría. El objetivo es definir una primera integración reproducible para el proyecto mGBA-to-PS3, priorizando PS3 HEN y sin depender de RPCS3.

## Hallazgos verificables en ps3gba

El repositorio de referencia compila primero `libmgba` mediante CMake y después enlaza la aplicación PSL1GHT con Make. Su `cmake/ps3.cmake` define:

- `CMAKE_SYSTEM_NAME Generic`
- procesador `powerpc64`
- compiladores `ppu-gcc` y `ppu-g++`
- `ppu-ar` y `ppu-ranlib`
- raíces de búsqueda PPU y portlibs.

El script `build.sh` configura mGBA con `LIBMGBA_ONLY=ON`, `USE_PTHREADS=ON`, `CMAKE_REQUIRED_LIBRARIES=pthread` y flags de color 16-bit 5:6:5 más `ENABLE_VFS_FD`. La aplicación consume `libmgba.a`. Esto demuestra una ruta de integración concreta ya usada por el proyecto de referencia, no que todas sus opciones sean necesarias para nuestro primer hito.

El Makefile de ps3gba muestra una dependencia importante: sus defines de compilación se extraen de `mgba-build/CMakeFiles/mgba.dir/flags.make` y se reutilizan al compilar la aplicación. El comentario explica que los layouts de structs de mGBA dependen de esos defines. Nuestro build debe preservar esa coherencia; no conviene mantener una lista de defines duplicada manualmente.

## Fuentes mGBA incluidas en el commit fijado

En `src/gba/CMakeLists.txt`, el grupo principal GBA incluye CPU/core, memoria, DMA, timers, vídeo, audio, guardado, serialización, GPIO y renderer software. También declara renderer GL, extras, debugger y tests en grupos separados.

En `src/util/CMakeLists.txt`, el grupo de utilidades contiene VFS, buffers, configuración, hashing, strings, tablas, vectores, audio buffers/resampler, geometría, imagen, parches IPS/UPS/BPS y SFO. La lista base contiene `vfs.c`; las fuentes VFS específicas se seleccionan en el CMake raíz.

El CMake raíz de ese commit establece que `LIBMGBA_ONLY=ON` activa biblioteca estática, desactiva frontends y dependencias externas, y deja habilitados GBA y GB salvo que se indique lo contrario. La plataforma `Generic` activa además `MINIMAL_CORE`, `ENABLE_EXTRA` y desactiva frontends/dependencias. Sin embargo, el propio CMake también condiciona VFS y threading según las funciones detectadas y las opciones de plataforma: no se debe asumir que `Generic` equivale automáticamente a una plataforma PS3 completamente resuelta.

## Decisiones para nuestro port

1. **Fijar el submódulo en SHA `52de910807c0178d6cfb088aa350952569e8f08f` para el primer build integrado.** Es la revisión concreta que usa ps3gba y sobre la que están basados sus parches locales. No mezclar en la primera integración cambios de upstream más recientes.
2. **Construir una biblioteca estática PPU de GBA primero.** No necesitamos GB/GBC para validar la primera carga de ROM GBA. La opción `M_CORE_GB=OFF` debe probarse en CI y ajustar la lista si alguna dependencia compartida lo requiere.
3. **Mantener el renderer software de GBA.** No incluir GL ni renderer SPU en el primer enlace.
4. **No incluir todavía debugger, tests, frontends ni extras no requeridos.** La configuración `LIBMGBA_ONLY` reduce esos componentes, pero se debe verificar el resultado real del target y sus fuentes generadas.
5. **VFS: validar explícitamente `ENABLE_VFS_FD`.** ps3gba lo activa y su toolchain aporta headers POSIX; nuestra app ya ha demostrado escritura en HDD con sysFs, pero eso no demuestra que el backend FD de mGBA funcione sobre PSL1GHT. El primer test debe cargar ROM desde un descriptor/archivo y luego probar guardado. Si FD no compila o no funciona, implementar un backend VFS PS3 pequeño apoyado en sysFs, sin cambiar el core innecesariamente.
6. **Threading: no dar por supuesto que pthread es requisito del primer core.** ps3gba lo activa, pero el primer hito de mGBA-to-PS3 debe intentar build single-threaded. Si la configuración del core o el audio exige pthread, habilitarlo explícitamente después de comprobar headers, símbolos y bibliotecas disponibles en el toolchain.
7. **Reutilizar defines exactos del build CMake.** Exportar un archivo de flags generado por CMake o derivarlos de `flags.make`; compilar frontend y core con los mismos defines ABI/estructura, especialmente profundidad y formato de color.

## Experimento de CI recomendado

Crear un workflow separado de integración de core, sin reemplazar el smoke test observable que ya funcionó en PS3 HEN:

- checkout del repositorio y submódulo en el SHA fijado;
- provisionar toolchain PSL1GHT/PPU en runner Linux;
- configurar CMake con `LIBMGBA_ONLY=ON`, `M_CORE_GBA=ON`, `M_CORE_GB=OFF`, `USE_PTHREADS=OFF`, `COLOR_16_BIT`, `COLOR_5_6_5`, y `ENABLE_VFS_FD`;
- construir `libmgba.a`;
- compilar un pequeño frontend PPU que incluya headers públicos, cree un `mCore`, seleccione GBA y enlace contra `libmgba.a`;
- guardar ELF, mapa del linker y logs como artefactos.

Si la configuración sin pthread falla por una dependencia demostrada, repetir con pthread habilitado y documentar qué símbolo/función lo exige. No añadir de entrada todas las librerías gráficas o de audio de ps3gba.

## Secuencia de hitos

- **P0 — core link:** crear/destruir instancia GBA y consultar sus callbacks, sin ROM.
- **P1 — ROM load:** cargar una ROM de prueba legalmente obtenida desde almacenamiento PS3 y confirmar tamaño/header.
- **P2 — frame:** ejecutar hasta un frame y renderizar a buffer 240×160.
- **P3 — pantalla:** presentar el buffer con RSX/tiny3d.
- **P4 — controles y guardado:** pad, SRAM/Flash/EEPROM y persistencia.
- **P5 — audio:** integrar salida de audio con buffering estable.

El smoke test observable ya probado en consola sigue siendo una prueba independiente de arranque PPU y escritura sysFs. No acredita todavía ninguno de los hitos P0–P5.

## Fuentes

- ps3gba Makefile: https://github.com/Khoxle21/ps3gba/blob/main/Makefile
- ps3gba build.sh: https://github.com/Khoxle21/ps3gba/blob/main/build.sh
- ps3gba cmake/ps3.cmake: https://github.com/Khoxle21/ps3gba/blob/main/cmake/ps3.cmake
- mGBA GBA source list (pinned): https://github.com/mgba-emu/mgba/blob/52de910807c0178d6cfb088aa350952569e8f08f/src/gba/CMakeLists.txt
- mGBA utility source list (pinned): https://github.com/mgba-emu/mgba/blob/52de910807c0178d6cfb088aa350952569e8f08f/src/util/CMakeLists.txt
- mGBA root CMake (pinned): https://github.com/mgba-emu/mgba/blob/52de910807c0178d6cfb088aa350952569e8f08f/CMakeLists.txt
