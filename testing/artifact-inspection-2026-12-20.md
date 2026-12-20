# Inspección estática del artefacto PPU/SELF/PKG

**Fecha:** 2026-12-20  
**Repositorio:** `Yankeeweb/mGBA-to-PS3`  
**Commit inspeccionado:** `98148aa7e025f3216d96a32cc1e063928ea1248c`  
**Workflow:** [run 50669643628](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/50669643628)  
**Artifact:** [mgba-ps3-ppu-smoke-98148aa7e025f3216d96a32cc1e063928ea1248c](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/50669643628/artifacts/17383657513)

## Integridad del artefacto descargado

- Artifact ID: `17383657513`
- Tamaño publicado por GitHub: `420627` bytes
- SHA-256 del ZIP descargado: `692bd0e64e1a131c8d2caa2422334ceafe24059bd8b6f90bae185b83d69709c8`

El ZIP contiene:

| Archivo | Bytes |
|---|---:|
| `mgba_ps3_smoke.elf` | 744,648 |
| `mgba_ps3_smoke.self` | 59,808 |
| `mgba_ps3_smoke.pkg` | 75,568 |
| `mgba_ps3_smoke.gnpdrm.pkg` | 75,568 |
| `elf-header.txt` | 947 |
| `elf-program-headers.txt` | 1,769 |
| `ppu-smoke-build.log` | 207 |
| `ppu-smoke-package.log` | 1,006 |
| Makefile y fuente | 2,183 |

## Hashes y cabeceras

| Archivo | SHA-256 | Comprobación |
|---|---|---|
| ELF | `d21a260fec65291749120a9fb3399ac415f9235b3598506bf22dd299145527a1` | Magic ELF `7f 45 4c 46` |
| SELF | `ea6f9f1e6c91582e0265e25d104a91a5f79473e6e1632122df64d42aa8cdd3a6` | Magic `SCE\0` |
| PKG | `48999bd7fea3b0179169704c31a330cfa979a994f552f7376046752801646e89` | Magic `7f 50 4b 47` |
| GNPDRM PKG | `1c95919a36e365e998f7f0766a66f019fe71b020689e7f3a752d8fe5fff31134` | Magic `7f 50 4b 47` |

El ELF reporta:
- Clase: ELF64.
- Endianness: big-endian.
- Máquina: PowerPC64.
- ABI: Power ELF V1 (ELFv1).
- Tipo: EXEC.
- Entry point: `0x10000000`.
- 8 program headers.

## Entrada ELF y layout PPU

A primera vista, el entry point `0x10000000` parece caer en el segmento de solo lectura `.rodata`, no en el segmento de código. Se comprobó el motivo contra la revisión exacta de PSL1GHT usada por CI:

- El linker script `ppu/crt/lv2.ld` declara `ENTRY(_start)` y alinea `.rodata` en el límite de 256 MiB.
- `ppu/crt/crt0.S` define `_start` como descriptor en `.rodata`, mientras que el código de arranque ejecutable es `._start`.
- En el ELF generado, `._start` está en el segmento ejecutable y el descriptor `_start` se encuentra en la dirección de entrada.

Por lo tanto, la ubicación del entry point en `.rodata` es coherente con el arranque ELFv1 de PSL1GHT; no debe marcarse como fallo solamente por no apuntar directamente a una sección `AX`.

Fuentes de implementación:
- [lv2.ld, commit PSL1GHT fijado por CI](https://github.com/ps3dev/PSL1GHT/blob/89e42a743c40e42d0aa236f50445901b38e8d52d/ppu/crt/lv2.ld)
- [crt0.S, commit PSL1GHT fijado por CI](https://github.com/ps3dev/PSL1GHT/blob/89e42a743c40e42d0aa236f50445901b38e8d52d/ppu/crt/crt0.S)

## Diferencia entre los dos PKG

Las reglas `ppu_rules` de PSL1GHT hacen lo siguiente:

1. Generan el PKG desde el directorio del paquete.
2. Copian ese archivo como `.gnpdrm.pkg`.
3. Ejecutan `package_finalize` sobre la copia `.gnpdrm.pkg`.

La diferencia de SHA-256 entre `mgba_ps3_smoke.pkg` y `mgba_ps3_smoke.gnpdrm.pkg` es, por tanto, esperable. Los dos archivos tienen igual tamaño en esta ejecución. Esto confirma que se produjeron dos variantes, pero **no** demuestra que el paquete sea aceptado por RPCS3 o PS3HEN.

Referencia: [PSL1GHT ppu_rules](https://github.com/ps3dev/PSL1GHT/blob/master/ppu_rules).

## Qué está validado y qué falta

### Validado estáticamente
- [x] El artifact ZIP se descargó y su SHA-256 coincide con el digest publicado por GitHub.
- [x] El ZIP contiene ELF, SELF y dos PKG no vacíos.
- [x] El ELF tiene formato ELF64 big-endian PowerPC64 y ABI ELFv1.
- [x] Las cabeceras SELF y PKG tienen sus magic esperados.
- [x] Se explicó el entry point ELFv1 contrastándolo con el linker script y el startup assembly de la revisión PSL1GHT fijada.

### Todavía no validado
- [ ] Extraer el PKG y revisar `PARAM.SFO`, APPID, CONTENTID, `USRDIR/EBOOT.BIN` y estructura interna.
- [ ] Arrancar el SELF en RPCS3.
- [ ] Instalar el PKG en RPCS3.
- [ ] Instalar y ejecutar en PS3HEN real.

**Decisión:** no instalar todavía el PKG en la PS3. El siguiente ensayo debe ser el SELF en RPCS3, seguido por inspección interna del PKG. La prueba no incluye mGBA, RSX, audio, mandos ni SPU: solamente verifica el arranque de una aplicación PPU mínima.
