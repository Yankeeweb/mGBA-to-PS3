# PPU core initialization — intento 4

**Fecha:** 2026-12-21  
**Commit probado:** `292932296c0a4850379d4b8ecdc045f44ee82764`  
**Workflow run:** [50706949674](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/50706949674)  
**Resultado:** fallo en compilación del frontend, después de compilar el core.

## Resultado observado

El paso de compilación del core terminó correctamente:

- `[100%] Built target mgba`
- Se construyó `mgba-build/libmgba.a`.

El fallo ocurrió al compilar `tests/mgba-core-init/source/main.c`, antes del enlazado:

```text
mgba/include/mgba/core/directories.h:17:23:
error: 'PATH_MAX' undeclared here (not in a function)
char baseName[PATH_MAX];
```

Por lo tanto, esta ejecución **no llegó a probar el enlazador** ni generó ELF, SELF o PKG del frontend.

## Corrección aplicada

En el Makefile del frontend se agregaron los mismos ajustes de compatibilidad que ya utiliza el toolchain del core:

- `-U__STRICT_ANSI__`
- `-DPATH_MAX=4096`

Commit de la corrección: `a60daebbfc033f663d636a2869d84739f6144b60`.

## Próxima validación

El siguiente workflow debe comprobar si el frontend compila y, si lo hace, revelar los posibles símbolos no resueltos durante el enlace estático. No se debe considerar validada la inicialización hasta ejecutar el PKG resultante en la PS3 y observar el archivo de registro esperado.
