# mGBA upstream

Repositorio oficial: https://github.com/mgba-emu/mgba

## Estrategia
El núcleo upstream debe ser la referencia funcional y de comportamiento. Antes de portar o modificar, fijar un tag o commit y mantenerlo registrado. Evitar desarrollar sobre una rama móvil sin anotar el SHA.

## Auditoría necesaria
- Identificar dependencias requeridas por el núcleo y las opcionales.
- Revisar abstracciones de plataforma, audio, vídeo, entrada, archivos y temporización.
- Identificar código específico de JIT y sus backends.
- Comparar la versión del submódulo usada por ps3gba con el upstream actual.
- Mantener un registro de cherry-picks y parches locales.

## Principio de mantenimiento
Preferir parches pequeños y aislados frente a divergencias grandes. Cada parche debe explicar: problema, archivo afectado, motivo específico de PS3/PowerPC, alternativa upstream considerada y prueba de regresión.
