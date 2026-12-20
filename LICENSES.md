# Licencias, atribución y reutilización

Este documento es una lista de comprobación, no una autorización legal para copiar código.

| Proyecto/componente | Licencia indicada o conocida | Acción requerida |
|---|---|---|
| mGBA upstream | MPL-2.0 | Conservar avisos; revisar obligaciones al modificar/redistribuir archivos cubiertos. |
| Khoxle21/ps3gba | MPL-2.0 declarada en el repositorio | Auditar cada archivo y sus avisos antes de reutilizarlo. |
| PSL1GHT | Revisar licencia en el commit que se use | Registrar versión y avisos. |
| rsxkit | MIT (según metadatos del proyecto) | Incluir texto de licencia y atribución si se incorpora. |
| spukit | MIT (según metadatos del proyecto) | Incluir texto de licencia y atribución si se incorpora. |
| Salsa64 | GPL-2.0-or-later indicada en el repositorio | No copiar código sin evaluar compatibilidad de licencias. |

## Reglas del proyecto
1. Cada dependencia debe quedar fijada por URL, commit/tag y licencia.
2. No asumir que la licencia de un repositorio cubre automáticamente submódulos, blobs o archivos importados.
3. Mantener avisos de copyright y archivos LICENSE cuando corresponda.
4. Documentar los parches derivados y su archivo de origen.
5. Antes de distribuir binarios, revisar obligaciones de todas las dependencias enlazadas estática o dinámicamente.

Referencias: [mGBA](https://github.com/mgba-emu/mgba), [ps3gba](https://github.com/Khoxle21/ps3gba), [PSL1GHT](https://github.com/ps3dev/PSL1GHT), [rsxkit](https://github.com/ricowp81/rsxkit), [spukit](https://github.com/ricowp81/spukit), [Salsa64](https://github.com/ricowp81/Salsa64).
