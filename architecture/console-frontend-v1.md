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
