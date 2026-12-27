# Estado del proyecto

**Actualizado:** 2026-12-27  
**Estado:** mGBA ejecuta juegos GBA en PS3 real con vídeo RSX/GPU visible, controles y audio audible. FAST + GPU es la base de trabajo actual. Pokémon Esmeralda carga desde el selector de ROMs. La mecánica de guardado nativa de FFTA fue probada dentro del juego y el usuario confirma que está resuelta.

## Funciones confirmadas

- Vídeo: imagen visible en TV mediante RSX/GPU con escalado.
- Core: ROM GBA cargada y ejecutada en PS3 real.
- Controles: DualShock 3 integrado.
- Audio: tono diagnóstico y audio integrado de mGBA audibles en PS3.
- Selector ROM: el log V1 registra 15 ROMs y carga Pokémon Esmeralda desde HDD.
- Guardado FFTA: guardar durante una batalla, volver al menú principal del juego y cargar desde el propio juego; recuperación confirmada por el usuario.

## Rendimiento

- FAST + GPU es la base funcional que debe preservarse.
- Los logs muestran presentación cercana a 59.9 FPS; no es una medición suficiente de velocidad GBA real.
- El usuario sigue percibiendo lentitud. El objetivo de velocidad plena sostenida no está demostrado.
- No sustituir la ruta GPU funcional por variantes CPU/GPU antiguas que presentaron regresiones visuales.

## Frontend y texto

### Lo que funciona
- El selector V1 escanea ROMs y carga Pokémon Esmeralda.
- El log registra como ROM seleccionada: `/dev_hdd0/ROMS/Pokémon - Edición Esmeralda (Spain).gba`.
- La ruta HDD documentada es `/dev_hdd0/ROMS`. USB debe seguir siendo una fuente admitida.

### Defectos comunicados
- Los acentos y algunos caracteres de los nombres de ROM no se conservan.
- Los nombres pueden perder caracteres.
- La fuente es demasiado grande y los títulos largos quedan recortados.
- Se desea cobertura de español y japonés.

### Auditoría pendiente de incorporación
- El PDF **Auditoría de fuentes del frontend — mGBA-to-PS3** está almacenado en la raíz del repositorio.
- Aún no se ha podido extraer y verificar su contenido en esta revisión; por eso no se atribuye una causa raíz ni se presentan sus recomendaciones como conclusiones confirmadas.
- Próximo paso: leer el PDF completo, identificar cada archivo/función que menciona, contrastar con el código fuente y registrar hallazgos reproducibles antes de modificar la implementación.

## Guardados

- El guardado nativo de FFTA está resuelto según confirmación del usuario.
- No implementar save states ni cheats; solo los mecanismos nativos de cada juego.
- `SAVE_RENAME_FAILED` corresponde a una prueba técnica antigua e independiente. Mantenerlo como histórico, no como bloqueo actual.

## Próximas tareas

1. Medir velocidad real del core y separar core, sincronización de vídeo y audio.
2. Revisar el PDF de auditoría de fuentes/texto y contrastar cada hallazgo con el código.
3. Corregir codificación, conversión de nombres, cobertura de glifos y dimensionamiento/recorte del texto según evidencia.
4. Probar nombres con áéíóúüñÑ, símbolos y japonés; comprobar también archivos desde USB.
5. Mantener pruebas reales en PS3 y registrar build, pasos y resultado.

## Criterios de aceptación de texto

- Los nombres de ROM conservan exactamente los caracteres del nombre del archivo.
- Se visualizan correctamente á, é, í, ó, ú, ü, ñ y Ñ.
- Se comprueba la cobertura japonesa con una muestra explícita.
- El tamaño de fuente permite mostrar títulos largos sin recorte indebido; si no caben, aplicar una estrategia de layout deliberada, no truncar bytes UTF-8.
- La navegación HDD/USB no se rompe.
