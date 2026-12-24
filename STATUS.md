# Estado del proyecto

**Actualizado:** 2026-12-24  
**Estado:** mGBA ejecuta FFTA en PS3 real con vídeo RSX/GPU visible, controles y audio audible. La mecánica de guardado de suspensión propia de FFTA fue probada con éxito dentro del juego. La persistencia de ese guardado después de cerrar y relanzar el emulador aún no está documentada.

## Resumen de funciones confirmadas

- Vídeo: imagen visible en la TV mediante RSX/GPU con escalado.
- Juego: FFTA carga y llega a la pantalla de título/selección y a una batalla en las pruebas del usuario.
- Controles: entrada DualShock 3 integrada.
- Audio: tono diagnóstico audible y audio integrado de mGBA escuchado en PS3.
- **Guardado de suspensión propio de FFTA: confirmado por el usuario.** Flujo probado: guardar durante una batalla, volver al menú principal del juego y cargar ese guardado desde el propio juego; la batalla se recuperó correctamente.
- Rendimiento: las mediciones de presentación se acercan a 59.9 FPS, pero el usuario percibe la emulación lenta. El objetivo de 100% de velocidad no está cumplido.

## Guardado de FFTA y prueba técnica de archivos

### A. Mecánica de guardado de suspensión del juego — probada

No es un save state de mGBA. Es la función que ofrece el propio Final Fantasy Tactics Advance. El usuario confirmó en la PS3 que pudo guardar durante una batalla, regresar al menú principal y cargar ese guardado desde el menú del juego, recuperando correctamente la partida/batalla.

La prueba confirma que esa mecánica funciona en la sesión observada. Queda pendiente comprobar si el guardado sigue disponible después de cerrar completamente mGBA y volver a abrirlo.

### B. Prueba técnica V1 de persistencia — resultado fallido independiente

La prueba separada `MGBA-PS3-SAVE-PERSISTENCE-V1` intenta manejar el archivo de guardado del cartucho a través de `core->loadSave` y `core->savedataClone`.

El log `mgba_ps3_save_persistence_test.txt` informa:
- `SAVE_FILE_SIZE_BEFORE_LOAD=65536`
- `STAGE=SAVE_FILE_ATTACHED`
- al salir: `STAGE=SAVE_RENAME_FAILED`
- luego `STAGE=CORE_DEINIT_OK` y `STAGE=RSX_FINISH_OK`

Aunque en GitHub existen `mgba_test.sav` y `mgba_test.sav.tmp` de 65.536 bytes, el marcador `SAVE_RENAME_FAILED` indica que esa prueba técnica no completó su renombrado final. No debe confundirse con la prueba funcional de guardado dentro de FFTA. Tampoco demuestra que el guardado de FFTA se pierda: ese punto requiere una prueba de cierre y reapertura.

## Rendimiento y audio

- FAST + GPU y VIDEO-B GPU registraron ventanas de aproximadamente 59.9 FPS de presentación.
- El FPS de presentación no equivale necesariamente a velocidad de ejecución del juego.
- Mantener la ruta RSX/GPU que mostró imagen en TV.
- Mantener FAST + GPU como base de comparación; el recuento corregido del log FAST + GPU es 79.092 bloques, no 23.999.
- El juego integrado tiene sonido, pero el usuario informa que la experiencia global sigue lenta.
- Próxima instrumentación: tiempo del core y frames reales de juego, ocupación de cola de audio (mínimo/máximo/promedio), muestras producidas/consumidas/descartadas y underruns.

## Próximos pasos

1. Priorizar la optimización de velocidad real, separando core, sincronización de vídeo y audio.
2. Probar la persistencia del guardado de suspensión de FFTA cerrando y relanzando mGBA.
3. Investigar por separado la causa de `SAVE_RENAME_FAILED` en la prueba técnica V1.
4. Mantener pruebas independientes con builds y logs separados.
5. Después de estabilidad: RTC, bezels, RetroAchievements y conectividad/link.

## Criterios de aceptación

- Guardado de FFTA: guardar con la función propia del juego durante la batalla, volver al menú principal y cargarlo; comprobar recuperación.
- Persistencia entre sesiones: cerrar completamente mGBA, volver a abrirlo y comprobar que FFTA aún permite recuperar ese guardado.
- La prueba técnica de renombrado de archivos se registra por separado y no sustituye las pruebas funcionales del juego.
