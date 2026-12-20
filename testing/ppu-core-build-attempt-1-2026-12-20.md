# Informe de primer build del core PPU — 2026-12-20

## Resultado

Workflow: [mGBA PPU core library build](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/50695178361)  
Commit: `6d6900b8b90ddf813070359d73b26776d9b818db`  
mGBA: `52de910807c0178d6cfb088aa350952569e8f08f`  
Resultado: **falló durante la compilación del objeto `src/util/vfs.c`**.

## Qué quedó validado

- SDK PS3DEV descargado y hash comprobado.
- PSL1GHT fijado e instalado correctamente.
- Compiladores PPU GCC/G++ identificados correctamente por CMake.
- CMake configuró el proyecto mGBA con `LIBMGBA_ONLY=ON`, GBA habilitado y pthreads deshabilitado.
- Se compilaron módulos de core, ARM, GBA, audio, DMA, memoria, renderer software, savedata y utilidades.
- La compilación llegó aproximadamente al 69%.

## Causa raíz

CMake se ejecutó con `CMAKE_SYSTEM_NAME=Generic`. En la revisión fijada, el CMake raíz agrega `ENABLE_VFS_FD` y `src/util/vfs/vfs-fd.c` a `CORE_VFS_SRC` solamente dentro de las ramas `WIN32` o `UNIX`. Generic no entra en ninguna de ellas.

Como resultado, `src/util/vfs.c` se compiló con VFS habilitado pero sin un backend seleccionado y emitió:

```
#error "Can't build VFS subsystem without a VFile backend"
```

Esto es una deficiencia de configuración del port, no una evidencia de incompatibilidad del CPU PPU ni del core GBA.

## Corrección experimental

El siguiente intento conserva `Generic` para evitar que CMake importe indiscriminadamente los módulos POSIX de plataforma. Se añadirá explícitamente:

- Define `ENABLE_VFS_FD` a los flags PPU.
- Fuente `src/util/vfs/vfs-fd.c` al conjunto `CORE_VFS_SRC`.

La implementación FD usa llamadas de descriptor POSIX; el build comprobará si la libc del SDK las resuelve. Si compila la biblioteca pero falla el enlace del frontend, evaluaremos un backend VFile nativo PSL1GHT. No vamos a considerar el backend validado hasta ejecutar operaciones reales de abrir, leer, buscar y cerrar archivos en PS3HEN.

## Observaciones secundarias

- CMake incluyó `src/gba/renderers/gl.c` aunque el objetivo final inicial sea renderer software. El objeto compiló, pero todavía debemos comprobar si arrastra símbolos externos al enlazar el frontend. Si lo hace, se desactivará el renderer GL mediante la opción o parche mínimo correspondiente.
- También aparecieron fuentes compartidas de GB, lo que no implica por sí solo que el core GB esté habilitado; el conjunto de fuentes común puede incluir utilidades compartidas.
- Hubo warnings de formato/truncamiento y SHA-1. No fueron la causa del fallo.
- No se generó artefacto porque el build se detuvo antes del empaquetado.

## Decisión

Mantener la prueba separada del smoke observable ya validado en consola. Corregir selección de backend VFS y repetir. No crear todavía un PKG de emulador ni solicitar una nueva prueba física.
