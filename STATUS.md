# Estado del proyecto

**Fecha de actualización:** 2026-12-20  
**Fase:** auditoría técnica y validación incremental del toolchain PPU.

## Hechos confirmados en esta etapa
- Existe un proyecto público llamado [Khoxle21/ps3gba](https://github.com/Khoxle21/ps3gba) que adapta mGBA a PS3.
- El submódulo `third_party/mgba` de ps3gba está fijado al commit `52de910807c0178d6cfb088aa350952569e8f08f`; la auditoría no debe usar una versión flotante como sustituto.
- El build de referencia separa compilación PPU y SPU: PSL1GHT/ppu-gcc para la aplicación y spu-gcc para el renderer.
- El renderer SPU consume un flujo de cambios de vídeo emitido por mGBA mediante un `mVideoLogger`, en lugar de trasladar toda la emulación al SPU.
- Se identificaron seis parches mGBA y se documentó su alcance y riesgo individual.
- Existe el SDK homebrew [PSL1GHT](https://github.com/ps3dev/PSL1GHT).
- El objetivo de hardware de este proyecto es una PS3 Super Slim con HEN; el entorno de desarrollo preferido es Windows.

## Auditorías incorporadas
- `architecture/jit-audit.md`: cobertura ARM/Thumb, ABI PPU, precisión de ciclos, caché ejecutable, invalidación y self-check diferencial.
- `research/ps3gba-submodules.md`: SHA del submódulo, build pipeline, toolchains y estructura.
- `research/patch-audit.md`: revisión individual de los seis parches.
- `architecture/spu-renderer.md`: diseño del renderer PPU/SPU, protocolo, DMA y estrategia de validación.
- `build/toolchain-audit.md`: auditoría de PSL1GHT, ps3toolchain, ps3libraries, alternativas Windows y primera implementación de CI.
- `.github/workflows/ps3-ppu-smoke.yml` y `tests/ps3-smoke/`: compilación PPU verificada, validación ELF y generación de SELF/PKG de baseline.
- `.github/workflows/ps3-observable-smoke.yml` y `tests/ps3-smoke-observable/`: variante independiente que añade escritura de un registro mediante LV2 sysFs. Su compilación CI está pendiente.

## Decisiones técnicas provisionales
- Mantener mGBA upstream como referencia funcional y fijar cada revisión por SHA.
- No incorporar los seis parches en bloque. Cada uno debe ser un cambio aislado con pruebas propias.
- Priorizar primero un renderer software en PPU; dejar el SPU como optimización posterior.
- Priorizar la corrección big-endian de IPS/UPS/BPS antes de optimizaciones de rendimiento.
- No asumir que Docker es requisito final para el usuario: auditar una ruta reproducible desde Windows antes de adoptarlo.
- Mantener siempre una ruta PPU de fallback y comparar PPU/SPU si se implementa el renderer SPU.
- No implementar JIT en el primer hito jugable: primero intérprete estable; después microprueba de memoria ejecutable y JIT Thumb mínimo con self-check.
- Mantener el smoke test original como baseline inalterada; la prueba observable usa APPID separado y no inicializa sysutil/RSX/audio.

## Afirmaciones que requieren reproducción independiente
- Rendimiento/FPS anunciados por autores.
- Compatibilidad completa con PS3HEN en distintas versiones.
- Funcionamiento de todas las funciones de conectividad.
- Estabilidad de JIT bajo diferentes permisos y tamaños de memoria.
- Compatibilidad de juegos y periféricos.
- Resultados de pruebas citados en las descripciones de los parches de ps3gba.

## Inspección estática de artefactos (2026-12-20)
- Se descargó e inspeccionó el artifact de la CI del commit `98148aa7e025f3216d96a32cc1e063928ea1248c` (run [50669643628](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/50669643628), artifact `17383657513`).
- Se verificó el SHA-256 del ZIP contra el digest publicado por GitHub, la presencia de ELF/SELF/PKG y sus cabeceras básicas.
- El ELF es ELF64 big-endian PowerPC64, ABI ELFv1. Se contrastó el entry point con `lv2.ld` y `crt0.S` de la revisión PSL1GHT fijada por CI; la dirección en `.rodata` corresponde al descriptor `_start` de ELFv1.
- Se documentó por qué los dos PKG difieren: PSL1GHT copia el paquete generado y finaliza la variante `.gnpdrm.pkg` con `package_finalize`.
- Informe: [`testing/artifact-inspection-2026-12-20.md`](testing/artifact-inspection-2026-12-20.md).

## Herramientas de inspección PKG/SELF (2026-12-20)
- Se auditó estáticamente PkgLens v1.1.0 como candidato para inspección de solo lectura: parser PS3 PKG, distinción debug/retail, PARAM.SFO, tabla de entradas, verificación estructural y parser SELF.
- PyKG v0.1.5 no se seleccionó como primera opción porque su README advierte que los PKG homebrew no fueron probados y que puede faltar tratamiento de EBOOT.
- Informe: [`research/pkg-inspection-tools.md`](research/pkg-inspection-tools.md).
- PkgLens todavía no se ejecutó contra nuestros artefactos; su compatibilidad con este PKG concreto sigue pendiente.
- Se fijó PS3HEN en una PS3 Super Slim como único entorno de ejecución disponible; no se dependerá de RPCS3. Plan: [`testing/ps3hen-validation-plan.md`](testing/ps3hen-validation-plan.md).

## Segunda prueba observable
- Se revisó en PSL1GHT commit `89e42a743c40e42d0aa236f50445901b38e8d52d` la cabecera `ppu/include/lv2/sysfs.h`: declara `sysFsOpen`, `sysFsWrite`, `sysFsClose` y los flags `SYS_O_CREAT`/`SYS_O_TRUNC`.
- Se añadió una segunda prueba aislada que intenta escribir `/dev_hdd0/tmp/mgba_ps3_observable_smoke.txt`; no depende de inicialización de sysutil y no toca RSX/audio.
- La existencia y permisos efectivos de esa ruta desde PS3HEN no están confirmados; la prueba lo verificará empíricamente. El archivo está en un directorio temporal, no es almacenamiento persistente garantizado.
- APPID nuevo: `MGBA00002`; baseline conserva `MGBA00001`.
- Workflow: [`.github/workflows/ps3-observable-smoke.yml`](.github/workflows/ps3-observable-smoke.yml).

## No realizado todavía
- No se ha compilado una build propia de mGBA desde este repositorio; solo los smoke tests PPU.
- El nuevo workflow observable aún no ha sido comprobado como exitoso.
- No se han inspeccionado los PKG/SELF de la variante observable con PkgLens.
- No se instalaron ni ejecutaron los PKG en PS3HEN.
- No se ha modificado el código de mGBA ni se han incorporado parches externos.
- No se han vuelto a ejecutar los tests de los parches ni las pruebas de JIT/SPU en hardware propio.
- No se ha probado una rutina JIT propia ni se ha reproducido la prueba de memoria ejecutable en nuestra PS3.

## Registro de pruebas
Añadir una entrada por cada prueba con: fecha, commit, toolchain, plataforma (PS3 real), versión HEN, ROM de prueba y hash (si aplica), configuración, resultado y log.


## Corrección del primer enlace observable
- Run [50676516389](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/50676516389) terminó en fallo: `sysFsOpen`, `sysFsWrite` y `sysFsClose` quedaron indefinidas en el enlace.
- La causa fue omitir las bibliotecas de import stubs `libsysfs` y `libsysmodule`; PSL1GHT sí las construye e instala durante `make`/`make install`.
- Se corrigió el Makefile para enlazar `-lsysfs -lsysmodule -llv2`, y el programa carga `SYSMODULE_FS` antes de invocar sysFs.
- Corrección en commits `eac1c2f51732445b0f7260d5e922c4a3e87b53b5` y `4c62db444759ef45576db9ef8326e7eca7d66243`.
- Nuevo run [50678590295](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/50678590295) está en cola; no hay artifact corregido todavía.
