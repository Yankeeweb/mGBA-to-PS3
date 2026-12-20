# Prueba mínima del toolchain PPU

Este directorio contiene una prueba de compilación, no un emulador ni una aplicación final.

El programa solo declara y modifica un marcador global y retorna desde main. No inicializa RSX, audio, mandos, red, mGBA ni SPU. La intención es aislar la primera comprobación: compilador PPU + cabeceras/bibliotecas PSL1GHT + linker.

## Ejecución local dentro de un entorno PS3DEV

Con PS3DEV y PSL1GHT instalados:

    make -C tests/ps3-smoke

El resultado esperado es mgba_ps3_smoke.elf en este directorio. Para generar los contenedores de prueba, ejecutar:\n\n    make -C tests/ps3-smoke pkg\n\nEsto genera mgba_ps3_smoke.self, mgba_ps3_smoke.pkg y mgba_ps3_smoke.gnpdrm.pkg mediante las reglas de PSL1GHT. La CI comprueba que los dos archivos PKG existan; no certifica su instalación ni su ejecución en una consola.

## CI

El workflow .github/workflows/ps3-ppu-smoke.yml descarga el bundle Linux de ps3dev fijado en nightly-2026-12-18, verifica su SHA-256, instala PSL1GHT desde el commit fijado y compila el ELF.

La CI verifica que el archivo sea ELF64, big-endian y PowerPC64. Esto no demuestra que arranque en RPCS3 ni en PS3 real. Tampoco produce un SELF o PKG instalable.

No se debe instalar ni ejecutar un artefacto en PS3HEN hasta completar las validaciones posteriores y revisar el contenido del paquete.
