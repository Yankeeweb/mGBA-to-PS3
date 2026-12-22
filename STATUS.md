# Estado del proyecto

**Actualizado:** 2026-12-21  
**Fase actual:** core GBA ejecutado en PS3 real; RSX V1 y V2 fallaron visualmente (pantalla negra). V3 compiló y generó PKG correctamente; prueba física pendiente.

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

## RSX: V3 compilado; prueba física pendiente

V3 agrega telemetría del dispositivo/salida de vídeo y del estado bruto devuelto por videoGetState; registra modo, resolución, scan mode, aspecto, refresh flags, tipo/estado de dispositivo y disponibilidad del modo. También adopta la convención de primer flip de PSL1GHT videoTest (buffer 1 primero, flush y espera del estado de flip) y corrige el terminador de línea del log de limpieza.

Se detectó una ambigüedad en el SDK: video.h declara VIDEO_STATE_DISABLED=0 y VIDEO_STATE_ENABLED=1, pero el ejemplo upstream videoTest acepta state.state==0 tras comentar que está comprobando que la pantalla esté habilitada. V3 conserva la condición del ejemplo y registra el valor bruto; no se afirma que esta discrepancia sea la causa de la pantalla negra.

- Workflow CI: https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/50811966394 (run 50811966394; job build-rsx-smoke: success).
- Artefacto: mgba-ps3-rsx-smoke, ID 17441813628, ZIP 327,554 bytes.
- SHA-256 del ZIP: 646f1dceea4d46f51e0736502f35aef68b85f9784881683737905895ae97ab02.
- Incluye mgba_ps3_rsx_smoke.gnpdrm.pkg y mgba_ps3_rsx_smoke.pkg (52,656 bytes cada uno), SELF (36,896 bytes) y ELF (690,880 bytes).
- ELF verificado como ELF64 PowerPC64 big-endian, ABI V1. El log de empaquetado registra generación de SELF CEX y PKG sin errores.
- SHA-256 GNPDRM PKG: 02bf9b270a8c10ac093b1b000aefad018e01f170c802aaa22414cb62de3d62c8.
- SHA-256 PKG alternativo: 5e81c146714536cc5a49dd50af5aaed621ba8b3ff109e3ec0f5988aa54344858.
- La inspección del artefacto confirma estructura de build/paquetizado y arquitectura; todavía no equivale a una validación de PkgLens ni a una prueba de instalación o salida HDMI en la consola.
- V3 es un diagnóstico RSX independiente; no contiene todavía el emulador mGBA.
- No integrar todavía mGBA con RSX: primero se necesita confirmar un patrón de color visible en hardware.

### Resultado de telemetría V3 en PS3 física (2026-12-21)

El usuario aportó log que alcanza `COLOR_PATTERN_PRESENTED`: detecta un dispositivo HDMI (port type 1), informa modo disponible, 1080p progresivo/16:9/59.94, configura XRGB con pitch 7680, registra buffers, envía el primer flip y obtiene estado idle sin timeout. Esto es un avance sobre la inicialización, pero **no confirma que el patrón sea visible en la pantalla**. `VIDEO_STATE_RAW=0` y `VIDEO_STATE_AFTER_CONFIG=0` reproducen el valor que acepta el sample upstream; `VIDEO_DEVICE_STATE=1` es un campo distinto del dispositivo. No cambiar la condición de estado sin evidencia adicional. El log no incluye salida limpia (`EXIT_REQUESTED` / `RSX_FINISH_OK`). Informe: [testing/rsx-v3-hardware-result-2026-12-21.md](testing/rsx-v3-hardware-result-2026-12-21.md).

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

1. **P3 — RSX diagnóstico:** patrón visible y salida limpia en PS3 física (V3 compilado; validación física pendiente).
2. **P3b — Blit mGBA:** subir framebuffer RGB565/16-bit y escalar 240×160 con nearest/fit.
3. **P4 — Bucle sostenido:** ejecutar frames continuamente con sincronización y medir estabilidad.
4. **P5 — Entrada:** leer DualShock 3/SIXAXIS mediante ioPad y mapear botones GBA.
5. **P6 — Guardados:** SRAM/Flash/EEPROM y persistencia.
6. **P7 — Audio:** salida estable con buffering.

## PkgLens: inspección del PKG RSX V3

El usuario publicó la captura `smoke test v3.png`. PkgLens muestra PKG estructuralmente legible (magic, tamaño, región de datos, metadata e item table: OK), pero falla Header SHA-1, Header CMAC y Header ECDSA. La captura identifica `mGBA PS3 RSX Smoke Test V3`, Content ID `UP0001-MGBA00006_00-0000000000000000`, tipo PS3 Retail y tamaño 52.656 bytes. El cruce con el `ppu_rules` fijado por CI indica que corresponde al PKG `.gnpdrm.pkg` finalizado; falta el hash del archivo para cerrar trazabilidad absoluta.

