# mGBA-to-PS3

Investigación y desarrollo de un port nativo de **mGBA para PlayStation 3**, con prioridad en PS3HEN y un flujo de trabajo desde Windows.

> **Estado actualizado (2026-12-27):** mGBA ejecuta juegos GBA en una PS3 Super Slim real con vídeo RSX/GPU visible, controles y audio integrado audible. La ruta de trabajo de referencia es **FAST + GPU**. Las pruebas de presentación han rondado 59.9 FPS, pero eso no equivale a demostrar velocidad GBA completa; el usuario todavía informa lentitud perceptible. La mecánica de guardado nativa de FFTA fue probada correctamente dentro del propio juego y el usuario confirma que el guardado está resuelto.

## Entorno objetivo

- Consola: PlayStation 3 Super Slim con PS3HEN 3.6.0.
- PC de desarrollo: Windows 10 x64.
- Restricción práctica: evitar requerir instalación de Linux en el PC.
- SDK homebrew: [PSL1GHT](https://github.com/ps3dev/PSL1GHT).

## Hitos confirmados en PS3 física

- Core GBA de mGBA compilado para PPU y ROM cargada desde HDD.
- Presentación visible mediante RSX/GPU con escalado.
- Entrada DualShock 3 integrada.
- Audio integrado de mGBA audible en PS3.
- Pokémon Esmeralda cargado correctamente desde el selector de ROMs.
- El selector V1 registró 15 ROMs y seleccionó `/dev_hdd0/ROMS/Pokémon - Edición Esmeralda (Spain).gba`.
- Guardado de suspensión propio de FFTA probado dentro del juego: guardar durante una batalla, volver al menú principal y cargar desde el menú del propio juego. El usuario confirma que está resuelto.

## Rendimiento

- Mantener **FAST + GPU** como base funcional y de comparación; no reemplazarla por la ruta CPU ni por builds GPU anteriores que dieron pantalla negra o imagen incorrecta.
- Las mediciones cercanas a 59.9 FPS son de presentación. No prueban por sí solas que el core ejecute a velocidad GBA completa.
- Prioridad pendiente: medir y optimizar velocidad real del core, sin degradar vídeo, audio ni controles.
- Ajustar sincronización de audio con mediciones de producción/consumo/descartes y underruns, sin ralentizar el core.

## Frontend, ROMs y texto

- El selector V1 ya detectó y cargó Pokémon Esmeralda.
- Se debe conservar el directorio HDD `/dev_hdd0/ROMS` y mantener la posibilidad de seleccionar ROMs desde USB.
- Problemas comunicados por el usuario: acentos y caracteres de nombres de ROM que no se conservan correctamente; tamaño de fuente excesivo y nombres que se recortan.
- Objetivo de texto: Unicode real donde sea viable, incluyendo español (á, é, í, ó, ú, ü, ñ, Ñ) y caracteres japoneses; no asumir que UTF-8 por sí solo resuelve la cobertura de glifos.
- La auditoría PDF de fuentes/texto está en el repositorio: [Auditoría de fuentes del frontend](Auditor%C3%ADa%20de%20fuentes%20del%20frontend%20%E2%80%94%20mGBA-to-PS3.pdf). Sus hallazgos deben transcribirse y contrastarse con el código antes de convertirlos en cambios técnicos. No se atribuye todavía una causa raíz concreta a los defectos de texto.
- Próximo trabajo frontend: identificar codificación de entrada/salida, conversión de nombres de archivo, fuente y cobertura de glifos, medición de texto, límites/recorte y navegación de listas; luego probar con cadenas multilingües reales.

## Guardados

- La mecánica de guardado propia de FFTA fue probada con éxito dentro del juego. El usuario confirma que el guardado está resuelto; no tratarlo como bloqueo actual.
- No implementar save states ni cheats. Se utilizan únicamente los mecanismos nativos de guardado de cada juego.
- Los logs de pruebas técnicas antiguas, incluido `SAVE_RENAME_FAILED`, se conservan como evidencia histórica independiente y no deben reabrirse como fallo actual del guardado funcional.

## Prioridades actuales

1. Preservar la ruta FAST + GPU que funciona en PS3 física.
2. Investigar y mejorar la velocidad real de emulación, distinguiéndola de los FPS de presentación.
3. Ajustar sincronización de audio sin regresiones.
4. Auditar e implementar las correcciones del frontend de ROMs y texto, una vez contrastado el PDF con las fuentes efectivas.
5. Ampliar pruebas con más juegos y, después, RTC, bezel fijo, RetroAchievements y conectividad/link según viabilidad.

## Documentos

- [Hoja de ruta](ROADMAP.md)
- [Estado actual](STATUS.md)
- [Licencias y atribución](LICENSES.md)
- [Auditoría de presentación RSX](research/rsx-presentation-audit-2026-12-21.md)
- [Prueba de primer fotograma](tests/mgba-first-frame/README.md)
- [Prueba de ROM load](tests/mgba-rom-load/README.md)
- [Prueba de audio y controles](tests/mgba-first-image/README.md)

## Principios de ingeniería

1. No confundir compilación/CI con validación en PS3 física.
2. No confundir FPS de presentación con velocidad de emulación.
3. Separar guardados nativos del juego de las pruebas técnicas del frontend.
4. No reemplazar una ruta de vídeo visible sin prueba comparativa en consola.
5. Registrar resultados positivos y negativos, incluidos los fallos.
6. No declarar una corrección de texto sin probar nombres de ROM con acentos, eñe y caracteres japoneses.
