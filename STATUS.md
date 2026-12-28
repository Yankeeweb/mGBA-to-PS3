# Estado del proyecto

**Actualizado:** 2026-12-28  
**Estado:** mGBA ejecuta juegos GBA en PS3 real con vídeo RSX/GPU visible, controles y audio audible. FAST + GPU es la base que debe preservarse. Pokémon Esmeralda carga desde el selector. El guardado nativo de FFTA está resuelto según confirmación del usuario.

## Funciones confirmadas

- Vídeo RSX/GPU visible en TV.
- Core GBA ejecutado en PS3 física.
- Entrada DualShock 3.
- Audio integrado audible.
- Selector V1 registra 15 ROMs y carga Pokémon Esmeralda desde HDD.
- Guardado nativo de FFTA probado dentro del juego y confirmado como resuelto por el usuario.

## Rendimiento

- FAST + GPU es la base funcional.
- Las mediciones cercanas a 59.9 FPS describen presentación, no necesariamente velocidad real del core.
- La velocidad GBA plena sostenida aún no está demostrada.
- No sustituir la ruta GPU funcional por variantes anteriores con regresiones visuales.

## Frontend: ubicación del código

La auditoría de 2026-12-27 determina que `main` no contiene el código del frontend. El navegador se encuentra en:
- `feature/minimal-rom-browser-v1`, commit `c062c6969b0fe1d1618697515fc9f0c069f288f4`.
- `feature/console-frontend-v1`, commit `194b62b20aaf66fad20f9367064eddad3ba16a05`, la rama más nueva examinada en el informe.

El menú está en `tests/mgba-first-image/source/main.c`; el decodificador estricto está en `tests/mgba-first-image/source/frontend_unicode.h`. La rama contiene `frontend_unicode_is_japanese`, pero la auditoría observa que el menú no la utiliza.

## Hallazgos confirmados por auditoría

### Codificación
- `scan_rom_directory` copia los bytes de `d_name` sin conversión.
- El registro `mgba_ps3_rom_browser_v1.txt` contiene `é` como byte `E9` y `ó` como `F3`.
- `frontend_utf8_next` es un decodificador UTF-8 estricto; bytes aislados E9/F3 son inválidos y se convierten en reemplazo, que el renderer representa como `?`.
- La causa de los bytes no UTF-8 no está probada. Transferencia FTP sin UTF-8 es una hipótesis, no una conclusión.

### Fuente y glifos
- `font5x7[36][5]` contiene solo A–Z y 0–9.
- `menu_text` reduce la fuente a 3×5 usando columnas 0, 2 y 4 y filas 0, 1, 3, 5 y 6. Esto hace indistinguibles H/M/N, I/1, 3/8, paréntesis y puntuación mencionada en el informe.
- La cobertura de signos es incompleta; varios caracteres se convierten en `?` o se dibujan igual que él.
- Los acentos son aproximados y no todos se conservan correctamente.
- No hay glifos japoneses. El decodificador puede decodificar Unicode, pero el renderer no tiene kana/kanji que dibujar.

### Layout y resolución
- El menú se dibuja en el framebuffer GBA 240×160 y se escala junto con la imagen del juego.
- La lista tiene 13 filas, corte fijo a 48 puntos de código y avance fijo de 4 px; no existe medición real de ancho/alto.
- En 1080p, por escalado ×6, cada glifo ocupa aproximadamente 18×30 píxeles de pantalla, con avance de 24.
- El informe estima que el ancho útil permitiría unas 52 posiciones tras la etiqueta HDD/USB, pero el corte fijo actual es 48 puntos de código.
- Los nombres largos no caben y las dos líneas de ayuda del pie se superponen.

### Límites y recursos
- `MAX_ROM_ENTRIES=96`; los archivos que exceden el máximo no se listan.
- `rom_entry.name` tiene 256 bytes.
- La auditoría recomienda una caché limitada a glifos visibles, evitando cargar miles de glifos.
- La lectura de memoria RSX por PPU es lenta; el texto suavizado debe mezclarse en RAM o sobre un fondo conocido.
- El informe propone probar fuentes TTF del firmware con `stb_truetype`, más un respaldo pequeño incluido en el PKG. Esto es una recomendación por validar, no una integración ya existente.

## Recomendación técnica acordada para la siguiente etapa

1. Registrar en hexadecimal los bytes reales de cada `d_name` desde HDD y USB.
2. Probar la transferencia FileZilla en modo automático y «Forzar UTF-8».
3. Para presentación: aceptar UTF-8 válido; si no es válido, fallback Windows-1252. Conservar ruta y nombre originales sin modificarlos.
4. Probar aisladamente el TTF del firmware con `stb_truetype` en PS3, incluyendo A, á, ñ, ¿, ポ, ッ, 星 y の.
5. Si TTF falla, evaluar `libfont` o atlas bitmap japonés propio.
6. Crear un módulo de menú separado y dibujarlo en buffers nativos de pantalla; no usar el framebuffer GBA.
7. Medir cada glifo, permitir varias líneas para la selección y aplicar elipsis por ancho real a los demás.
8. Limpiar ambos buffers a negro al salir del menú y antes de lanzar el juego.
9. Validar 1080p/720p, bordes, audio, controles, Start+Select y tiempos FAST + GPU en PS3 real.

## Guardados

- Guardado nativo de FFTA resuelto según confirmación del usuario.
- No implementar save states ni cheats; solo guardados nativos de cada juego.
- `SAVE_RENAME_FAILED` es una prueba técnica antigua e independiente, no un fallo actual del guardado funcional.

## Próximas tareas

1. Medir velocidad real del core y separar core, vídeo y audio.
2. Ejecutar pruebas de codificación de HDD/USB.
3. Validar el rasterizador TTF en la PS3.
4. Implementar el menú nativo separado, sin alterar core/audio/controles/FAST + GPU.
5. Probar nombres internacionales y japoneses largos en 1080p y 720p.

## Criterios de aceptación

- Ruta y nombre originales se conservan byte por byte.
- El menú presenta correctamente español, puntuación y japonés cuando los bytes de origen son recuperables.
- Nunca se corta una secuencia UTF-8 por la mitad.
- El elemento seleccionado puede mostrarse en varias líneas; los demás se ajustan por ancho medido.
- El menú no deja restos al cargar el juego y no modifica la presentación GBA.
- HDD y USB siguen funcionando.
- El juego conserva imagen, sonido, controles y tiempos FAST + GPU.