Conclusión: no declarar firma Retail válida ni integridad criptográfica verificada. Los fallos tampoco prueban por sí solos que HEN no pueda instalarlo. El artefacto CI se descargó y verificó: el PKG Retail/GNPDRM tiene SHA-256 `02bf9b270a8c10ac093b1b000aefad018e01f170c802aaa22414cb62de3d62c8`. Se reprodujo el SHA-1 final de `package_finalize` y coincide byte por byte con el digest almacenado (`25a6c0fe0b7a53af32db0495d462663bc58b1e09`), aunque PkgLens marca Header SHA-1 FAIL. El finalizador no genera CMAC/ECDSA. Queda por investigar qué campo/alcance verifica PkgLens; no cambiar el pipeline hasta resolverlo. No resignar ni editar cabeceras a ciegas. Informe: [testing/pkg-integrity-analysis-2026-12-21-rsx-v3.md](testing/pkg-integrity-analysis-2026-12-21-rsx-v3.md).

## Límites de lo demostrado

Todavía no hay un emulador jugable completo. Se ejecutó un solo fotograma y se leyó el framebuffer en CPU; no se ha presentado por RSX. Tampoco se han validado compatibilidad de juegos, rendimiento, audio, controles, guardados, link cable, renderer SPU ni JIT. Los resultados de PkgLens (fallos de verificaciones criptográficas) se conservan en su informe; la instalación/ejecución de un PKG se registra como observación independiente, no como autenticación criptográfica.

## Registro de pruebas

Cada prueba debe incluir fecha, commit, toolchain, plataforma, firmware/HEN, configuración, ROM/hash si corresponde, resultado y log.

 
## Addendum — 2026-12-22: RSXKit hardware result and live integration

This addendum supersedes earlier statements in this file that described the standalone RSXKit RGB565 presentation test as still awaiting physical validation.

- The user confirmed the standalone RSXKit RGB565 test showed its pattern, retained the XMB's existing resolution, and returned normally to the XMB on the PS3 HEN console.
- This validates the standalone RSXKit presentation path and the preserve-video behavior. It does not yet validate mGBA pixels presented through RSXKit.
- New integration branch: `integration/mgba-rsxkit-live`.
- The integration frontend uses mGBA's native 240×160 RGB565 framebuffer as the source for `rsxkit_fb_upload(..., RSXKIT_RGB565)`; the previous CPU expansion to XRGB8888 is removed from this candidate.
- The existing DualShock 3 mapping (Cross=A, Circle=B, D-pad, Select/Start, L1=L, R1=R; Start+Select exits) is retained from the controller-input branch. Do not describe controls as unimplemented. Hardware validation of the mapping in this RSXKit-integrated build remains pending.
- The integration workflow builds the pinned mGBA core, pinned RSXKit v0.1.0 with the active-video-mode preservation patch, and the combined PPU frontend. CI result and artifact must be checked before delivering a PKG.
- No integrated PKG has yet been physically tested. Required next proof: visible game image, stable continuous frames, working existing controls, and clean return to XMB without a resolution change.

Current integration log: `/dev_hdd0/tmp/mgba_ps3_first_image.txt`.


## Addendum — 2026-12-22: XRGB8888 isolation experiment (Test 04)

- Branch: `experiment/rsxkit-xrgb8888-isolation`.
- CI run 51099500955 succeeded and produced artifact ID 17563812808 from commit `63703cd8f83cc0b20dc671ae707b7fd9d13a0fe7`. ELF is ELF64 PowerPC64 big-endian; mGBA core, RSXKit, link and package stages all completed. One non-fatal const-qualifier warning appears in mGBA commandline.c.
- Important provenance limit: that artifact predates the later direct-XRGB8888 diagnostic-buffer edits. Do not present it as the final direct-pattern test package or ask the user to install it as such.
- Current branch source writes known XRGB8888 bars directly into the upload buffer for 120 display frames, bypassing mGBA and RGB565 conversion; it then runs FFTA and converts mGBA RGB565 to XRGB8888. The log stage is `STAGE=XRGB8888_DIRECT_PATTERN_PRESENTED`.
- Latest source commit: `e784f9b1d7f7ccb8fdda56444d241c3a186aeec5`. No CI run/artifact for this latest source commit has been confirmed yet. Rebuild latest branch before physical testing.
- This is an experiment to isolate the XRGB8888 upload/draw path; it does not supersede the earlier successful standalone RSXKit RGB565 hardware test or prove integrated video correctness.
