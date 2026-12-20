# Análisis de integridad de PKG con PkgLens — 2026-12-20

## Capturas del usuario

- `mgba smoke 7.png`: verificación del paquete de depuración `mgba_ps3_observable_smoke.pkg`.
- `mgba smoke 5.png`: inspección de cabecera del `EBOOT.BIN`.
- `mgba smoke 6.png`: verificación del SELF extraído del paquete.

## Resultados observados

### PKG debug (revision 0x0000)

PkgLens informa:
- Magic, tamaño total, región de datos, metadata e item table: OK.
- Header SHA-1: FAIL.
- Header CMAC: SKIP (non-finalized debug package).
- Header ECDSA: FAIL.

### PKG GNPDRM (revision 0x8000)

En la captura anterior del usuario:
- Magic, tamaño total, región de datos, metadata e item table: OK.
- Header SHA-1: FAIL.
- Header CMAC: FAIL.
- Header ECDSA: FAIL.

### SELF / EBOOT.BIN

PkgLens informa:
- Header signature: Valid (supported legacy public key).
- Decryption: Succeeded.
- Recuperados 268,192 bytes; estructura ELF aceptada.
- CEX / retail, NPDRM, key revision 0x0001, license Free.
- La propia herramienta advierte que no autentica el payload ELF ni verifica compatibilidad con la consola.

### PARAM.SFO y contenido

La inspección GUI muestra:
- TITLE: mGBA PS3 observable smoke test
- TITLE_ID: MGBA00002
- CATEGORY: HG
- BOOTABLE: 1
- PS3_SYSTEM_VER: 01.8000
- APP_VER: 01.00
- USRDIR/EBOOT.BIN presente (59.48 KB en el listado GUI).

## Revisión del proceso PSL1GHT

La regla `%.pkg` de `ppu_rules` hace lo siguiente:
1. Crea `EBOOT.BIN` mediante `make_self_npdrm` usando el CONTENTID.
2. Genera `PARAM.SFO`.
3. Empaqueta el directorio mediante `pkg --contentid ...`.
4. Copia el PKG a la variante `.gnpdrm.pkg`.
5. Ejecuta `package_finalize` sobre la copia GNPDRM.

El código de `tools/geohot/package_finalize.c` de PSL1GHT cambia el byte de finalización del header, transforma la región de datos y escribe el digest SHA-1 final. El paquete debug se deja sin finalizar.

## Interpretación y límites

- Los fallos de PkgLens son reales como resultado de su verificador; no deben ignorarse.
- No prueban por sí solos que el PKG sea imposible de instalar en PS3HEN. La ECDSA/CMAC y los formatos de paquetes homebrew/finalizados pueden depender de firmas de desarrollo y del tratamiento específico del firmware/HEN.
- Tampoco se puede concluir que el paquete sea instalable solo porque PkgLens pueda abrirlo o porque el SELF tenga una cabecera válida.
- No se ha realizado aún una instalación ni ejecución en PS3.
- El SELF recuperado tiene ELF de 268,192 bytes, mientras que el ELF original del artifact era 750,016 bytes; no comparar tamaños directamente como si fueran el mismo objeto, ya que el SELF está comprimido/cifrado y tiene segmentos.

## Próximo paso controlado

Antes de instalar, mantener como candidato únicamente el PKG GNPDRM finalizado. Confirmar que el usuario conserva el PKG original y puede borrarlo desde Package Manager si la instalación falla. Con HEN activado y el paquete copiado a `/dev_hdd0/packages/`, intentar instalar desde Package Manager. No instalar el paquete debug.

Si instala, ejecutar una sola vez y comprobar por FTP la presencia y contenido de:
`/dev_hdd0/tmp/mgba_ps3_observable_smoke.txt`

Si la instalación falla, registrar el mensaje/código exacto y detenerse; no probar resignado, modificar SFO ni editar cabeceras a ciegas.
