# Frontend de consola V1 — arquitectura y plan de implementación

**Rama:** `feature/console-frontend-v1`  
**Base:** `feature/minimal-rom-browser-v1`  
**Estado:** diseño técnico inicial; todavía no es una implementación ni una validación en PS3 física.

## Objetivo

Evolucionar el selector mínimo de ROMs hacia una interfaz de consola completa, aprovechando RSX, el almacenamiento y los periféricos de PS3, sin comprometer el core mGBA ni la ruta FAST + GPU.

La interfaz debe funcionar enteramente con DualShock 3 y conservar el soporte de HDD y USB.

## Auditoría del punto de partida

La rama base ya contiene un navegador funcional a nivel de código y un paquete generado por CI (APPID `MGBA00016`). La documentación registra una compilación correcta, pero deja pendiente la validación física del paquete.

El navegador actual:
- Busca archivos `.gba` en `/dev_hdd0/ROMS/` y `/dev_usb000/ROMS/` a `/dev_usb007/ROMS/`.
- Tiene un máximo de 96 entradas.
- Lee el nombre y la ruta completa de cada ROM.
- Navega con Arriba/Abajo y ejecuta con X.
- Usa Start+Select para salir.
- Dibuja el menú en el framebuffer de 240×160 que luego se escala mediante la ruta RSX.
- Está concentrado en `tests/mgba-first-image/source/main.c`, junto con inicialización, audio, vídeo, core, guardado y bucle principal.

Limitaciones visibles en la arquitectura actual:
- No hay separación entre biblioteca, navegación, presentación y servicios.
- La lista se escanea al entrar y no hay actualización de biblioteca desde el menú.
- No existen favoritos, recientes, búsqueda, ordenamiento ni fichas.
- El menú usa la superficie de 240×160 destinada al juego; eso sirve para el selector mínimo, pero no es la base adecuada para una interfaz PS3 de alta resolución.
- La lógica de selección no contempla volver del juego a la biblioteca.
- La persistencia del guardado sigue sin estar validada; no debe confundirse con la persistencia de ajustes del frontend.

## Principios no negociables

1. **Aislamiento del core:** no alterar la emulación, el framebuffer GBA ni el camino FAST + GPU para añadir menús.
2. **Dos superficies distintas:** el framebuffer GBA de 240×160 pertenece al core. El frontend tendrá su propio canvas, recursos y ciclo de dibujo.
3. **Composición RSX:** la interfaz se compondrá como una capa independiente. Durante el juego, la imagen GBA conserva su relación 3:2 y escalado entero nearest-neighbor; el bezel ocupa únicamente el espacio libre.
4. **No cargar trabajo permanente al juego:** animaciones, escaneo de ROMs, lectura de metadatos y carga de carátulas se realizan en el menú, no dentro del bucle de emulación.
5. **Recursos acotados:** las texturas se cargan al entrar al menú, se reutilizan y se liberan al iniciar el juego cuando no sean necesarias.
6. **Sin funciones prohibidas para este proyecto:** no implementar save states ni cheats. Los guardados siguen siendo los mecanismos nativos de cada juego.
7. **Validación real:** CI demuestra compilación y empaquetado; solo una prueba en PS3 física demuestra navegación, imagen, controles y funcionamiento.
8. **No reemplazar la versión probada:** cada avance va en esta rama y usa un APPID de pruebas independiente hasta su validación.

## Arquitectura propuesta

### 1. App / estado de navegación

Mantener una máquina de estados explícita:
- `FRONTEND_HOME`
- `FRONTEND_LIBRARY`
- `FRONTEND_GAME_DETAILS`
- `FRONTEND_SETTINGS`
- `FRONTEND_ABOUT`
- `GAME_RUNNING`
- `APP_EXITING`

Las transiciones se controlan con DualShock 3. Un único gestor de entrada aplica debounce, repetición controlada y detección de combinaciones. Start+Select conserva su comportamiento de salida acordado.

### 2. Biblioteca y catálogo

