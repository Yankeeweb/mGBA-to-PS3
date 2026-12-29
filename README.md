# mGBA-to-PS3

Investigación y desarrollo de un port nativo de **mGBA para PlayStation 3**, con prioridad en PS3HEN y un flujo de trabajo desde Windows.

> **Estado actualizado (2026-12-29):** mGBA ejecuta juegos GBA en una PS3 Super Slim real con vídeo RSX/GPU visible, controles y audio integrado audible. La ruta de trabajo de referencia es **FAST + GPU**. Las pruebas de presentación han rondado 59.9 FPS, pero eso no demuestra velocidad GBA completa. Pokémon Esmeralda carga desde el selector. El guardado nativo de FFTA está resuelto según confirmación del usuario.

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

## Pokémon Esmeralda: lectura de RAM y SaveBlocks

La identificación de los bloques de guardado de Pokémon Esmeralda está validada en una PS3 real con la ROM española **BPES Rev. 0**:

- Game Code: `BPES`; revisión: `0`; tamaño: 16 MiB.
- SHA-1 de la ROM: `FE1558A3DCB0360AB558969E09B690888B846DD9`.
- Los tres punteros globales se leen directamente desde IWRAM (direcciones GBA):
  - `0x03005D8C` → `gSaveBlock1Ptr`.
  - `0x03005D90` → `gSaveBlock2Ptr`.
  - `0x03005D94` → `gPokemonStoragePtr`.
- Los valores almacenados en esas posiciones apuntan a EWRAM. Los destinos pueden cambiar durante la ejecución por la reubicación de los SaveBlocks; no deben tratarse como direcciones fijas.
- En la prueba V3, los tres punteros fueron válidos en las 20 muestras y las estructuras de SaveBlock1/SaveBlock2 resultaron plausibles.
- Las diferencias relativas observadas fueron estables: `SaveBlock2 - SaveBlock1 = 0xFFFFF054` y `PokemonStorage - SaveBlock1 = 0x00003E08`. Esto concuerda con el desplazamiento común aplicado por el código de Emerald.
- La muestra registró 1 Pokémon en el equipo, 1 especie capturada y 5 vistas en la Pokédex. Son valores de esa partida/muestra, no constantes del juego.

### Offsets estructurales usados (relativos al comienzo de cada bloque)

| Bloque | Offset | Dato |
|---|---:|---|
| SaveBlock1 | `0x000` | Coordenadas X/Y |
| SaveBlock1 | `0x004` | Ubicación: MapGroup/MapNum |
| SaveBlock1 | `0x234` | Cantidad de Pokémon en el equipo |
| SaveBlock1 | `0x238` | Array del equipo |
| SaveBlock2 | `0x000` | Nombre del jugador |
| SaveBlock2 | `0x008` | Género del jugador |
| SaveBlock2 | `0x00A` | ID de entrenador |
| SaveBlock2 | `0x018` | Inicio de la estructura Pokédex |
| SaveBlock2 | `0x028` | Banderas de especies capturadas |
| SaveBlock2 | `0x05C` | Banderas de especies vistas |

Tamaños de las estructuras según la decompilación de Emerald: SaveBlock1 `0x3D88` bytes y SaveBlock2 `0xF2C` bytes. Las lecturas interpretan explícitamente los valores GBA como little-endian; no se deben mapear estas estructuras directamente a structs nativos PowerPC.


### Formato de Pokémon Gen 3: descifrado y checksum

La investigación cruzada de **PKHeX**, **PokeGen 3** y la decompilación **pret/pokeemerald** permite fijar el formato de los registros Pokémon de tercera generación. Esto resuelve las reglas del formato, pero todavía no equivale a haber descifrado un Pokémon real leído desde la RAM de la PS3.

- Pokémon del equipo: **100 bytes (0x64)**.
- Pokémon de caja: **80 bytes (0x50)**; comparte los primeros 80 bytes con el registro del equipo.
- Los 20 bytes adicionales del registro de equipo contienen estado y estadísticas actuales.

#### Registro de equipo (100 bytes)

| Offset | Tamaño | Campo |
|---|---:|---|
| 0x00 | 4 | Personality Value (PID) |
| 0x04 | 4 | Original Trainer ID (OTID) |
| 0x08 | 10 | Apodo |
| 0x12 | 1 | Idioma |
| 0x13 | 1 | Flags |
| 0x14 | 7 | Nombre del entrenador original |
| 0x1B | 1 | Marcas |
| 0x1C | 2 | Checksum almacenado |
| 0x1E | 2 | Campo desconocido |
| 0x20 | 48 | Cuatro subestructuras cifradas |
| 0x50 | 4 | Estado |
| 0x54 | 1 | Nivel |
| 0x55 | 1 | Mail |
| 0x56 | 2 | HP actual |
| 0x58 | 2 | HP máximo |
| 0x5A | 2 | Ataque |
| 0x5C | 2 | Defensa |
| 0x5E | 2 | Velocidad |
| 0x60 | 2 | Ataque especial |
| 0x62 | 2 | Defensa especial |

