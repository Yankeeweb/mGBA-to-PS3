# Estado del proyecto

## Validación física del core init

El usuario reportó en PS3 real: `MAIN_REACHED`, `CORE_CREATE_OK`, `CONFIG_INIT_OK`, `CORE_INIT_OK`, `BASE_VIDEO_SIZE_240X160` y `CORE_DEINIT_OK`. Prueba de inicialización y liberación exitosa; no demuestra ejecución de ROM ni vídeo. Workflow de origen: [50708769981](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/50708769981).

Siguiente prueba: [ROM load](tests/mgba-rom-load/README.md), [workflow](https://github.com/Yankeeweb/mGBA-to-PS3/actions/workflows/mgba-rom-load-ppu.yml). Pendiente de compilación y prueba física.


**Fecha de actualización:** 2026-12-21  
**Fase:** integración del core mGBA GBA en PPU; compilación de la biblioteca validada y prueba de inicialización en corrección de compatibilidad del frontend.

## Hechos confirmados

- La prueba observable `MGBA00002` fue instalada y ejecutada en una PS3 Super Slim con firmware 4.93 y HEN 3.6.0.
- La aplicación alcanzó `MAIN_REACHED` y `SYSFS_WRITE_OK`; el archivo fue leído desde `/dev_hdd0/tmp/mgba_ps3_observable_smoke.txt`.
- Esto confirma ejecución nativa PPU y escritura sysFs en esa consola. No confirma emulación mGBA, vídeo RSX, audio, controles ni guardados.
- El workflow [mGBA PPU core library build](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/50704062987) terminó correctamente.
- Se descargó e inspeccionó su artefacto. Contiene `libmgba-ps3-ppu.a` (2.533.494 bytes) y diagnósticos. El ZIP tiene SHA-256 `962bb2d421de1ec713c0677a744774b6affac9c76a31393ef891855a618f2b95`, coincidente con el digest publicado por GitHub.
- La biblioteca usa la revisión mGBA `52de910807c0178d6cfb088aa350952569e8f08f`, incluye renderer software y VFS FD. La compilación de la biblioteca no demuestra que el frontend enlace ni que el core se ejecute en PS3.
- Se añadió `tests/mgba-core-init` y el workflow `.github/workflows/mgba-core-init-ppu.yml` para enlazar el core con un frontend PPU, inicializarlo y escribir un registro observable.
- La ejecución `50706949674` compiló el core al 100%, pero el frontend se detuvo antes del enlace porque `PATH_MAX` no estaba definido en el entorno PSL1GHT. Diagnóstico: `testing/ppu-core-init-attempt-4-2026-12-21.md`.
- Se corrigió el Makefile del frontend agregando `-U__STRICT_ANSI__` y `-DPATH_MAX=4096`. La validación de esa corrección está en cola en [run 50708769981](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/50708769981), commit `a60daebbfc033f663d636a2869d84739f6144b60`. Aún no hay ELF/SELF/PKG de inicialización.
- No se requiere RPCS3 ni instalar Linux en el PC del usuario.

## Auditorías y documentos

- `research/ps3gba-submodules.md`: submódulos y estructura de referencia.
- `research/patch-audit.md`: alcance y riesgos de seis parches.
- `research/ppu-core-source-audit-2026-12-20.md`: auditoría de Makefile, toolchain y fuentes.
- `research/ppu-build-risk-audit-2026-12-20.md`: riesgos del VFS FD, threading y selección de fuentes en Generic.
- `architecture/mgba-ppu-integration-plan.md`: etapas de integración.
- `architecture/jit-audit.md`: cobertura ARM/Thumb, ABI, precisión y riesgos del JIT.
- `architecture/spu-renderer.md`: diseño y riesgos del renderer SPU.
- `build/toolchain-audit.md`: toolchain y compilación CI.
- `testing/ps3hen-observable-validation-2026-12-20.md`: prueba física observable en PS3HEN.
- `testing/ppu-core-build-attempt-1-2026-12-20.md` y `testing/ppu-core-build-attempt-2-2026-12-20.md`: diagnóstico de los intentos iniciales de compilación.
- `testing/pkg-integrity-analysis-2026-12-20.md`: inspección de PKG/SELF y resultados de PkgLens.
- `testing/observable-artifact-inspection-2026-12-20.md`: inspección de artefactos de CI.
- `research/pkg-inspection-tools.md`: herramientas de inspección.

## Decisiones actuales

- Mantener mGBA fijado en el SHA `52de910807c0178d6cfb088aa350952569e8f08f`.
- Construir primero GBA para PPU; GB/GBC pueden esperar.
- Mantener renderer software PPU. SPU/JIT quedan fuera del primer hito.
- Probar inicialmente sin pthreads.
- Preservar los defines generados por CMake al compilar el frontend.
- Validar VFS FD en PS3; la escritura sysFs del smoke test no demuestra por sí sola que VFS FD funcione.
- Mantener la prueba observable como baseline independiente.

## Próximos hitos

1. **P0 — Link/init:** enlazar el frontend, inicializar/destruir `mCore` y revisar el PKG antes de instalarlo.
2. **P1 — ROM load:** cargar una ROM GBA y validar su cabecera.
3. **P2 — Framebuffer:** ejecutar un frame y obtener 240×160.
4. **P3 — RSX:** presentar la imagen.
5. **P4 — Entrada/guardado:** controles y persistencia SRAM/Flash/EEPROM.
6. **P5 — Audio:** salida estable con buffering.

## Límites de lo demostrado

Todavía no se ha ejecutado mGBA en la PS3. Tampoco se han validado compatibilidad de juegos, rendimiento, link cable, renderer SPU ni JIT. Los resultados de PkgLens (fallos de verificaciones criptográficas) se conservan en su informe; la instalación y ejecución exitosa del PKG concreto se registra como observación independiente, no como autenticación criptográfica.

## Registro de pruebas

Cada prueba debe incluir fecha, commit, toolchain, plataforma, firmware/HEN, configuración, ROM/hash si corresponde, resultado y log.
