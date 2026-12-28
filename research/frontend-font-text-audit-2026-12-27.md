# Auditoría de fuentes y texto del frontend

**Fecha del informe original:** 2026-12-27  
**Estado de esta transcripción:** hallazgos del PDF aportado por el usuario, contrastados parcialmente con la rama y el código disponibles en GitHub el 2026-12-28. No se modificó el código del frontend en esta actualización documental.

## Alcance y ubicación del código

El informe original señala que `main` (en el momento de la auditoría, commit `8beaeaf`) contiene documentos, PKG, registros y parches, pero no el código del navegador ROM.

El frontend examinado está en:
- `feature/minimal-rom-browser-v1`, commit `c062c6969b0fe1d1618697515fc9f0c069f288f4`.
- `feature/console-frontend-v1`, commit `194b62b20aaf66fad20f9367064eddad3ba16a05`, la rama más nueva según el informe.

Comprobación realizada el 2026-12-28: GitHub todavía lista ambas ramas y `feature/console-frontend-v1` apunta a `194b62b20aaf66fad20f9367064eddad3ba16a05`. Se recuperó `tests/mgba-first-image/source/main.c` y `tests/mgba-first-image/source/frontend_unicode.h` desde esa rama. El código del menú está concentrado en `main.c`; el decodificador se encuentra separado.

## Resumen ejecutivo

- Fuente bitmap propia `font5x7[36][5]`, con solo A–Z y 0–9, reducida a 3×5.
- El menú se dibuja en el framebuffer GBA de 240×160, no en una superficie de interfaz nativa de PS3.
- El registro contiene bytes `E9` para é y `F3` para ó, que no son secuencias UTF-8 válidas por sí solas.
- El decodificador actual es UTF-8 estricto; las secuencias inválidas producen U+FFFD. El renderer termina mostrándolas como `?`.
- No hay glifos kana ni kanji: decodificar un punto de código no equivale a poder dibujarlo.
- La lista usa avance fijo y corte fijo; no mide el ancho real de los glifos.
- La recomendación principal es probar una fuente TTF japonesa del firmware con `stb_truetype`, respaldada por una fuente pequeña incluida en el PKG, y separar el menú del framebuffer GBA.

## Archivos, funciones y datos

| Área | Símbolo | Hallazgo |
|---|---|---|
| Tabla de fuente | `font5x7[36][5]` | Bitmap fijo; solo A–Z y 0–9. |
| Escaneo | `scan_rom_directory` | Copia bytes de `d_name` sin conversión. |
| Decodificación | `frontend_utf8_next` en `frontend_unicode.h`, vía `menu_utf8_next` | UTF-8 estricto. |
| Clasificación | `frontend_unicode_is_japanese` | Existe, pero `main.c` no la usa para resolver glifos. |
| Dibujo | `menu_text`, `menu_pixel` | Escribe RGB565 en el framebuffer GBA; acentos y puntuación se aproximan manualmente. |
| Lista | `draw_rom_menu` | 13 filas; corte fijo a 48 puntos de código. |
| Presentación | `rom_browser_select` → `present_gpu` → `flip_buffer` | Usa la misma ruta de escalado RSX del juego. |
| Medición | — | No existe medición de ancho/alto por glifo; avance fijo de 4 px. |
| Capacidad | `MAX_ROM_ENTRIES` | 96 entradas como máximo. |
| Nombre | `rom_entry.name` | Buffer de 256 bytes según el informe. |

## Causas raíz y defectos visuales

### 1. Codificación de entrada

El registro `mgba_ps3_rom_browser_v1.txt` contiene bytes `E9` y `F3` para vocales acentuadas. Esos bytes aislados son compatibles con Latin-1/Windows-1252, pero no con UTF-8. El decodificador estricto los rechaza y el menú muestra `?`.

La transferencia FTP sin UTF-8 es una hipótesis del informe, no una causa demostrada. Debe compararse el mismo archivo transferido desde FileZilla en modo automático y con «Forzar UTF-8», registrando los bytes de `d_name` en HDD y USB.

**Tratamiento recomendado:** para visualización, aceptar UTF-8 válido y, si la secuencia completa no es UTF-8 válida, intentar Windows-1252. Esto no debe modificar ni normalizar la ruta ni el nombre originales almacenados. Si los bytes japoneses ya se perdieron durante una transferencia no compatible, ningún decodificador ni fuente puede reconstruirlos: hay que volver a copiar el archivo con codificación correcta.

### 2. Reducción de la fuente

`menu_text` toma solo las columnas 0, 2 y 4 y las filas 0, 1, 3, 5 y 6 de una fuente 5×7. El informe identifica colisiones visuales como H/M/N, I/1, 3/8, paréntesis y puntuación. La comilla doble queda invisible.

Los acentos se dibujan de forma aproximada: algunos se convierten en acento agudo aunque deban ser grave, circunflejo o tilde; otros pierden el acento. La Ñ puede conservarse cuando llega como UTF-8, pero la cobertura general sigue siendo insuficiente.

### 3. Cobertura Unicode y japonés

La tabla de fuente no contiene glifos japoneses. Por eso `ポケットモンスター エメラルド` termina como una fila de signos de reemplazo, aunque el decodificador sea capaz de producir los puntos de código.

El soporte japonés requiere tanto:
- conservar bytes válidos UTF-8 de kana/kanji en el nombre de archivo;
- disponer de una fuente/atlas que contenga esos glifos y un renderer que los mida y dibuje.

### 4. Tamaño, layout y recorte

