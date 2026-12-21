# Estado del proyecto

**Actualizado:** 2026-12-21  
**Fase actual:** core GBA ejecutado en PS3 real; V1 y V2 del diagnóstico RSX fallaron visualmente (pantalla negra). V3 está en desarrollo/CI, todavía no autorizado para instalar.

## Validación física del core init y primer fotograma

La prueba anterior confirmó creación, inicialización y liberación de mCore, y luego ejecución de un fotograma real documentada en testing/ps3-first-frame-validation-2026-12-21.md.

## Hechos confirmados

- Consola de prueba: PS3 Super Slim, firmware 4.93, HEN 3.6.0.
- El frontend PPU compilado contra mGBA alcanzó CORE_INIT_OK.
- El VFS FD abrió la ROM en /dev_hdd0/ROMS/mgba_test.gba, la validó y la cargó.
- core->reset() terminó y core->runFrame() retornó.
- core->getPixels() devolvió un puntero válido y stride 240.
- El core reportó FRAME_COUNTER=1; checksum FNV-1a 7E883F35.
- ROM unload y core deinit terminaron correctamente.
- Esto confirma ejecución de un fotograma y acceso al framebuffer en hardware físico. No confirma imagen visible por HDMI, audio, entrada, guardados ni rendimiento sostenido.
- No se requiere RPCS3 ni instalar Linux en el PC del usuario.

## RSX: V1 y V2 fallaron en la prueba visual

- V1 registró inicialización RSX, configuración, buffers, flip y cierre, pero la pantalla permaneció negra y la consola quedó bloqueada hasta reiniciar.
- V2 registró RSX_INIT_OK, RSX_IDLE_OK, VIDEO_CONFIGURED, buffers, FIRST_FLIP_DONE y RSX_FINISH_OK; el usuario confirmó nuevamente pantalla negra.
- Estos registros solo demuestran que el flujo llegó a las llamadas y escribió sus marcas. No prueban scanout HDMI visible.
- No volver a instalar ni ejecutar V1 o V2.

## RSX: V3 en desarrollo

V3 agrega telemetría del dispositivo/salida de vídeo y del estado bruto devuelto por videoGetState; registra modo, resolución, scan mode, aspecto, refresh flags, tipo/estado de dispositivo y disponibilidad del modo. También adopta la convención de primer flip de PSL1GHT videoTest (buffer 1 primero, flush y espera del estado de flip) y corrige el terminador de línea del log de limpieza.

Se detectó una ambigüedad en el SDK: video.h declara VIDEO_STATE_DISABLED=0 y VIDEO_STATE_ENABLED=1, pero el ejemplo upstream videoTest acepta state.state==0 tras comentar que está comprobando que la pantalla esté habilitada. V3 conserva la condición del ejemplo y registra el valor bruto; no se afirma que esta discrepancia sea la causa de la pantalla negra.

El nuevo código está en tests/rsx-smoke/source/main.c y el título del paquete es V3. La compilación CI y la inspección del PKG deben pasar antes de entregarlo. No probar en la consola hasta recibir un enlace verificado al PKG nuevo.

## Auditorías y documentos

- research/ps3gba-submodules.md: submódulos y estructura de referencia.
- research/patch-audit.md: alcance y riesgos de seis parches.
- research/ppu-core-source-audit-2026-12-20.md: auditoría de Makefile, toolchain y fuentes.
- research/ppu-build-risk-audit-2026-12-20.md: riesgos del VFS FD, threading y selección de fuentes en Generic.
- research/rsx-presentation-audit-2026-12-21.md: auditoría RSX y diagnóstico de pantalla negra.
- tests/rsx-smoke/README.md: versiones V1/V2 fallidas y diagnóstico V3.
- architecture/mgba-ppu-integration-plan.md: etapas de integración.
- architecture/jit-audit.md: cobertura ARM/Thumb, ABI, precisión y riesgos del JIT.
- architecture/spu-renderer.md: diseño y riesgos del renderer SPU.
- build/toolchain-audit.md: toolchain y compilación CI.
- testing/ps3hen-observable-validation-2026-12-20.md: prueba física observable en PS3HEN.
- testing/ps3-first-frame-validation-2026-12-21.md: primer frame ejecutado en PS3 real.
- testing/pkg-integrity-analysis-2026-12-20.md: inspección de PKG/SELF y resultados de PkgLens.
- testing/observable-artifact-inspection-2026-12-20.md: inspección de artefactos de CI.
- research/pkg-inspection-tools.md: herramientas para inspeccionar paquetes.

## Decisiones actuales

- Mantener mGBA fijado en SHA 52de910807c0178d6cfb088aa350952569e8f08f.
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