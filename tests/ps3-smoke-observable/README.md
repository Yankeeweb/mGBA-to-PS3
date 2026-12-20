# Smoke test PPU observable

Complementa, pero no reemplaza, `tests/ps3-smoke`. La prueba original sigue siendo la baseline sin servicios. Esta variante añade una única operación: escribir un registro corto mediante la API LV2 `sysFs`.

## Comportamiento

- Entra en `main`.
- Abre o crea `/dev_hdd0/tmp/mgba_ps3_observable_smoke.txt`.
- Escribe las marcas `MAIN_REACHED` y `SYSFS_WRITE_OK`.
- Cierra el archivo y retorna.

No inicializa RSX, audio, mandos, red, sysutil, mGBA ni SPU. No crea directorios ni modifica archivos de configuración. Usa un APPID distinto (`MGBA00002`) para no colisionar con el paquete baseline.

## Interpretación

Si el archivo aparece y contiene ambas marcas, hay evidencia de que el proceso llegó a `main`, pudo abrir/escribir/cerrar mediante sysFs y completó esa ruta. Si no aparece, el resultado es inconcluso: puede haber fallado el arranque, el acceso a la ruta o la escritura.

La ruta está en el directorio temporal de HDD; no debe tratarse como almacenamiento permanente de datos de usuario. Copiar el archivo a USB/PC antes de limpiar temporales. Esta prueba no verifica persistencia tras reinicio.

## Compilación

```sh
make -C tests/ps3-smoke-observable
make -C tests/ps3-smoke-observable pkg
```

La CI publica ELF, SELF, PKG y logs. Compilar no demuestra que el PKG sea instalable ni que el código se haya ejecutado. No instalarlo hasta completar la inspección PkgLens descrita en `testing/ps3hen-validation-plan.md`.
