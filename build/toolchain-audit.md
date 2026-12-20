# Auditoría de toolchain y estrategia de compilación

**Fecha:** 2026-12-20  
**Alcance:** PSL1GHT, ps3toolchain, ps3libraries y el pipeline de build de `Khoxle21/ps3gba`.  
**Modo:** lectura de repositorios y scripts públicos; no se ejecutó una compilación.

## Conclusión ejecutiva

Para este proyecto conviene **no compilar el toolchain en el PC del usuario**. La ruta más realista es utilizar un runner Linux remoto de GitHub Actions para compilar y producir artefactos descargables. Esto evita instalar Linux en Windows 10 y evita someter un Sempron 145 con 4 GB de RAM a la compilación de GCC/binutils.

La compilación nativa de Windows no queda descartada en teoría, pero el script `toolchain-mingw.sh` disponible en `ps3toolchain` es una ruta antigua de MinGW32: presupone MSYS/MinGW de 32 bits, Python 2.7 y ubicaciones globales concretas. No es una ruta moderna y reproducible que debamos recomendar para Windows 10 x64.

El bundle oficial `ps3dev/ps3dev` ofrece una alternativa precompilada, pero el release más reciente revisado (`nightly-2026-12-18`) publica un archivo Linux x64 de 304,109,333 bytes y paquetes macOS; no publica un paquete Windows. La CI oficial de PSL1GHT utiliza precisamente ese bundle Linux para sus pruebas.

## 1. Capas y dependencias reales

### A. Toolchain PPU/SPU

`ps3toolchain` construye compiladores cruzados, binutils y newlib para dos arquitecturas distintas:

- **PPU:** `powerpc64-ps3-elf`, compilador invocado como `ppu-gcc` / `ppu-g++`.
- **SPU:** `spu`, compilador invocado como `spu-gcc`.

En la revisión actual del script aparecen estas etapas:

| Etapa | Componente | Necesidad para el proyecto |
|---|---|---|
| 001 | Binutils PPU | Obligatorio |
| 002 | GCC/newlib PPU | Obligatorio |
| 003 | GDB PPU | Opcional para compilar |
| 004 | Enlaces/nombres PPU | Necesario para las rutas esperadas por PSL1GHT |
| 005 | Binutils SPU | Necesario si se compila el renderer SPU |
| 006 | GCC/newlib SPU | Necesario si se compila el renderer SPU |
| 007 | GDB SPU | Opcional para compilar |
| 008 | PSL1GHT | Obligatorio para el pipeline de aplicación revisado |
| 009 | ps3libraries | No es un requisito universal del SDK; depende de las bibliotecas usadas por la aplicación |

El script principal acepta una lista de etapas numeradas, pero **ejecuta antes todos los scripts de comprobación de dependencias del host**. Por tanto, seleccionar etapas reduce los componentes construidos, pero no convierte automáticamente el proceso en una instalación mínima sin dependencias.

Para una primera prueba PPU sin renderer SPU se puede investigar una selección reducida de las etapas PPU y PSL1GHT. Para reproducir el build de referencia completo también hacen falta las herramientas SPU.

### B. PSL1GHT

PSL1GHT es el SDK homebrew: cabeceras, bibliotecas, reglas Make, utilidades de enlace y empaquetado.

El archivo `ppu_rules` confirma que:
- Incluye `base_rules` y `data_rules`.
- Expone `PORTLIBS` como `$PS3DEV/portlibs/ppu`.
- Define las herramientas `SELF`, `FSELF`, `SPRX`, `PKG`, `SFO` y `PACKAGE_FINALIZE`.
- Define la regla `.elf -> .self` y la regla `.self -> .pkg`.

La documentación oficial indica que PSL1GHT es el SDK y que el toolchain aporta los compiladores PPU/SPU, binutils, newlib y herramientas requeridas. También aclara que `ps3libraries` es una colección de bibliotecas opcionales para aplicaciones que las necesiten.

### C. ps3libraries y dependencias de la aplicación

