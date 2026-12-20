# Auditoría de riesgos de configuración PPU — 2026-12-20

## Resultado

La revisión del build real de `Khoxle21/ps3gba` confirma que su integración usa el submódulo mGBA en el SHA `52de910807c0178d6cfb088aa350952569e8f08f`, aplica cinco parches antes de configurar CMake y compila `libmgba.a` antes de enlazar la aplicación PSL1GHT.

Esta auditoría no ejecutó una compilación nueva. Identifica qué debemos reproducir y qué debemos comprobar en CI antes de copiar la receta completa.

## Hallazgos adicionales

### 1. El build de referencia no es solo CMake

El script `build.sh` aplica los parches de `patches/mgba/` al submódulo y luego ejecuta CMake. El Makefile principal extrae los defines y flags de `mgba-build/CMakeFiles/mgba.dir/flags.make` y los reutiliza al compilar la aplicación. También copia `src/gba/sio/lockstep.c` al build de la app porque esa fuente queda fuera del conjunto mínimo de `libmgba`.

Por tanto, para nuestro primer hito no debemos copiar a ciegas el Makefile completo de ps3gba: incluye JIT PPC, SPU renderer, tiny3d, Cairo, Pixman, FreeType, PNG, red y funciones multijugador que no necesitamos para demostrar el core.

### 2. Riesgo VFS: el define no demuestra que el backend esté incluido

En el build de referencia, `ENABLE_VFS_FD` se pasa mediante `CFLAGS`. El backend `vfs-fd.c` usa llamadas POSIX como `open`, `fstat`, `read`, `write`, `lseek`, `fsync` y `ftruncate`. En el CMake de esta revisión, la selección de fuentes de VFS FD está asociada a la detección de plataforma (`UNIX` o `WIN32`), mientras que ps3gba declara `CMAKE_SYSTEM_NAME Generic`.

No debemos inferir que definir `ENABLE_VFS_FD` basta para compilar y enlazar esa implementación en Generic. El workflow debe comprobar que `vfs-fd.c` aparece realmente en el target y que los símbolos POSIX requeridos resuelven. Tampoco debemos inferir que la escritura por `sysFsWrite` ya probada en consola valida las funciones POSIX de descriptor.

**Plan de contingencia:** si el backend FD no queda correctamente seleccionado o no funciona en PS3, mantener el core desacoplado e implementar un backend VFS pequeño para PSL1GHT apoyado en `sysFsOpen/sysFsRead/sysFsWrite/sysFsSeek/sysFsClose` (confirmando primero las firmas disponibles en el SDK). No cambiar el core para esto.

### 3. Threading es una variable de configuración, no una dependencia demostrada

ps3gba configura `USE_PTHREADS=ON` y enlaza `-lpthread`, pero eso no demuestra que el core mínimo de GBA requiera hilos. Nuestro primer intento debe mantener threading desactivado y examinar el resultado. Si la configuración lo activa indirectamente o el enlace revela símbolos de pthread, repetiremos con threading habilitado y registraremos el motivo.

### 4. El primer target de biblioteca puede incluir más de lo que necesitamos

La lista GBA de mGBA incluye el renderer software y también declara `renderers/gl.c`; la inclusión final depende de cómo el CMake raíz compone los grupos y opciones. El core también incluye utilidades comunes, serialización y biblioteca de ROM. No conviene fabricar una lista manual de fuentes a partir de los nombres de los directorios: el primer experimento debe usar el target CMake oficial y revisar el mapa/linker output.

## Configuración experimental propuesta

- Revisión mGBA: `52de910807c0178d6cfb088aa350952569e8f08f`.
- Toolchain: PPU GCC/PSL1GHT ya usado por el smoke test que se ejecutó en PS3 HEN.
- `LIBMGBA_ONLY=ON`, `M_CORE_GBA=ON`, `M_CORE_GB=OFF`.
- `USE_PTHREADS=OFF` inicialmente.
- `COLOR_16_BIT` y `COLOR_5_6_5` coherentes entre core y frontend.
- No aplicar los parches de JIT, DMA, SPU ni audio todavía. Primero medir si el core limpio compila y enlaza.
- Guardar `CMakeCache.txt`, `flags.make`, listado de objetos de `libmgba.a`, mapa del linker y logs.

## Pruebas que debe exigir el siguiente workflow

1. CMake detecta el compilador PPU y genera el target de biblioteca estática.
2. `libmgba.a` se genera y contiene objetos GBA, core y utilidades.
3. Se registra si `vfs-fd.c` fue incluido; no se da por supuesto por el define.
4. El frontend de prueba enlaza con la biblioteca sin incorporar renderer RSX, audio ni JIT.
5. El ELF resultante es ELF64 PowerPC64 big-endian.
6. El artefacto no se considera apto para PS3 hasta instalarlo y probarlo en la consola.

## Decisión

El siguiente paso seguro es un workflow de **core build/link PPU** separado del smoke observable. No crear todavía un PKG de emulador ni importar el frontend completo de ps3gba. El smoke observable existente queda como regresión de arranque PPU y escritura sysFs.

## Fuentes

- ps3gba build script: https://github.com/Khoxle21/ps3gba/blob/main/build.sh
- ps3gba Makefile: https://github.com/Khoxle21/ps3gba/blob/main/Makefile
- ps3gba toolchain CMake: https://github.com/Khoxle21/ps3gba/blob/main/cmake/ps3.cmake
- mGBA root CMake, pinned: https://github.com/mgba-emu/mgba/blob/52de910807c0178d6cfb088aa350952569e8f08f/CMakeLists.txt
- mGBA core source list, pinned: https://github.com/mgba-emu/mgba/blob/52de910807c0178d6cfb088aa350952569e8f08f/src/core/CMakeLists.txt
- mGBA GBA source list, pinned: https://github.com/mgba-emu/mgba/blob/52de910807c0178d6cfb088aa350952569e8f08f/src/gba/CMakeLists.txt
- mGBA utility source list, pinned: https://github.com/mgba-emu/mgba/blob/52de910807c0178d6cfb088aa350952569e8f08f/src/util/CMakeLists.txt
- mGBA VFS FD implementation, pinned: https://github.com/mgba-emu/mgba/blob/52de910807c0178d6cfb088aa350952569e8f08f/src/util/vfs/vfs-fd.c
