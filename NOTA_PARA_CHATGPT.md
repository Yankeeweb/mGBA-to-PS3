# Traspaso: rama experiment/rsx-transfer-scale-ab

Repo: Yankeeweb/mGBA-to-PS3. Base: e49be8e2bfb283a054adca0b979d4057d765fdb9
(experiment/audio-resampler-ab-2026-12-23). La rama NO está subida a GitHub:
el cambio está en el archivo 0001-*.patch. No tocar main.

## Aplicar
    git fetch origin
    git switch -c experiment/rsx-transfer-scale-ab e49be8e
    git am 0001-*.patch

## Qué cambia (solo tests/mgba-first-image/source/main.c)
- A (sin macro): dibujo por CPU como e49be8e.
- B (-DMGBA_RSX_SCALE): escalado entero nearest con rsxSetTransferScaleSurface,
  desde una copia RGB565 en memoria RSX por cada back buffer.
- Ambas: código de juego y contadores de audio por ventana. Resampler BASELINE.
- A: MGBA00012, /dev_hdd0/tmp/mgba_ps3_video_cpu_test.txt
- B: MGBA00013, /dev_hdd0/tmp/mgba_ps3_video_gpu_test.txt

## Estado
- Compilado y empaquetado fuera de CI (ps3dev nightly-2026-12-18, PSL1GHT 89e42a7,
  mGBA 52de910, core con -O3). NO probado en consola.
- El workflow no se actualizó: hay que hacer que compile las dos variantes.

## Contexto medido (BASELINE en la PS3 real)
- DRAW ~5,08 ms; CORE 6,4-11,7 ms; las ventanas lentas tienen 16,6-17 ms ocupados.
- ROM de prueba: FFTA europea (AFXP).

## Pendiente, en pruebas separadas
1. idleOptimization=detect.  2. Control de tasa de audio.  3. Guardado de partidas.