Los cuatro bloques lógicos de 12 bytes son **Growth**, **Attacks**, **EV/Condition** y **Miscellaneous**. El orden físico de esos bloques depende de la permutación PID módulo 24.

#### Descifrado y validación

1. Leer PID y OTID como enteros little-endian.
2. Calcular la clave PID XOR OTID.
3. Aplicar XOR con esa clave a las 12 palabras de 32 bits del área cifrada de 48 bytes.
4. Reordenar los cuatro bloques de 12 bytes según la permutación determinada por PID módulo 24.
5. Calcular el checksum sumando las 24 palabras de 16 bits del bloque descifrado y conservando el resultado módulo 65536.
6. Comparar el resultado con el checksum almacenado en 0x1C.

El lector debe trabajar sobre una **copia temporal** de los 100 bytes y nunca escribir el resultado descifrado en la RAM del juego. Todos los campos multibyte se decodifican explícitamente como little-endian, también en el host PowerPC de PS3.

#### Referencias de implementación

- [PKHeX](https://github.com/kwsch/PKHeX): referencia principal para estructuras, permutaciones, cifrado y checksum de Gen 3.
- [PokeGen 3](https://github.com/nuew/pokegen): implementación independiente útil para contrastar la construcción y el tratamiento de los bloques Gen 3. No confundirlo con el PokeGen clásico 3.1.13, orientado a generaciones posteriores.
- [pret/pokeemerald](https://github.com/pret/pokeemerald): referencia del propio juego para las estructuras y su interpretación en Emerald.

**Separación importante:** los editores como PKHeX trabajan con estructuras/sectores de archivos de guardado; sus offsets de archivo no se trasladan directamente a RAM. En nuestra aplicación, primero se resuelven los punteros dinámicos de SaveBlock y después se interpreta el registro de 100 bytes desde el array de equipo.

#### Qué queda por validar en la consola

- Leer los 100 bytes de cada integrante desde SaveBlock1 + 0x238, respetando el contador en SaveBlock1 + 0x234.
- Descifrar y validar checksum de cada integrante real de BPES Rev. 0.
- Contrastar especie, nivel y movimientos con el menú del juego.
- Probar cajas (80 bytes) y casos especiales como huevos.
- Localizar y validar el Pokémon rival/encuentro activo durante un combate; el formato persistente no identifica por sí solo las estructuras activas como gBattleMons.
- Después, integrar la tabla de tipos y efectividad en el panel DexNav, sin intervenir en la ruta crítica FAST + GPU.

### Estado y límites de lo demostrado

- **Confirmado en consola:** acceso a IWRAM/EWRAM, lectura de los tres punteros, destinos válidos, coherencia estructural y estabilidad de sus diferencias relativas durante las muestras.
- **Todavía pendiente:** descifrado y validación del checksum de cada Pokémon, lectura completa del equipo, comprobación en más transiciones/mapas y validación de otros juegos/perfiles de ROM.
- El lector de diagnóstico es de solo lectura y toma muestras desde el hilo de emulación. No escribe en RAM ni sustituye el guardado nativo.
- No implementar save states ni cheats.

Prueba V3: [registro de PS3](https://github.com/Yankeeweb/mGBA-to-PS3/blob/main/mgba_ps3_pokemon_saveblock_validator_v3_20261230_969789197.txt) · [rama experimental](https://github.com/Yankeeweb/mGBA-to-PS3/tree/experiment/pokemon-saveblock-validator-v3-20261230) · [documentación de V3](https://github.com/Yankeeweb/mGBA-to-PS3/blob/experiment/pokemon-saveblock-validator-v3-20261230/docs/POKEMON_SAVEBLOCK_VALIDATOR_V3_20261230.md).

Rendimiento medido durante esa prueba: mediana de 59,917 FPS, mínimo 59,162 y máximo 60,726; CORE mediano 6,4 ms y DRAW mediano 86 µs. Es una medición de presentación bajo esa prueba, no una demostración de velocidad GBA exacta. Se observó además una discrepancia entre `FRAMES_SUBMITTED=19525` y `FRAMES_EXECUTED=12000`, que sigue pendiente de auditoría.

### Presentación gráfica: diferencia de ojos pendiente

La diferencia de tamaño aparente de los ojos observada en la salida de PS3 sigue sin resolverse. El usuario aportó una muestra de mGBA en PC donde los ojos se ven iguales; por tanto, no debe atribuirse al arte original sin una comparación de píxeles. La siguiente verificación debe comparar el framebuffer GBA original de 240×160 con la salida RSX escalada y la referencia de PC, sin modificar la base FAST + GPU antes de localizar la etapa responsable.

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