No hay que confundir «opcional para PSL1GHT» con «prescindible para ps3gba».

El Makefile actual de `ps3gba` enlaza explícitamente:
- `libmgba`
- `tiny3d`
- `cairo`
- `pixman-1`
- `freetype`
- `png` y `z`
- bibliotecas de audio, RSX, GCM, sistema, red, pthread y runtime de PSL1GHT.

Además, el renderer SPU se compila separadamente con `spu-gcc` y enlaza `sputhread`. Por eso, para reproducir el proyecto completo necesitamos las portlibs pertinentes, aunque no necesariamente cada biblioteca del catálogo de ps3libraries.

El Dockerfile de ps3gba confirma que su imagen de build:
1. Instala dependencias host.
2. Construye ps3toolchain, omitiendo la etapa 009 de ps3libraries.
3. Construye ps3libraries por separado.
4. Aplica una revisión y un parche propios de Tiny3D.

Esto prueba que la separación entre toolchain y portlibs no es teórica: el propio proyecto de referencia las trata como etapas distintas.

## 2. Windows 10: opciones evaluadas

### Opción A — Toolchain MinGW antiguo

`toolchain-mingw.sh` no es recomendable como base del proyecto:
- Solo entra por la rama `MSYSTEM == MINGW32`.
- Usa rutas heredadas como `/c/msysgit`, `/c/python27` y `/usr/local/ps3dev`.
- Puede modificar `/etc/profile`.
- Descarga dependencias antiguas y convierte `python27.dll` en una biblioteca de enlace.
- No corresponde al entorno Linux Debian 12/13 usado por los Dockerfiles actuales.

**Decisión:** no usarlo ni pedir al usuario que instale esa cadena heredada.

### Opción B — WSL

Técnicamente podría proporcionar el entorno Linux esperado, pero contradice la preferencia de evitar instalar Linux en el PC. Además, con 4 GB de RAM no es la opción inicial más prudente.

**Decisión:** mantenerlo como alternativa voluntaria, no como requisito.

### Opción C — Bundle precompilado oficial

El release `nightly-2026-12-18` de `ps3dev/ps3dev` contiene:
- `ps3dev-linux-X64.tar.gz`: 304,109,333 bytes.
- `ps3dev-macos-ARM64.tar.gz`.
- `ps3dev-macos-X64.tar.gz`.

No se encontró un asset Windows en ese release. El bundle Linux tampoco es directamente ejecutable en Windows nativo. Sí es útil para runners Linux y evita reconstruir el compilador desde cero.

**Decisión:** usarlo en CI Linux, no descargarlo para el Windows del usuario.

### Opción D — GitHub Actions remoto

La CI oficial de PSL1GHT ya demuestra este patrón:
1. Ejecuta un runner Ubuntu.
2. Descarga el bundle precompilado de `ps3dev/ps3dev`.
3. Define `PS3DEV` y `PSL1GHT`.
4. Construye PSL1GHT y sus muestras.
5. Publica artefactos.

Nuestro repositorio es público y puede adoptar un workflow equivalente. El flujo previsto sería:
- checkout del proyecto y submódulos fijados;
- descarga del SDK Linux precompilado;
- configuración del entorno;
- compilación del ELF;
- validación de formato/arquitectura y logs;
- generación del SELF y, cuando la firma/packaging esté resuelta, del PKG;
- publicación de artefactos de CI para descargar desde Windows.

Esto es una propuesta técnica basada en el workflow público existente; todavía no se ha creado ni ejecutado un workflow en este repositorio.

## 3. ELF, SELF, RPCS3 y PKG para PS3HEN

El pipeline PSL1GHT distingue tres salidas:

1. **ELF:** ejecutable enlazado para PPU. Es el primer artefacto útil para inspección estática y diagnóstico.
2. **SELF:** contenedor ejecutable PS3 creado mediante las herramientas de PSL1GHT. El proyecto de referencia también crea un SELF alternativo para RPCS3 con un cambio de permisos de segmento para su JIT.
3. **PKG:** paquete instalable que contiene `EBOOT.BIN`, `PARAM.SFO` e icono, generado con las herramientas NPDRM/PKG del SDK.

