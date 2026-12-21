# Auditoría unificada del ecosistema mGBA/GBA en PS3

**Fecha de corte:** 2026-12-21  
**Rama de trabajo:** `research/unified-ecosystem-audit-2026-12-21`  
**Repositorio objetivo:** `Yankeeweb/mGBA-to-PS3`

## 1. Conclusión ejecutiva

No estamos frente a un port sin precedentes. Hay al menos tres líneas externas relevantes:

1. **`Khoxle21/ps3gba`:** port nativo de mGBA para PS3, con frontend PSL1GHT, JIT ARM/Thumb→PPC64, renderer de vídeo en SPU, audio, gestión de saves, link cable y Wireless Adapter. Es la referencia técnica más importante.
2. **Experimento publicado en Reddit (30-10-2026):** el autor afirma haber conseguido un port de mGBA estable a 60 FPS/1080p, pero declara que no piensa mantenerlo ni upstreamarlo. Compartió un diff y un PKG fuera de GitHub. Es material de auditoría, no una base segura ni reproducible.
3. **`pGBA` dentro de pEMU PS3:** existe un paquete PS3 publicado por theheroGAC. pGBA es un frontend/core basado en mGBA en otras plataformas, pero no se ha identificado todavía un repositorio PS3 público y reproducible que permita auditar exactamente qué código, backend gráfico y optimizaciones usa esa build.

Además, **`rsxkit` y `spukit`**, extraídos como bibliotecas MIT del proyecto Salsa64, son componentes reutilizables de alto valor. Salsa64 demuestra que una arquitectura PS3 moderna puede repartir trabajo entre PPE, SPE y RSX y mantener emulación exigente en hardware real. No debemos copiar el emulador completo: su licencia principal es GPL-2.0-or-later, mientras que sus bibliotecas independientes rsxkit/spukit son MIT.

**Diagnóstico:** nuestro proyecto ya probó que el core mGBA corre en una PS3 HEN real y ejecuta un frame. No hay razón para rehacer el core. La mayor oportunidad es aprovechar el trabajo existente en presentación RSX y, después de obtener un baseline visual estable, estudiar el renderer SPU y el JIT de ps3gba. El camino no es copiar ps3gba entero a ciegas, sino integrar por subsistemas y validar cada uno.

## 2. Estado de cada opción

### A. Khoxle21/ps3gba — referencia prioritaria

Repositorio: https://github.com/Khoxle21/ps3gba  
Último commit observado: `b74ff2af10735d99917870577eeb076e14051628`, 2026-11-03.  
Último release: `v0.19.0`, publicado 2026-11-03, marcado como prerelease.  
PKG publicado: `ps3gba-v0.19.0.pkg`, SHA-256 publicado por GitHub: `e4f4b8feaaca3ea6f77e65a12df719ed47a9a2179cde1b393eb76fef5a02a0d3`.

El repositorio no está archivado, pero el historial visible no muestra nuevos commits después del 3 de noviembre de 2026. Tiene un issue abierto sobre la carga de saves desde móvil. Por tanto, al corte de esta auditoría, es un proyecto funcional con una release pública, pero sin actividad reciente visible durante unas siete semanas. No lo describimos como abandonado definitivamente: solo como sin nuevos commits/release observados en el período consultado.

El README declara:
- Hasta cuatro instancias GBA, cada una con mando, juego y save.
- GB/GBC mediante mGBA.
- Link cable y Wireless Adapter emulados.
- Parches IPS/UPS/BPS aplicados en la consola.
- Página local desde teléfono para administrar juegos, covers y saves.
- 60 FPS con hasta cuatro jugadores.

La documentación distingue las pruebas en RPCS3 y hardware. El README indica PS3HEN 3.5.0 entre los entornos probados, pero el documento de Wireless Adapter especifica que sus pruebas físicas de trades se hicieron en CFW; deja HEN y Emerald como no probados para esa función. No debemos extrapolar la validación de cada subsistema a HEN.

#### Arquitectura comprobada en su código

- mGBA se compila como `libmgba.a` para PPU con CMake y `ppu-gcc`.
- Frontend nativo PSL1GHT, enlazado contra la biblioteca.
- mGBA se incorpora como submódulo; los cambios específicos están en parches separados.
- JIT propio que traduce ARM/Thumb de GBA a PowerPC64 en el PPE.
- Renderer de vídeo mGBA ejecutado en SPU mediante un flujo de eventos de vídeo (registros, paleta, OAM, VRAM y scanlines) enviado por un ring buffer y DMA.
- Threads separados para las instancias de emulación.
- El sonido se calcula para la instancia audible; las demás omiten la generación de muestras mediante un parche específico, manteniendo la evolución del estado de audio.

#### Componentes de mayor valor para nosotros

