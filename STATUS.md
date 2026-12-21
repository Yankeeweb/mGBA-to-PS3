# Estado del proyecto

**Actualizado:** 2026-12-21  
**Fase actual:** core GBA ejecutado en PS3 real; V2 del diagnóstico RSX compilada y empaquetada, pendiente de prueba HDMI física.

## Validación física del core init y primer fotograma

La prueba anterior confirmó creación, inicialización y liberación de `mCore`, y luego ejecución de un fotograma real documentada en [testing/ps3-first-frame-validation-2026-12-21.md](testing/ps3-first-frame-validation-2026-12-21.md).

## Hechos confirmados

- Consola de prueba: PS3 Super Slim, firmware 4.93, HEN 3.6.0.
- El frontend PPU compilado contra mGBA alcanzó `CORE_INIT_OK`.
- El VFS FD abrió la ROM en `/dev_hdd0/ROMS/mgba_test.gba`, la validó y la cargó.
- `core->reset()` terminó y `core->runFrame()` retornó.
- `core->getPixels()` devolvió un puntero válido y stride 240.
- El core reportó `FRAME_COUNTER=1`; checksum FNV-1a `7E883F35`.
- ROM unload y core deinit terminaron correctamente.
- Esto confirma ejecución de un fotograma y acceso al framebuffer en hardware físico. No confirma imagen visible por HDMI, audio, entrada, guardados ni rendimiento sostenido.
- No se requiere RPCS3 ni instalar Linux en el PC del usuario.

## RSX: resultado de la primera prueba física

El primer PKG registró inicialización RSX, configuración de vídeo, registro de dos buffers, flip y cierre. Sin embargo, el usuario confirmó pantalla negra desde el lanzamiento y bloqueo de la consola hasta reiniciarla. El log no demuestra que la imagen llegara a ser visible. La primera prueba se considera **fallida/no aceptada**.

Se comparó el código con los ejemplos oficiales de PSL1GHT `samples/graphics/videoTest` y `samples/graphics/rsxtest`. V2 añade espera RSX-idle previa a `videoConfigure`, pitch XRGB compacto (`width * 4`, 7680 bytes a 1920 píxeles), validación del estado de vídeo y del formato/pitch configurados, comprobación de retornos y liberación de recursos en orden. CI pasó en [run 50809093551](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/50809093551); el ELF es ELF64 big-endian PowerPC64 ABI V1, el build no produjo warnings y el PKG CEX se generó con 52.080 bytes (SHA-256 `b7f2d8dc04e8e2eba0b4028cd9734f17ebdfbb0798f14926104295a15fe36dc5`). El paquete aún no fue probado en la PS3 física. Estas correcciones siguen siendo hipótesis hasta validar la imagen HDMI.

## Auditorías y documentos

- `research/ps3gba-submodules.md`: submódulos y estructura de referencia.
- `research/patch-audit.md`: alcance y riesgos de seis parches.
- `research/ppu-core-source-audit-2026-12-20.md`: auditoría de Makefile, toolchain y fuentes.
- `research/ppu-build-risk-audit-2026-12-20.md`: riesgos del VFS FD, threading y selección de fuentes en Generic.
- `research/rsx-presentation-audit-2026-12-21.md`: auditoría RSX y diagnóstico de pantalla negra.
- `tests/rsx-smoke/README.md`: test RSX independiente; V1 falló en la prueba visual física, V2 corregido pendiente de CI/hardware.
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

- Mantener mGBA fijado en SHA `52de910807c0178d6cfb088aa350952569e8f08f`.
- Construir primero GBA para PPU; GB/GBC pueden esperar.
- Mantener renderer software PPU. SPU/JIT quedan fuera del primer hito.
- Probar inicialmente sin pthreads.
- Preservar defines generados por CMake al compilar el frontend.
- No integrar todavía mGBA con RSX: primero aprobar un test de color visible en hardware.
- Evaluar rsxkit para blit 2D solo después de validar la salida básica.

## Próximos hitos

1. **P3 — RSX diagnóstico:** patrón visible y salida limpia en PS3 física (pendiente).
2. **P3b — Blit mGBA:** subir framebuffer RGB565/16-bit y escalar 240×160 con nearest/fit.
3. **P4 — Bucle sostenido:** ejecutar frames continuamente con sincronización y medir estabilidad.
4. **P5 — Entrada:** leer DualShock 3/SIXAXIS mediante ioPad y mapear botones GBA.
5. **P6 — Guardados:** SRAM/Flash/EEPROM y persistencia.
6. **P7 — Audio:** salida estable con buffering.

## Límites de lo demostrado

Todavía no hay un emulador jugable completo. Se ejecutó un solo fotograma y se leyó el framebuffer en CPU; no se ha presentado por RSX. Tampoco se han validado compatibilidad de juegos, rendimiento, audio, controles, guardados, link cable, renderer SPU ni JIT. Los resultados de PkgLens (fallos de verificaciones criptográficas) se conservan en su informe; la instalación/ejecución de un PKG se registra como observación independiente, no como autenticación criptográfica.

## Registro de pruebas

Cada prueba debe incluir fecha, commit, toolchain, plataforma, firmware/HEN, configuración, ROM/hash si corresponde, resultado y log.
