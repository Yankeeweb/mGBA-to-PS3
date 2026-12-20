# Auditoría de Khoxle21/ps3gba

Repositorio: https://github.com/Khoxle21/ps3gba

## Rol como referencia
Es la referencia prioritaria para estudiar un port PS3 de mGBA. La arquitectura documentada integra el núcleo mGBA con un frontend PS3 y adaptaciones específicas de plataforma. No debe tratarse como prueba automática de que nuestro propio build funciona.

## Áreas identificadas
- Núcleo mGBA incorporado como submódulo.
- Código JIT ARM/Thumb → PowerPC separado del núcleo.
- Renderizado de vídeo con trabajo delegado a SPU, según la documentación del proyecto.
- Parches específicos sobre mGBA.
- Infraestructura de compilación y notas de PS3.
- Funciones anunciadas para GBA/GB/GBC y periféricos.

## Parches enumerados por el repositorio
| Archivo | Propósito indicado | Revisión pendiente |
|---|---|---|
| dma-fast-path | Ruta rápida para DMA | Comparar semántica/ciclos con upstream |
| lockstep-clock | Sincronización de reloj | Revisar efectos sobre Link y temporización |
| patch-formats-big-endian | Correcciones para formatos en big-endian | Verificar límites y regresiones |
| proxy-register-masks | Máscaras de registros proxy | Verificar registros y casos de vídeo |
| shared-rom | ROM compartida | Revisar concurrencia y ciclo de vida |
| skip-sound-samples | Omitir muestras de audio en escenarios específicos | Comprobar sincronización A/V |

No aplicar estos parches a otra revisión de mGBA sin verificar el contexto y resolver conflictos.

## JIT y memoria ejecutable
La documentación del proyecto describe el uso de una región de código ejecutable y registra experiencias con diferentes permisos/tamaños. También menciona un bloqueo en una prueba con una región RWX de 32 MB. Es un reporte del autor, no una regla general ni una recomendación para reproducir sin aislamiento.

## Evidencia y cautelas
- Las capturas del README que muestran el emulador ejecutándose en RPCS3 no demuestran por sí mismas funcionamiento en consola física.
- Las notas del proyecto describen pruebas en hardware PS3 y HEN; se deben reproducir en nuestro hardware y registrar versión exacta de HEN, commit, configuración y resultado.
- Las funciones de conectividad deben verificarse individualmente: que una función exista en el código no prueba que funcione en HEN ni que tenga un servicio compatible.

## Próximas tareas
1. Fijar SHA del commit y del submódulo mGBA.
2. Descargar el árbol completo y generar inventario de archivos propios frente a upstream.
3. Obtener diff de cada parche y mapearlo a la versión exacta de mGBA.
4. Revisar scripts/toolchain y dependencias.
5. Reproducir build sin modificaciones antes de optimizar.
