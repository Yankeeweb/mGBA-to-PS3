# Hoja de ruta

## Fase 0 — Auditoría y trazabilidad (completada para el primer hito)
- [x] Crear repositorio y documentar objetivo.
- [x] Identificar mGBA upstream, PSL1GHT y proyectos de referencia.
- [x] Registrar diferencias entre artefactos CI y ejecución en consola.
- [x] Auditar dependencias, licencias y scripts de compilación.

## Fase 1 — Base PPU reproducible (completada)
- [x] Compilar ELF PPU, SELF y PKG mediante CI.
- [x] Instalar y ejecutar el frontend enlazado con mGBA en PS3 Super Slim/HEN.
- [x] Construir mGBA como biblioteca estática PPU.
- [x] Cargar una ROM GBA y ejecutar el core en consola real.

## Fase 2 — Emulación visible e interacción (parcialmente completada)
- [x] Cargar ROM desde almacenamiento PS3.
- [x] Ejecutar fotogramas del core y obtener framebuffer 240×160.
- [x] Presentar imagen visible mediante la ruta RSX/GPU con escalado.
- [x] Integrar entrada DualShock 3 en el frontend.
- [x] Integrar salida de audio PS3 y obtener sonido audible en prueba física.
- [ ] Confirmar velocidad GBA completa y sostenida en juego real.
- [ ] Ajustar sincronización de audio sin afectar velocidad ni introducir cortes.
- [ ] Validar salida Start + Select en una sesión de juego prolongada.

## Fase 3 — Persistencia y compatibilidad
- [ ] Validar SRAM/Flash/EEPROM en PS3 física mediante ciclo guardar/salir/relanzar/continuar.
- [ ] Confirmar que el guardado no se corrompe ante salida normal y reinicio.
- [ ] Probar más ROMs y documentar compatibilidad por juego.
- [ ] Verificar RTC con títulos que lo utilicen.

## Fase 4 — Optimización y funciones avanzadas
- [ ] Perfilar intérprete y localizar el cuello de botella de velocidad.
- [ ] Evaluar JIT PPC mediante pruebas diferenciales.
- [ ] Evaluar renderer SPU y composición RSX solo con perfiles comparables.
- [ ] Investigar Link cable y Wireless Adapter por separado.
- [ ] Evaluar bezels y RetroAchievements tras estabilizar velocidad/guardados.
- [ ] Investigar conectividad GTS/servicios compatibles como línea separada.

## Criterio de salida

Una fase no se considera terminada por compilar solamente. Debe incluir commit/versión, configuración, pasos reproducibles, log y resultado observado en PS3 física cuando corresponda. Para persistencia, el criterio es recuperar el progreso tras cerrar y relanzar el emulador.


## Frontend V1 — rama experimental

- Selector de ROMs `.gba` para `/dev_hdd0/ROMS/` y `/dev_usb000/ROMS/` a `/dev_usb007/ROMS/`.
- Mantener FAST + RSX/GPU y controles actuales.
- Guardados por ROM, con origen HDD/USB en el nombre.
- [x] Compilación CI FAST + RSX/GPU y generación de PKG (workflow 51602911004).
- [ ] Validar en PS3 física el menú, HDD/USB, navegación, carga de ROM, vídeo y audio.
- [ ] Resolver y validar persistencia de guardados; el código actual aún usa `rename()` y la prueba previa falló en `SAVE_RENAME_FAILED`.
- Después del selector: bezel estático inspirado en Pokémon Box, dibujado en los márgenes del back buffer sin modificar el core. Véase [estudio del bezel](architecture/pokemon-box-bezel-study.md).
