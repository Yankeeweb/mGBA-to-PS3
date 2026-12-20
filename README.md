# mGBA-to-PS3

Investigación y desarrollo de un port nativo de **mGBA para PlayStation 3**, con prioridad en PS3HEN y un flujo de trabajo desde Windows.

> Estado: fase de auditoría y validación incremental del toolchain. Este repositorio no contiene todavía un port propio ni afirma que una compilación propia haya sido probada en hardware.

## Objetivos

- Aprovechar el núcleo upstream de [mGBA](https://github.com/mgba-emu/mgba).
- Estudiar y validar las adaptaciones existentes para PS3, especialmente [Khoxle21/ps3gba](https://github.com/Khoxle21/ps3gba).
- Separar resultados de RPCS3, pruebas en PS3 real y afirmaciones de los autores.
- Conseguir una aplicación funcional en PS3HEN.
- Mantener trazabilidad de parches, dependencias y licencias.

## Entorno objetivo

- Consola: PlayStation 3 Super Slim con PS3HEN.
- PC de desarrollo: Windows 10 x64.
- Restricción práctica: evitar requerir instalación de Linux en el PC.
- SDK homebrew de referencia: [PSL1GHT](https://github.com/ps3dev/PSL1GHT).

## Documentos

- [Hoja de ruta](ROADMAP.md)
- [Estado actual y criterios de verificación](STATUS.md)
- [Licencias y atribución](LICENSES.md)
- [Auditoría de ps3gba](research/ps3gba.md)
- [Port experimental independiente](research/experimental-port.md)
- [mGBA upstream](research/upstream-mgba.md)
- [Arquitectura Cell/PS3](architecture/cell.md)
- [JIT y memoria ejecutable](architecture/jit.md)
- [Pruebas en PS3HEN](testing/platform-validation.md)
- [Plan de validación con PS3HEN](testing/ps3hen-validation-plan.md)
- [Entorno Windows](build/windows.md)
- [Auditoría de toolchain y CI PPU](build/toolchain-audit.md)
- [Smoke test PPU baseline](tests/ps3-smoke/README.md)
- [Smoke test PPU observable](tests/ps3-smoke-observable/README.md)
- [Inspección estática del primer artifact SELF/PKG](testing/artifact-inspection-2026-12-20.md)
- [Herramientas para inspeccionar PKG y SELF](research/pkg-inspection-tools.md)

## Principios de ingeniería

1. No confundir compatibilidad con RPCS3 con compatibilidad en una PS3 física.
2. No presentar como verificado lo que solo figura en README, comentarios o reportes de terceros.
3. No copiar código sin revisar licencia, procedencia y diferencias respecto de upstream.
4. Mantener los cambios pequeños y medibles; primero arranque, ROM, vídeo, audio, controles y guardado.
5. Conservar una ruta de compilación reproducible y documentar cada herramienta y versión.

## Estado

La primera etapa es una auditoría técnica/documental. Ya existe una CI PPU que genera ELF/SELF/PKG de prueba y una variante observable separada que intenta dejar un registro mediante sysFs. El siguiente umbral es compilar e inspeccionar ese nuevo artifact; todavía no hay una prueba de ejecución en PS3HEN ni una build propia de mGBA.
