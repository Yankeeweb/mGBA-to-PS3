# Estado del proyecto

**Fecha de actualización:** 2026-12-20  
**Fase:** auditoría técnica y preparación de una línea base.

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
- `build/toolchain-audit.md`: auditoría de PSL1GHT, ps3toolchain, ps3libraries, alternativas Windows y plan de ELF/SELF/PKG.

## Decisiones técnicas provisionales
- Mantener mGBA upstream como referencia funcional y fijar cada revisión por SHA.
- No incorporar los seis parches en bloque. Cada uno debe ser un cambio aislado con pruebas propias.
- Priorizar primero un renderer software en PPU; dejar el SPU como optimización posterior.
- Priorizar la corrección big-endian de IPS/UPS/BPS antes de optimizaciones de rendimiento.
- No asumir que Docker es requisito final para el usuario: auditar una ruta reproducible desde Windows antes de adoptarlo.
- Mantener siempre una ruta PPU de fallback y comparar PPU/SPU si se implementa el renderer SPU.
- No implementar JIT en el primer hito jugable: primero intérprete estable; después microprueba de memoria ejecutable y JIT Thumb mínimo con self-check.

## Afirmaciones que requieren reproducción independiente
- Rendimiento/FPS anunciados por autores.
- Compatibilidad completa con PS3HEN en distintas versiones.
- Funcionamiento de todas las funciones de conectividad.
- Estabilidad de JIT bajo diferentes permisos y tamaños de memoria.
- Compatibilidad de juegos y periféricos.
- Resultados de pruebas citados en las descripciones de los parches de ps3gba.

## No realizado todavía
- No se ha compilado una build propia desde este repositorio.
- No se ha probado un PKG generado por este proyecto.
- No se ha modificado el código de mGBA ni se han incorporado parches externos.
- No se ha confirmado una compilación reproducible desde Windows. La auditoría de toolchain identifica GitHub Actions Linux con el SDK precompilado como ruta preferida; ver `build/toolchain-audit.md`.
- No se han vuelto a ejecutar los tests de los parches ni las pruebas de JIT/SPU en hardware propio.
- No se ha probado una rutina JIT propia ni se ha reproducido la prueba de memoria ejecutable en nuestra PS3.

## Registro de pruebas
Añadir una entrada por cada prueba con: fecha, commit, toolchain, plataforma (RPCS3/PS3 real), versión HEN/CFW, ROM de prueba y hash, configuración, resultado y log.
