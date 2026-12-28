# mGBA-to-PS3

Investigación y desarrollo de un port nativo de **mGBA para PlayStation 3**, con prioridad en PS3HEN y un flujo de trabajo desde Windows.

> **Estado actualizado (2026-12-28):** mGBA ejecuta juegos GBA en una PS3 Super Slim real con vídeo RSX/GPU visible, controles y audio integrado audible. La ruta de trabajo de referencia es **FAST + GPU**. Las pruebas de presentación han rondado 59.9 FPS, pero eso no demuestra velocidad GBA completa. Pokémon Esmeralda carga desde el selector. El guardado nativo de FFTA está resuelto según confirmación del usuario.

## Entorno objetivo

- Consola: PlayStation 3 Super Slim con PS3HEN 3.6.0.
- PC de desarrollo: Windows 10 x64; no requerir Linux en el PC.
- SDK homebrew: [PSL1GHT](https://github.com/ps3dev/PSL1GHT).

## Hitos confirmados en PS3 física

- Core GBA de mGBA compilado para PPU y ROM cargada desde HDD.
- Presentación visible mediante RSX/GPU con escalado.
- Entrada DualShock 3 integrada.
- Audio integrado de mGBA audible en PS3.
- Pokémon Esmeralda cargado correctamente desde el selector de ROMs.
- El selector V1 registró 15 ROMs y seleccionó `/dev_hdd0/ROMS/Pokémon - Edición Esmeralda (Spain).gba`.
- Guardado nativo de FFTA probado dentro del juego; el usuario confirma que está resuelto.

## Rendimiento

- Mantener **FAST + GPU** como base funcional; no reemplazarla por rutas CPU o builds GPU anteriores que dieron regresiones.
- Las mediciones cercanas a 59.9 FPS son de presentación. No prueban por sí solas que el core ejecute a velocidad GBA completa.
- Prioridad pendiente: medir y optimizar velocidad real del core, sin degradar vídeo, audio ni controles.
- Ajustar sincronización de audio con mediciones de producción/consumo/descartes y underruns.

## Frontend, ROMs y texto

- El navegador V1 funcional está en ramas de desarrollo, no en `main`: `feature/minimal-rom-browser-v1` (c062c69) y `feature/console-frontend-v1` (194b62b, rama examinada por la auditoría).
- El código de menú está concentrado en `tests/mgba-first-image/source/main.c`; el decodificador UTF-8 está separado en `frontend_unicode.h`.
- El selector escanea HDD `/dev_hdd0/ROMS` y puertos USB `/dev_usb000/ROMS` a `/dev_usb007/ROMS`; máximo actual: 96 entradas.
- La auditoría encontró que el menú usa `font5x7[36][5]`, reducido a 3×5 y dibujado sobre el framebuffer GBA de 240×160. No es una interfaz de resolución nativa.
- Los bytes E9 y F3 observados en el registro de nombres no son UTF-8 válido aislado; el decodificador estricto los sustituye por U+FFFD y el dibujo termina mostrando `?`. La causa de esos bytes (por ejemplo, transferencia FTP sin UTF-8) todavía requiere prueba en consola.
- La fuente carece de kana y kanji. Aunque el decodificador pueda obtener puntos de código japoneses, no existen glifos para dibujarlos.
- La reducción de la fuente a 3×5 vuelve indistinguibles pares de caracteres (por ejemplo H/M/N e I/1); hay además cobertura incompleta de puntuación y acentos aproximados.
- El diseño actual usa avance fijo de 4 px, 13 filas y corte a 48 puntos de código; no mide el ancho real de los glifos. Los nombres largos se recortan y el pie tiene líneas superpuestas.
- La auditoría recomienda probar TTF de firmware con `stb_truetype`, mantener una fuente pequeña de respaldo en el PKG y crear un menú separado del framebuffer GBA, con redibujado solo cuando cambie la selección.
- Informe técnico completo y plan de verificación: [Auditoría de fuentes y texto (2026-12-27)](research/frontend-font-text-audit-2026-12-27.md).

## Próximo trabajo frontend

1. Verificar en PS3 los bytes reales de `d_name` desde HDD y USB y comparar FileZilla en modo automático y «Forzar UTF-8».
2. Implementar conversión solo para visualización: UTF-8 válido primero; si no, fallback Windows-1252. Nunca modificar la ruta ni el nombre almacenados.
3. Probar por separado que el TTF japonés del firmware se abre y produce píxeles para caracteres latinos, acentuados, kana y kanji. Si falla, evaluar `libfont` o un atlas bitmap propio.
4. Crear módulo de menú independiente (por ejemplo `frontend_menu.c`) que dibuje en buffers de pantalla nativos, sin tocar framebuffer GBA, core, audio, controles ni sincronización.
5. Medir ancho por glifo, mostrar el elemento seleccionado en varias líneas y aplicar elipsis según ancho real a los no seleccionados.
6. Validar 1080p y 720p, memoria, limpieza de buffers al lanzar el juego y pruebas reales en PS3.

## Guardados

- El guardado nativo de FFTA está resuelto según confirmación del usuario.
- No implementar save states ni cheats; se utilizan únicamente los mecanismos nativos de cada juego.
- Los logs de pruebas técnicas antiguas, incluido `SAVE_RENAME_FAILED`, son antecedentes independientes, no un bloqueo actual del guardado funcional.

## Prioridades actuales

1. Preservar FAST + GPU.
2. Investigar velocidad real de emulación y sincronización de audio.
3. Corregir frontend: codificación de nombres, glifos, tipografía y layout, siguiendo la auditoría.
4. Ampliar pruebas en PS3 real con nombres internacionales desde HDD y USB.
5. Más adelante: RTC, bezel fijo, RetroAchievements y conectividad/link según viabilidad.

## Documentos

- [Hoja de ruta](ROADMAP.md)
- [Estado actual](STATUS.md)
- [Licencias y atribución](LICENSES.md)
- [Auditoría de fuentes y texto](research/frontend-font-text-audit-2026-12-27.md)
- [Auditoría de presentación RSX](research/rsx-presentation-audit-2026-12-21.md)
- [Prueba de primer fotograma](tests/mgba-first-frame/README.md)
- [Prueba de ROM load](tests/mgba-rom-load/README.md)

## Principios de ingeniería

1. No confundir compilación/CI con validación en PS3 física.
2. No confundir FPS de presentación con velocidad de emulación.
3. Separar guardados nativos del juego de las pruebas técnicas del frontend.
4. No reemplazar una ruta de vídeo visible sin prueba comparativa en consola.
5. No modificar el core, audio o ruta FAST + GPU para resolver un defecto exclusivo del menú.
6. No declarar una corrección de texto sin probar acentos, eñe, puntuación y japonés en PS3 real.