- El menú se dibuja a 240×160 y se amplía junto con el juego.
- A 1080p, el escalado ×6 hace que cada carácter ocupe aproximadamente 18×30 píxeles de pantalla; avance de 24 px.
- La lista tiene 13 filas y corte fijo a 48 puntos de código. No hay cálculo de ancho real.
- Los nombres largos con región/idioma no caben; el informe calcula que el ancho disponible permitiría alrededor de 52 posiciones después de la etiqueta HDD/USB, pero el límite fijo es menor.
- Las dos líneas de ayuda del pie se superponen en las filas de píxeles indicadas por el informe (y=146 e y=150).

## Límites de PS3 y memoria

- PS3: 256 MB de RAM principal y 256 MB de memoria de vídeo.
- No se propone cargar miles de glifos permanentemente: usar caché de glifos visibles.
- La lectura de memoria RSX desde PPU es lenta. El texto suavizado debe componerse en RAM o sobre un color de fondo conocido.
- `d_name` admite el nombre; `rom_entry.name` tiene 256 bytes según el informe.
- `MAX_ROM_ENTRIES=96`; entradas por encima del límite no aparecen.

## Recursos y alternativas

| Opción | Evaluación del informe |
|---|---|
| Ampliar bitmap actual | Cambio mínimo, pero sin japonés y mantiene la limitación de resolución. |
| Firmware + libfont | Posible, pero API/módulos aún no probados para este uso. |
| Firmware + stb_truetype | Recomendación principal: probar TTF del firmware, rasterizar/cachear glifos y mantener fallback pequeño en PKG. |
| FreeType | Robusto, pero dependencia mayor y disponibilidad en CI no verificada. |
| Atlas bitmap japonés propio | Determinista, pero limitado a glifos incluidos; tamaño estimado por el informe. |
| Noto Sans JP en PKG | Buena cobertura y licencia OFL a revisar; aumenta el tamaño del paquete. |

Las estimaciones de tamaño y RAM del PDF son estimaciones, no mediciones. La prueba TTF debe preceder a una decisión de arquitectura. Fuentes citadas en el informe incluyen `/dev_flash/data/font/` y nombres TTF de firmware documentados hasta firmware 4.93; disponibilidad y formato deben verificarse en la consola objetivo.

## Diseño recomendado

1. **Codificación primero:** si el nombre completo es UTF-8 válido, usarlo; si no, interpretarlo como Windows-1252 para mostrarlo. Mantener path y name originales intactos.
2. **Prueba aislada de fuente en PS3:** abrir TTF japonés del firmware con `stb_truetype` y generar píxeles para `A á ñ ¿ ポ ッ 星 の`. Si falla, probar `libfont` o atlas propio.
3. **Menú independiente:** crear por ejemplo `frontend_menu.c`, compilado solo con `MGBA_ROM_BROWSER`; dibujar en buffers de pantalla, nunca en framebuffer GBA.
4. **Diseño adaptable:** referencia propuesta de 32 px a 1080p y 24 px a 720p. Medir el avance de cada glifo; mostrar nombre seleccionado en varias líneas y aplicar elipsis según ancho real a los demás.
5. **Fallback:** incluir fuente pequeña Latin-1 en el PKG y mostrar un cuadro visible para glifos ausentes.
6. **Transición al juego:** limpiar ambos buffers a negro antes de cargar la ROM, evitando restos alrededor de la imagen GBA de 1440×960.
7. **Aislamiento:** no cambiar `present_gpu`, core, audio, controles ni sincronización para corregir el menú.

El menú no se ejecuta durante la emulación; por eso la solución debería tener impacto despreciable en rendimiento de juego, pero el redibujado completo a 1080p (aprox. 2 millones de píxeles / 8.3 MB por buffer según el informe) debe medirse. La memoria de fuente puede liberarse al iniciar el juego.

## Pruebas necesarias

### PC
- Decodificación: UTF-8 válido, bytes E9/F3, secuencias truncadas y japonés.
- Glifos: pares distintos deben producir imágenes distintas; probar Ñ ñ á é í ó ú ü ¿ ¡ y puntuación.
- Nombres de 255 bytes sin salirse de pantalla ni cortar una secuencia UTF-8 a la mitad.
- Medición de texto y elipsis por ancho real.

### PS3
- Registrar en hexadecimal cada `d_name`, desde HDD y USB.
- Subir el mismo archivo con FileZilla en modo automático y «Forzar UTF-8» y comparar.
- Fotografiar menú 1080p y 720p con `ポケットモンスター エメラルド`, `ファイナルファンタジータクティクスアドバンス`, `星のカービィ` y un nombre largo con acentos.
- Cargar ROM con acentos y japonesa; comprobar que el guardado nativo sigue accesible.
- Confirmar bordes negros, audio, controles, Start+Select y tiempos FAST + GPU iguales a la referencia.

## Riesgo de guardados mencionado por el informe

La auditoría advierte que la primera versión eliminaba acentos del nombre del archivo de guardado, mientras la rama nueva conserva los bytes; esto podría hacer que se busque un nombre de archivo de save distinto. No es una propuesta de modificar el sistema de guardado ni un bloqueo actual: el usuario confirmó que el guardado está resuelto. Antes de probar un PKG nuevo, conservar una copia de seguridad de `/dev_hdd0/ROMS/saves` y verificar que el nombre/ruta de guardado siga siendo el esperado.

## Estado de compilación y validación

El informe indica que el flujo que genera el PKG del navegador se activa al subir cambios a `feature/minimal-rom-browser-v1`, mediante PR o manualmente. La arquitectura `feature/console-frontend-v1` todavía no tenía PKG ni prueba en consola en el momento del informe.

**Conclusión:** esta auditoría es diagnóstico de código y diseño, no evidencia de una corrección implementada ni probada en PS3. La próxima etapa debe ser una prueba aislada del rasterizador TTF y de los bytes reales de nombres, antes de rediseñar el menú.