Separar el catálogo de la presentación. Cada entrada contiene:
- Ruta completa original.
- Nombre de archivo UTF-8.
- Fuente (HDD o puerto USB).
- Identificador estable derivado de fuente + ruta normalizada.
- Extensión y tamaño cuando estén disponibles.
- Metadatos opcionales (título, región, código de juego).
- Referencias opcionales a carátula y tema.

La biblioteca no debe truncar la ruta ni modificar bytes UTF-8. El truncado visual se realiza por puntos de código y nunca cambia el nombre almacenado.

Funciones iniciales:
- HDD y USB como fuentes.
- Buscar por nombre.
- Ordenar por nombre y último acceso.
- Favoritos.
- Recientes.
- Actualizar biblioteca.
- Mostrar origen del archivo y errores de lectura.

No asumir que todos los nombres de ROM coinciden con el título comercial. El nombre de archivo es el fallback.

### 3. Ficha del juego

La ficha se construye con datos detectados, no inventados:
- Título disponible.
- Nombre de archivo.
- Código de juego y región si se identifican.
- Origen y ruta.
- Tamaño de ROM.
- Última ejecución.
- Favorito.
- Carátula opcional.
- Acción Jugar.

La ausencia de carátula o metadatos no debe impedir iniciar la ROM.

### 4. Renderer del frontend

No volver a dibujar menús dentro de `framebuffer[240×160]`.

Separar:
- Canvas o superficie de interfaz.
- Texturas estáticas (fondos, iconos, carátulas).
- Elementos dinámicos (cursor, selección, texto y paneles).
- Compositor de capas.

Primera opción a evaluar: composición con geometría/texturas RSX. Si la API disponible o el coste de implementación no lo justifican, usar un canvas de interfaz independiente y acotado, transferido a RSX. La decisión se toma con una prueba visual y medición, no por suposición.

Las carátulas se preparan fuera del bucle de juego y se convierten a formatos/tamaños controlados. No decodificar imágenes ni leer HDD/USB en cada frame.

### 5. Servicios PS3

Interfaces separadas para:
- Entrada DualShock 3.
- HDD y dispositivos USB.
- Audio de menú (futuro; apagado al iniciar el juego).
- Reloj/tiempo de sesión.
- Capturas de pantalla (futuro).
- Red y servicios online (fase posterior).

No asumir acceso irrestricto a XMB ni a funciones del firmware oficial bajo HEN. Cada integración se prueba con PSL1GHT y en la consola objetivo.

### 6. Configuración y datos persistentes

Los datos del frontend son independientes de los saves de los juegos:
- Configuración global.
- Favoritos.
- Historial de recientes.
- Preferencias de visualización.
- Tiempo de uso, si se puede medir con fiabilidad.

Usar un formato versionado y escritura segura: escribir temporal, verificar, sincronizar y reemplazar mediante una operación compatible con el sistema de archivos PS3. No reutilizar a ciegas la función `rename()` que falló en la prueba técnica de guardado. La persistencia de ajustes debe tener su propia prueba de apagado/reinicio.

## Aprovechamiento del hardware PS3

| Recurso | Uso previsto | Límite |
|---|---|---|
| RSX | Composición, texturas, fondos, carátulas y bezel | No tocar el framebuffer del core |
| PPE | Core, estados, catálogo, lógica y coordinación | Evitar escaneos y decodificación en el frame loop |
| SPU | Posibles tareas auxiliares medidas | No usar hasta demostrar beneficio neto |
| XDR | Catálogo, estructuras y buffers de trabajo | Presupuesto y vida útil explícitos |
| GDDR3/RSX | Texturas y buffers gráficos | Cargar/liberar por escena |
| HDD | Biblioteca, recursos, favoritos y ajustes | No bloquear el renderizado con I/O |
| USB | Fuentes adicionales de ROMs | Dispositivo ausente/desconectado es normal |
| DualShock 3 | Navegación y controles del juego | No cambiar el mapeo de juego existente |

