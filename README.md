# mGBA-to-PS3

Investigación y desarrollo de un port nativo de **mGBA para PlayStation 3**, con prioridad en PS3HEN y un flujo de trabajo desde Windows.

> Estado: la biblioteca estática GBA de mGBA ya compila para PPU/PowerPC. Se está probando el enlace con un frontend PPU y la inicialización del core. Todavía no hay un emulador jugable probado en PS3.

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

## Documentos y pruebas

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
- [Smoke test PPU observable](tests/ps3-smoke-observable/README.md)
- [Prueba de inicialización del core mGBA](tests/mgba-core-init/README.md)
- [Workflow de compilación de biblioteca](.github/workflows/mgba-core-ppu.yml)
- [Workflow de inicialización del core](.github/workflows/mgba-core-init-ppu.yml)
- [Herramientas para inspeccionar PKG y SELF](research/pkg-inspection-tools.md)

## Principios de ingeniería

1. No confundir compatibilidad con RPCS3 con compatibilidad en una PS3 física.
2. No presentar como verificado lo que solo figura en README, comentarios o reportes de terceros.
3. No copiar código sin revisar licencia, procedencia y diferencias respecto de upstream.
4. Mantener cambios pequeños y medibles: arranque, ROM, vídeo, audio, controles y guardado.
5. Conservar una ruta de compilación reproducible y documentar cada herramienta y versión.

## Estado

La prueba observable independiente fue ejecutada en una PS3 HEN real y confirmó arranque PPU y escritura sysFs. Además, GitHub Actions compiló y publicó la biblioteca estática GBA para PPU. El siguiente umbral es enlazarla con el frontend, ejecutar `mCore` y validar ese comportamiento en la consola. La compilación de la biblioteca, por sí sola, no es un port funcional.
