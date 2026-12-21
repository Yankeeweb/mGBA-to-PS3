# Auditoría de presentación de vídeo RSX para mGBA-to-PS3

**Fecha:** 2026-12-21  
**Objetivo:** elegir un camino de bajo riesgo para presentar el framebuffer GBA 240×160 generado por mGBA en PS3HEN.

## Estado de partida confirmado

El core GBA ejecutó un fotograma en la PS3 física y `getPixels()` devolvió un framebuffer válido con stride 240. El renderer actual es software en CPU. La salida HDMI/RSX aún no está validada.

## Evidencia de hardware: primera prueba RSX

El primer PKG produjo este registro:

```text
STAGE=RSX_INIT_OK
STAGE=VIDEO_CONFIGURED
STAGE=DISPLAY_BUFFERS_OK
DISPLAY_SIZE=1920x1080
DISPLAY_PITCH=8192
STAGE=FIRST_FLIP_DONE
STAGE=COLOR_PATTERN_PRESENTED
STAGE=EXIT_REQUESTED
STAGE=RSX_FINISH_OK
```

El usuario confirmó que la pantalla permaneció negra desde el inicio y que la consola quedó bloqueada hasta reiniciarla. Por tanto, el log prueba que el flujo llegó a esas llamadas y que escribió sus marcas, pero **no prueba scanout visible ni una salida RSX funcional**. La etapa se mantiene fallida/no aceptada.

## Auditoría comparativa del código

Se comparó el test propio con los ejemplos upstream del repositorio [ps3dev/PSL1GHT](https://github.com/ps3dev/PSL1GHT), en particular:

- `samples/graphics/videoTest/source/main.c`
- `samples/graphics/videoTest/source/rsxutil.c`
- `samples/graphics/rsxtest/source/rsxutil.cpp`

Diferencias relevantes detectadas y corregidas en V2:

1. **Espera de RSX antes de videoConfigure.** El ejemplo `videoTest` invoca una espera de idle basada en labels antes de cambiar la configuración de vídeo. V1 no lo hacía. V2 añade la secuencia de labels y un timeout.
2. **Pitch.** V1 reutilizaba el pitch leído de la configuración actual, que en la PS3 del usuario fue 8192. El ejemplo upstream configura XRGB con `resolution.width * sizeof(u32)`. Para 1920 píxeles esto da 7680 bytes. V2 adopta el pitch empaquetado y comprueba alineación a 64 bytes.
3. **Estado de salida.** V2 comprueba que `videoState.state == 0` antes de configurar y verifica el formato/pitch después de `videoConfigure`.
4. **Resultados y liberación.** V2 comprueba los resultados de `rsxAddressToOffset`, `gcmSetDisplayBuffer` y `gcmSetFlip`; libera buffers RSX antes de `rsxFinish`.

Estas diferencias son hipótesis técnicas para una segunda prueba, no una explicación causal demostrada del bloqueo. El pitch anterior de 8192 era un valor válido/alineado en términos de tamaño, pero no coincide con la configuración compacta utilizada por el ejemplo upstream.

## V2: estado

Código corregido en `tests/rsx-smoke/source/main.c`. La compilación CI y la inspección del nuevo PKG todavía deben completarse. No instalar V2 hasta que el workflow pase y se compruebe el artefacto.

La aprobación final requiere dos evidencias independientes:
- log de V2 con las etapas de configuración, buffer y flip;
- confirmación visual del usuario de que las barras aparecen por HDMI y de que Cross devuelve al XMB sin bloquear la consola.

## Camino posterior

No integrar todavía el framebuffer de mGBA. Una vez validado un patrón visible:
1. probar un blit 2D independiente;
2. subir el framebuffer de mGBA y escalar 240×160 con nearest-neighbor;
3. ejecutar frames sostenidos;
4. integrar entrada, audio y persistencia.

## Referencias primarias

- [PSL1GHT upstream](https://github.com/ps3dev/PSL1GHT)
- [PSL1GHT videoTest main.c](https://github.com/ps3dev/PSL1GHT/blob/master/samples/graphics/videoTest/source/main.c)
- [PSL1GHT videoTest rsxutil.c](https://github.com/ps3dev/PSL1GHT/blob/master/samples/graphics/videoTest/source/rsxutil.c)
- [PSL1GHT rsxtest rsxutil.cpp](https://github.com/ps3dev/PSL1GHT/blob/master/samples/graphics/rsxtest/source/rsxutil.cpp)
- [rsxkit](https://github.com/ricowp81/rsxkit), candidato 2D a evaluar después del smoke test.