SPU no forma parte del primer hito del frontend. Primero medir PPE, RSX y transferencia; luego evaluar tareas independientes aptas para SPU.

## Fases de implementación

### F0 — Base segura y refactor de responsabilidades
- [ ] Crear módulos lógicos para input, catálogo, UI, configuración y lanzamiento.
- [ ] Mantener el mismo comportamiento del navegador V1.
- [ ] Añadir identificadores de build y logs por etapa.
- [ ] Confirmar que el código FAST + GPU no cambió funcionalmente.

### F1 — Biblioteca de consola
- [ ] Pantalla principal: Continuar, Biblioteca, Favoritos, Recientes, Configuración e Información.
- [ ] Biblioteca en lista y cuadrícula.
- [ ] Búsqueda y ordenamiento.
- [ ] Navegación y selección con DualShock 3.
- [ ] Corregir visualización UTF-8 y nombres largos.
- [ ] Lanzar una ROM conservando audio, vídeo y salida actuales.

### F2 — Fichas y datos
- [ ] Ficha individual.
- [ ] Favoritos persistentes.
- [ ] Historial de recientes.
- [ ] Metadatos seguros y opcionales.
- [ ] Configuración global e individual.

### F3 — Interfaz acelerada y temas
- [ ] Canvas independiente del framebuffer GBA.
- [ ] Fondos y transiciones ligeras.
- [ ] Carátulas en texturas RSX.
- [ ] Bezel fijo por juego, sin invadir el área de juego.
- [ ] Medición de memoria y coste de composición.

### F4 — Servicios avanzados
- [ ] Capturas y galería.
- [ ] Estadísticas y monitor de rendimiento.
- [ ] Vibración configurable.
- [ ] RetroAchievements, sujeto a compatibilidad y red.
- [ ] Evaluación de tareas SPU solo con perfil de cuello de botella.

## Pruebas de aceptación

Cada hito necesita:
1. Compilación reproducible y artefacto identificado.
2. Log de inicialización y errores.
3. Comparación de rendimiento contra el build FAST + GPU de referencia.
4. Prueba en PS3 física de navegación, selección y regreso/salida.
5. Confirmación de que el juego conserva imagen, sonido y controles.
6. Prueba de apagado/reinicio para los datos persistentes del frontend.

**Regresión bloqueante:** cualquier deformación de imagen, caída relevante de velocidad, pérdida de audio o corrupción de guardados detiene la promoción del build.


## Requisito prioritario corregido: frontend Full HD y tipografía

La primera versión del navegador **no cumple** el requisito de interfaz. Es una lista de ROMs dibujada en 240×160 con una fuente bitmap 5×7 muy pequeña y luego ampliada. No debe considerarse un menú terminado ni una implementación aceptable de la biblioteca.

### Resolución de diseño

- El frontend se diseña en coordenadas nativas **1920×1080** para salida Full HD.
- El frontend usa una superficie/canvas propio de alta resolución y su propio compositor RSX.
- La resolución lógica de la interfaz no se deriva de la resolución GBA.
- La UI no se dibuja en `framebuffer[240×160]` ni se escala desde esa superficie.
- Si la salida real de la consola está en 720p, se adapta el layout a 1280×720 manteniendo tamaños legibles; Full HD es el objetivo principal, no una suposición de que toda TV está configurada a 1080p.
- La superficie del juego sigue siendo 240×160, relación 3:2, con escalado entero nearest-neighbor. El menú Full HD jamás cambia los píxeles del juego.

### Tipografía y Unicode — requisito bloqueante

La fuente actual 5×7 se retira del frontend definitivo. No se debe ampliar esa fuente para simular una tipografía Full HD.

Usar una fuente legible con pesos regular/semibold/bold, preparada como atlas de glifos para RSX (o una solución equivalente ya disponible y medida). Preferir un recurso con licencia redistribuible. El rasterizado/preparación de glifos se hace fuera del bucle de emulación; no introducir un rasterizador pesado en cada frame.

