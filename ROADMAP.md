# Hoja de ruta

## Fase 0 — Auditoría y trazabilidad (completada para el primer hito)
- [x] Crear repositorio y documentar objetivo.
- [x] Identificar mGBA upstream, PSL1GHT y ps3gba.
- [x] Registrar diferencias entre artefactos CI y ejecución en consola.
- [x] Fijar la revisión de mGBA de referencia: `52de910807c0178d6cfb088aa350952569e8f08f`.
- [x] Revisar los seis parches contra la revisión fijada.
- [x] Auditar dependencias, licencias y scripts de compilación.
- [x] Documentar la prueba PPU observable ejecutada en PS3HEN.

## Fase 1 — Base PPU reproducible (completada)
- [x] Compilar ELF PPU, SELF y PKG mediante CI.
- [x] Instalar y ejecutar el PKG observable en PS3 Super Slim/HEN.
- [x] Confirmar escritura sysFs y lectura del archivo marcador.
- [x] Construir mGBA como biblioteca estática PPU.
- [x] Enlazar un frontend mínimo contra el core GBA.
- [x] Guardar ELF, SELF, PKG y logs como artefactos.
- [x] Confirmar en consola el arranque del frontend enlazado con mGBA.

## Fase 2 — Ejecución mínima del core (parcialmente completada)
- [x] Crear y destruir una instancia `mCore` GBA en PS3 real.
- [x] Cargar y validar una ROM GBA desde almacenamiento PS3.
- [x] Ejecutar un fotograma y obtener framebuffer 240×160.
- [ ] Presentar imagen mediante RSX.
- [ ] Ejecutar frames sostenidos con sincronización estable.
- [ ] Leer controles.
- [ ] Guardar y restaurar SRAM/Flash/EEPROM.
- [ ] Integrar audio.

## Fase 3 — Compatibilidad y funciones avanzadas
- [ ] Pruebas de compatibilidad por juego.
- [ ] Medir rendimiento del intérprete.
- [ ] Evaluar JIT PPC mediante pruebas diferenciales.
- [ ] Evaluar renderer SPU y composición RSX.
- [ ] Investigar Link cable y Wireless Adapter por separado.
- [ ] Optimizar solo con perfiles y mediciones repetibles.

## Criterio de salida

Una fase no se considera terminada por compilar solamente. Debe incluir commit/versión, configuración, consola real usada cuando corresponda, pasos reproducibles, logs y resultado observado.
