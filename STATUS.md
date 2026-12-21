# Estado del proyecto

**Fecha de actualización:** 2026-12-20  
**Fase:** integración inicial del core mGBA en PPU.

## Hechos confirmados

- El proyecto compila una aplicación PPU/SELF/PKG mediante GitHub Actions.
- La prueba observable `MGBA00002` fue instalada y ejecutada en una PS3 Super Slim con firmware 4.93 y HEN 3.6.0.
- La aplicación alcanzó `MAIN_REACHED` y `SYSFS_WRITE_OK`; el archivo de prueba fue leído desde `/dev_hdd0/tmp/mgba_ps3_observable_smoke.txt`.
- Esto confirma ejecución nativa PPU y escritura sysFs en esa consola. No confirma todavía emulación mGBA, vídeo RSX, audio, controles ni guardados.
- El entorno de prueba disponible es PS3HEN real. No se requiere RPCS3 ni instalar Linux en el PC del usuario.

## Auditorías y documentos

- `research/ps3gba-submodules.md`: submódulos y estructura de referencia.
- `research/patch-audit.md`: alcance y riesgos de seis parches.
- `research/ppu-core-source-audit-2026-12-20.md`: auditoría del Makefile, CMake toolchain y fuentes de mGBA.\n- `research/ppu-build-risk-audit-2026-12-20.md`: riesgos del VFS FD, threading y selección de fuentes en Generic.\n- `.github/workflows/mgba-core-ppu.yml`: build aislado de `libmgba.a` PPU; segundo intento compiló la biblioteca al 100 %, pero el job falló en una comprobación de nombres de objetos. Corrección aplicada en el commit `fec75ba9432c42d8a0f49812ad9851ef0a839b34`; falta validar una nueva ejecución y publicar el artefacto.
- `architecture/mgba-ppu-integration-plan.md`: etapas de integración.
- `architecture/jit-audit.md`: cobertura ARM/Thumb, ABI, precisión y riesgos del JIT.
- `architecture/spu-renderer.md`: diseño y riesgos del renderer SPU.
- `build/toolchain-audit.md`: toolchain y compilación CI.
- `testing/ps3hen-observable-validation-2026-12-20.md`: prueba física observable en PS3HEN.\n- `testing/ppu-core-build-attempt-1-2026-12-20.md`: primer build del core; compilación PPU avanzó hasta el VFS y se diagnosticó backend no seleccionado.
- `testing/ppu-core-build-attempt-2-2026-12-20.md`: segundo build compiló y enlazó `libmgba.a`; falló solo la aserción posterior de inspección. Workflow corregido; artefacto aún no publicado.
- `testing/pkg-integrity-analysis-2026-12-20.md`: inspección de PKG/SELF y resultados de PkgLens.
- `testing/observable-artifact-inspection-2026-12-20.md`: inspección de artefactos de CI.
- `research/pkg-inspection-tools.md`: herramientas de inspección.

## Decisiones actuales

- Fijar mGBA en el SHA `52de910807c0178d6cfb088aa350952569e8f08f` para la primera integración, coincidente con la revisión usada por ps3gba y sus parches.
- Construir primero biblioteca estática GBA para PPU; GB/GBC pueden esperar.
- Mantener renderer software PPU. SPU/JIT quedan fuera del primer hito.
- Probar inicialmente sin pthreads; habilitarlos solo si una dependencia concreta lo requiere.
- Preservar exactamente los defines generados por CMake al compilar el frontend.
- Validar el backend VFS FD en PS3; la escritura sysFs del smoke test no demuestra por sí sola que VFS FD funcione.
- Mantener la prueba observable como baseline de arranque/escritura independiente.

## Próximos hitos

1. **P0 — Core artifact/link:** validar el workflow corregido, publicar e inspeccionar `libmgba-ps3-ppu.a`; después enlazar y crear/destruir un `mCore` GBA desde un frontend PPU mínimo.
2. **P1 — ROM load:** cargar una ROM GBA y validar su cabecera.
3. **P2 — Framebuffer:** ejecutar un frame y obtener 240×160.
4. **P3 — RSX:** presentar la imagen.
5. **P4 — Entrada/guardado:** controles y persistencia SRAM/Flash/EEPROM.
6. **P5 — Audio:** salida estable con buffering.

## Límites de lo demostrado

No se ha ejecutado aún mGBA en la PS3. Tampoco se han validado compatibilidad de juegos, rendimiento, link cable, renderer SPU ni JIT. Los resultados de PkgLens (fallos de verificaciones criptográficas) se conservan en su informe; la instalación y ejecución exitosa del PKG concreto en la consola se registra como observación independiente, no como autenticación criptográfica.

## Registro de pruebas

Cada prueba debe incluir fecha, commit, toolchain, plataforma, firmware/HEN, configuración, ROM/hash si corresponde, resultado y log.
