# Estado del proyecto

**Actualizado:** 2026-12-21  
**Fase actual:** core GBA ejecutado en PS3 real; siguiente hito: presentación RSX.

## Validación física del core init

La prueba anterior confirmó creación, inicialización y liberación de `mCore`, pero todavía no ejecutaba una ROM. Ese hito fue superado por la prueba de primer fotograma documentada en [testing/ps3-first-frame-validation-2026-12-21.md](testing/ps3-first-frame-validation-2026-12-21.md).

## Hechos confirmados

- Consola de prueba: PS3 Super Slim, firmware 4.93, HEN 3.6.0.
- El frontend PPU compilado contra mGBA alcanzó `CORE_INIT_OK`.
- El VFS FD abrió la ROM en `/dev_hdd0/ROMS/mgba_test.gba`, la validó y la cargó.
- `core->reset()` terminó y `core->runFrame()` retornó.
- `core->getPixels()` devolvió un puntero válido y stride 240.
- El core reportó `FRAME_COUNTER=1`; se calculó checksum FNV-1a `7E883F35`.
- ROM unload y core deinit terminaron correctamente.
- Workflow de compilación: [50801962308](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/50801962308), commit `f855f7a201ae1f3aeabe1deaa2df34a9feb46441`.
- Esto confirma ejecución de un fotograma y acceso al framebuffer en hardware físico. No confirma todavía que la imagen sea visible por HDMI, que el checksum corresponda a una imagen visualmente correcta, ni audio, entrada, guardados o rendimiento sostenido.
- No se requiere RPCS3 ni instalar Linux en el PC del usuario.

## Auditorías y documentos

- `research/ps3gba-submodules.md`: submódulos y estructura de referencia.
- `research/patch-audit.md`: alcance y riesgos de seis parches.
- `research/ppu-core-source-audit-2026-12-20.md`: auditoría de Makefile, toolchain y fuentes.
- `research/ppu-build-risk-audit-2026-12-20.md`: riesgos del VFS FD, threading y selección de fuentes en Generic.
- `research/rsx-presentation-audit-2026-12-21.md`: evaluación de PSL1GHT RSX y rsxkit.
- `tests/rsx-smoke/README.md`: prueba RSX independiente con patrón de color; código publicado, compilación CI validada (run 50805034253); falta prueba física de salida HDMI en PS3.
- `architecture/mgba-ppu-integration-plan.md`: etapas de integración.
- `architecture/jit-audit.md`: cobertura ARM/Thumb, ABI, precisión y riesgos del JIT.
- `architecture/spu-renderer.md`: diseño y riesgos del renderer SPU.
- `build/toolchain-audit.md`: toolchain y compilación CI.
- `testing/ps3hen-observable-validation-2026-12-20.md`: prueba física observable en PS3HEN.
- `testing/ps3-first-frame-validation-2026-12-21.md`: primer frame ejecutado en PS3 real.
- `testing/pkg-integrity-analysis-2026-12-20.md`: inspección de PKG/SELF y resultados de PkgLens.
- `testing/observable-artifact-inspection-2026-12-20.md`: inspección de artefactos de CI.
- `research/pkg-inspection-tools.md`: herramientas para inspeccionar paquetes.

## Decisiones actuales

- Mantener mGBA fijado en el SHA `52de910807c0178d6cfb088aa350952569e8f08f`.
- Construir primero GBA para PPU; GB/GBC pueden esperar.
- Mantener renderer software PPU. SPU/JIT quedan fuera del primer hito.
- Probar inicialmente sin pthreads.
- Preservar los defines generados por CMake al compilar el frontend.
- Mantener la prueba observable como baseline independiente.
- Para RSX, evaluar primero una capa de presentación 2D pequeña; rsxkit es candidato con licencia MIT, pero su compatibilidad exacta con nuestro toolchain debe comprobarse antes de adoptarlo.

## Próximos hitos

1. **P3 — RSX diagnóstico:** inicializar RSX, configurar salida, limpiar pantalla y presentar patrón de prueba; verificar en PS3 física.
2. **P3b — Blit mGBA:** subir el framebuffer RGB565/16-bit y escalar 240×160 con nearest/fit.
3. **P4 — Bucle sostenido:** ejecutar frames continuamente con sincronización y medir estabilidad.
4. **P5 — Entrada:** leer DualShock 3/SIXAXIS mediante ioPad y mapear botones GBA.
5. **P6 — Guardados:** SRAM/Flash/EEPROM y persistencia.
6. **P7 — Audio:** salida estable con buffering.

## Límites de lo demostrado

Todavía no hay un emulador jugable completo. Se ejecutó un solo fotograma y se leyó el framebuffer en CPU; no se ha presentado por RSX. Tampoco se han validado compatibilidad de juegos, rendimiento, audio, controles, guardados, link cable, renderer SPU ni JIT. Los resultados de PkgLens (fallos de verificaciones criptográficas) se conservan en su informe; la instalación y ejecución exitosa del PKG concreto se registra como observación independiente, no como autenticación criptográfica.

## Registro de pruebas

Cada prueba debe incluir fecha, commit, toolchain, plataforma, firmware/HEN, configuración, ROM/hash si corresponde, resultado y log.
