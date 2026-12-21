# RSX V3: diagnóstico tras dos pantallas negras

**Fecha:** 2026-12-21
**Estado:** código enviado a main; CI en curso al momento de esta nota. No instalar el PKG hasta verificar build y artefacto.

## Resultado físico V2

El usuario confirmó que V2 también mostró pantalla negra. Su log llegó a RSX_INIT_OK, RSX_IDLE_OK, VIDEO_CONFIGURED, DISPLAY_BUFFERS_OK, FIRST_FLIP_DONE, COLOR_PATTERN_PRESENTED y RSX_FINISH_OK. Esto demuestra ejecución del flujo de llamadas, no imagen visible por HDMI.

## Hallazgo sobre el estado de vídeo

El header PSL1GHT ppu/include/sysutil/video.h define VIDEO_STATE_DISABLED=0 y VIDEO_STATE_ENABLED=1. Sin embargo, el comentario y la condición del ejemplo oficial samples/graphics/videoTest/source/rsxutil.c son contradictorios: el comentario dice “Make sure display is enabled”, pero el código aborta cuando state.state != 0. V2 heredó esa condición y no registró el valor bruto. No hay evidencia suficiente para decidir si el header enum o el ejemplo está equivocado en hardware real. V3 registra VIDEO_STATE_RAW y VIDEO_STATE_AFTER_CONFIG, además del estado del dispositivo.

## Cambios de V3

- Registra número de dispositivos y, cuando existe dispositivo 0, portType, state, colorSpace y availableModeCount.
- Registra el estado bruto de videoGetState, colorSpace, resolution ID, scanMode, aspect y refreshRates.
- Registra videoGetResolutionAvailability para el modo actual.
- Registra los campos devueltos por videoGetConfiguration después de configurar.
- Adopta el primer flip del ejemplo videoTest: buffer 1 primero; gcmSetFlip, rsxFlushBuffer y espera del estado de flip antes de aceptar COLOR_PATTERN_PRESENTED.
- Añade timeout a la espera de flip.
- Corrige el terminador de línea del mensaje RSX_FINISH_OK, que en V2 estaba escrito como barra invertida+n literal.

## Límites

V3 es una prueba diagnóstica, no una solución demostrada. No cambia el modo de resolución, no incorpora shaders ni render targets 3D, y no integra mGBA. La salida solo se acepta cuando el usuario ve las barras por HDMI. Si V3 vuelve a quedar negra, el siguiente paso no será seguir variando parámetros al azar: se debe ejecutar una muestra upstream videoTest construida lo más literalmente posible y comparar su comportamiento, o revisar el estado/puerto reportado.

## Fuentes

- PSL1GHT video.h: https://github.com/ps3dev/PSL1GHT/blob/master/ppu/include/sysutil/video.h
- PSL1GHT videoTest main.c: https://github.com/ps3dev/PSL1GHT/blob/master/samples/graphics/videoTest/source/main.c
- PSL1GHT videoTest rsxutil.c: https://github.com/ps3dev/PSL1GHT/blob/master/samples/graphics/videoTest/source/rsxutil.c
- PSL1GHT rsx.h display-management guide: https://github.com/ps3dev/PSL1GHT/blob/master/ppu/include/rsx/rsx.h