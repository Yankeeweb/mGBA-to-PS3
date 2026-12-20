# Prueba mínima del toolchain PPU

Este directorio contiene una prueba de compilación y empaquetado, no un emulador ni una aplicación final.

El programa solo declara y modifica un marcador global y retorna desde `main`. No inicializa RSX, audio, mandos, red, mGBA ni SPU. La intención es aislar la primera comprobación: compilador PPU, cabeceras/bibliotecas PSL1GHT y linker.

## Ejecución local dentro de un entorno PS3DEV

Con PS3DEV y PSL1GHT instalados:

```sh
make -C tests/ps3-smoke
make -C tests/ps3-smoke pkg
```

El primer comando genera `mgba_ps3_smoke.elf`. El segundo genera `mgba_ps3_smoke.self`, `mgba_ps3_smoke.pkg` y `mgba_ps3_smoke.gnpdrm.pkg` mediante las reglas de PSL1GHT.

## CI

El workflow `.github/workflows/ps3-ppu-smoke.yml` descarga el bundle Linux de ps3dev fijado en `nightly-2026-12-18`, verifica su SHA-256, instala PSL1GHT desde el commit fijado, compila el ELF, valida su arquitectura y genera los contenedores SELF/PKG.

La CI comprueba que los archivos existan y publica ELF, SELF, ambos PKG y logs. Esto no demuestra que el SELF arranque en RPCS3 ni en una PS3 real, ni que los PKG puedan instalarse correctamente. Tampoco equivale a una prueba de compatibilidad con PS3HEN.

El siguiente paso es inspeccionar los metadatos y el contenido del paquete en Windows. Como el único entorno de ejecución disponible es una PS3 Super Slim con HEN, la validación posterior será una instalación controlada en esa consola; no se presupone disponibilidad de RPCS3. Consultar `testing/ps3hen-validation-plan.md` y no instalar el PKG hasta completar la inspección.
