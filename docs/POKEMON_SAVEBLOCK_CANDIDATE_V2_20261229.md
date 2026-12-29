# Pokémon SaveBlock Candidate Reader V2 — 2026-12-29

## Objetivo
Inspeccionar de forma estrictamente read-only los valores de 32 bits alineados almacenados en IWRAM que parezcan apuntar a EWRAM. La intención es localizar candidatos para los punteros dinámicos de SaveBlock1/SaveBlock2 sin reutilizar direcciones absolutas obtenidas de una ROM distinta.

## Perfil de entrada
La prueba solo activa el escaneo cuando coinciden simultáneamente:
- Game Code: BPES
- Revisión: 0
- Tamaño: 16 MiB
- SHA-1 observado en la consola del usuario: FE1558A3DCB0360AB558968E09B690888B846DD9

Este identificador valida que se está ejecutando la misma imagen observada; no demuestra que las direcciones internas coincidan con un ELF de decompilación ni con otra edición.

## Qué hace
- Reutiliza la enumeración read-only de EWRAM e IWRAM de V1.
- Después de cada 600 frames, lee IWRAM como bytes little-endian y busca palabras alineadas cuyo valor caiga dentro del rango EWRAM.
- Registra dirección del slot IWRAM, valor candidato, desplazamiento dentro de EWRAM y desplazamiento módulo 128.
- Emite el conjunto inicial y vuelve a emitirlo solo si cambia su hash o el número de candidatos.
- Limita el detalle a 64 candidatos por informe; el total y el indicador de truncamiento permiten detectar si hay más.
- No escribe en RAM, no cambia SaveBlocks y no interpreta todavía los candidatos como SaveBlock1/2.
- Mantiene FAST + GPU, el navegador ROM y los controles existentes.

## Interpretación
Un valor que apunta a EWRAM es solo un candidato. Para identificar los punteros gSaveBlock1Ptr y gSaveBlock2Ptr hace falta correlacionar las direcciones con estructuras y datos observables del juego. El hecho de que dos candidatos compartan el desplazamiento módulo 128 puede ser una pista del desplazamiento aleatorio común, pero no es prueba suficiente.

## Archivos únicos
- Rama: experiment/pokemon-saveblock-candidate-v2-20261229
- Workflow: .github/workflows/pokemon-saveblock-candidate-v2.yml
- PKG/artifact: nombres con el ID de ejecución de GitHub Actions.
- Log PS3: mgba_ps3_pokemon_saveblock_candidate_v2_20261229_<sysGetSystemTime>.txt; el sufijo cambia en cada lanzamiento, evitando sobrescribir una ejecución anterior.
- APPID: MGBA00021, separado de V1 (MGBA00020).

## Criterio de aceptación
Primero debe compilar CI. Después se instala como aplicación diagnóstica independiente y se ejecuta en PS3 con BPES Rev0. El resultado se considera útil solo si aparecen candidatos estables y luego pueden asociarse a coordenadas/mapa/equipo mediante una validación independiente. No se debe presentar ningún candidato como puntero SaveBlock confirmado antes de esa correlación.
