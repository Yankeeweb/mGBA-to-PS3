# Validación física: primer fotograma mGBA en PS3

**Fecha del reporte:** 2026-12-21  
**Plataforma:** PS3 Super Slim, firmware 4.93, HEN 3.6.0  
**Frontend:** `MGBA-PS3-FIRST-FRAME`  
**Commit del frontend/build:** `f855f7a201ae1f3aeabe1deaa2df34a9feb46441`  
**Workflow:** [mGBA PPU first frame test — run 50801962308](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/50801962308)  
**mGBA:** `52de910807c0178d6cfb088aa350952569e8f08f`  
**ROM:** `/dev_hdd0/ROMS/mgba_test.gba` (hash no registrado en este reporte).

## Log reportado desde la consola

```text
MGBA-PS3-FIRST-FRAME
STAGE=MAIN_REACHED
STAGE=CORE_INIT_OK
STAGE=ROM_OPEN_OK
STAGE=ROM_VALID
STAGE=ROM_LOAD_OK
STAGE=VIDEO_BUFFER_SET
STAGE=CORE_RESET_OK
STAGE=RUN_FRAME_RETURNED
STAGE=FRAMEBUFFER_OK
FRAME_COUNTER=1
FRAMEBUFFER_STRIDE=240
FRAMEBUFFER_FNV1A=7E883F35
STAGE=FRAME_CHECKSUM_OK
STAGE=ROM_UNLOAD_OK
STAGE=CORE_DEINIT_OK
```

## Interpretación

| Evidencia | Conclusión |
|---|---|
| `CORE_INIT_OK` | `mCore` GBA inicializó en PPU. |
| `ROM_OPEN_OK` + `ROM_VALID` + `ROM_LOAD_OK` | VFS FD abrió, reconoció y cargó la ROM. |
| `CORE_RESET_OK` | El reset posterior a la carga terminó. |
| `RUN_FRAME_RETURNED` | La llamada a `core->runFrame()` retornó. |
| `FRAMEBUFFER_OK` | `core->getPixels()` devolvió puntero válido y stride suficiente. |
| `FRAME_COUNTER=1` | El core reportó un fotograma completado. |
| `FRAMEBUFFER_STRIDE=240` | El stride informado equivale a 240 píxeles por fila. |
| `FRAMEBUFFER_FNV1A=7E883F35` | Se calculó el checksum FNV-1a sobre el framebuffer leído. |
| `ROM_UNLOAD_OK` + `CORE_DEINIT_OK` | Descarga y cierre del core completaron. |

## Resultado

**PASS — ejecución de un fotograma y lectura del framebuffer en PS3 física.**

Esta prueba no presenta la imagen por HDMI/RSX. El checksum por sí solo tampoco demuestra que la imagen sea visualmente correcta: para eso se necesita una prueba de presentación y, preferentemente, comparación de píxeles conocidos o captura visual. No se han validado todavía bucle continuo, sincronización, controles, audio, guardados, rendimiento ni compatibilidad general de juegos.

## Próximo paso

Crear una prueba RSX independiente que inicialice la salida de vídeo, limpie la pantalla y presente un patrón de color/quad. Una vez validado el camino RSX en la consola, conectar el framebuffer de mGBA (240×160) al blit 2D, empezando con nearest-neighbor y una proporción 3:2 sin interpolación.
