# Segundo intento de compilación del core PPU — 2026-12-20

## Resultado técnico

La ejecución de GitHub Actions `50696918162` compiló correctamente la biblioteca estática de mGBA para PPU:

- Revisión mGBA fijada: `52de910807c0178d6cfb088aa350952569e8f08f`.
- Toolchain: PS3DEV PPU GCC/G++, PSL1GHT fijado en `89e42a743c40e42d0aa236f50445901b38e8d52d`.
- Configuración: `LIBMGBA_ONLY=ON`, GBA habilitado, GB deshabilitado, pthreads deshabilitados.
- El backend `vfs-fd.c` fue seleccionado y compilado.
- El log muestra `[100%] Linking C static library libmgba.a` y `[100%] Built target mgba`.
- El archivo `libmgba.a` fue encontrado, copiado como `libmgba-ps3-ppu.a` y listado mediante `ppu-ar t`.

## Por qué el workflow terminó en failure

El paso de inspección posterior falló en una expresión `grep` que buscaba nombres de miembros de archivo con rutas, por ejemplo `gba/core.c.obj`. El archivo creado por CMake/AR contiene nombres aplanados como `core.c.obj`, `vfs.c.obj` y `vfs-fd.c.obj`. Por lo tanto, falló una aserción de inspección, no la compilación de la biblioteca.

El paso de subida de artefactos quedó omitido debido al fallo de ese mismo job. No se publicó un ZIP descargable de esta ejecución.

## Corrección aplicada

En el commit `fec75ba9432c42d8a0f49812ad9851ef0a839b34`, el workflow `.github/workflows/mgba-core-ppu.yml` fue corregido para comprobar los nombres aplanados de los objetos:

- `core.c.obj`
- `vfs.c.obj`
- `vfs-fd.c.obj`

La corrección debe validarse en una nueva ejecución. No se debe considerar todavía que existe un artefacto de biblioteca publicado.

## Qué demuestra y qué no

Demuestra que, con esta configuración y revisión fijada, el compilador PPU pudo compilar y enlazar estáticamente el core mGBA completo configurado para GBA, incluyendo el backend VFS FD.

Todavía no demuestra que un frontend PS3 pueda enlazar contra esa biblioteca, que las llamadas POSIX del backend VFS se resuelvan en el enlace final, que el core inicialice en la consola, ni que pueda cargar ROM, producir framebuffer, reproducir audio o alcanzar rendimiento jugable.

## Próximo hito

Repetir el workflow corregido, descargar e inspeccionar el artefacto `libmgba-ps3-ppu.a`, y después crear un frontend PPU mínimo que enlace el core e invoque `GBACoreCreate()`/inicialización de `mCore`. La siguiente prueba en hardware debe limitarse inicialmente a crear y destruir el core y registrar el resultado en HDD, sin introducir todavía RSX, audio ni entrada.
