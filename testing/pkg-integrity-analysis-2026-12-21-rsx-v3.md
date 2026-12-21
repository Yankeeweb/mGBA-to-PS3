# PkgLens — inspección del RSX Smoke Test V3 (2026-12-21)

## Evidencia del repositorio

Captura aportada por el usuario: [smoke test v3.png](../smoke%20test%20v3.png).

La ventana Package overview identifica:
- Título: `mGBA PS3 RSX Smoke Test V3`.
- Content ID: `UP0001-MGBA00006_00-0000000000000000`.
- Plataforma: PS3; tipo mostrado: Retail; región: US; categoría: HG.
- Versión mostrada: 01.00.
- Tamaño: 52.656 bytes.

La captura no muestra el nombre del archivo PKG ni su SHA-256. Como el artefacto CI contiene dos PKG de igual tamaño (52.656 bytes), no es posible distinguir solo con esta imagen si se inspeccionó `mgba_ps3_rsx_smoke.pkg` o `mgba_ps3_rsx_smoke.gnpdrm.pkg`.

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
