# Plan de validación con PS3HEN como único entorno disponible

**Fecha:** 2026-12-20  
**Objetivo:** conseguir el primer arranque verificable de un smoke test en una PS3 real, sin depender de RPCS3.

## Entorno confirmado

- Consola objetivo: PS3 Super Slim con HEN.
- No hay RPCS3 disponible como entorno de prueba.
- El PC Windows se utiliza para descargar e inspeccionar los artefactos y preparar el medio de instalación.
- No asumir una versión concreta de HEN ni del firmware hasta registrarla antes de la prueba.

## Dos niveles de smoke test

### Baseline original — `tests/ps3-smoke`

Solo modifica un marcador global y retorna desde `main`. No inicializa servicios. Sirve para aislar compilación, enlace y generación de contenedores.

### Variante observable — `tests/ps3-smoke-observable`

Usa únicamente las funciones LV2 `sysFsOpen`, `sysFsWrite` y `sysFsClose`, declaradas en `ppu/include/lv2/sysfs.h` de PSL1GHT commit `89e42a743c40e42d0aa236f50445901b38e8d52d`. Intenta crear/escribir:

```
/dev_hdd0/tmp/mgba_ps3_observable_smoke.txt
```

El contenido esperado incluye `MAIN_REACHED` y `SYSFS_WRITE_OK`. No inicializa RSX, audio, mandos, red, sysutil, mGBA ni SPU. No crea directorios ni toca archivos del sistema. Tiene APPID distinto (`MGBA00002`) para evitar colisionar con la baseline (`MGBA00001`).

La declaración de las APIs está confirmada en el código de PSL1GHT; el acceso efectivo a esa ruta desde nuestra aplicación/PS3HEN todavía no está probado. El directorio `/dev_hdd0/tmp` se trata como temporal, no como almacenamiento persistente garantizado. Si el archivo no aparece, el resultado es inconcluso: puede ser un fallo de arranque o de acceso/escritura.

## Secuencia segura

### Fase A — Inspección en Windows (sin consola)

1. Descargar el artifact de la CI y verificar su SHA-256.
2. Ejecutar PkgLens en modo lectura sobre ambos PKG de la variante elegida.
3. Registrar `APPID`, `CONTENTID`, título, categoría, versión, `PARAM.SFO`, estructura y ruta del ejecutable.
4. Extraer el paquete a una carpeta separada y guardar el log.
5. Inspeccionar el SELF y el EBOOT contenido en el paquete.
6. Confirmar cuál variante generada por PSL1GHT corresponde al flujo homebrew previsto. No elegir por intuición ni instalar ambas.

No ejecutar operaciones de reempaquetado, resignado, parcheo o descifrado. No editar los paquetes durante esta primera inspección.

### Fase B — Preparar la consola

Antes de transferir nada:
- Registrar modelo, firmware y versión exacta de HEN.
- Confirmar que HEN está habilitado después del último reinicio.
- Asegurar espacio libre suficiente.
- Mantener disponible el gestor de paquetes habitual de HEN y una forma conocida de eliminar el paquete instalado.
- No reemplazar ni borrar archivos del sistema.
- No usar opciones de actualización de firmware, CFW o flash.

### Fase C — Primer intento de instalación

Solo después de superar A:
1. Copiar **una sola** variante PKG seleccionada a un USB FAT32.
2. Instalarla desde Package Manager / Install Package Files.
3. Registrar si aparece en el XMB, el nombre mostrado y cualquier error.
4. Lanzar la aplicación una sola vez.
5. Si vuelve al XMB, se congela o muestra pantalla negra, no repetir intentos en bucle: registrar síntomas y recopilar información.

No instalar todavía: falta inspeccionar el artifact de esta nueva variante observable. La instalación de un homebrew PKG no requiere tocar la flash del sistema; aun así, no se instala hasta conocer metadatos y contenido.

### Fase D — Evidencia

Registrar:
- Modelo de PS3, firmware y versión HEN.
- Variante exacta del PKG y SHA-256.
- Resultado de instalación y lanzamiento.
- Si apareció `/dev_hdd0/tmp/mgba_ps3_observable_smoke.txt` y su contenido.
- Mensaje/código de error, si existe.
- Foto o vídeo si el resultado no es evidente.

Copiar el log a USB/PC antes de limpiar temporales.

## Criterios de éxito

- **Instalación:** el gestor acepta el PKG y el título aparece en XMB.
- **Ejecución:** el proceso inicia y alcanza `main`.
- **Prueba observable:** el archivo contiene ambas marcas y el proceso retorna después de cerrar el archivo.
- **No equivale a mGBA funcional:** todavía no prueba RSX, controles, audio, ROM, guardado, SPU ni rendimiento.

## Criterios de parada

Detenerse y no probar otra variante si:
- El paquete no coincide con los hashes documentados.
- El `PARAM.SFO` o la estructura no corresponden al ejecutable esperado.
- APPID/CONTENTID entra en conflicto con otra instalación.
- El instalador muestra un error no explicado.
- La consola se congela o reinicia.

## Próximo paso

Inspeccionar el PKG/SELF observable con PkgLens en Windows. Solo después decidir si está listo para una instalación controlada en PS3HEN.

## Incidente de compilación observable y corrección
El primer run observable falló en enlace porque el Makefile no enlazaba los import stubs `libsysfs` y `libsysmodule`. Se corrigió añadiendo `-lsysfs -lsysmodule -llv2` y solicitando `sysModuleLoad(SYSMODULE_FS)` antes de usar sysFs. La recompilación está en cola en [run 50678590295](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/50678590295).