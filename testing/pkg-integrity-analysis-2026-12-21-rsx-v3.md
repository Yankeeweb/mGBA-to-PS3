# PkgLens — inspección del RSX Smoke Test V3 (2026-12-21)

## Evidencia del repositorio

Captura aportada por el usuario: [smoke test v3.png](../smoke%20test%20v3.png).

La ventana Package overview identifica:
- Título: `mGBA PS3 RSX Smoke Test V3`.
- Content ID: `UP0001-MGBA00006_00-0000000000000000`.
- Plataforma: PS3; tipo mostrado: Retail; región: US; categoría: HG.
- Versión mostrada: 01.00.
- Tamaño: 52.656 bytes.

La captura no muestra el nombre del archivo PKG ni su SHA-256. Sin embargo, PkgLens lo identifica como **PS3 Retail**. En el `ppu_rules` fijado por el workflow, PSL1GHT copia el PKG base a `.gnpdrm.pkg` y ejecuta `package_finalize` únicamente sobre esa copia; el finalizador establece el flag Retail (byte 4 = 0x80). Por eso la evidencia apunta al artefacto `mgba_ps3_rsx_smoke.gnpdrm.pkg`, no al PKG debug/base. Sigue faltando el hash del archivo inspeccionado para cerrar la trazabilidad absoluta.

## Resultado PkgLens

**INTEGRITY: FAILED — 3 check(s) failed.**

| Comprobación | Resultado |
|---|---|
| Magic | OK — 0x7F504B47 (`.PKG`) |
| Tamaño total | OK — 52.656 bytes = longitud del archivo |
| Región de datos | OK — offset 0x140, tamaño 52.240 |
| Bloque de metadatos | OK — 5 entradas |
| Header SHA-1 | FAIL — mismatch |
| Header CMAC | FAIL — mismatch |
| Header ECDSA | FAIL — firma presente pero no verifica |
| Item table | OK — 3 archivos, 1 directorio; offsets dentro del rango |

PkgLens describe el paquete como reempaquetado, con firma falsa/no verificable o alterado.

## Interpretación

- La estructura PKG básica y sus offsets pasan las comprobaciones que muestra la captura.
- Las tres comprobaciones criptográficas fallan. No se debe describir este PKG como autenticado ni con firma Retail válida.
- Este resultado, por sí solo, **no determina** si PS3HEN 3.6.0 permitirá instalarlo o ejecutarlo.
- Tampoco demuestra que la aplicación arranque ni que el test RSX produzca imagen HDMI.
- La captura no permite atribuir el resultado a uno de los dos PKG de igual tamaño. Para cerrar esa trazabilidad se necesita asociar el archivo inspeccionado con su SHA-256.
- No modificar cabeceras, resignar ni alterar PARAM.SFO a ciegas.

## Estado y siguiente paso

V3 está compilado en CI, pero sigue pendiente la validación visual en la PS3. El PKG no queda certificado por esta inspección. Antes de una prueba en consola, identificar el archivo exacto mediante SHA-256 y conservar el PKG original. Si se decide hacer una prueba de instalación con HEN, registrar el nombre/hash exacto, resultado y cualquier código de error; una instalación correcta no reemplaza la validación de salida de vídeo.

## Cruce con el empaquetador PSL1GHT fijado

El workflow compila PSL1GHT en el commit `89e42a743c40e42d0aa236f50445901b38e8d52d`. En ese commit, `ppu_rules`:
1. crea `$(TARGET).pkg` con la herramienta `pkg`;
2. copia ese archivo a `$(TARGET).gnpdrm.pkg`;
3. ejecuta `package_finalize` sobre la copia GNPDRM.

El código `tools/geohot/package_finalize.c` fija `data[4] = 0x80`, re-cifra la región de datos y escribe un SHA-1 al final del archivo. No implementa una firma ECDSA ni un CMAC nuevo. Referencias upstream fijadas por CI:
- [ppu_rules](https://github.com/ps3dev/PSL1GHT/blob/89e42a743c40e42d0aa236f50445901b38e8d52d/ppu_rules)
- [package_finalize.c](https://github.com/ps3dev/PSL1GHT/blob/89e42a743c40e42d0aa236f50445901b38e8d52d/tools/geohot/package_finalize.c)

El resultado SHA-1 FAIL de PkgLens queda como una discrepancia concreta: el finalizador escribe un digest, pero el verificador no lo acepta. No debemos atribuirlo todavía a un bug específico del finalizador ni asumir que PkgLens interpreta mal el paquete. Hay que comparar el PKG exacto con el log/herramienta y offsets que usa PkgLens antes de cambiar el pipeline.
