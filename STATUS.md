# Estado del proyecto

**Actualizado:** 2026-12-24  
**Estado:** mGBA ejecuta FFTA en PS3 real con vídeo RSX/GPU visible, controles y audio audible. Los guardados rápidos fueron probados con éxito durante la misma sesión. La persistencia del guardado interno del cartucho sigue pendiente y la primera prueba V1 terminó con un error de renombrado.

## Resumen de funciones confirmadas

- Vídeo: imagen visible en la TV mediante RSX/GPU con escalado.
- Juego: FFTA carga y llega a la pantalla de título/selección y a una batalla en las pruebas del usuario.
- Controles: entrada DualShock 3 integrada.
- Audio: tono diagnóstico audible y audio integrado de mGBA escuchado en PS3.
- **Guardado rápido (save state): confirmado por el usuario.** Flujo probado: guardar durante una batalla, volver al menú principal y cargar el guardado rápido; el estado se recuperó correctamente.
- Rendimiento: las mediciones de presentación se acercan a 59.9 FPS, pero el usuario percibe la emulación lenta. El objetivo de 100% de velocidad no está cumplido.

## Distinción de guardados

### A. Save state / guardado rápido — probado

El usuario confirmó en hardware real que pudo guardar el estado del emulador durante una batalla de FFTA, volver al menú principal y cargar ese guardado rápido con éxito.

Esto demuestra restauración del estado durante la sesión de ejecución. No demuestra por sí solo que el estado sobreviva al cierre del proceso, al reinicio de la consola o que el guardado interno del cartucho funcione.

### B. Guardado interno del juego — no validado

La prueba separada `MGBA-PS3-SAVE-PERSISTENCE-V1` intenta manejar el guardado SRAM/Flash/EEPROM del cartucho a través de `core->loadSave` y `core->savedataClone`.

El log publicado en el repositorio, `mgba_ps3_save_persistence_test.txt`, informa:
- `SAVE_FILE_SIZE_BEFORE_LOAD=65536`
- `STAGE=SAVE_FILE_ATTACHED`
- al salir: `STAGE=SAVE_RENAME_FAILED`
- luego `STAGE=CORE_DEINIT_OK` y `STAGE=RSX_FINISH_OK`

Aunque en GitHub existen `mgba_test.sav` y `mgba_test.sav.tmp` de 65.536 bytes, el marcador explícito `SAVE_RENAME_FAILED` significa que la exportación final no terminó correctamente. No declarar guardado interno funcional ni inferir restauración exitosa a partir del tamaño del archivo.

La siguiente tarea de guardado debe corregir la causa de `SAVE_RENAME_FAILED` y validar por separado el ciclo guardar dentro del juego → salir del emulador → relanzar → continuar la partida.

## Rendimiento y audio

- FAST + GPU y VIDEO-B GPU registraron ventanas de aproximadamente 59.9 FPS de presentación.
- El FPS de presentación no equivale necesariamente a velocidad de ejecución del juego.
- Mantener la ruta RSX/GPU que mostró imagen en TV.
- Mantener FAST + GPU como base de comparación; el recuento corregido del log FAST + GPU es 79.092 bloques, no 23.999.
- El juego integrado tiene sonido, pero el usuario informa que la experiencia global sigue lenta.
- Próxima instrumentación: tiempo del core y frames reales de juego, ocupación de cola de audio (mínimo/máximo/promedio), muestras producidas/consumidas/descartadas y underruns.

## Próximos pasos

1. Analizar el error de renombrado en el guardado interno V1; no cambiar el método de vídeo.
2. Mantener los save states funcionales y añadir pruebas de persistencia del propio estado si esa función lo permite.
3. Localizar el cuello de botella de velocidad real, separando core, sincronización de vídeo y audio.
4. Probar cada ajuste con builds independientes y logs separados.
5. Después de estabilidad: RTC, bezels, RetroAchievements y conectividad/link.

## Regla de aceptación

- Save state: guardar y cargar un estado en la PS3 y observar que el juego vuelve al punto guardado.
- Save de cartucho: guardar con la función propia del juego, cerrar el emulador, relanzar y recuperar el progreso.
- Una función no sirve como evidencia de la otra.