**Unicode completo para los nombres del catálogo:** el requisito no se limita al español ni a Latin-1. Los juegos japoneses deben poder mostrarse con sus títulos en escritura japonesa original. La UI debe contemplar:
- Español y Latin-1: á é í ó ú, Á É Í Ó Ú, ü Ü, ñ Ñ, ¿ ¡.
- Hiragana y katakana, incluidos caracteres pequeños y marcas de sonido.
- Kanji usados en títulos japoneses.
- Puntuación japonesa y signos de ancho completo, por ejemplo 「 」 ・ ー ！ ？.
- Latin Extended y otros caracteres Unicode que aparezcan en nombres internacionales.

**No confundir nombre de archivo con título comercial:** conservar siempre la ruta y el nombre de archivo originales, y mostrar ese nombre como fallback. Cuando exista una fuente fiable de metadatos para una ROM, se podrá mostrar además el título localizado/original correspondiente. La ficha debe distinguir el título mostrado del nombre de archivo.

**Codificación de origen:** no asumir que todos los nombres japoneses llegan ya en UTF-8. El catálogo debe identificar/gestionar explícitamente las codificaciones que realmente entreguen los sistemas de archivos y dispositivos usados (por ejemplo, UTF-8 o una codificación japonesa heredada como Shift-JIS/CP932 cuando corresponda). La conversión es solo para presentación y búsqueda: jamás reescribe el nombre ni la ruta usada para abrir la ROM. Si la codificación no puede determinarse con seguridad, preservar los bytes y ofrecer un nombre alternativo legible mediante metadatos, en vez de destruir caracteres.

**Fuente y atlas CJK:** una fuente limitada a Latin Extended no sirve para este requisito. Seleccionar una tipografía redistribuible con cobertura japonesa real (hiragana, katakana y kanji) y verificar su licencia y tamaño. No hace falta cargar de entrada todos los glifos CJK en VRAM: generar/preparar glifos fuera del frame loop y usar un atlas/cache por demanda con límites de memoria, reemplazo seguro y fallback visible para glifos ausentes. Los títulos y nombres deben medirse por avance de glifo, no por cantidad de bytes; no cortar secuencias UTF-8 ni pares de sustitutos si se usa UTF-16 internamente.

La decodificación debe validar secuencias, continuaciones, longitud y puntos de código inválidos. Nunca eliminar bytes acentuados o japoneses silenciosamente. Si un glifo realmente no existe, mostrar un carácter de reemplazo visible y registrar el código faltante; no borrar la letra.

### Cadenas de prueba obligatorias

Las pruebas de tipografía deben incluir, como mínimo:
- `Pokémon Esmeralda`
- `Español — edición española`
- `Árbol, corazón, pingüino y ñandú`
- `¡Qué emoción! ¿Dónde está la canción?`
- `Pokémon: Edición Rojo Fuego`
- `ポケットモンスター エメラルド`
- `ポケモン`
- `ファイナルファンタジータクティクスアドバンス`
- `星のカービィ`
- Un nombre de ROM largo con acentos y otro con caracteres japoneses, ambos truncados visualmente con elipsis sin alterar el nombre almacenado ni su ruta.

La prueba debe verificar no solo que los glifos existan, sino también que el texto se componga correctamente: orden, espaciado, marcas combinantes, ancho proporcional y mezcla de japonés/latín/números.

### Primera pantalla real requerida

Antes de favoritos, estadísticas o funciones online, F1 debe entregar estas pantallas utilizables:
1. **Inicio:** Continuar, Biblioteca, Favoritos, Recientes, Configuración e Información.
2. **Biblioteca:** lista y cuadrícula con carátulas opcionales, nombre completo, búsqueda y ordenamiento.
3. **Ficha del juego:** imagen opcional, título, fuente HDD/USB, datos detectados y acción Jugar.
4. **Configuración:** vídeo, audio, controles y directorios.

La lista simple de ROMs no satisface este hito.

### Criterios de aceptación Full HD y Unicode

