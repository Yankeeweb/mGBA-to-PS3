# Traspaso v2: escalado por GPU sobre AUDIO-FAST

Reemplaza la nota anterior y las variantes MGBA00012/13 (usaban BASELINE).
Base e49be8e + gpu_scale_fast.patch (2 commits). Sin subir a GitHub, sin tocar main.

    git switch -c experiment/rsx-transfer-scale-ab e49be8e
    git am gpu_scale_fast.patch

- Compilar con -DMGBA_AUDIO_FAST -DMGBA_RSX_SCALE. MGBA00014.
- TXT: /dev_hdd0/tmp/mgba_ps3_fast_gpu_test.txt
- Fuente R5G6B5 (pitch 480), destino X8R8G8B8 (pitch 7680), nearest x6.
- Contadores: PERF_COPY, PERF_RSX_SUBMIT, PERF_DRAW, PERF_WAIT_FLIP, PERF_CORE, audio.
- PERF_RSX_SUBMIT no es el tiempo que tarda la GPU en escalar.
- Compilado, NO probado en consola. Workflow sin actualizar.
- Detección del bucle de espera: fuera de esta prueba.
