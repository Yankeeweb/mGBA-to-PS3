# Arquitectura de PlayStation 3 / Cell

La PS3 usa el procesador Cell: un PPE principal y varios SPE con memoria local, además del RSX para gráficos. El diseño debe respetar que los SPE no son núcleos CPU convencionales con acceso transparente a toda la memoria.

## Reparto inicial propuesto
- **PPE:** lógica principal del emulador, ejecución del núcleo, sistema de archivos, interfaz y coordinación.
- **SPE:** tareas paralelas adecuadas y acotadas, como partes del renderizado, si la transferencia de datos compensa el coste.
- **RSX:** presentación de imagen, composición y escalado.
- **Audio:** ruta de salida de baja latencia, sincronizada con el reloj de emulación.

## Decisión de diseño
No mover trabajo al SPU por principio. Medir coste de transferencia, sincronización, tamaño de lotes y ocupación. El primer objetivo es una ruta software simple y correcta; la optimización Cell llega después.

Referencias técnicas: documentación PSL1GHT y código/documentación de [ps3gba](https://github.com/Khoxle21/ps3gba).
