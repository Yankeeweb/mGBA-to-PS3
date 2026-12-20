# Herramientas para inspeccionar SELF y PKG de prueba

**Fecha:** 2026-12-20  
**Objetivo:** elegir una herramienta de lectura para inspeccionar los artefactos de `tests/ps3-smoke` antes de probarlos en RPCS3 o PS3HEN.

## Candidato preferido: PkgLens

Repositorio: https://github.com/primetime43/PkgLens  
Release revisado: [v1.1.0](https://github.com/primetime43/PkgLens/releases/tag/v1.1.0)  
Asset Windows x64: [PkgLens-1.1.0-win-x64.zip](https://github.com/primetime43/PkgLens/releases/download/v1.1.0/PkgLens-1.1.0-win-x64.zip)

Datos publicados del asset Windows:
- Tamaño: 78,910,665 bytes.
- SHA-256: `a8b73b79a84b11dd4ce30235deb7f9ad975b8ad9e37f74c71dd606d49699a0c9`.

### Motivos de selección

La revisión del código fuente confirma que PkgLens incluye:
- Lector de PKG PS3 y PSP/PS Vita.
- Parser de cabecera PKG con distinción entre plataforma y finalización debug/retail.
- Lectura de metadatos, tabla de entradas y PARAM.SFO.
- Extracción de entradas con control de rutas de salida.
- Verificación estructural de tamaños y regiones, digest SHA-1, CMAC cuando corresponda y firma ECDSA cuando corresponda.
- Parser de SELF para leer cabecera SCE, ELF embebido, segmentos y bloques de control.
- CLI con comandos de consulta y extracción.

Archivos de código revisados:
- `src/PkgLens.Core/Shared/Models/PkgHeader.cs`
- `src/PkgLens.Core/Shared/Formats/PkgContainerReader.cs`
- `src/PkgLens.Core/Shared/PkgReader.cs`
- `src/PkgLens.Core/Shared/PkgVerifier.cs`
- `src/PkgLens.Core/Ps3/Self/SelfReader.cs`
- `src/PkgLens.Cli/Program.cs`
- `src/PkgLens.Cli/CommandLine.cs`

Guía de verificación SELF: https://github.com/primetime43/PkgLens/blob/main/docs/self-verification.md

### Comandos de solo lectura previstos

Una vez descargado y extraído el release de Windows, desde CMD/PowerShell en la carpeta del ejecutable:

```text
pkglens info mgba_ps3_smoke.pkg
pkglens list mgba_ps3_smoke.pkg
pkglens sfo mgba_ps3_smoke.pkg
pkglens verify mgba_ps3_smoke.pkg
pkglens self mgba_ps3_smoke.self
```

Si la inspección básica funciona, extraer a una carpeta nueva:

```text
pkglens extract mgba_ps3_smoke.pkg --out pkg-inspected
```

Repetir luego con `mgba_ps3_smoke.gnpdrm.pkg`. El paquete `.pkg` generado antes de `package_finalize` tiene el campo de finalización debug (`0x0000)); la variante `.gnpdrm.pkg` tiene el bit de finalización retail (`0x8000`). Según el parser de PkgLens, los paquetes debug usan un flujo SHA-1 autocontenido y los retail requieren el mecanismo de clave AES-CTR. No se debe asumir que ambas variantes tendrán el mismo resultado de extracción sin ejecutar la herramienta.

**Usar solamente los comandos de lectura anteriores.** No utilizar `pack`, `resign`, `patch`, `decrypt` ni comandos que reescriban archivos durante esta validación.

### Limitaciones y precauciones

- El código y la documentación fueron auditados estáticamente; no se ejecutó PkgLens contra nuestro artifact.
- La versión publicada revisada es v1.1.0; el hash del asset sirve para verificar la descarga.
- La verificación de SELF documentada no comprueba todas las firmas de footer NPDRM, entitlement de licencia ni compatibilidad real de consola.
- Un resultado de verificación satisfactorio no prueba que el SELF arranque en RPCS3 ni en hardware.
- No se debe instalar el PKG en PS3HEN basándose únicamente en esta inspección.

## Alternativa descartada para este caso: PyKG

Repositorio: https://github.com/AphelionWasTaken/PyKG  
Release revisado: [v0.1.5](https://github.com/AphelionWasTaken/PyKG/releases/tag/v0.1.5).

PyKG ofrece un asset Windows y anuncia extracción de PKG retail y debug. Sin embargo, su propio README advierte expresamente que los PKG de juegos homebrew no han sido probados y que probablemente necesitan tratamiento de EBOOT que todavía no está implementado. Por ese motivo no es la primera herramienta para validar el PKG homebrew generado por PSL1GHT.

## Siguiente puerta de validación

1. Ejecutar PkgLens en modo lectura sobre el PKG debug.
2. Confirmar APPID, CONTENTID, TITLE, CATEGORY, estructura de entradas y presencia de `USRDIR/EBOOT.BIN`.
3. Extraer `EBOOT.BIN` y compararlo por tamaño/hash con el SELF/ELF esperado, teniendo en cuenta que el EBOOT NPDRM no tiene por qué ser byte a byte igual al SELF suelto.
4. Inspeccionar el SELF suelto con `pkglens self`.
5. Solo después pasar a la prueba de arranque en RPCS3.

No se considera superada ninguna de estas pruebas hasta conservar los resultados reales y el log.