Precauciones:
- No debemos asumir que cualquier ELF PPU se puede lanzar directamente en RPCS3 sin comprobar el formato y el comportamiento de esa build.
- El Makefile de ps3gba genera un SELF especial para RPCS3 porque el JIT escribe dentro de `.text`; esa modificación no debe copiarse a un primer ejecutable sin JIT.
- Para PS3HEN, la salida relevante es un PKG correctamente empaquetado. Un ELF no es un instalador.
- El pipeline de empaquetado utiliza herramientas PSL1GHT/PS3DEV; no equivale a firmar un ELF arbitrario con una herramienta genérica.

## 4. Plan mínimo de compilación para mGBA-to-PS3

### Hito 0 — Validar el runner y el SDK
- Workflow manual de GitHub Actions.
- Descargar el bundle oficial Linux x64 y comprobar SHA-256.
- Mostrar versiones de `ppu-gcc`, `spu-gcc`, `make_self`, `pkg` y `package_finalize`.
- No compilar todavía mGBA.

### Hito 1 — ELF PPU mínimo
- Crear un pequeño programa de prueba que use PSL1GHT y no dependa de mGBA, Cairo ni Tiny3D.
- Compilarlo y conservar ELF, mapa de enlace y logs.
- Verificar que es ELF64 big-endian PowerPC y revisar sus segmentos.
- Probarlo en RPCS3 antes de pasar al hardware.

### Hito 2 — SELF y PKG de prueba
- Generar SELF con las herramientas PSL1GHT.
- Empaquetar un PKG de prueba con APPID propio del proyecto.
- Inspeccionar `PARAM.SFO`, estructura interna y EBOOT.
- Instalar y probar en PS3HEN solo después de validar el artefacto y conservar una vía segura de salida.

### Hito 3 — mGBA sin SPU
- Compilar el núcleo mGBA como biblioteca PPU con renderer software.
- Mantener el JIT deshabilitado.
- Añadir ROM, vídeo, audio, controles y guardado por etapas.
- No introducir Tiny3D/Cairo hasta que el prototipo mínimo esté validado, salvo que una decisión de interfaz lo haga imprescindible.

### Hito 4 — Dependencias de interfaz y SPU
- Integrar portlibs concretas requeridas por la interfaz elegida.
- Incorporar Tiny3D y renderer SPU solo cuando exista una referencia PPU estable.
- Medir tamaño, memoria y rendimiento por separado.

## 5. Impacto en el PC del usuario

Con Sempron 145 y 4 GB de RAM:
- No recomiendo compilar GCC/binutils completos localmente.
- No recomiendo ejecutar una imagen Docker de toolchain como requisito inicial.
- La edición del código, Git y descarga de artefactos sí pueden hacerse desde Windows.
- La compilación pesada debe delegarse a CI mientras se mantenga disponible.

La limitación principal no es que Windows sea incapaz de participar, sino que las herramientas oficiales actuales se distribuyen y prueban principalmente en entornos Unix/Linux. La CI remota evita convertir esa diferencia en una barrera para el desarrollo.

## 6. Fuentes auditadas

