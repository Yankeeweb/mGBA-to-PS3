# Auditoría del JIT ARM/Thumb → PowerPC

Fecha: 2026-12-20  
Referencia: `Khoxle21/ps3gba`, commit `b74ff2af10735d99917870577eeb076e14051628`.  
mGBA base: `52de910807c0178d6cfb088aa350952569e8f08f`.

## Conclusión ejecutiva

El JIT de ps3gba es un dynarec específico para el núcleo **GBA** de mGBA: traduce ARM/Thumb del ARM7TDMI a instrucciones PowerPC del PPE. No acelera Game Boy/Game Boy Color; el propio frontend ejecuta esos sistemas con el intérprete. El JIT tampoco es un reemplazo completo del intérprete: combina traducción nativa, llamadas a handlers de mGBA y ejecución interpretada para instrucciones no soportadas o límites de eventos.

La arquitectura es técnicamente sólida como referencia, pero no es una pieza pequeña para copiar. Está acoplada a detalles internos de mGBA, al ABI ELFv1 de PowerPC, al mapa de memoria GBA, a los waitstates, a los handlers de memoria y al layout exacto de estructuras compiladas.

## 1. Cobertura de instrucciones

La documentación del JIT describe estas rutas:

- **Thumb:** traducción nativa para un subconjunto amplio de operaciones aritméticas/lógicas, movimientos, cargas/almacenamientos, ramas y multiplicación.
- **ARM:** traducción nativa para procesamiento de datos con inmediato o registro desplazado inmediato, MUL/MLA, múltiples formas de LDR/STR, LDM/STM y B/BL/BX.
- **Fallback al handler de mGBA:** instrucciones que el traductor no implementa se ejecutan mediante los handlers originales. Entre ellas aparecen ADC/SBC y desplazamientos por registro, SWI/BKPT, instrucciones indefinidas, varias formas de acceso especial a PC, operaciones largas, RRX, SWP, LDRSH y coprocessor.
- **Límites temporales:** el JIT comprueba `nextEvent` por segmentos y sale en el mismo punto en que el intérprete debe procesar eventos. El dispatcher interpreta el resto cuando corresponde.

Por tanto, el objetivo no es traducir todas las instrucciones. Es ejecutar nativamente las rutas frecuentes sin alterar el estado visible por mGBA. Esta estrategia debe conservarse: fallback correcto antes que cobertura artificial.

## 2. Modelo de estado y ABI

El código mantiene los registros GBA en registros no volátiles del PPE:

- r14-r28: GBA r0-r14.
- r29: puntero a `struct jit`.
- r30: contador de ciclos.
- r31: `struct ARMCore*`.
- CR2/CR3/CR4: flags N/Z/C/V.

Se alterna entre estado REG (estado GBA residente en registros PPE) y MEM (estado sincronizado en `ARMCore`). Las transiciones hacia handlers C vuelcan el estado y después lo recargan. La implementación también tiene en cuenta ELFv1: los punteros a funciones C son descriptores con entry/TOC/environment, y el JIT conserva r2 (TOC).

**Riesgo de portabilidad:** no basta con que el compilador genere PowerPC. Deben coincidir ABI, convención de llamadas, descriptores de función, registros preservados, estructura de stack, TOC y clobbers de ensamblador. No asumir que un compilador PowerPC genérico o una build Linux PPC sea intercambiable con el ABI PPU/PS3.

## 3. Ciclos y precisión

El JIT busca equivalencia ciclo por ciclo con `ARMRunLoop`:

- El intérprete ejecuta hasta `cpu->nextEvent` y luego procesa eventos.
- El JIT agrupa instrucciones en segmentos y comprueba el límite temporal antes de ejecutar el segmento.
- Los ciclos se acumulan y se confirman en los puntos de salida.
- Las llamadas a handlers reciben PC, prefetch y contador de ciclos como los vería el intérprete.
- Los accesos a memoria incorporan waits de IWRAM/EWRAM/ROM, prefetch y stall.
- Las ramas que pueden cambiar modo, detener CPU o modificar PC vuelven a los helpers de mGBA en el orden esperado.

Esto es esencial para audio, DMA, timers, IRQ y sincronización. Una traducción que “da la imagen correcta” pero altera un ciclo puede producir fallos intermitentes.

## 4. Memoria y self-modifying code

El JIT no asume que el código GBA es inmutable:

- Sustituye los callbacks de escritura de mGBA por wrappers que notifican escrituras.
- Mantiene bits por halfword para identificar código traducido en IWRAM/EWRAM.
- Agrupa bloques RAM por páginas de 256 bytes.
- Al escribir sobre código, invalida los bloques afectados y deshace los enlaces directos entrantes.
- Puede revivir traducciones antiguas si los bytes del código vuelven a coincidir.
- Si una escritura modifica el bloque que se está ejecutando, fuerza una salida segura.
- Cambios de WAITCNT/EWRAM que modifican waitstates o prefetch vacían la caché.

Esta parte no se debe simplificar a “vaciar toda la caché en cada escritura”: los juegos pueden parchear rutinas dinámicas con frecuencia y esa política puede destruir el rendimiento.

## 5. Caché de código ejecutable en PS3

