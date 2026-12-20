# Entorno de compilación desde Windows

## Restricción del proyecto
El flujo debe funcionar desde Windows 10 x64 sin exigir al usuario instalar Linux como sistema operativo principal.

## Opciones a evaluar
1. Toolchain PS3 nativa para Windows, si está mantenida y documentada.
2. Docker Desktop/entorno de contenedor, si el equipo puede ejecutarlo con recursos suficientes.
3. Máquina virtual o entorno remoto de compilación como último recurso.

## Criterios
- Compatibilidad con PSL1GHT y dependencias.
- Versiones fijadas y verificables.
- Capacidad de compilar desde una carpeta de trabajo en Windows.
- Logs accesibles y artefactos reproducibles.
- Uso razonable de RAM y disco.

## Equipo objetivo conocido
PC Windows 10 Home 22H2 x64, AMD Sempron 145 2.80 GHz, 4 GB RAM, NVIDIA GT 710. Estas limitaciones aconsejan empezar con una prueba mínima de toolchain y no compilar el proyecto completo hasta confirmar que el entorno es viable.

## Próximo paso
Documentar una receta mínima para compilar un “hello world” PSL1GHT desde Windows y solo después reproducir ps3gba.
