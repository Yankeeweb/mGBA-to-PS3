# Hoja de ruta

## Fase 0 — Auditoría y trazabilidad
- [x] Crear repositorio y documentar objetivo.
- [x] Identificar mGBA upstream, PSL1GHT y proyectos de referencia.
- [x] Registrar diferencias entre artefactos CI y ejecución en consola.
- [x] Auditar dependencias, licencias y scripts de compilación.

## Fase 1 — Base PPU reproducible
- [x] Compilar ELF PPU, SELF y PKG mediante CI.
- [x] Ejecutar el frontend enlazado con mGBA en PS3 Super Slim/HEN.
- [x] Construir mGBA como biblioteca estática PPU.
- [x] Cargar una ROM GBA y ejecutar el core en consola real.

## Fase 2 — Emulación visible e interacción (parcialmente completada)
- [x] Cargar ROM desde almacenamiento PS3.
- [x] Ejecutar fotogramas del core y obtener framebuffer 240×160.
- [x] Presentar imagen visible mediante RSX/GPU con escalado.
- [x] Integrar entrada DualShock 3.
- [x] Integrar salida de audio PS3 y obtener sonido audible.
- [x] Probar la mecánica de guardado de suspensión propia de FFTA: guardar durante batalla, volver al menú principal y cargar desde el juego.
- [ ] Confirmar velocidad GBA completa y sostenida en juego real.
- [ ] Ajustar sincronización de audio sin afectar velocidad ni introducir cortes.
- [ ] Validar salida Start + Select en sesión prolongada.

## Fase 3 — Persistencia y compatibilidad
- [x] Guardado resuelto según confirmación del usuario; conservar evidencia histórica por separado.
- [x] Registrar `SAVE_RENAME_FAILED` como resultado histórico de V1, no como bloqueo actual del guardado.
- [ ] Validar el guardado interno del cartucho mediante pruebas funcionales separadas.
- [ ] Confirmar que el guardado no se corrompe ante salida normal y reinicio.
- [ ] Probar más ROMs y documentar compatibilidad por juego.
- [ ] Verificar RTC con títulos que lo utilicen.

## Fase 4 — Optimización y funciones avanzadas
- [ ] Perfilar el core y localizar el cuello de botella de velocidad.
- [ ] Evaluar JIT PPC mediante pruebas diferenciales.
- [ ] Evaluar renderer SPU y composición RSX solo con perfiles comparables.
- [ ] Investigar Link cable y Wireless Adapter por separado.
- [ ] Evaluar bezels y RetroAchievements tras estabilizar velocidad y guardados.
- [ ] Investigar conectividad GTS/servicios compatibles como línea separada.

## Criterio de salida

Una fase no se considera terminada por compilar solamente. Debe incluir commit/versión, configuración, pasos reproducibles y resultado observado en PS3 física cuando corresponda. Las mecánicas de guardado del propio juego y las pruebas técnicas del frontend se registran por separado.
