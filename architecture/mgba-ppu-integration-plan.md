# Plan de integración del núcleo mGBA en PPU — 2026-12-20

## Revisión upstream fijada para auditoría

- Repositorio: https://github.com/mgba-emu/mgba
- Rama consultada: `master`
- SHA observado el 2026-12-20: `e86d28f1387a6b68c49a255e1b3edf56d9469b26`
- No usar `master` flotante en builds: el SHA debe fijarse en el submódulo/checkout.

## Hallazgo del sistema de build

El CMakeLists upstream contiene una modalidad `LIBMGBA_ONLY`:
- Excluye frontends (`DISABLE_FRONTENDS`).
- Desactiva dependencias externas (`DISABLE_DEPS`).
- Fuerza biblioteca estática (`BUILD_STATIC` ON, `BUILD_SHARED` OFF).
- Mantiene GBA y GB activados por defecto si no se especifica lo contrario.

También trata `CMAKE_SYSTEM_NAME=Generic` como plataforma embebida: desactiva frontends y dependencias para plataformas sin sistema operativo convencional, activa `MINIMAL_CORE` y `ENABLE_EXTRA`, y fuerza biblioteca estática. Sin embargo, la configuración de plataforma y sus funciones libc deben auditarse: PS3/PSL1GHT no debe asumirse equivalente a una plataforma bare-metal genérica.

## Recomendación

No intentar compilar la aplicación completa mGBA (Qt/SDL) ni añadir dependencias multimedia de escritorio. El primer target debe ser una biblioteca estática del core GBA, con un adaptador PPU que use:
- VFS/archivos PSL1GHT o una capa mínima de lectura de ROM.
- Framebuffer intermedio de 240x160 en RAM.
- Audio desactivado inicialmente.
- Sin JIT y sin threading al comienzo.
- Sin GB/GBC en el primer hito si complica el tamaño/dependencias; habilitarlo después.
- Sin SQLite, PNG, zlib, libzip, FFmpeg, Lua, Qt, SDL, OpenGL/GLES ni scripting en la primera build, salvo que el análisis de dependencias del core demuestre que algo es imprescindible.

## Hitos incrementales

1. **Core-link smoke:** compilar y enlazar un pequeño ejecutable PS3 con el core estático y una llamada de inicialización/destrucción. No cargar ROM todavía.
2. **ROM-load smoke:** cargar una ROM homebrew GBA conocida, crear el contexto/core y comprobar estado/identidad sin vídeo.
3. **Frame smoke:** ejecutar un frame y comprobar que el framebuffer 240x160 se actualiza con valores esperados.
4. **RSX present:** presentar ese framebuffer en pantalla.
5. **Pad:** mapear controles PS3 a botones GBA.
6. **Audio:** añadir salida y sincronización.
7. **Save:** SRAM/Flash/EEPROM y save states.

## Riesgos a resolver antes del primer enlace

- mGBA usa abstracciones de plataforma, VFS, threading, timers y atomics que pueden asumir POSIX/libc.
- El port PPU requiere confirmar soporte de atomics C11 y disponibilidad de funciones libc bajo PSL1GHT/newlib.
- Big-endian: revisar todos los accesos a buffers, formatos de píxel, archivos de save y formatos de patch; no asumir que el host es little-endian.
- Desactivar threading no basta si el código incluye pthreads o espera semánticas de sincronización específicas.
- La compilación CMake upstream no es todavía el build final de PS3; evaluar primero un target Makefile/PSL1GHT con fuentes del core y lista de dependencias explícita.

## Criterio

No declarar “mGBA integrado” hasta que el ejecutable contenga y enlace el core upstream fijado por SHA. No declarar “juego funcional” hasta que cargue una ROM y produzca frames verificables en la consola real.
