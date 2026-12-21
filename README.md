# mGBA-to-PS3

Investigación y desarrollo de un port nativo de **mGBA para PlayStation 3**, con prioridad en PS3HEN y un flujo de trabajo desde Windows.

> Estado: el core GBA de mGBA compila para PPU, está enlazado a un frontend nativo y ya ejecutó un fotograma en una PS3 Super Slim real. El framebuffer 240×160 fue leído correctamente en CPU. La presentación RSX, controles, audio y guardados siguen pendientes; todavía no es un emulador jugable completo.

## Objetivos

- Aprovechar el núcleo upstream de [mGBA](https://github.com/mgba-emu/mgba).
- Estudiar y validar adaptaciones existentes para PS3, especialmente [Khoxle21/ps3gba](https://github.com/Khoxle21/ps3gba).
- Separar resultados de RPCS3, pruebas en PS3 real y afirmaciones de terceros.
- Conseguir una aplicación funcional en PS3HEN.
- Mantener trazabilidad de parches, dependencias y licencias.

## Entorno objetivo

- Consola: PlayStation 3 Super Slim con PS3HEN.
- PC de desarrollo: Windows 10 x64.
- Restricción práctica: evitar requerir instalación de Linux en el PC.
- SDK homebrew: [PSL1GHT](https://github.com/ps3dev/PSL1GHT).

## Hitos verificados

- Biblioteca estática GBA mGBA compilada para PPU.
- Frontend enlazado y ejecutado en PS3 física.
- ROM abierta, validada y cargada desde el HDD interno.
- Un fotograma ejecutado y framebuffer 240×160 leído por el PPU.
- Evidencia y log: [validación del primer fotograma](testing/ps3-first-frame-validation-2026-12-21.md).
- Compilación: [GitHub Actions 50801962308](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/50801962308).

## Documentos y pruebas

- [Hoja de ruta](ROADMAP.md)
- [Estado actual y criterios de verificación](STATUS.md)
- [Licencias y atribución](LICENSES.md)
- [Auditoría de ps3gba](research/ps3gba.md)
- [Port experimental independiente](research/experimental-port.md)
- [mGBA upstream](research/upstream-mgba.md)
- [Auditoría de presentación RSX](research/rsx-presentation-audit-2026-12-21.md)
- [Arquitectura Cell/PS3](architecture/cell.md)
- [JIT y memoria ejecutable](architecture/jit.md)
- [Pruebas en PS3HEN](testing/platform-validation.md)
- [Plan de validación con PS3HEN](testing/ps3hen-validation-plan.md)
- [Entorno Windows](build/windows.md)
- [Auditoría de toolchain y CI PPU](build/toolchain-audit.md)
- [Prueba de inicialización del core mGBA](tests/mgba-core-init/README.md)
- [Prueba de primer fotograma](tests/mgba-first-frame/README.md)
- [Prueba diagnóstica RSX](tests/rsx-smoke/README.md) (compilación y prueba física pendientes)

## Principios de ingeniería

1. No confundir compatibilidad con RPCS3 con compatibilidad en una PS3 física.
2. No presentar como verificado lo que solo figura en README, comentarios o reportes de terceros.
3. No copiar código sin revisar licencia, procedencia y diferencias respecto de upstream.
4. Mantener cambios pequeños y medibles: arranque, ROM, vídeo, audio, controles y guardado.
5. Conservar una ruta de compilación reproducible y documentar cada herramienta y versión.

## Estado

El proyecto ya superó la fase de inicialización/carga y ejecutó un fotograma real del core GBA en la consola objetivo. El siguiente umbral es presentar el framebuffer mediante RSX y luego mantener el emulador en un bucle de frames con entrada y sincronización. La prueba de un fotograma no debe confundirse con compatibilidad completa ni con una versión jugable.