1. **JIT ARM/Thumb→PPC64.** Potencialmente el mayor salto de rendimiento para el core GBA. No es un JIT genérico ni un parche trivial: está acoplado al ABI ELFv1/PPU, registros preservados, TOC, ciclos, waitstates, DMA, memoria y código automodificable. El proyecto incluye comparación diferencial contra el intérprete. Reutilizar el diseño, los tests y eventualmente el código bajo MPL-2.0, con revisión por archivo y validación de ABI.
2. **Renderer SPU.** Muy relevante para nuestro cuello de botella. En vez de expandir por CPU cada píxel GBA a una salida HD, mGBA emite cambios de estado de vídeo y el SPU dibuja scanlines, que vuelven por DMA al framebuffer. Incluye timeout, fallback PPU y modo de comparación PPU/SPU. Es una línea posterior, no el siguiente paso inmediato.
3. **Instrumentación.** Sus logs separan coste de emulación, render, waits, audio, JIT y SPU. Su metodología de benchmarks repetibles es mejor que optimizar a ciegas.
4. **Parches mGBA.** DMA fast path, sincronización de reloj, máscaras de registros, ROM compartida y omisión de muestras. Deben auditarse uno por uno contra nuestro pin de mGBA; no aplicar en bloque.
5. **Frontend y biblioteca.** Gestión de juegos/saves, menú, input, directorio de ROMs y controles de ciclo de vida son referencias útiles, pero no prioritarias mientras no tengamos presentación estable.

Fuentes técnicas: README, CONTRIBUTING.md, Makefile, docs/jit.md, docs/performance-plan.md, docs/ps3-homebrew-notes.md, source/spu_render.c, spu/render.c, include/spu_render.h y patches/mgba/.

### B. Experimento de Reddit — evidencia incompleta

Post: https://www.reddit.com/r/ps3homebrew/comments/1xja0ic/experiment_mgba_port_for_ps3/  
Fecha: 2026-10-30.

El autor afirma que consiguió un port funcional y que, tras varias iteraciones, alcanzó 60 FPS estables a 1080p. También declara explícitamente que no planea mantenerlo ni upstreamarlo. Los enlaces publicados son un ZIP de fuentes/diff en MediaFire y un PKG.

Estado: **no auditado de forma reproducible en este corte**. No se ha verificado el hash, el contenido completo, la revisión base de mGBA, el toolchain, las licencias de cada cambio ni que el PKG corresponda exactamente al diff. No instalarlo en la consola principal ni copiar parches desde él sin inspección estática y comparación contra una revisión concreta.

Valor potencial:
- Comparar su ruta de presentación, sincronización, escalado y mediciones de FPS con nuestro diagnóstico.
- Extraer ideas de optimización que no estén ya en ps3gba.
- Contrastar si usa PPU, SPU o RSX para cada etapa.

No debe ser una dependencia del proyecto hasta que se audite.

### C. pGBA / pEMU PS3 — alternativa de frontend y benchmark

Se encontró un paquete pGBA vPS3 dentro de pEMU PS3, publicado por theheroGAC el 2026-11-02. pGBA, en su proyecto original Cpasjuste/pemu, es un frontend multiplataforma basado en mGBA y pensado para facilitar actualizaciones del core sin modificarlo, con escalado por hardware, save states y filtros.

No se encontró durante esta auditoría una fuente PS3 específica que permita confirmar si el port vPS3 usa exactamente ese mismo backend, qué revisión de mGBA integra, ni si usa RSX directamente o una capa diferente. El paquete es una opción para prueba comparativa de compatibilidad, interfaz y rendimiento, pero no se debe asumir que su código PS3 está disponible ni que es más rápido.

Fuente de paquete: https://store.brewology.com/ahomebrew.php?brewid=369  
Fuente upstream pEMU: https://github.com/rdo93/pemu  
Referencia de pGBA: https://github.com/Cpasjuste/pemu/tree/master/src/cores/pgba

### D. rsxkit — candidato inmediato para presentación

Repositorio: https://github.com/ricowp81/rsxkit  
Licencia: MIT. Release v0.1.0, con biblioteca, headers y PKG demo.

La biblioteca ofrece:
- Inicialización RSX y vídeo.
- Doble buffer y flip sincronizado con VSYNC.
- Subida de framebuffer CPU en RGB565, XRGB1555, RGBA5551 y formatos de 32 bits.
- Escalado fit, integer y stretch.
- Filtro nearest o linear.
- Render targets, dibujo 2D/3D, texto y postprocesado.
- Esperas con timeout y hook de diagnóstico.

La API documentada muestra una ruta directa para subir una imagen GBA RGB565 de 240×160 y escalarla a pantalla. Esto coincide con la necesidad inmediata de nuestro frontend y evita seguir manteniendo a mano una ruta RSX cruda sin haber validado todavía el scanout visible.

