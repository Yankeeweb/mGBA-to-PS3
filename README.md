# mGBA-to-PS3

Investigación y desarrollo de un port nativo de **mGBA para PlayStation 3**, con prioridad en PS3HEN y un flujo de trabajo desde Windows.

> **Estado actualizado (2026-12-24):** el core GBA compila para PPU y ejecuta juegos en una PS3 Super Slim real. Se consiguió imagen visible mediante la ruta de presentación RSX con escalado GPU, controles DualShock 3 y salida de audio integrada audible. FFTA alcanza su pantalla inicial. La velocidad percibida todavía es inferior a la deseada y el objetivo sigue siendo 100% de velocidad sostenida. La persistencia de partidas tiene una implementación candidata compilada, pero aún no está validada mediante guardar, salir y continuar tras relanzar.

## Entorno objetivo

- Consola: PlayStation 3 Super Slim con PS3HEN 3.6.0.
- PC de desarrollo: Windows 10 x64.
- Restricción práctica: evitar requerir instalación de Linux en el PC.
- SDK homebrew: [PSL1GHT](https://github.com/ps3dev/PSL1GHT).

## Hitos verificados en hardware

- Core mGBA GBA compilado para PPU y enlazado a un frontend nativo.
- ROM GBA cargada desde el HDD interno y fotograma del core ejecutado.
- Ruta de presentación RSX/GPU con imagen visible en la TV; FFTA llegó a mostrar su pantalla de título/selección.
- El camino de vídeo GPU es el que debe preservarse: no sustituirlo por el camino de blit CPU que produjo rendimiento inferior y/o artefactos en pruebas anteriores.
- Entrada DualShock 3 integrada; el mapeo y la salida Start + Select están presentes en la rama de integración.
- El diagnóstico aislado de tono confirmó que la salida de audio de PS3 funciona.
- La integración de audio en mGBA produjo sonido audible en la prueba del usuario; aún requiere ajuste de sincronización/rendimiento.
- Las pruebas FAST + GPU registraron ventanas cercanas a 59.9 FPS de presentación. Esto no equivale por sí solo a velocidad de emulación correcta: el usuario todavía percibe el juego lento.

## Guardados: candidato pendiente de validación

La rama `feature/persistent-gba-save-v1` incorpora apertura de save mediante VFS de mGBA y exportación de una copia al salir. Se compiló un PKG de prueba independiente. No declarar guardado persistente funcional hasta que una PS3 real complete el ciclo: guardar dentro de FFTA, salir, relanzar y recuperar el progreso.

Detalles: [SAVE-PERSISTENCE-V1](tests/mgba-first-image/SAVE-PERSISTENCE-V1.md).

## Prioridades actuales

1. Mantener intacta la ruta de vídeo RSX/GPU que ya mostró imagen.
2. Medir y corregir la velocidad real del core; no confundir FPS de presentación con velocidad del juego.
3. Ajustar la sincronización de audio sin introducir underruns, latencia excesiva ni ralentización.
4. Validar guardado y restauración real de SRAM/Flash/EEPROM.
5. Seguir validando controles y salida Start + Select en juegos.
6. Después: RTC, bezels, RetroAchievements y conectividad/link según viabilidad.

## Documentos y pruebas

- [Hoja de ruta](ROADMAP.md)
- [Estado actual y criterios de verificación](STATUS.md)
- [Licencias y atribución](LICENSES.md)
- [Auditoría de ps3gba](research/ps3gba.md)
- [mGBA upstream](research/upstream-mgba.md)
- [Auditoría de presentación RSX](research/rsx-presentation-audit-2026-12-21.md)
- [Prueba de primer fotograma](tests/mgba-first-frame/README.md)
- [Prueba de audio y controles](tests/mgba-first-image/README.md)
- [Prueba de persistencia](tests/mgba-first-image/SAVE-PERSISTENCE-V1.md)

## Frontend experimental

La rama `feature/minimal-rom-browser-v1` incorpora el primer selector de ROMs `.gba` para HDD y USB. La compilación CI FAST + RSX/GPU terminó correctamente y generó PKG (workflow [51602911004](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/51602911004)); la validación en PS3 física sigue pendiente. El código del paquete coincide con el código fuente actual de la rama. **No confiar todavía en los guardados:** la exportación usa `rename()` y la prueba previa de persistencia falló en `SAVE_RENAME_FAILED`. Diseño y criterios: [ROM Browser V1](architecture/minimal-rom-browser-v1.md).

El PKG V1 no incluye bezel. El marco visual inspirado en Pokémon Box se mantiene como una función gráfica separada, posterior a la validación del selector. Estudio: [Pokémon Box-inspired bezel](architecture/pokemon-box-bezel-study.md).

## Principios de ingeniería

1. No confundir compilación/CI con validación en una PS3 física.
2. No confundir FPS de presentación con velocidad de emulación.
3. No reemplazar una ruta de vídeo visible y funcional sin una prueba comparativa en consola.
4. Registrar resultados negativos y positivos con sus logs y límites.
5. Mantener cambios experimentales aislados; no sobrescribir la rama estable.
6. No declarar persistencia de guardados hasta demostrar restauración tras relanzar.
