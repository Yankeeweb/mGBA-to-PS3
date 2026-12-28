# Hoja de ruta

## Fase 0 — Auditoría y trazabilidad
- [x] Crear repositorio y documentar objetivo.
- [x] Identificar mGBA upstream, PSL1GHT y proyectos de referencia.
- [x] Registrar diferencias entre artefactos CI y ejecución en consola.
- [x] Auditar dependencias, licencias y scripts de compilación.
- [x] Auditar fuente, decodificación y layout del navegador ROM (informe 2026-12-27).

## Fase 1 — Base PPU reproducible
- [x] Compilar ELF PPU, SELF y PKG mediante CI.
- [x] Ejecutar el frontend enlazado con mGBA en PS3 Super Slim/HEN.
- [x] Construir mGBA como biblioteca estática PPU.
- [x] Cargar una ROM GBA y ejecutar el core en consola real.

## Fase 2 — Emulación visible e interacción
- [x] Cargar ROM desde almacenamiento PS3.
- [x] Ejecutar fotogramas del core y obtener framebuffer 240×160.
- [x] Presentar imagen visible mediante RSX/GPU con escalado.
- [x] Integrar entrada DualShock 3.
- [x] Integrar salida de audio PS3 y obtener sonido audible.
- [x] Probar guardado nativo de FFTA dentro del propio juego.
- [ ] Confirmar velocidad GBA completa y sostenida en juego real.
- [ ] Ajustar sincronización de audio sin afectar velocidad ni introducir cortes.
- [ ] Validar salida Start + Select en sesión prolongada.

## Fase 3 — Frontend ROM y tipografía

### Estado del navegador actual
- [x] Selector V1 escanea ROMs y carga Pokémon Esmeralda.
- [x] Identificar ubicación real del código: `feature/console-frontend-v1`, `tests/mgba-first-image/source/main.c`.
- [x] Identificar decodificador: `frontend_unicode.h`.
- [x] Identificar limitación de fuente 5×7 reducida a 3×5 y framebuffer 240×160.
- [x] Documentar hallazgos en `research/frontend-font-text-audit-2026-12-27.md`.

### Pruebas de origen/codificación
- [ ] Registrar en hexadecimal cada `d_name` desde HDD y USB.
- [ ] Subir el mismo archivo con FileZilla en modo automático y en «Forzar UTF-8» y comparar bytes.
- [ ] Probar decodificación UTF-8 válida, bytes Windows-1252 E9/F3, secuencias truncadas y nombres japoneses.
- [ ] Mantener intactos los bytes de ruta/nombre almacenados; fallback Windows-1252 solo para presentación.

### Fuente
- [ ] Prueba aislada en PS3 de TTF japonés del firmware abierto con `stb_truetype`.
- [ ] Confirmar rasterización visible de A, á, ñ, ¿, ポ, ッ, 星 y の.
- [ ] Si falla, probar libfont; como alternativa, evaluar atlas bitmap japonés propio.
- [ ] Incluir fuente pequeña de respaldo Latin-1 en el PKG y mostrar marcador visible para glifos ausentes.
- [ ] Verificar licencia y redistribución de cualquier fuente empaquetada.

### Nuevo renderer de menú
- [ ] Crear módulo separado (por ejemplo `frontend_menu.c`) y compilarlo solo con `MGBA_ROM_BROWSER`.
- [ ] Dibujar sobre buffers nativos de pantalla / superficie de UI propia, nunca en framebuffer GBA 240×160.
- [ ] Redibujar solo al cambiar selección o estado.
- [ ] Adaptar layout a 1080p y 720p; referencia tipográfica propuesta: ~32 px a 1080p y ~24 px a 720p.
- [ ] Medir avance/ancho por glifo.
- [ ] Mostrar nombre completo seleccionado en dos o más líneas; aplicar elipsis a los demás según ancho real.
- [ ] Corregir superposición del pie.
- [ ] Limpiar ambos buffers a negro antes de iniciar el juego.
- [ ] Mantener HDD `/dev_hdd0/ROMS` y USB `/dev_usb000`–`/dev_usb007`.
- [ ] Validar hasta 96 entradas y documentar el límite.

### Pruebas en PS3 física
- [ ] Fotos a 1080p y 720p con `ポケットモンスター エメラルド`, `ファイナルファンタジータクティクスアドバンス`, `星のカービィ` y nombre largo con acentos.
- [ ] Cargar ROMs con acentos y japonés y comprobar que la partida nativa sigue siendo accesible.
- [ ] Confirmar bordes negros, sonido, controles, Start+Select y mismos tiempos FAST + GPU.

## Fase 4 — Rendimiento y funciones avanzadas
- [ ] Perfilar el core y localizar el cuello de botella de velocidad real.
- [ ] Evaluar JIT PPC mediante pruebas diferenciales.
- [ ] Evaluar renderer SPU y composición RSX solo con perfiles comparables.
- [ ] Investigar Link cable y Wireless Adapter por separado.
- [ ] Evaluar bezel fijo y RetroAchievements tras estabilizar velocidad y frontend.
- [ ] Investigar RTC y conectividad GTS/servicios compatibles como líneas separadas.

## Guardados
- [x] Guardado nativo de FFTA probado dentro del juego; el usuario confirma que está resuelto.
- No implementar save states ni cheats.

## Criterio de salida

Una fase no se considera terminada por compilar solamente. Debe incluir commit/versión, configuración, pasos reproducibles y resultado observado en PS3 física cuando corresponda. Los FPS de presentación no sustituyen una medición de velocidad real del core.