**Recomendación:** hacer primero una prueba aislada con el demo/ejemplo de rsxkit y una segunda prueba con un patrón RGB565 de 240×160. Si la imagen se ve en nuestra PS3 HEN, adaptar el backend de presentación del proyecto para usar rsxkit. No integrar todavía los shaders de postprocesado ni los render targets avanzados.

Riesgos:
- API v0.1.0: fijar tag/commit, no seguir main sin control.
- El build completo documenta dependencia de `cgcomp`/Cg Toolkit para shaders precompilados. Determinar si la ruta mínima de framebuffer 2D necesita todos esos artefactos o si podemos compilar solo los módulos necesarios.
- La compatibilidad con nuestra revisión de PSL1GHT y el modo de vídeo debe validarse en PS3 HEN física.
- La librería declara funcionar en hardware real, pero eso no sustituye nuestra prueba en la Super Slim objetivo.

### E. spukit y Salsa64 — infraestructura Cell reutilizable

`spukit`: https://github.com/ricowp81/spukit  
Licencia MIT. Cola de trabajos para SPE persistentes, descriptores de 128 bytes, mailbox doorbell, DMA y espera/consulta de resultados. Está pensado para trabajos grandes (frame completo, buffer de audio, filtro), no mensajes finos.

`Salsa64`: https://github.com/ricowp81/Salsa64  
Emulador N64 para PS3 HEN/CFW. Su arquitectura demuestra PPE recompiler + SPEs + RSX en hardware real. El proyecto completo es GPL-2.0-or-later; no copiar código del emulador completo al proyecto sin aceptar y documentar sus obligaciones de licencia. Las bibliotecas separadas rsxkit y spukit son MIT y deben tratarse por sus propias licencias.

Valor para mGBA:
- spukit puede simplificar el ciclo de vida y la cola de trabajos SPE cuando llegue el momento de offload.
- Salsa64 documenta problemas reales de RSX, buffers, alineación, sincronización, depth test, comandos y audio que son útiles como conocimiento técnico.
- No es necesario adoptar el framework completo ni copiar su renderer N64.

## 3. Diagnóstico de nuestro estado frente a esas opciones

Nuestro repositorio: https://github.com/Yankeeweb/mGBA-to-PS3

Hechos ya confirmados en nuestra PS3 Super Slim con HEN:
- mGBA se compila como biblioteca estática PPU.
- El frontend PPU enlaza con el core.
- La ROM se abre, valida y carga desde el HDD.
- `core->runFrame()` ejecutó un frame y `getPixels()` devolvió framebuffer válido 240×160.
- Se ha implementado input y salida Start+Select.
- El renderer CPU optimizado redujo considerablemente el tiempo frente al blit inicial.
- La instrumentación posterior mostró `DRAW_AVG_US` alrededor de 5.15 ms, `CORE_AVG_US` variable y pérdidas de plazo en ventanas exigentes.
- La prueba RSX V1/V2 dio pantalla negra. V3 registró `COLOR_PATTERN_PRESENTED` y telemetría HDMI, pero el registro por sí solo no equivale a confirmación visual del patrón.

Lo que todavía no está demostrado en nuestro proyecto:
- Presentación visible y estable del framebuffer mGBA por RSX.
- 59.7 FPS sostenidos y 100% de velocidad de emulación.
- Audio funcional, sincronización A/V y persistencia de SRAM/Flash/EEPROM.
- JIT, renderer SPU y link cable.
- Compatibilidad de funciones avanzadas de ps3gba en nuestro HEN.

### El error de estrategia que debemos corregir

Hemos invertido esfuerzo en desarrollar un renderer CPU y en diagnosticar RSX antes de convertir el conocimiento de ps3gba y rsxkit en un plan de integración comparativo. Eso no invalida las pruebas que ya hicimos: ahora tenemos una baseline real en HEN y mediciones propias. Pero sí significa que debimos estudiar desde el principio:
- El renderer SPU ya implementado en ps3gba.
- La capa rsxkit ya funcional en hardware.
- Las notas de sincronización/RSX de Salsa64.
- El JIT con self-check y las pruebas diferenciales.

A partir de ahora, cada optimización debe responder a una comparación A/B y a un subsistema bien delimitado.

## 4. Matriz de aprovechamiento

