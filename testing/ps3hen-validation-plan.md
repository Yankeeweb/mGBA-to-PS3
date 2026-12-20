# Plan de validación con PS3HEN como único entorno disponible

**Fecha:** 2026-12-20  
**Objetivo:** conseguir el primer arranque verificable del smoke test en una PS3 real, sin depender de RPCS3.

## Entorno confirmado

- Consola objetivo: PS3 Super Slim con HEN.
- No hay RPCS3 disponible como entorno de prueba.
- El PC Windows se utiliza para descargar e inspeccionar los artefactos y preparar el medio de instalación.
- No se debe asumir una versión concreta de HEN ni del firmware hasta que se registre antes de la prueba.

## Situación del binario

La CI generó un ELF PPU, un SELF y dos PKG. La inspección estática confirmó las cabeceras básicas y la arquitectura del ELF. No se ha probado la instalación ni la ejecución de ninguno de esos archivos.

El programa es intencionalmente mínimo: no inicializa RSX, audio, mandos, red, mGBA ni SPU. Su `main` retorna. Por lo tanto, incluso si arranca, el resultado esperado puede ser simplemente una salida inmediata; no es todavía una aplicación con interfaz visible.

## Secuencia segura

### Fase A — Inspección en Windows (sin consola)

1. Descargar el artifact de la CI y verificar su SHA-256.
2. Usar PkgLens en modo lectura para inspeccionar ambos PKG.
3. Registrar `APPID`, `CONTENTID`, título, categoría, versión, `PARAM.SFO`, estructura y ruta del ejecutable.
4. Extraer los paquetes a carpetas separadas y guardar el log.
5. Inspeccionar el SELF y el ejecutable contenido en el paquete.
6. Confirmar cuál de las dos variantes generadas por PSL1GHT corresponde al flujo homebrew previsto. No elegir una variante por intuición ni instalar ambas.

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
2. Instalarla desde Package Manager / Install Package Files, como cualquier homebrew conocido.
3. Registrar si aparece en el XMB, el nombre mostrado y cualquier error.
4. Lanzar la aplicación una sola vez y observar el resultado.
5. Si vuelve al XMB, se congela o muestra pantalla negra, no repetir intentos en bucle: registrar síntomas y recopilar información.

La instalación de un homebrew PKG normal en HEN no debería requerir tocar la flash del sistema. Aun así, no se debe instalar hasta conocer el contenido y los metadatos del paquete.

### Fase D — Evidencia

Registrar:
- Modelo de PS3.
- Firmware.
- Versión de HEN.
- Variante exacta del PKG.
- SHA-256 del PKG.
- Resultado de instalación.
- Resultado de lanzamiento.
- Mensaje/código de error, si existe.
- Foto o vídeo de la pantalla si el resultado no es evidente.

## Criterios de éxito

- **Instalación:** el gestor acepta el PKG y el título aparece en el XMB.
- **Ejecución:** el proceso se inicia sin error inmediato y llega al punto de entrada.
- **Smoke test:** el programa termina de forma limpia. Como no tiene interfaz ni bucle, puede retornar rápidamente al XMB; eso debe distinguirse de un fallo.
- **No equivale a mGBA funcional:** todavía no prueba RSX, controles, audio, ROM, guardado, SPU ni rendimiento.

## Criterios de parada

Detenerse y no probar otra variante si:
- El paquete no coincide con los hashes documentados.
- El `PARAM.SFO` o la estructura no corresponden al ejecutable esperado.
- El APPID/CONTENTID entra en conflicto con otra instalación.
- El instalador muestra un error no explicado.
- La consola se congela o se reinicia.

## Siguiente cambio de ingeniería recomendado

Antes del ensayo físico, mejorar el smoke test para que dé una señal observable y persistente: inicialización mínima de sysutil, escritura de un archivo de resultado/log en el directorio de datos de la aplicación y una salida controlada. Esa segunda prueba debe conservar el smoke test actual como baseline y no incorporar todavía RSX, audio ni mGBA.
