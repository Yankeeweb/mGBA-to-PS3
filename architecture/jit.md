# JIT ARM/Thumb → PowerPC

El JIT traduce bloques de instrucciones del procesador emulado a código nativo PowerPC. Es una optimización crítica potencial, pero también aumenta la complejidad de memoria ejecutable, invalidación y coherencia.

## Aspectos que deben auditarse
- Cobertura de instrucciones ARM y Thumb.
- Traducción de flags, excepciones, interrupciones y ciclos.
- Gestión de bloques y caché de código.
- Invalidación cuando el juego modifica código ejecutable.
- Alineación, endianness y convenciones ABI de PowerPC.
- Permisos de memoria y transición entre escritura y ejecución.
- Comportamiento bajo HEN frente a CFW.

## Plan de validación
1. Establecer intérprete como referencia funcional.
2. Ejecutar ROMs de prueba deterministas con intérprete y JIT.
3. Comparar registros, memoria y salida de vídeo/audio cuando sea posible.
4. Medir rendimiento solo después de confirmar equivalencia.
5. Registrar región, tamaño, permisos y resultado en cada prueba.

No asumir que una región RWX sea aceptable en HEN. El reporte de bloqueo documentado por ps3gba debe tratarse como advertencia y estudiarse sin repetir a ciegas la configuración problemática.
