# Validación en hardware PS3HEN — 2026-12-20

## Resultado confirmado por el usuario

El usuario ejecutó en una PS3 Super Slim con firmware 4.93 y PS3HEN 3.6.0 el paquete observable `MGBA00002` y recuperó por FTP el archivo:

`/dev_hdd0/tmp/mgba_ps3_observable_smoke.txt`

Contenido reportado exactamente:

```text
MGBA-PS3-OBSERVABLE-SMOKE
STAGE=MAIN_REACHED
STAGE=SYSFS_WRITE_OK
```

## Qué demuestra

- El paquete pudo instalarse y la aplicación pudo iniciarse en ese hardware/configuración.
- El flujo de ejecución llegó a `main()`.
- La aplicación pudo cargar el módulo de filesystem y escribir el registro mediante las funciones sysFs de PSL1GHT.
- Se valida el toolchain PPU y el ciclo de empaquetado/instalación/ejecución para esta configuración concreta de PS3HEN.

## Qué NO demuestra

- No demuestra que el núcleo mGBA esté integrado.
- No prueba vídeo RSX, audio, entrada de mando, carga de ROM, guardados ni rendimiento.
- No prueba compatibilidad con otras versiones de firmware/HEN o modelos de PS3.
- No convierte automáticamente el PKG en un paquete con firma comercial/oficial. La inspección PkgLens previa indicó fallos en sus verificaciones de autenticidad PKG, aunque el SELF se pudo analizar y la ejecución real fue exitosa. Registrar ambos hechos: verificación criptográfica PkgLens fallida y aceptación/ejecución empírica en la consola.

## Plataforma validada

- Consola: PS3 Super Slim.
- Firmware: 4.93.
- HEN: 3.6.0.
- Transferencia/inspección del archivo: FTP con FileZilla.
- Resultado: PASS para el smoke test observable.

## Próxima fase técnica

No añadir todavía renderer SPU ni JIT. Crear una rama/target de integración mGBA PPU que:
1. Fije el SHA exacto del núcleo mGBA.
2. Empiece con dependencias mínimas y desactive backends no usados (Qt, SDL, OpenGL, Vulkan, audio host, JIT).
3. Compile el core estático para PPC64 big-endian con PSL1GHT.
4. Primero ejecute una prueba de inicialización y apagado del core sin ROM ni vídeo.
5. Después cargue una ROM homebrew de prueba y mida ciclos/tiempo.
6. Mantenga el smoke observable como regresión independiente.

Antes de integrar, auditar los sistemas de build de mGBA (CMake) y dependencias realmente necesarias en PS3; no asumir que todo el proyecto compila solo cambiando el compilador.
