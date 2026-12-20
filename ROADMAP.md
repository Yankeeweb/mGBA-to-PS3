# Hoja de ruta

## Fase 0 — Auditoría y trazabilidad (actual)
- [x] Crear repositorio y documentar objetivo.
- [x] Identificar mGBA upstream, PSL1GHT y ps3gba.
- [x] Registrar diferencias entre emulación RPCS3 y pruebas en consola.
- [ ] Fijar commits exactos de upstream y ps3gba en una ficha reproducible.
- [ ] Descargar y revisar todos los parches contra el submódulo mGBA exacto.
- [ ] Revisar dependencias, licencias y scripts de compilación.

## Fase 1 — Reproducir una compilación conocida
- [ ] Identificar toolchain PS3 compatible con Windows (nativa o contenedor).
- [ ] Registrar versiones de compiler, linker, PSL1GHT y dependencias.
- [ ] Compilar ps3gba sin modificaciones para disponer de una línea base.
- [ ] Probar primero en RPCS3 y después en PS3 Super Slim/HEN.
- [ ] Guardar logs, hashes de artefactos y resultados de cada prueba.

## Fase 2 — Definir la base del proyecto
- [ ] Elegir revisión upstream de mGBA y documentar divergencias.
- [ ] Determinar si conviene mantener el port como fork o aplicar parches externos.
- [ ] Separar frontend PS3, núcleo mGBA, JIT, vídeo, audio y entrada.
- [ ] Establecer una compilación mínima reproducible.

## Fase 3 — Funcionalidad mínima
- [ ] Arranque y menú.
- [ ] Selección y carga de ROM GBA/GB/GBC.
- [ ] Presentación de imagen y escalado.
- [ ] Controles y configuración.
- [ ] Audio.
- [ ] Guardado SRAM/Flash/EEPROM y save states.
- [ ] Pruebas de compatibilidad por juego.

## Fase 4 — Rendimiento y funciones avanzadas
- [ ] Medir intérprete frente a JIT.
- [ ] Evaluar renderizado SPU y composición RSX.
- [ ] Evaluar sincronización y estabilidad de audio.
- [ ] Investigar Link cable y Wireless Adapter por separado.
- [ ] Optimizar solo con perfiles y mediciones repetibles.

## Criterio de salida
Una fase no se considera terminada por compilar solamente. Debe incluir commit/versión, configuración, consola o emulador usado, pasos reproducibles, logs y resultado observado.
