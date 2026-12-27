# Hoja de ruta

## Fase 0 — Auditoría y trazabilidad
- [x] Crear repositorio y documentar objetivo.
- [x] Identificar mGBA upstream, PSL1GHT y proyectos de referencia.
- [x] Registrar diferencias entre artefactos CI y ejecución en consola.
- [x] Auditar dependencias, licencias y scripts de compilación.

## Fase 1 — Base PPU reproducible
- [x] Compilar ELF PPU, SELF y PKG mediante CI.
- [x] Ejecutar el frontend enlazado con mGBA en PS3 Super Slim/HEN.
- [x] Construir mGBA como biblioteca estática PPU.
- [x] Cargar una ROM GBA y ejecutar el core en consola real.

## Fase 2 — Emulación visible e interacción
- [x] Cargar ROM desde almacenamiento PS3.
- [x] Ejecutar fotogramas del core y obtener framebuffer 240×160.
- [x] Presentar imagen visible mediante RSX/GPU con escalado.
- [x] Integrar entrada DualShock 3.
- [x] Integrar salida de audio PS3 y obtener sonido audible.
- [x] Probar guardado de suspensión nativo de FFTA dentro del propio juego.
- [ ] Confirmar velocidad GBA completa y sostenida en juego real.
- [ ] Ajustar sincronización de audio sin afectar velocidad ni introducir cortes.
- [ ] Validar salida Start + Select en sesión prolongada.

## Fase 3 — Frontend y compatibilidad de ROMs
- [x] Selector V1 escanea ROMs y carga Pokémon Esmeralda.
- [ ] Auditar el recorrido completo del texto: bytes del nombre de archivo, conversión de codificación, almacenamiento, fuente, glifos y medición.
- [ ] Leer y contrastar con el código la auditoría PDF de fuentes/texto.
- [ ] Corregir preservación de acentos, eñe y caracteres de nombres de ROM.
- [ ] Añadir/verificar cobertura de glifos japoneses.
- [ ] Reducir/ajustar tamaño de fuente y evitar recortes de nombres largos.
- [ ] Mantener selección desde HDD (`/dev_hdd0/ROMS`) y USB.
- [ ] Probar un conjunto de nombres Unicode y documentar el resultado en PS3 real.

## Fase 4 — Rendimiento y funciones avanzadas
- [ ] Perfilar el core y localizar el cuello de botella de velocidad real.
- [ ] Evaluar JIT PPC mediante pruebas diferenciales.
- [ ] Evaluar renderer SPU y composición RSX solo con perfiles comparables.
- [ ] Investigar Link cable y Wireless Adapter por separado.
- [ ] Evaluar bezel fijo y RetroAchievements tras estabilizar velocidad y frontend.
- [ ] Investigar RTC y conectividad GTS/servicios compatibles como líneas separadas.

## Guardados
- [x] Guardado nativo de FFTA probado dentro del juego; el usuario confirma que está resuelto.
- [x] Registrar pruebas técnicas antiguas de persistencia como evidencia histórica, no como bloqueos actuales.
- No implementar save states ni cheats.

## Criterio de salida

Una fase no se considera terminada por compilar solamente. Debe incluir commit/versión, configuración, pasos reproducibles y resultado observado en PS3 física cuando corresponda. Los FPS de presentación no sustituyen una medición de velocidad real del core.