- [ps3gba build.sh](https://github.com/Khoxle21/ps3gba/blob/main/build.sh)
- [ps3gba Dockerfile](https://github.com/Khoxle21/ps3gba/blob/main/docker/Dockerfile)
- [ps3gba Makefile](https://github.com/Khoxle21/ps3gba/blob/main/Makefile)
- [ps3gba CMake toolchain](https://github.com/Khoxle21/ps3gba/blob/main/cmake/ps3.cmake)
- [ps3toolchain](https://github.com/ps3dev/ps3toolchain)
- [ps3libraries](https://github.com/ps3dev/ps3libraries)
- [PSL1GHT README](https://github.com/ps3dev/PSL1GHT/blob/master/README.md)
- [PSL1GHT CI](https://github.com/ps3dev/PSL1GHT/blob/master/.github/workflows/build.yml)
- [ps3dev nightly 2026-12-18](https://github.com/ps3dev/ps3dev/releases/tag/nightly-2026-12-18)

## Estado de verificación

- [x] Auditoría estática de los scripts y Makefiles.
- [x] Separación de toolchain, PSL1GHT y portlibs.
- [x] Comprobación de que el bundle actual no ofrece un asset Windows.
- [x] Identificación de la CI oficial como patrón de compilación remota.
- [ ] Workflow propio de GitHub Actions.
- [ ] ELF PPU mínimo generado.
- [ ] SELF/PKG propio generado.
- [ ] Prueba en RPCS3.
- [ ] Prueba en PS3HEN real.

No se afirma que se haya compilado ni probado ningún binario de este proyecto.


## 7. Primera implementación de CI (2026-12-20)

Se añadieron al repositorio:
- `.github/workflows/ps3-ppu-smoke.yml`: workflow de GitHub Actions con ejecución manual y disparadores por cambios relevantes.
- `tests/ps3-smoke/Makefile`: Makefile mínimo basado en las reglas oficiales de PSL1GHT.
- `tests/ps3-smoke/source/main.c`: programa de prueba PPU sin dependencias gráficas ni mGBA.
- `tests/ps3-smoke/README.md`: alcance y límites de la prueba.

El workflow:
1. Descarga el bundle `ps3dev-linux-X64.tar.gz` de `nightly-2026-12-18`.
2. Verifica SHA-256 `3bba4b949e1c01f6bda368faab309045af54799ee971e955f81dc5d0a3faa929`.
3. Fija PSL1GHT al commit `89e42a743c40e42d0aa236f50445901b38e8d52d`.
4. Instala PSL1GHT en el bundle.
5. Compila el ELF y valida clase ELF64, big-endian y máquina PowerPC64.
6. Publica ELF, cabecera, segmentos, log y fuentes como artifact.

La verificación de arquitectura es estática. Un build exitoso no demuestra todavía que el ejecutable arranque en RPCS3 ni en PS3 real. El workflow tampoco produce SELF ni PKG.

**Estado de ejecución:** el workflow quedó publicado y se espera su primera ejecución automática tras el push; no se registra éxito hasta inspeccionar el resultado real de Actions.


## 8. Resultado de la primera CI y empaquetado

**Ejecución verificada:** [GitHub Actions run 50668389837](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/50668389837), commit `40eb261bd24bb06fee599154e1d1e20578cf9682`, conclusión `success`.

Pasos completados:
- Descarga y verificación SHA-256 del bundle PS3DEV.
- Checkout de PSL1GHT fijado.
- Instalación de PSL1GHT, incluidas herramientas PPU/SPU y utilidades.
- Compilación del programa PPU mínimo.
- Validación de ELF64, big-endian, PowerPC64.
- Generación de SELF y de ambos contenedores PKG mediante reglas PSL1GHT.
- Publicación del artefacto de CI.

Datos del ELF observados en el log:
- GCC PPU: 13.2.0.
- Formato: ELF 64-bit MSB executable.
- ABI: Power ELF V1 (ELFv1).
- Entry point reportado: `0x10000000`.
- Enlace estático.

El log confirma que se generaron `mgba_ps3_smoke.self`, `mgba_ps3_smoke.pkg` y `mgba_ps3_smoke.gnpdrm.pkg`; el workflow exige que los dos PKG existan y los adjunta al artefacto. El artefacto publicado tiene ID `17383407179`, tamaño 362,471 bytes y SHA-256 `0a4b64cb1922964012ddec4b31d8b6982407d8d1b9b488af4560d38988ec38e7`.

**Límite de esta evidencia:** se verificó compilación, formato ELF y creación de contenedores. No se inspeccionó su instalación, no se lanzó el SELF en RPCS3 y no se instaló el PKG en PS3HEN. La siguiente prueba debe ser de ejecución controlada, no de emulación GBA todavía.
