# Revisión comparativa de emuladores PS3: PlayCube, PPSSPP y ps3gba

**Fecha:** 2026-12-23  
**Proyecto destino:** mGBA-to-PS3  
**Estado:** investigación; no implica integración ni validación física de las técnicas.

## Resumen ejecutivo

Los registros de PlayCube/SCZ Cube y PPSSPP confirman que los emuladores PS3 que aprovechan mejor Cell separan el trabajo por tipo: PPU para lógica y coordinación, RSX para presentación, y SPU para tareas de datos paralelizables. La referencia más útil para nuestro caso no es PlayCube, sino ps3gba: ya implementa el renderizador software de mGBA en SPU mediante mVideoLogger, DMA y una comparación PPU/SPU píxel por píxel.

Sin embargo, el diagnóstico actual de mGBA-to-PS3 sitúa el cuello de botella en la expansión del framebuffer de 240x160 a la superficie 1920x1080, no en el núcleo GBA. Por eso la prioridad inmediata sigue siendo validar la optimización de filas RGB565 que ya está compilada. El renderizador SPU de ps3gba es una segunda línea de investigación, no un sustituto automático de la optimización actual.

## 1. PlayCube / SCZ Cube

### 1.1 Qué está respaldado por el registro

El registro aportado para PlayCube v1.0 build 1.26 muestra:

- RSX inicializado a 1920x1080.
- Tres buffers de presentación y flips sucesivos.
- Un juego CISO cargado desde HDD.
- Fastmem con una ventana virtual indicada como 0x70000000, tamaño 0x40000000 (1 GiB).
- Cola de eventos, notificación de fallos de página y un hilo manejador creados con resultado 0.
- 24 accesos que provocan fallo y se parchean a la ruta lenta.
- Hilo gráfico separado y FIFO troceado activados al inicio.
- Una caché de geometría comprobada desde un SPU.
- Un mezclador DSP/SPU disponible, pero el registro indica explícitamente «modo PPU» para el audio de esa ejecución.
- Más adelante, el propio registro informa que el hilo gráfico y el FIFO troceado están desactivados. El motivo no se puede deducir sin el contexto de esos cambios.

Los 24 fallos no equivalen por sí solos a 24 errores fatales: el propio mensaje dice que cada uno fue recuperado y parcheado hacia la ruta lenta. No se aporta aquí una medición de cuánto cuesta esa ruta ni si esos fallos se repiten después del primer acceso.

### 1.2 Fastmem: qué hace y qué no sabemos

La ventana de 1 GiB y el manejador sugieren un esquema de memoria rápida basado en accesos directos desde código recompilado y recuperación de fallos. El registro muestra que el manejador recibe el PC de la instrucción y la dirección de memoria que causó el fallo, y que cambia el acceso para usar una ruta lenta.

El código público de HarissaCube contiene un mecanismo conceptualmente relacionado:

- El JIT registra intervalos de instrucciones de memoria en una tabla.
- Al recibir un fallo, verifica que el PC pertenece a código generado y que la instrucción es realmente una operación de memoria.
- Busca el intervalo correspondiente, reemplaza la instrucción por un salto a una ruta lenta/trampolín y vacía la caché de instrucciones.
- Registra el PC invitado para aprender el acceso.
- La fuente pública implementa manejadores de excepción para Xbox y SIGSEGV en Linux PowerPC64; no es el manejador PS3 del registro.

Por tanto, no se debe afirmar que el manejador PS3 de SCZ sea idéntico al de HarissaCube. La adaptación PS3 concreta —incluidos los nombres enable_pf_notify y el protocolo de cola de eventos— no aparece en el código público que pudimos localizar.

**Conclusión para mGBA:** no implementar ahora una ventana Fastmem de 1 GiB. Nuestro frontend actual no tiene un JIT PPC propio, y el tiempo del núcleo GBA medido está por debajo del presupuesto de 16,67 ms por frame. Si más adelante se desarrolla un JIT GBA para PPC, la ruta de memoria explícita de ps3gba es una referencia más directa y controlable que copiar el manejador de SCZ.

### 1.3 Hilos, FIFO y audio

El registro de PlayCube muestra que el segundo hilo gráfico y el FIFO troceado están activos al inicio. La cola de 4096 KiB pertenece al flujo de comandos de GameCube; no es una cola que podamos copiar directamente a mGBA.

