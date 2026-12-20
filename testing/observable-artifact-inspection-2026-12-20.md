# Inspección del artifact observable — 2026-12-20

## Identificación de la CI

- Workflow: [PS3 observable PPU smoke build](https://github.com/Yankeeweb/mGBA-to-PS3/actions/workflows/ps3-observable-smoke.yml)
- Run exitoso: [50678593997](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/50678593997)
- Commit: `4c62db444759ef45576db9ef8326e7eca7d66243`
- Job: `observable-smoke`, conclusión `success`.
- Pasos Build observable PPU ELF, Package observable smoke test y Upload artifacts: todos exitosos.
- Artifact ID: `17387176993`
- ZIP: `mgba-ps3-observable-smoke-4c62db444759ef45576db9ef8326e7eca7d66243`
- Tamaño publicado: 424,553 bytes.
- SHA-256 ZIP verificado localmente contra el digest de GitHub: `2dc7f50c0c6a771ff5837d2514444cb753e440af89a7867b27e1ed60f54aa025`.

## Contenido del artifact

| Archivo | Tamaño |
|---|---:|
| `mgba_ps3_observable_smoke.elf` | 750,016 bytes |
| `mgba_ps3_observable_smoke.self` | 60,736 bytes |
| `mgba_ps3_observable_smoke.pkg` | 76,528 bytes |
| `mgba_ps3_observable_smoke.gnpdrm.pkg` | 76,528 bytes |
| `observable-elf-header.txt` | 947 bytes |
| `observable-build.log` | 240 bytes |
| `observable-package.log` | 1,050 bytes |

## Verificación del ELF

- ELF64, big-endian, PowerPC64, ABI ELFv1.
- Tipo EXEC; entry point `0x10000000`; 8 program headers.
- Segmentos de carga: código RX, datos RW, rodata R y segmento de datos/BSS RW.
- Secciones de importación PSL1GHT presentes: `.sceStub.text`, `.rodata.sceFNID`, `.lib.ent`, `.lib.stub` y `.data.sceFStub`.
- Tabla de símbolos contiene los imports/stubs para `sysModuleLoad`, `sysFsOpen`, `sysFsWrite` y `sysFsClose`. Esto confirma que el enlace corregido incorporó los import stubs, no que esas llamadas hayan funcionado en consola.
- Hash ELF: `cb49545b8b903b73bcebeaec2743a727e9312ac271dc39f0816589aeb776ef28`.

## Verificación del SELF

- Cabecera comienza con `SCE\0`.
- Tamaño: 60,736 bytes.
- Hash: `c791dde5b222c5aa551329886b77deec75b9766e43f5d7073817e7b3482f1c32`.
- La herramienta `make_self` completó sin error. No se ha ejecutado el SELF en PS3.

## Verificación de los PKG

Ambos archivos tienen cabecera `\x7fPKG`, tipo PS3 (`0x0001`), metadata offset `0xC0`, 5 entradas de metadata, 4 items, total size 76,528 bytes, data offset `0x140`, data size `0x12950`, y Content ID:

`UP0001-MGBA00002_00-0000000000000000`

Diferencia de variante:
- `mgba_ps3_observable_smoke.pkg`: revision `0x0000` (debug/no finalizado).
- `mgba_ps3_observable_smoke.gnpdrm.pkg`: revision `0x8000` (finalizado por `package_finalize`).

Hashes:
- PKG debug: `5c1214cd4079d145605cf7160e2af58779e6b1a9abd8923389f4bfe9f288ea8b`
- PKG GNPDRM: `49754bcaa75ef1a7ed9afbea37dfa3a87b681af3dcbdde49bdb8f38a4afa656a`

La cabecera y el Content ID se inspeccionaron directamente. **Todavía no se ha extraído ni validado el PARAM.SFO ni el EBOOT.BIN interno**, ni se ha ejecutado PkgLens. Por tanto, aún no se elige una variante para instalar.

## Resultado y límites

- **Confirmado:** CI compila el programa observable, enlaza los imports PSL1GHT, genera SELF y ambos PKG, y publica un artifact íntegro.
- **No confirmado:** instalación, arranque, carga de SYSMODULE_FS, escritura en `/dev_hdd0/tmp`, ni compatibilidad real con PS3HEN.
- **Siguiente paso:** inspeccionar PARAM.SFO y contenido del paquete con PkgLens en Windows; luego decidir una única variante para una prueba controlada en PS3 Super Slim con HEN.
- No usar RPCS3 como sustituto: el único entorno de ejecución disponible es PS3HEN.