- Captura real de PS3 a 1920×1080 mostrando texto nítido y correctamente espaciado.
- Todas las cadenas de prueba en español y japonés se ven con sus glifos correctos.
- Una ROM japonesa puede conservar y mostrar su título original; no se translitera ni se romaniza por defecto.
- No se pierde ninguna letra del nombre almacenado ni de la ruta.
- Navegación con DualShock 3 en Inicio, Biblioteca, Ficha y Configuración.
- Seleccionar un juego inicia el core y salir/volver al frontend no deja RSX ni audio en estado inválido.
- Medir el coste de UI por separado; al jugar, las animaciones y tareas del frontend quedan suspendidas.
- Repetir la prueba a 1280×720 para asegurar adaptación sin recortes.

**Orden de trabajo actualizado:** primero canvas Full HD + motor de texto Unicode con cobertura japonesa + menú Inicio/Biblioteca; después fichas y persistencia. No invertir tiempo en funciones avanzadas mientras la tipografía y la navegación básica sigan sin resolverse.


## Registro de implementación — Unicode, primer incremento

**Implementado en la rama de trabajo (todavía sin PKG ni prueba en PS3):**
- Se añadió `source/frontend_unicode.h` con decodificación UTF-8 estricta de secuencias de 1 a 4 bytes.
- El decodificador rechaza secuencias sobrelargas, continuaciones inválidas, sustitutos UTF-16 y valores fuera de U+10FFFF. Ante un byte inválido consume solo ese byte y devuelve U+FFFD para permitir recuperación.
- Se añadieron rangos de detección de hiragana, katakana, extensiones katakana, CJK y formas de ancho completo.
- El navegador actual usa el nuevo decodificador en lugar de su decodificador parcial anterior.
- El buffer de nombre de ROM del catálogo de prueba se amplió de 128 a 256 bytes para alojar nombres de archivo de hasta 255 bytes más terminador, evitando el truncado prematuro en ese campo.
- Se añadió una prueba host independiente para español, un título japonés, secuencias inválidas y detección de caracteres japoneses. Compilada con `cc -std=c99 -Wall -Wextra -Werror`; resultado observado: `frontend Unicode decoder tests: PASS`.

**Limitación importante de este incremento:** el renderer actual sigue siendo el menú de prueba 240×160 con fuente 5×7. Los puntos de código japoneses ya se decodifican correctamente, pero todavía se dibujan como sustitutos ASCII porque no existe un atlas CJK conectado al renderer. Por tanto, esto no significa que los nombres japoneses ya se vean correctamente en la PS3. El siguiente paso es incorporar una fuente CJK redistribuible, preparar glifos/atlas y separarlos del framebuffer GBA en la interfaz Full HD. Tampoco se ha ejecutado aún la compilación PSL1GHT ni generado un PKG con estos cambios.


## Segundo incremento: pruebas automáticas y selección del backend de fuentes

### Verificación ejecutada

El test host `tests/frontend-unicode/test_frontend_unicode.c` se compiló y ejecutó localmente con:

```sh
cc -std=c99 -Wall -Wextra -Werror -pedantic \
  tests/frontend-unicode/test_frontend_unicode.c -o frontend-unicode-tests
./frontend-unicode-tests
```

Salida observada: `frontend Unicode decoder tests: PASS`.

Se añadió `.github/workflows/frontend-unicode.yml` para repetir esta prueba en GitHub Actions en pushes/PR de esta rama y bajo ejecución manual. La ejecución local no equivale a una ejecución CI; todavía no hay un resultado de Actions confirmado para este commit.

### Backend de fuentes investigado

La revisión de PSL1GHT encontró una vía específica para PS3: los headers públicos `font/font.h` y `font/fontset.h` exponen el sistema de fuentes de PS3, incluido `FONT_MAP_UNICODE` y el conjunto japonés `FONT_TYPE_NEWRODIN_GOTHIC_JP_SET`. El SDK también define los módulos `SYSMODULE_FONT`, `SYSMODULE_FONTFT` y `SYSMODULE_FREETYPE`.