| Área | Referencia | Acción recomendada | Prioridad |
|---|---|---|---|
| Core GBA | mGBA upstream + ps3gba | Mantener nuestro pin; comparar parches por separado | Alta |
| Salida RSX 2D | rsxkit | Probar demo y framebuffer RGB565 en HEN | Inmediata |
| Timing/VSYNC | rsxkit + notas Salsa64 | Adoptar un solo mecanismo de pacing; medir wait y flip | Alta |
| Render de vídeo | ps3gba SPU renderer | Estudiar e implementar tras RSX visible | Alta, fase posterior |
| JIT ARM/Thumb | ps3gba | Reutilización selectiva con self-check contra intérprete | Alta, después de baseline |
| Audio | ps3gba + upstream mGBA | Revisar ruta y parámetros de salida; no omitir muestras para el único juego audible | Media |
| Input | ps3gba / nuestro frontend | Ya tenemos mapping básico; comparar remapeo y hotkeys | Baja |
| Guardados | mGBA + ps3gba | Reutilizar APIs nativas y estudiar gestión de múltiples saves | Media |
| Link cable/RFU | ps3gba | Solo si se decide ampliar alcance; no afecta al primer emulador individual | Baja |
| UI / biblioteca | ps3gba | Referencia funcional, no bloquear el hito visual | Baja |
| Offload genérico SPE | spukit | Evaluar junto al renderer SPU, no antes | Posterior |
| Port experimental Reddit | diff/PKG | Auditoría forense antes de usar cualquier código | Exploratoria |
| pGBA pEMU | paquete PS3 | Benchmark funcional; pedir/ubicar source exacto antes de integrar | Exploratoria |

## 5. Orden de trabajo revisado

### P0 — Cerrar auditoría y reproducibilidad
- Guardar esta matriz como índice maestro.
- Fijar hashes/commits de ps3gba, rsxkit, spukit y mGBA.
- Registrar licencias y procedencia por componente.
- Mantener las referencias externas separadas del código de producción.

### P1 — RSX visible con rsxkit
1. Fijar rsxkit v0.1.0 o un commit auditado.
2. Construir su demo y probarlo en la misma PS3 HEN.
3. Confirmar visualmente el patrón, el cierre limpio y la estabilidad.
4. Crear un test mínimo que suba 240×160 RGB565 y escale nearest a 1080p.
5. Comparar contra el renderer CPU actual, sin borrar la baseline.

### P2 — Integrar mGBA con el backend RSX
- Entregar el framebuffer del core directamente al módulo de presentación.
- Evitar conversiones intermedias innecesarias.
- Medir tiempo de subida, render RSX, espera de flip y tiempo de core por separado.
- Mantener fallback CPU mientras se valida.

### P3 — Optimizar el core con evidencia
- Repetir pruebas con Final Fantasy Tactics y una ROM homebrew de carga controlada.
- Separar ciclos emulados, tiempo de pared y FPS presentados.
- Auditar los parches ps3gba uno por uno.
- Si el core PPU sigue excediendo presupuesto, preparar una rama experimental de JIT con intérprete como oráculo.

### P4 — Renderer SPU
- Reproducir primero el protocolo PPU↔SPU en harness host.
- Portar el video logger y el ring buffer.
- Medir bytes/frame, tiempo de DMA, tiempo de dibujo SPU y espera del PPU.
- Mantener modo PPU/SPU compare y fallback si SPU falla.

### P5 — Audio y guardados
- Implementar salida de audio con buffering y reloj estable.
- Validar SRAM, Flash y EEPROM tras cerrar/reabrir la aplicación.
- No tomar como válido un save solo porque el archivo existe: probar round-trip de datos.

### P6 — Funciones avanzadas
- GB/GBC, link cable, Wireless Adapter, multi-instancia, patching IPS/UPS/BPS y frontend ampliado.

## 6. Licencias y límites de reutilización

- mGBA: MPL-2.0.
- ps3gba: MPL-2.0. Sus modificaciones a mGBA y sus archivos propios deben revisarse según el alcance MPL y los avisos originales.
- rsxkit: MIT; conservar copyright, licencia y avisos.
- spukit: MIT; conservar copyright, licencia y avisos.
- Salsa64 completo: GPL-2.0-or-later; no mezclar su código principal sin decidir explícitamente cómo cumplir la licencia.
- Experimento Reddit: licencia/procedencia no confirmadas; no copiar hasta auditar archivos, autoría y términos.

No asumir que una licencia de repositorio cubre automáticamente cualquier archivo de terceros. Mantener un inventario de archivos copiados, modificados y enlazados.

## 7. Fuentes consultadas

- https://github.com/Khoxle21/ps3gba
- https://github.com/ricowp81/rsxkit
- https://github.com/ricowp81/spukit
- https://github.com/ricowp81/Salsa64
- https://github.com/mgba-emu/mgba
- https://github.com/Cpasjuste/pemu/tree/master/src/cores/pgba
- https://github.com/rdo93/pemu
- https://www.reddit.com/r/ps3homebrew/comments/1xja0ic/experiment_mgba_port_for_ps3/
- https://store.brewology.com/ahomebrew.php?brewid=369

---
**Regla de proyecto:** ningún componente se considera aprovechado por aparecer en una auditoría o compilar en CI. Para integrarlo se exige licencia revisada, commit fijado, build reproducible, prueba física en PS3 HEN y comparación con la baseline anterior.
