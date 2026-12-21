# RSX V3 — resultado de prueba física (log del usuario)

Fecha del registro: 2026-12-21. Hardware del proyecto: PS3 Super Slim, firmware 4.93, HEN 3.6.0.

## Log recibido

```text
MGBA-PS3-RSX-SMOKE-V3
STAGE=MAIN_REACHED
STAGE=RSX_INIT_OK
VIDEO_DEVICE_COUNT=1
VIDEO_PORT_TYPE=1
VIDEO_DEVICE_STATE=1
VIDEO_DEVICE_COLOR_SPACE=3
VIDEO_AVAILABLE_MODE_COUNT=13
VIDEO_STATE_RAW=0
VIDEO_COLOR_SPACE_RAW=1
VIDEO_RESOLUTION_ID=1
VIDEO_SCAN_MODE=1
VIDEO_ASPECT=2
VIDEO_REFRESH_RATES=1
VIDEO_CURRENT_MODE_AVAILABLE=1
STAGE=RSX_IDLE_OK
VIDEO_STATE_AFTER_CONFIG=0
VIDEO_CONFIG_RESOLUTION=1
VIDEO_CONFIG_FORMAT=0
VIDEO_CONFIG_PITCH=7680
STAGE=VIDEO_CONFIGURED
DISPLAY_WIDTH=1920
DISPLAY_HEIGHT=1080
DISPLAY_PITCH=7680
STAGE=DISPLAY_BUFFERS_OK
STAGE=FIRST_FLIP_SUBMITTED
STAGE=FLIP_STATUS_IDLE
STAGE=COLOR_PATTERN_PRESENTED
```

## Interpretación técnica

- `VIDEO_DEVICE_COUNT=1`: el sistema enumera un dispositivo de salida.
- `VIDEO_PORT_TYPE=1`: coincide con `VIDEO_PORT_HDMI` en el `video.h` del PSL1GHT fijado por CI.
- `VIDEO_DEVICE_STATE=1`: el campo de estado del dispositivo vale 1 (el encabezado define este campo como byte, pero no documenta aquí sus valores semánticos).
- `VIDEO_DEVICE_COLOR_SPACE=3`: máscara compatible con RGB (0x01) | YUV (0x02) en los defines del SDK.
- `VIDEO_STATE_RAW=0` y `VIDEO_STATE_AFTER_CONFIG=0`: coincide con la condición que acepta el sample upstream `videoTest`. No se debe cambiar esa condición basándose solo en el nombre `VIDEO_STATE_DISABLED`, porque el propio sample tiene un comentario contradictorio (“Make sure display is enabled”) seguido de la comprobación `state.state != 0`.
- Resolución 1 = 1080p mode ID, 1920×1080 según `videoGetResolution`; scan mode 1 = progressive; aspect 2 = 16:9; refresh flags 1 = 59.94 Hz.
- `VIDEO_CURRENT_MODE_AVAILABLE=1`: la API informa disponibilidad del modo seleccionado.
- `VIDEO_CONFIG_FORMAT=0`: XRGB, como solicita el código.
- Pitch 7680 = 1920 × 4 bytes, correcto y alineado a 64 bytes.
- Dos buffers fueron asignados/registrados; el primer flip se envió y el estado de flip volvió a idle. La ejecución alcanzó `COLOR_PATTERN_PRESENTED`.

## Qué queda demostrado y qué no

**Demostrado:** RSX init, detección de salida HDMI, modo 1080p progresivo disponible, configuración XRGB, pitch coherente, buffers registrados y primera operación flip completada sin timeout.

**No demostrado por este log:** que el patrón haya sido visible en el monitor/TV. `gcmGetFlipStatus()==0` indica que la operación de flip terminó/está idle; no es un sensor de imagen HDMI. La marca `COLOR_PATTERN_PRESENTED` es emitida por el propio programa tras completar esa secuencia.

El log termina inmediatamente después de `COLOR_PATTERN_PRESENTED`; no incluye `EXIT_REQUESTED` ni `RSX_FINISH_OK`. No sabemos si se capturó mientras la aplicación seguía abierta o si fue cerrada/interrumpida.

## Próxima observación requerida

Confirmar si durante esta ejecución se vieron las ocho barras verticales y las franjas de calibración blanco/negro en pantalla. Si la imagen no apareció, mantener el modo 1080p por ahora: la telemetría dice que está disponible y la configuración fue aceptada. La siguiente prueba debe comparar el patrón físico y el cierre de la app, no cambiar al azar resolución, pitch o formato.

## Referencia de SDK

El análisis se contrastó con:
- `ppu/include/sysutil/video.h` en PSL1GHT commit `89e42a743c40e42d0aa236f50445901b38e8d52d`.
- `samples/graphics/videoTest/source/rsxutil.c` en el mismo commit.