Esto ofrece una alternativa potencialmente más ligera que empaquetar un archivo Noto CJK completo: probar la fuente japonesa del firmware mediante la API de fuentes de PS3 y renderizar glifos a un atlas propio. No se debe asumir que el set está disponible o que cubre los mismos caracteres en todas las instalaciones/HEN hasta probarlo en la consola real. La API exacta de inicialización, apertura del set y ciclo de vida debe confirmarse con un pequeño probe PSL1GHT antes de integrarla al frontend.

Como respaldo independiente del firmware, Noto Sans JP está publicado bajo SIL Open Font License 1.1 y cubre japonés, Latin y Latin Extended. Su tamaño y estrategia de empaquetado/cache deben medirse antes de decidir incluirlo. No se ha incorporado ningún archivo de fuente todavía.

### Decisión pendiente

No elegir todavía entre:
1. fuente japonesa del firmware PS3 vía `libfont`, con fallback si el set no está disponible; o
2. fuente CJK incluida en el paquete, rasterizada fuera del frame loop y con atlas/cache bajo demanda.

La decisión se toma después de un probe que confirme cobertura de los títulos de prueba (`ポケットモンスター エメラルド`, `ファイナルファンタジータクティクスアドバンス`, `星のカービィ`) y coste de memoria. El renderer de menú actual sigue siendo 240×160 y no ha sido reemplazado.


### Hallazgo adicional: fuente Unicode nativa del firmware PS3

La inspección de los headers públicos de PSL1GHT confirma que el firmware expone conjuntos de fuentes mediante `libfont`, con `FONT_MAP_UNICODE` y `FONT_TYPE_NEWRODIN_GOTHIC_JP_SET`. También existen variantes combinadas NewRodin/Latin y conjuntos de caracteres japoneses. Esta vía podría evitar distribuir una fuente CJK grande dentro del PKG.

No se debe integrar como si ya estuviera validada: un proyecto de referencia con una implementación detallada de `libfont` documenta que su primera prueba en PS3 abrió el conjunto, pero el render de la letra de calibración `H` no dejó tinta en la superficie. Por eso una integración correcta necesita un probe por etapas:
1. cargar `SYSMODULE_FONT`, `SYSMODULE_FREETYPE` y `SYSMODULE_FONTFT` y abortar limpiamente si falla alguno;
2. inicializar `font` y `FreeType`, crear renderer y abrir el set Unicode japonés;
3. comprobar cobertura y métricas para `A`, `á`, `ñ`, `ポ`, `ッ`, `星` y `の`;
4. probar las rutas de salida de glifo de libfont y verificar que la superficie realmente contenga píxeles;
5. registrar memoria reservada, fallos, glifos ausentes y modo de rasterizado;
6. cerrar renderer, fuente, biblioteca y módulos en orden inverso.

El frontend debe mantener fallback visible si falta un glifo o la fuente del firmware no puede inicializarse. No se debe dejar que una llamada a libfont sin sus módulos cargados pueda bloquear la aplicación.

**Decisión provisional:** probar primero el set japonés del firmware en una aplicación de diagnóstico independiente; solo después conectar la fuente al atlas del frontend. Noto Sans JP (SIL OFL 1.1) queda como alternativa empaquetada si el firmware no cubre los caracteres o no renderiza de forma fiable. Ningún cambio a la ruta FAST + GPU ni al framebuffer GBA forma parte de esta fase.


**CI confirmado:** la ejecución de GitHub Actions `52010933453` terminó en `success` para el commit `1a4e45267d30cb9ca1b508daebf45696cc318c59`. Compiló con `-std=c99 -Wall -Wextra -Werror -pedantic` y ejecutó correctamente los casos de español, japonés, Unicode suplementario y secuencias inválidas. La ejecución anterior falló únicamente por la ruta relativa incorrecta del include; esa ruta fue corregida antes de la ejecución verde. Esta CI valida el decodificador en host, no el renderer ni la fuente de PS3.


## Tercer incremento: identificar ROMs japonesas aunque el archivo esté romanizado