El proyecto reserva 16 MiB dentro de `.text`, divididos en cuatro slices de 4 MiB, uno por instancia GBA. El código emitido se sincroniza con la secuencia PowerPC:

```text
dcbst por línea de caché
sync
icbi por línea de caché
isync
```

La prueba `tests/jitprobe` escribe una secuencia PowerPC en regiones de memoria y la ejecuta. El README del proyecto declara que `.text` fue escribible y ejecutable en Evilnat 4.93 CFW y PS3HEN 3.5.0. Declara también que heap, BSS y asignaciones lv2 probadas no eran ejecutables. Un intento de una cueva RWX de 32 MiB colgó la consola HEN; el tamaño normal documentado es 16 MiB.

**Estado de evidencia:** son resultados publicados por el autor de ps3gba; no los hemos reproducido en nuestra PS3. No ejecutar probes de memoria/JIT en nuestra consola como primer paso. Si llega el momento, empezar con un test mínimo aislado y con recuperación conocida, no con una build completa ni con escrituras lv2.

## 6. Validación diferencial

La mejor parte del diseño es el self-check:

- Crea un segundo core de referencia con la misma ROM y save.
- Ejecuta ese core con el intérprete de mGBA.
- Compara estado CPU, CPSR/SPSR, registros bancados, ciclos, nextEvent, halt y prefetch.
- Compara la secuencia y bytes de escrituras.
- Compara DMA/FIFO después de eventos.
- Compara IWRAM, EWRAM, IO, paleta, VRAM y OAM una vez por frame.
- Registra el primer mismatch con opcodes y trazas de PC/ciclos.

La prueba se detiene al encontrar una diferencia, pero el juego sigue corriendo. Esta es una excelente base para nuestra metodología: cualquier JIT propio debe tener intérprete como oráculo.

El proyecto también documenta `jitcheck.sh` con secuencias de botones reproducibles y perfiles que miden cuánto se ejecuta nativamente, por handlers y por intérprete. Sus resultados y tiempos publicados no han sido reproducidos por nosotros.

## 7. Qué se puede reutilizar y qué no

| Componente | Decisión |
|---|---|
| Diseño REG/MEM y ABI PPU | Referencia técnica; no copiar sin verificar toolchain/ABI |
| Encoders PowerPC de `ppc.h` | Reutilización posible tras revisar licencia, endian y ABI |
| Decoder ARM/Thumb | Reutilización posible solo junto con su suite de tests y mGBA pinneado |
| Contabilidad de ciclos | Estudiar y validar diferencialmente; no simplificar |
| Accesos rápidos a IWRAM/EWRAM/ROM | Reutilizar solo tras comprobar layout y callbacks de mGBA |
| Invalidación/revival de bloques | Componente avanzado; posterior al JIT mínimo |
| Reserva de caché en `.text` | Probar en nuestro HEN con test aislado antes de integrar |
| Self-check contra intérprete | Adoptar como requisito de calidad desde el inicio |

No copiar código externo al repositorio todavía. Antes hay que revisar la licencia de cada archivo y preservar avisos/notices. La documentación describe el diseño; no concede permiso adicional sobre el código.

## 8. Plan recomendado para nuestro proyecto

### Fase A — baseline sin JIT
1. Compilar mGBA para PS3 con intérprete.
2. Validar GBA, GB y GBC por separado.
3. Registrar ROMs homebrew de prueba, hashes, saves y resultados.
4. Instrumentar ciclos, frames, audio y eventos.

### Fase B — microprueba PPU
1. Probar generación de una pequeña rutina PowerPC en una sección `.text` reservada.
2. Verificar escritura, ejecución y modificación de la misma rutina.
3. Verificar flush de caché de instrucciones.
4. Ejecutar primero en RPCS3 como prueba de lógica, y luego en HEN con procedimiento de recuperación.
5. No usar memoria RWX dinámica ni lv2 poke como primera solución.

### Fase C — JIT mínimo
1. Traducir solo unas pocas instrucciones Thumb aritméticas sin memoria.
2. Comparar cada bloque contra el intérprete con el mismo estado inicial.
3. Añadir flags y ramas condicionales.
4. Añadir checks de `nextEvent`.
5. Añadir memoria IWRAM/EWRAM y después ROM.
6. Mantener fallback a mGBA para todo lo demás.

### Fase D — robustez y rendimiento
1. Invalidación de código RAM.
2. LDM/STM, prefetch, waits y DMA.
3. Self-check de estado completo.
4. Perfilado con juegos reales.
5. Solo después, chaining y optimización de idle loops.

## Decisión

**No implementar JIT en el primer hito jugable.** Primero tener una build estable del intérprete. El JIT de ps3gba es una referencia muy valiosa y probablemente la ruta más prometedora para acelerar GBA en Cell, pero su corrección depende de ABI, ciclos, memoria dinámica y coherencia de caché. Debemos tratarlo como una segunda línea de trabajo con validación diferencial obligatoria.

Además, el JIT no beneficia al núcleo GB/GBC según la propia arquitectura de ps3gba; esos sistemas seguirían usando el intérprete salvo que se desarrolle otro dynarec.
