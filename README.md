# mGBA-to-PS3

Investigación y desarrollo de un port nativo de **mGBA para PlayStation 3**, con prioridad en PS3HEN y un flujo de trabajo desde Windows.

> **Estado actualizado (2026-12-24):** mGBA ya ejecuta FFTA en una PS3 Super Slim real con imagen visible mediante RSX/GPU, controles y sonido integrado audible. El usuario confirmó que funciona la **mecánica de guardado de suspensión propia de FFTA**: guardar durante una batalla, volver al menú principal del juego y cargar ese guardado desde el propio juego. La velocidad percibida sigue por debajo del objetivo de 100%. Una prueba técnica separada de escritura/renombrado de archivo terminó con `STAGE=SAVE_RENAME_FAILED`; ese resultado no invalida ni reemplaza la prueba funcional de la mecánica de guardado de FFTA.

## Entorno objetivo

- Consola: PlayStation 3 Super Slim con PS3HEN 3.6.0.
- PC de desarrollo: Windows 10 x64.
- Restricción práctica: evitar requerir instalación de Linux en el PC.
- SDK homebrew: [PSL1GHT](https://github.com/ps3dev/PSL1GHT).

## Hitos confirmados en PS3 física

- Core GBA de mGBA compilado para PPU, ROM cargada desde el HDD y frames ejecutados.
- FFTA mostrado en TV mediante la ruta de presentación RSX/GPU con escalado.
- Entrada DualShock 3 integrada; Start + Select está configurado como combinación de salida.
- El diagnóstico aislado de tono fue audible y la integración posterior de audio mGBA también produjo sonido.
- **Guardado de suspensión de FFTA:** confirmado por el usuario. Se guardó durante una batalla, se volvió al menú principal y se cargó el guardado desde el propio juego correctamente.
- Las pruebas FAST + GPU midieron aproximadamente 59.9 FPS de presentación, pero esto no demuestra por sí solo velocidad GBA real. El usuario todavía percibe el juego lento.

## Guardados

- **Mecánica de guardado de suspensión del propio FFTA:** probada y confirmada en PS3. El juego permitió guardar durante una batalla, regresar al menú principal y recuperar la batalla cargando ese guardado desde sus propios menús.
- **Persistencia tras cerrar y relanzar el emulador:** todavía no hay una prueba documentada que confirme que ese guardado siga disponible después de terminar el proceso y volver a abrir mGBA.
- **Prueba técnica V1 de persistencia:** el registro `mgba_ps3_save_persistence_test.txt` termina con `STAGE=SAVE_RENAME_FAILED`. Es una prueba separada del flujo funcional de guardado de FFTA; no debe usarse para negar el resultado observado dentro del juego ni para afirmar persistencia tras relanzar.

## Prioridades actuales

1. Preservar la ruta RSX/GPU visible.
2. Investigar la velocidad real de emulación: no confundir FPS de presentación con velocidad del juego.
3. Ajustar sincronización de audio sin ralentizar el core ni introducir cortes.
4. Verificar si el guardado de suspensión de FFTA se conserva al cerrar y relanzar el emulador.
5. Corregir por separado el fallo de renombrado de la prueba técnica V1.
6. Después: RTC, bezels, RetroAchievements y conectividad/link según viabilidad.

## Documentos y pruebas

- [Hoja de ruta](ROADMAP.md)
- [Estado actual y criterios de verificación](STATUS.md)
- [Licencias y atribución](LICENSES.md)
- [Auditoría de presentación RSX](research/rsx-presentation-audit-2026-12-21.md)
- [Prueba de primer fotograma](tests/mgba-first-frame/README.md)
- [Prueba de audio y controles](tests/mgba-first-image/README.md)
- [Candidato de persistencia V1](tests/mgba-first-image/SAVE-PERSISTENCE-V1.md)
- Logs de rendimiento y persistencia en la raíz del repositorio.

## Principios de ingeniería

1. No confundir compilación/CI con validación en PS3 física.
2. No confundir FPS de presentación con velocidad de emulación.
3. Describir por separado las mecánicas de guardado del juego y las pruebas técnicas de persistencia del frontend.
4. No reemplazar una ruta de vídeo visible sin prueba comparativa en consola.
5. Registrar los resultados positivos y negativos, incluidos los fallos.
6. No declarar persistencia tras relanzar hasta probar el cierre y la reapertura del emulador.