La biblioteca no debe depender del nombre visible del archivo para reconocer el juego. El usuario ya dispone de ROMs japonesas, pero sus archivos tienen nombres romanizados o no japoneses; por lo tanto, la prueba correcta es identificar el contenido de cada ROM y resolver un título de presentación por separado.

### Modelo de datos

Cada entrada de biblioteca debe conservar tres campos distintos:

1. `file_name`: nombre exacto encontrado en HDD/USB; nunca se modifica.
2. `header_identity`: datos técnicos leídos de la cabecera GBA (título interno ASCII, game code, maker code y versión).
3. `display_title`: título localizado/original obtenido de un catálogo verificado. Si no hay coincidencia, se usa el nombre de archivo y se puede mostrar el título interno como dato secundario.

La cabecera GBA comienza en `0xA0`; el título interno ocupa 12 bytes, el game code está en `0xAC`, el maker code en `0xB0` y la versión en `0xBC`. Esos campos son identificadores heredados y no deben tratarse como el título japonés Unicode: no se puede asumir que contienen kanji o kana.

### Identificación por contenido

Para diferenciar revisiones que comparten game code, el catálogo debe poder usar tamaño de ROM + game code + CRC32 como clave inicial de búsqueda. CRC32 es un identificador práctico para catálogo, no una prueba criptográfica; si se necesita resolver colisiones o fuentes ambiguas, se añadirá una huella SHA-1/SHA-256 validada contra una base de datos externa. No se debe descargar metadatos ni hacer I/O de red durante el juego.

El primer incremento implementado es deliberadamente independiente del navegador:
- `source/frontend_rom_id.h` extrae los campos estándar de la cabecera GBA desde un buffer.
- El mismo archivo incluye CRC32 IEEE incremental, para poder calcular la suma leyendo la ROM por bloques sin reservar toda la ROM en memoria.
- `tests/frontend-rom-id/test_frontend_rom_id.c` comprueba cabecera, recorte de espacios, rechazo de prefijos demasiado cortos y CRC32 con el vector estándar `123456789` → `CBF43926`.
- El workflow host ahora compila y ejecuta estas pruebas junto con las pruebas UTF-8.

### Próximo paso de integración

Crear un diagnóstico de catálogo que recorra las ROMs ya instaladas, lea solo la cabecera y calcule CRC32/tamaño por bloques, y escriba un informe en `/dev_hdd0/tmp/`. Ese informe permitirá construir un mapa de títulos japoneses para las ROMs reales del usuario sin cambiar nombres ni mover archivos. Después se incorporará una base de datos versionada de títulos con fuente y nivel de confianza.

**Límite actual:** todavía no existe una base de datos de títulos japoneses integrada, el navegador no muestra aún títulos localizados y no se ha probado el lector de cabeceras en PS3 física. Los helpers están cubiertos por pruebas host cuando el workflow termine correctamente.


### Fuentes de referencia para el catálogo

La investigación encontró dos recursos complementarios:
- [libretro-database — Nintendo - Game Boy Advance.dat](https://github.com/libretro/libretro-database/blob/master/metadat/genre/Nintendo%20-%20Game%20Boy%20Advance.dat): aporta nombres de catálogo, región y CRC32 para muchas ROMs GBA. Sirve como índice de identificación, pero sus nombres suelen estar romanizados; no garantiza el título japonés en kana/kanji.
- [GameDB-GBA](https://github.com/niemasd/GameDB-GBA): documenta el game code GBA en `0xAC–0xAF` y ofrece una base de títulos asociada a esos códigos. También debe tratarse como una fuente de identidad, no como garantía de escritura japonesa.

Por eso el catálogo final usará una capa adicional `jp_title` curada/verificada para la escritura japonesa original. No se convertirá automáticamente una romanización a kana/kanji: una transliteración inversa puede producir un título incorrecto. El CRC/tamaño identificará la revisión; la tabla japonesa decidirá qué texto mostrar y registrará su fuente. Si falta una entrada, se mantiene el nombre original del archivo.