El registro también es explícito: el audio de esa ejecución está en PPU. La existencia de un mezclador SPU no demuestra que el juego probado lo esté usando. Para mGBA, no conviene mover audio al SPU mientras el audio integrado ya es audible y el problema medido es la producción lenta de frames.

Fuentes:
- [Ficha de PlayCube v1.0](https://store.brewology.com/ps3/playcube/)
- [Análisis de PlayCube y disponibilidad de su fuente](https://heldgames.com/guides/playcube-gamecube-emulator-ps3)
- [HarissaCube: JIT y recuperación de fallos](https://github.com/kernel64/HarissaCube/blob/main/core/jit/cx_jit.cpp)
- [HarissaCube: generación de rutas rápidas y tabla de fallos](https://github.com/kernel64/HarissaCube/blob/main/core/jit/cx_jit_gen.cpp)

La ficha pública describe PlayCube como adaptación de HarissaCube con JIT, RSX y tareas SPU. No encontramos el código fuente específico de PlayCube en el repositorio público de herramientas PS3 de VIDEOGAMES SCZ ni en las páginas examinadas. La fuente PS3 exacta del manejador Fastmem sigue siendo una incógnita.

## 2. PPSSPP PS3

### 2.1 Diferenciar build 265 y build 313

El registro pegado en la conversación corresponde al arranque del build 265 y termina con cierre normal del frontend. Por sí solo no demuestra ejecución de un juego.

El repositorio de evidencias PPSSPP-to-PS3 contiene además un registro de juego del build 313 HEN-experimental. Ese registro corresponde a Tales of the World Radiant Mythology 3 y permite observar el rendimiento real por escena:

El registro completo está archivado en [launch.log de Yankeeweb/PPSSPP-to-PS3](https://github.com/Yankeeweb/PPSSPP-to-PS3/blob/main/launch.log). El archivo SOURCE_COMMIT.txt de ese repositorio fija el core PPSSPP en el commit 1fe661b75a9ece336349760a008059e8d91c07f. La configuración del juego activa cpujit, gethread, geasync, spuvertex, sputexture, vmx, vertexring y rsxtile; por tanto, los resultados de esa sesión corresponden a una combinación concreta de opciones, no a los valores por defecto de cualquier port.

- En algunas ventanas: 30 FPS y 100% de velocidad, que es el objetivo de 30 FPS de ese juego, no 60 FPS.
- En una escena más pesada: 13,3 FPS y 65%, con aproximadamente 49,5 ms de CPU PSP por frame.
- En otras ventanas vuelve a 30 FPS y 100%.
- En escenas con geometría activa aparecen varios milisegundos de trabajo GE, mientras que otras escenas tienen muy poco trabajo gráfico.

Esto demuestra que un resultado bueno en una escena no garantiza velocidad sostenida en todas las escenas.

### 2.2 Arquitectura RSX

El log y el código PS3 de PPSSPP muestran:

- Búfer de comandos de 1 MiB.
- Región I/O de 14 MiB.
- Segmentos de 64 KiB y wrap-around propio.
- Watchdog y diagnósticos de estado del RSX.
- Labels de fence y de espera GPU.
- Medición de esperas del RSX con el timebase del PPU.

El código de wrap-around espera a que el RSX abandone el segmento que se va a reutilizar, y emite un diagnóstico si la espera se prolonga. El código de fences inicializa las labels antes de usarlas, comprueba la finalización y tiene timeout con volcado de comandos.

**Aplicación a mGBA:** es una referencia sólida para robustecer la sincronización si pasamos a dibujar una textura con un quad RSX o si el perfil muestra esperas de comandos/fences. No es motivo para cambiar ya el tamaño del command buffer: nuestra salida GBA actual tiene muy pocos comandos y el coste dominante medido está en la CPU expandiendo píxeles.

### 2.3 Trabajo en SPU

El código PS3 de PPSSPP separa tareas específicas:

- Tres SPU preparan datos de transformación e iluminación (T&L).
- Dos SPU se usan para hashing/decodificación de texturas.
- Los trabajos pasan por slots alineados a 128 bytes.
- Hay secuencias de trabajo, buffers de salida y límites de espera.
- Si el grupo SPU no inicia o deja de responder, el sistema marca el backend como fallido y puede volver a PPU.
- La espera del PPU gira brevemente y luego cede tiempo; no espera indefinidamente.

El log del juego confirma que la preparación T&L llegó a utilizar tres SPU y que la decodificación de texturas se asignó a dos. La mezcla de audio de esa sesión aparece medida en PPU, aproximadamente 0,6 ms por frame; no debe suponerse que todos los subsistemas de audio usan SPU.

### 2.4 Audio y prioridad de hilos

El audio de PPSSPP usa una cola circular de 16.384 frames a 44,1 kHz, convierte a 48 kHz y alimenta el puerto PS3 en bloques de 256 frames. Mantiene tres bloques por delante (aproximadamente 16 ms). El hilo de audio tiene prioridad elevada y se despierta periódicamente.

El frontend también registra los hilos PPU y reduce su prioridad cuando el menú del sistema se superpone al emulador, restaurándola después. Es una solución de convivencia con el XMB, no una optimización del núcleo de emulación.

**Aplicación a mGBA:** mantener el audio actual. Las estadísticas de nuestro diagnóstico anterior mostraron que los underruns se explican por la falta de muestras producidas mientras el juego corre lento; no por una cola llena ni por bloques descartados. Aumentar la cola o migrar audio a SPU no corrige la causa.

Fuentes:
- [Código PS3 de PPSSPP](https://github.com/Calyps0man/ppsspp)
- [RSXCore.cpp: command buffer, wrap-around, watchdog y fences](https://github.com/Calyps0man/ppsspp/blob/master/PS3/rsx/RSXCore.cpp)
- [TLPrepSpu.cpp: trabajos de T&L en SPU y fallback](https://github.com/Calyps0man/ppsspp/blob/master/GPU/Software/TLPrepSpu.cpp)
- [TexSpu.cpp: dos SPU para texturas](https://github.com/Calyps0man/ppsspp/blob/master/PS3/rsx/TexSpu.cpp)
- [Audio.cpp: cola y conversión a 48 kHz](https://github.com/Calyps0man/ppsspp/blob/master/PS3/frontend/Audio.cpp)
- [Threads.cpp: prioridades de hilos al abrir el XMB](https://github.com/Calyps0man/ppsspp/blob/master/PS3/frontend/Threads.cpp)
- [Recurso PPSSPP PS3, build 313](https://psx-place.com/resources/psspp-psp-emulator.1809/)

## 3. La referencia más directa: ps3gba

El repositorio [Khoxle21/ps3gba](https://github.com/Khoxle21/ps3gba) ya implementa una ruta mGBA a SPU:

1. El PPU ejecuta el núcleo GBA y conecta un mVideoLogger.
2. El logger transmite cambios de registros, paleta, OAM, VRAM y eventos de scanline a un anillo de 256 KiB.
3. Un SPU por slot de jugador consume el flujo.
4. El SPU mantiene copias locales de VRAM, paleta y OAM, ejecuta el renderizador software de mGBA y transfiere las líneas terminadas mediante DMA.
5. El PPU espera el trabajo pendiente con timeout.
6. Existe un modo de comparación PPU/SPU que verifica el framebuffer píxel por píxel.
7. Si el SPU no inicia o se atasca, se puede mantener el renderizador PPU.

La implementación utiliza alineación de 128 bytes, barreras de memoria, DMA por tags, backpressure y comprobaciones de vida del trabajador. No traslada el CPU ARM7TDMI del GBA al SPU: solo el trabajo de vídeo.

El documento JIT de ps3gba también describe una optimización GBA específica: accesos directos desde código PPC generado a ROM, IWRAM y EWRAM, manteniendo los waitstates, el prefetch y los accesos lentos a I/O. Es más adecuado para un futuro JIT GBA que copiar una ventana Fastmem de 1 GiB pensada para otro mapa de memoria.

El changelog y la documentación de ps3gba declaran cuatro jugadores enlazados a 60 FPS con JIT y renderizador SPU. La propia documentación diferencia las mediciones de RPCS3 de las mediciones de hardware; solo las últimas son relevantes para validar el rendimiento real.

La tabla de rendimiento de su documento JIT registra, para una partida, alrededor de 11,2 ms/frame con intérprete y 5,85 ms/frame con JIT; para cuatro jugadores, aproximadamente 9,3 ms por jugador y 60 FPS sostenidos. Son cifras del propio proyecto y de su configuración, no una comparación directa con nuestro frontend actual.

Fuentes:
- [SPU renderer PPU-side](https://github.com/Khoxle21/ps3gba/blob/main/source/spu_render.c)
- [SPU renderer worker](https://github.com/Khoxle21/ps3gba/blob/main/spu/render.c)
- [Protocolo y estructuras compartidas](https://github.com/Khoxle21/ps3gba/blob/main/include/spu_render.h)
- [Diseño y mediciones del JIT GBA](https://github.com/Khoxle21/ps3gba/blob/main/docs/jit.md)
- [Rutas de memoria del JIT GBA](https://github.com/Khoxle21/ps3gba/blob/main/source/jit/memory.c)
- [Historial de versiones y optimizaciones](https://github.com/Khoxle21/ps3gba/blob/main/CHANGELOG.md)

## 4. Qué significan estos hallazgos para nuestro cuello de botella

El diagnóstico de hardware de mGBA-to-PS3 midió aproximadamente:

- 14,98 FPS efectivos.
- Dibujo del framebuffer: alrededor de 45,6 ms por frame.
- Núcleo GBA: aproximadamente 6–12 ms por frame en las ventanas observadas.
- Entrada y envío de flip: costes pequeños comparados con el dibujo.
- Audio: sin bloques descartados ni bloques tardíos; los underruns coinciden con la producción lenta de frames.

El presupuesto para 60 FPS es 16,67 ms por frame. Por lo tanto:

- El cuello de botella inmediato es la expansión/presentación de la imagen, no el CPU GBA.
- El JIT GBA de ps3gba podría reducir el coste del núcleo, pero no resuelve por sí solo los 45,6 ms de draw_frame.
- El renderizador SPU de ps3gba descarga el renderizado interno GBA, pero no hace automáticamente la ampliación final de 240x160 a 1920x1080.
- El audio SPU de PlayCube no es la primera solución: el registro de PlayCube está en modo PPU y nuestro audio actual ya es audible.

## 5. Plan técnico recomendado

### Fase A — validar la optimización actual

La rama experimental experiment/rsx-scaled-blit-optimization-v1 reduce el trabajo de CPU: convierte cada píxel fuente una vez, expande una fila y copia esa fila a las filas de destino. El build principal generó un PKG, pero aún falta validación física en PS3.

Criterios de aceptación:
- FFTA se ve correctamente, sin bandas, colores incorrectos ni distorsión.
- Sonido audible.
- Controles correctos y salida Start+Select.
- Prueba sostenida en una escena en movimiento.
- El log muestra una reducción clara de PERF_DRAW y acercamiento a 60 FPS.

### Fase B — si la CPU sigue gastando demasiado en escalar

Probar un camino RSX 2D: subir la imagen 240x160 RGB565 como textura y dibujar un quad con muestreo nearest-neighbor, manteniendo el modo de vídeo y el aspect ratio actuales. Conservar la ruta CPU como fallback. Medir upload, draw, fence y flip por separado.

### Fase C — si el renderizador interno GBA se convierte en cuello de botella

Adaptar el renderer SPU de ps3gba, con:
- modo PPU de referencia;
- modo SPU experimental;
- comparación exacta de frames;
- timeout, fallback y limpieza de DMA;
- mediciones de bytes por frame, busy/idle y tiempo de espera PPU.

No portar el renderizador SPU antes de saber que el coste de renderizado interno lo justifica.

### Fase D — si el CPU GBA se convierte en cuello de botella

Estudiar el JIT PPC de ps3gba y sus rutas directas de ROM/IWRAM/EWRAM, junto con sus pruebas de equivalencia frente al intérprete. No trasladar Fastmem de 1 GiB sin una necesidad demostrada.

### Fase E — robustez del frontend

Solo si aparecen síntomas concretos:
- incorporar watchdog/fences/diagnóstico de wrap-around al RSX;
- revisar prioridades de hilos cuando el XMB se superpone;
- mantener audio PPU mientras su coste siga siendo pequeño.

## 6. Decisión

**No cambiar ahora el camino de vídeo que ya fue visible y usable.** Primero probar el PKG de optimización de escalado que ya se compiló. Si alcanza el objetivo, conservarlo. Si no, el siguiente experimento debe ser un quad texturizado en RSX, no una reescritura completa.

La arquitectura SPU de ps3gba queda como la referencia prioritaria para una fase posterior porque trabaja sobre el mismo mGBA y la misma PS3. El Fastmem de SCZ/HarissaCube y los SPU de PPSSPP quedan como referencias específicas para memoria JIT y tareas paralelas, no como cambios que debamos integrar a ciegas.

Ninguna rama experimental se fusiona con la rama estable hasta que FFTA se vea correctamente y funcione con sonido y controles en la PS3 física.
