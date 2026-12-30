# Pokémon Esmeralda — catálogo de mapas, entrenadores y objetos para DexNav

**Documento de investigación:** 2026-12-30  
**Proyecto:** `Yankeeweb/mGBA-to-PS3`  
**Estado:** inventario preliminar basado en guías públicas; pendiente de verificación contra los datos de la ROM española BPES Rev 0.  
**Propósito:** servir como fuente de referencia para diseñar el lector de mundo/DexNav. No es todavía una tabla de eventos lista para leer directamente desde RAM.

---

## 1. Alcance y reglas de fiabilidad

Este documento reúne:
- El índice de mapas y zonas de Hoenn.
- Las ubicaciones de objetos ocultos descritas por la FAQ de Itemfinder de GameFAQs.
- Los ejemplos de entrenadores, objetos visibles y progresión descritos por Guías Nintendo.
- La lógica técnica de flags de entrenadores y objetos ocultos documentada por el proyecto de descompilación `pret/pokeemerald`.

**Importante:** las guías describen el juego desde la perspectiva del jugador; no proporcionan necesariamente coordenadas de tiles, IDs de mapa internos, IDs de entrenador ni números de flag. Esos campos se deben extraer del código/datos de Esmeralda y validar contra la ROM BPES española. No inventar ni deducir IDs a partir del orden de una guía.

### Etiquetas de evidencia

- **GUÍA:** ubicación o descripción escrita en una guía.
- **CÓDIGO:** comportamiento respaldado por la implementación de `pokeemerald`.
- **PENDIENTE-ROM:** requiere contrastar con mapas/scripts/flags de la ROM concreta.
- **NO LISTADO:** la FAQ consultada declara expresamente que no hay objetos ocultos en esa zona. No significa que no existan objetos visibles, NPCs o regalos.

---

## 2. Fuentes principales

### Guías y recorridos

1. [Guías Nintendo — Pokémon Edición Esmeralda, índice de zonas](https://www.guiasnintendo.com/1_GAMEBOY_ADVANCE/Pokemon_Esmeralda/pok_esmeralda_SP/zonas.html)  
   Índice alfabético de zonas y rutas. Incluye rutas 101–134 y lugares interiores.

2. [Guías Nintendo — Primera medalla / recorrido inicial](https://www.guiasnintendo.com/1_GAMEBOY_ADVANCE/Pokemon_Esmeralda/pok_esmeralda_SP/paso3.html)  
   Describe Ruta 102, Ciudad Petalia, Ruta 104, Bosque Petalia y Ciudad Férrica. Ejemplos: entrenadores en Ruta 102; Poké Ball en un sector elevado de Ruta 104; recluta del Equipo Aqua en Bosque Petalia; NPC que entrega una MT; dos entrenadores y combate doble de gemelas en la parte superior de Ruta 104.

3. [GameFAQs — Itemfinder FAQ, Liquefy (versión C, 22-11-2014)](https://gamefaqs.gamespot.com/gba/921905-pokemon-emerald-version/faqs/53176)  
   La FAQ declara un total de **109 objetos ocultos** y los enumera por ubicación. Explica el funcionamiento del Buscaobjetos y ofrece descripciones espaciales. Es la fuente principal de este inventario de objetos ocultos.

4. [GameFAQs — Itemfinder Guide, Pidgeotto](https://gamefaqs.gamespot.com/gba/921905-pokemon-emerald-version/faqs/27793)  
   Recorrido alternativo con descripciones adicionales de objetos ocultos, por ejemplo en Bosque Petalia y Ruta 104.

5. [GameFAQs — Guide and Walkthrough, Paradisio](https://gamefaqs.gamespot.com/gba/921905-pokemon-emerald-version/faqs/22455)  
   Incluye secciones de entrenadores y sus equipos por zona. Útil como fuente secundaria para completar nombres, clases y equipos; requiere cotejo con el juego.

6. [GameFAQs — Items Guide, RAMS](https://gamefaqs.gamespot.com/gba/921905-pokemon-emerald-version/faqs/22721)  
   Índice general de objetos y ubicaciones. No debe confundirse con un inventario exclusivo de objetos ocultos.

7. [GameFAQs — Harvest Guide, Califer](https://gamefaqs.gamespot.com/gba/921905-pokemon-emerald-version/faqs/57830)  
   Recorrido por zonas con objetos visibles, ocultos, regalos y bayas. Útil para contrastar categorías.

### Referencias técnicas

8. [pret/pokeemerald — item_use.c: ItemfinderCheckForHiddenItems](https://github.com/pret/pokeemerald/blob/master/src/item_use.c)  
   El Buscaobjetos recorre los eventos de fondo del mapa, filtra los eventos de tipo objeto oculto y comprueba el flag de recogida. También limita la detección a un área alrededor del jugador.

9. [pret/pokeemerald — macros de mapas y objetos ocultos](https://github.com/pret/pokeemerald/blob/master/asm/macros/map.inc)  
   La macro `bg_hidden_item_event` declara coordenadas, objeto y flag. El flag se almacena relativo a `FLAG_HIDDEN_ITEMS_START`.

10. [pret/pokeemerald — trainer_battle.inc](https://github.com/pret/pokeemerald/blob/master/data/scripts/trainer_battle.inc) y [event.inc](https://github.com/pret/pokeemerald/blob/master/asm/macros/event.inc)  
    Los scripts comprueban el flag del entrenador y distinguen el comportamiento previo y posterior a la derrota.

11. [pret/pokeemerald — battle_setup.c](https://github.com/pret/pokeemerald/blob/master/src/battle_setup.c)  
    Expone las funciones de consulta y modificación de flags de entrenadores. En el juego normal, el flag se asocia al ID del entrenador más la base `TRAINER_FLAGS_START`.

---

## 3. Índice maestro de mapas

El índice de Guías Nintendo enumera las siguientes rutas y zonas. Esta lista sirve para organizar la base de datos; **no implica que cada zona tenga entrenadores u objetos ocultos**.

### Rutas

- Ruta 101
- Ruta 102
- Ruta 103
- Ruta 104
- Ruta 105
- Ruta 106
- Ruta 107
- Ruta 108
- Ruta 109
- Ruta 110
- Ruta 111
- Ruta 112
- Ruta 113
- Ruta 114
- Ruta 115
- Ruta 116
- Ruta 117
- Ruta 118
- Ruta 119
- Ruta 120
- Ruta 121
- Ruta 122
- Ruta 123
- Ruta 124
- Ruta 125
- Ruta 126
- Ruta 127
- Ruta 128
- Ruta 129
- Ruta 130
- Ruta 131
- Ruta 132
- Ruta 133
- Ruta 134

### Ciudades y pueblos

- Villa Raíz
- Pueblo Escaso
- Ciudad Petalia
- Ciudad Férrica
- Pueblo Azuliza
- Ciudad Portual
- Ciudad Malvalona
- Pueblo Verdegal
- Pueblo Lavacalda
- Pueblo Pardal
- Ciudad Arborada
- Ciudad Calagua
- Ciudad Algaria
- Pueblo Oromar
- Ciudad Colosalia
- Arrecípolis

### Otras zonas e interiores

- Bosque Petalia
- Cueva Granito
- Túnel Fervergal
- Cueva Insular
- Nao Abandonada
- Malvalanova (Generador)
- Instituto Meteorológico
- Cascada Meteoro
- Monte Cenizo
- Senda Ígnea
- Desfiladero
- Ruinas Desierto
- Torre Espejismo
- Gruta Desértica
- Cueva Cambiante
- Cueva Cardumen
- Monte Pírico
- Guarida Magma
- Guarida Aqua
- Zona Safari
- Cueva Taller
- Caverna Abisal
- Tumba Antigua
- Cámara Sellada
- Pilar Celeste
- Calle Victoria
- Cueva Marina
- Cueva Terrena
- Isla Espejismo
- Frente de Batalla
- S.S. Marea
- Casa Treta

> Los nombres anteriores siguen el índice de Guías Nintendo; pueden diferir de nombres internos de mapas o de la localización exacta de la ROM española. La lista debe convertirse después a pares internos `mapGroup/mapNum`.

---

## 4. Inventario de objetos ocultos por zona

Fuente principal: FAQ de Liquefy. Se conservan los nombres de objeto en inglés cuando así aparecen en la FAQ; la localización española se añadirá después de verificar los nombres de la ROM BPES. Las descripciones son referencias espaciales humanas, **no coordenadas de tile**.

| Zona | Objeto oculto | Descripción de la guía | Evidencia / estado |
|---|---|---|---|
| Villa Raíz | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Ruta 101 | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Pueblo Escaso | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Ruta 103, primer sector | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Ruta 102 | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Ciudad Petalia | Rare Candy | Sector sur, cerca de la esquina sudeste del agua; requiere Surf. | GUÍA / PENDIENTE-ROM |
| Ruta 104, primer sector | Antidote | Esquina de la zona de arena, al oeste del niño corredor. | GUÍA / PENDIENTE-ROM |
| Ruta 104, primer sector | Heart Scale | Centro de la arena, entre el niño corredor y dos hombres que miran al mar. | GUÍA / PENDIENTE-ROM |
| Ruta 104, primer sector | Potion | Esquina noroeste de la arena. | GUÍA / PENDIENTE-ROM |
| Bosque Petalia | Poké Ball | Sector oeste, al sur de Bug Catcher James, hueco en una esquina de los parches de hierba. | GUÍA / PENDIENTE-ROM |
| Bosque Petalia | TinyMushroom | Sector norte, final de un camino sin salida. | GUÍA / PENDIENTE-ROM |
| Bosque Petalia | TinyMushroom | Sector este, hueco al sudoeste de un área de hierba. | GUÍA / PENDIENTE-ROM |
| Bosque Petalia | Potion | Cerca de la esquina sudeste, hueco entre parches de hierba. | GUÍA / PENDIENTE-ROM |
| Ruta 104, segundo sector | Poké Ball | Detrás de Pretty Petal Flower Shop, hueco sudoeste entre parches de hierba. | GUÍA / PENDIENTE-ROM |
| Ruta 104, segundo sector | Super Potion | Detrás de Pretty Petal Flower Shop, hueco hacia el nordeste entre parches de hierba. | GUÍA / PENDIENTE-ROM |
| Ciudad Férrica | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Ruta 116 | Super Potion | Zona central elevada, al final de un camino sin salida; acceso con Cut. | GUÍA / PENDIENTE-ROM |
| Ruta 116 | BlackGlasses | Cerca de la esquina sudeste, inmediatamente al norte del árbol de la derecha. | GUÍA / PENDIENTE-ROM |
| Túnel Fervergal | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Pueblo Azuliza | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Ruta 106 | Heart Scale | Esquina sudeste de la arena, al sudeste de Fisherman Ned. | GUÍA / PENDIENTE-ROM |
| Ruta 106 | Stardust | Zona central, al nordeste de Fisherman Elliot, en una roca aislada. | GUÍA / PENDIENTE-ROM |
| Ruta 106 | Poké Ball | Zona central, esquina de arena al noroeste de Fisherman Elliot. | GUÍA / PENDIENTE-ROM |
| Cueva Granito | Everstone | Segundo subsuelo, zona central, sobre área rectangular elevada. | GUÍA / PENDIENTE-ROM |
| Cueva Granito | Everstone | Segundo subsuelo, sala nordeste; acceso con Mach Bike. | GUÍA / PENDIENTE-ROM |
| Ruta 109 | Revive | Zona central de arena, al oeste del desembarco del barco de Mr. Briney. | GUÍA / PENDIENTE-ROM |
| Ruta 109 | Ether | Zona central de arena, al sudeste del Tuber que entrega Soft Sand. | GUÍA / PENDIENTE-ROM |
| Ruta 109 | Heart Scale | Cerca de la esquina nordeste, inmediatamente al norte del anciano. | GUÍA / PENDIENTE-ROM |
| Ruta 109 | Heart Scale | Sector oeste, al sur de Sailor Edmond, bajo la sombra de una sombrilla verde. | GUÍA / PENDIENTE-ROM |
| Ruta 109 | Great Ball | Sector oeste, al sur de Seashore House, dentro de una balsa azul. | GUÍA / PENDIENTE-ROM |
| Ruta 109 | Heart Scale | Cerca de la esquina sudoeste, en el banco de arena con la pareja joven, delante de Mel. | GUÍA / PENDIENTE-ROM |
| Ciudad Portual | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Ruta 110 | Full Heal | Sector este, al nordeste de Youngster Timmy, al norte del cartel, hueco entre hierbas. | GUÍA / PENDIENTE-ROM |
| Ruta 110 | Great Ball | Sector este, al norte del lugar del combate con el rival y al sur del cartel. | GUÍA / PENDIENTE-ROM |
| Ruta 110 | Revive | Sector este, al norte del lugar del combate con el rival y al este del cartel. | GUÍA / PENDIENTE-ROM |
| Ruta 110 | Poké Ball | Sector oeste, al noroeste del Ether, hueco entre hierbas. | GUÍA / PENDIENTE-ROM |
| Ruta 103, segundo sector | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Ciudad Malvalona | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Ruta 117 | Repel | Esquina sudoeste. | GUÍA / PENDIENTE-ROM |
| Pueblo Verdegal | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Ruta 105 | Big Pearl | Sector oeste, entre Ruin Maniac Andres y Bird Keeper Josue, junto a cuatro árboles. Exclusivo de Esmeralda según la FAQ. | GUÍA / PENDIENTE-ROM |
| Ruta 105 | Heart Scale | Cerca de la esquina sudoeste, en el banco de arena de dos casillas. | GUÍA / PENDIENTE-ROM |
| Cueva Insular | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Ruta 107 | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Ruta 108 | Rare Candy | Sector sur, frente a la Nao Abandonada, al sudeste de Swimmer Tara, en una roca cerca de agua poco profunda. | GUÍA / PENDIENTE-ROM |
| Nao Abandonada | Room 1 Key | Room 3, cerca de la esquina nordeste. | GUÍA / PENDIENTE-ROM |
| Nao Abandonada | Room 4 Key | Room 1, sector oeste. | GUÍA / PENDIENTE-ROM |
| Nao Abandonada | Room 6 Key | Room 4, esquina noroeste. | GUÍA / PENDIENTE-ROM |
| Nao Abandonada | Room 2 Key | Room 5, cerca del sector sur. | GUÍA / PENDIENTE-ROM |
| Malvalanova | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Ruta 118 | Heart Scale | Esquina sudoeste, roca al oeste de Fisherman Wade. | GUÍA / PENDIENTE-ROM |
| Ruta 118 | Iron | Sector este del agua, esquina de arena, dentro de una roca. | GUÍA / PENDIENTE-ROM |
| Ruta 119 | Full Heal | Sector sur, al norte de Bug Maniac Taylor, hueco entre hierba alta. | GUÍA / PENDIENTE-ROM |
| Ruta 119 | Calcium | Zona central accesible con Acro Bike, a la izquierda de una cascada, en una flor. | GUÍA / PENDIENTE-ROM |
| Ruta 119 | Ultra Ball | Sector este, zona accesible con Surf, hueco rodeado de hierba alta. | GUÍA / PENDIENTE-ROM |
| Ruta 119 | Max Ether | Sector norte, al pie de una cascada, a la derecha. | GUÍA / PENDIENTE-ROM |
| Instituto Meteorológico | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Ciudad Arborada | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Ruta 120 | Rare Candy | Esquina noroeste; acceso con Cut. | GUÍA / PENDIENTE-ROM |
| Ruta 120 | Revive | Cerca de la esquina nordeste, al noroeste de Bird Keeper Robert, hueco en hierba alta. | GUÍA / PENDIENTE-ROM |
| Ruta 120 | Zinc | Zona central, al sudoeste de Cooltrainer Jennifer, final de camino sin salida en hierba alta. | GUÍA / PENDIENTE-ROM |
| Ruta 120 | Rare Candy | Esquina sudoeste; acceso con Surf. | GUÍA / PENDIENTE-ROM |
| Cueva Taller | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Tumba Antigua | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Ruta 121 | HP Up | Sector sur, al este de Hex Maniac Tammy, final de camino sin salida. | GUÍA / PENDIENTE-ROM |
| Ruta 121 | Nugget | Sector norte, junto a dos flores; zona accesible con Cut. | GUÍA / PENDIENTE-ROM |
| Ruta 121 | Full Heal | Cerca de la esquina nordeste, al final de un camino sin salida. | GUÍA / PENDIENTE-ROM |
| Ruta 121 | Max Revive | Extremo este, entre Cooltrainer Marcel y Cooltrainer Cristin, hueco entre hierbas. Exclusivo de Esmeralda según la FAQ. | GUÍA / PENDIENTE-ROM |
| Zona Safari, primer sector | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Ciudad Calagua | PP Up | Cerca de la esquina nordeste, en roca aislada sobre arena poco profunda. | GUÍA / PENDIENTE-ROM |
| Ciudad Calagua | Poké Ball | Cerca de la esquina sudeste, en una roca al nordeste del faro (la FAQ marca la referencia con duda). | GUÍA / PENDIENTE-ROM |
| Ciudad Calagua | Heart Scale | Sector sur, en la arena, roca aislada más occidental. | GUÍA / PENDIENTE-ROM |
| Ruta 122 | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Monte Pírico | Max Ether | Exterior, aproximadamente a mitad de camino hacia la cima, final de camino sin salida, marcador de piedra amarillento. | GUÍA / PENDIENTE-ROM |
| Monte Pírico | Ultra Ball | Exterior, esquina noroeste, final de camino largo sin salida, marcador de piedra amarillento. | GUÍA / PENDIENTE-ROM |
| Monte Pírico | Zinc | Cima, esquina sudoeste, marcador de piedra amarillento más al sudoeste. | GUÍA / PENDIENTE-ROM |
| Monte Pírico | Rare Candy | Cima, cerca de la esquina nordeste, final de camino corto sin salida, parche de hierba. | GUÍA / PENDIENTE-ROM |
| Ruta 123 | PP Up | Extremo este, a la derecha de Ninja Boy Jonas y Parasol Lady Kayley. Exclusivo de Esmeralda según la FAQ. | GUÍA / PENDIENTE-ROM |
| Ruta 123 | Rare Candy | Esquina sudeste. Exclusivo de Esmeralda según la FAQ. | GUÍA / PENDIENTE-ROM |
| Ruta 123 | Hyper Potion | Sector sur, al este de Hex Maniac Kindra y Collector Ed, dentro de una roca. | GUÍA / PENDIENTE-ROM |
| Ruta 123 | Super Repel | Sector norte, al oeste del huerto de bayas, hueco entre parches de hierba. | GUÍA / PENDIENTE-ROM |
| Ruta 123 | Revive | Esquina noroeste, detrás de los huertos de bayas. | GUÍA / PENDIENTE-ROM |
| Guarida Magma | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Guarida Aqua | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Ruta 124 | Heart Scale | Cerca de la esquina sudeste, al sur de la casa, en el fondo marino. | GUÍA / PENDIENTE-ROM |
| Ruta 124 | Big Pearl | Sector sudeste, al sudoeste de la casa, en el fondo marino. | GUÍA / PENDIENTE-ROM |
| Ruta 124 | Pearl | Sector este, al noroeste de la casa, en el fondo marino. | GUÍA / PENDIENTE-ROM |
| Ruta 124 | Heart Scale | Zona central, al noroeste de Swimmer Jenny, en el fondo marino. | GUÍA / PENDIENTE-ROM |
| Ruta 124 | Calcium | Sector norte, en el fondo marino. | GUÍA / PENDIENTE-ROM |
| Ruta 124 | Carbos | Zona central, al sur de Swimmer Spencer, fondo marino, hueco entre algas. | GUÍA / PENDIENTE-ROM |
| Ruta 124 | Green Shard | Sector oeste, al sudeste de Swimmer Declan, fondo marino, hueco entre algas. | GUÍA / PENDIENTE-ROM |
| Ruta 125 | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Cueva Cardumen | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Ruta 127 | Red Shard | Cerca de la esquina nordeste, al este de Fisherman Roger, bajo el agua, en una roca. | GUÍA / PENDIENTE-ROM |
| Ruta 127 | HP Up | Cerca del centro, al nordeste de Triathlete Camden, bajo el agua, en una roca. | GUÍA / PENDIENTE-ROM |
| Ruta 127 | Star Piece | Sector oeste, bajo el agua, en una roca. | GUÍA / PENDIENTE-ROM |
| Ruta 127 | Heart Scale | Sector sur, bajo el agua, en una roca. | GUÍA / PENDIENTE-ROM |
| Ruta 128 | Heart Scale | Sector norte, un paso al este de Cooltrainer Ruben. | GUÍA / PENDIENTE-ROM |
| Ruta 128 | Pearl | Zona central, al noroeste de Triathlete Katelyn, bajo el agua, en una roca. | GUÍA / PENDIENTE-ROM |
| Ruta 128 | Heart Scale | Zona central, en una isla al noroeste de Fisherman Wayne. | GUÍA / PENDIENTE-ROM |
| Ruta 128 | Heart Scale | Cerca de la esquina sudoeste, en una isla al oeste de Triathlete Isaiah. | GUÍA / PENDIENTE-ROM |
| Ruta 128 | Elixir | Nivel inferior con agua, sector norte, sobre la cascada, pequeña alcoba al este del agua. | GUÍA / PENDIENTE-ROM |
| Cueva Cambiante | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Gruta Desértica | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Zona Safari, segundo sector | Zinc | Sector norte, repisa elevada, pequeña alcoba. Exclusivo de Esmeralda según la FAQ. | GUÍA / PENDIENTE-ROM |
| Zona Safari, segundo sector | Rare Candy | Cerca de la esquina nordeste, entre dos rocas. Exclusivo de Esmeralda según la FAQ. | GUÍA / PENDIENTE-ROM |
| Zona Safari, segundo sector | Full Restore | Cerca de la esquina sudeste, hueco entre parches de hierba. Exclusivo de Esmeralda según la FAQ. | GUÍA / PENDIENTE-ROM |
| Zona Safari, segundo sector | PP Up | Sector sur, hueco entre parches de hierba. Exclusivo de Esmeralda según la FAQ. | GUÍA / PENDIENTE-ROM |
| Cueva Terrena | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Cueva Marina | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| S.S. Marea | Leftovers | Nivel inferior, esquina noroeste. | GUÍA / PENDIENTE-ROM |
| Frente de Batalla | Ninguno listado | La FAQ indica “Nothing”. | GUÍA / NO LISTADO |
| Cueva Taller / Artisan Cave | Iron | Sector sur, roca norte de dos rocas. Exclusivo de Esmeralda según la FAQ. | GUÍA / PENDIENTE-ROM |
| Cueva Taller / Artisan Cave | Protein | Esquina noroeste, roca norte de dos rocas. Exclusivo de Esmeralda según la FAQ. | GUÍA / PENDIENTE-ROM |
| Cueva Taller / Artisan Cave | Calcium | Sector norte, terreno elevado, roca derecha de dos rocas. Exclusivo de Esmeralda según la FAQ. | GUÍA / PENDIENTE-ROM |
| Cueva Taller / Artisan Cave | Zinc | Sector este, al norte del HP Up, cráter, dentro de una roca. Exclusivo de Esmeralda según la FAQ. | GUÍA / PENDIENTE-ROM |

**Nota sobre el recuento:** la FAQ declara 109 objetos ocultos. Esta tabla es una transcripción estructurada de las entradas de ubicación recuperadas en la consulta; antes de tratarla como inventario cerrado hay que cotejar el recuento y las entradas restantes directamente con la FAQ completa y con los eventos de la ROM. Las zonas marcadas “Nothing” solo reflejan lo que esa FAQ reporta.

---

## 5. Entrenadores: catálogo inicial y campos necesarios

Las guías de recorrido sirven para identificar presencia y orden aproximado de entrenadores, pero las listas completas de nombres, equipos y niveles se deben cotejar con los scripts/datos de entrenador de Esmeralda.

### Ejemplos confirmados por Guías Nintendo

| Zona | Entrenadores / evento | Información disponible | Evidencia |
|---|---|---|---|
| Ruta 102 | Varios entrenadores del recorrido | La guía indica que varios entrenadores retan al jugador en el camino hacia Ciudad Petalia; no enumera aquí sus nombres ni equipos. | GUÍA |
| Bosque Petalia | Recluta del Equipo Aqua | Combate obligatorio para continuar el recorrido. | GUÍA |
| Ruta 104, sector superior | Dos entrenadores | La guía indica dos entrenadores en el sector superior. | GUÍA |
| Ruta 104, puente | Pareja de gemelas | Combate doble para cruzar el puente si el equipo tiene al menos dos Pokémon. | GUÍA |
| Gimnasio de Ciudad Férrica | Un entrenador y una pareja de entrenadores | Antes de Petra se combate contra un entrenador individual y otros dos juntos. | GUÍA |

### Fuente secundaria para equipos

La FAQ de Paradisio en GameFAQs contiene secciones tituladas “TRAINERS” y “BIKE ROUTE TRAINERS”, con nombres, especies y niveles. Debe usarse como índice auxiliar, no como fuente única de verdad. Los equipos pueden depender de la progresión, rematches o diferencias entre versiones.

### Modelo de registro recomendado

Cada entrenador debería convertirse en un registro con:

| Campo | Descripción |
|---|---|
| `game_version` | Esmeralda; indicar región/revisión cuando se conozca. |
| `map_group`, `map_num` | Identidad interna del mapa. |
| `local_object_id` | ID del objeto/NPC en el mapa. |
| `trainer_id` | ID de entrenador usado por el script. |
| `trainer_class`, `trainer_name` | Clase y nombre localizados. |
| `x`, `y`, `elevation` | Coordenadas del evento. |
| `view_radius` | Radio de detección si corresponde. |
| `party` | Pokémon, niveles y datos de combate aplicables. |
| `defeat_flag` | Flag de derrota verificado. |
| `rematch_data` | Datos de revancha, si existen. |
| `source`, `confidence` | Procedencia y grado de verificación. |

---

## 6. Lógica de estados para el DexNav

No usar una sola variable “encontrado/disponible” para todo. La guía y el código distinguen estados diferentes.

### Entrenadores

- **DISPONIBLE:** entrenador presente/activo en el mapa y flag de derrota apagado.
- **ENCONTRADO:** el DexNav registró que el jugador lo detectó/localizó durante la sesión o mediante un dato persistente propio. No asumir que existe un flag nativo de “descubierto”.
- **DERROTADO:** flag de entrenador activado.
- **NO_ACTIVO / CONDICIONAL:** objeto de mapa oculto por un script/flag, evento de historia o condición de aparición. No anunciarlo como disponible hasta resolver esa condición.

El flag de derrota no demuestra por sí solo que el entrenador esté actualmente visible en el mapa: se deben leer también los objetos activos y condiciones del mapa.

### Objetos ocultos

- **DISPONIBLE:** evento de objeto oculto presente en el mapa y flag de recogida apagado.
- **ENCONTRADO:** el Itemfinder lo detectó o el DexNav lo localizó; puede ser una marca de sesión del DexNav si el juego no persiste ese descubrimiento.
- **RECOGIDO:** flag de recogida activado.
- **NO_ACTIVO / CONDICIONAL:** el evento no está activo por condiciones de historia/mapa.

En `pokeemerald`, el Itemfinder recorre los eventos de fondo del mapa, filtra los de tipo objeto oculto y comprueba el flag correspondiente. La detección está limitada a una ventana alrededor del jugador; por eso un objeto puede estar disponible en el mapa pero no ser detectable desde la posición actual.

### Objetos visibles, bayas y regalos

Mantenerlos en categorías separadas:
- `VISIBLE_ITEM`: objeto en Poké Ball/objeto del suelo.
- `HIDDEN_ITEM`: evento de objeto oculto.
- `BERRY_TREE`: árbol o parcela de bayas.
- `NPC_GIFT`: regalo de personaje.
- `REWARD`: recompensa de combate, misión o evento.
- `SHOP`: objeto comprable; no es un pickup del mapa.

No aplicar a todas las categorías la misma lógica de flag.

---

## 7. Reglas para convertir la guía en datos utilizables

1. Mantener el nombre de guía y el nombre localizado en campos separados.
2. No inventar coordenadas a partir de frases como “cerca de la esquina”.
3. Extraer coordenadas, IDs y flags desde los datos de mapas/scripts de `pret/pokeemerald` y validarlos contra BPES Rev 0.
4. Tratar la FAQ como referencia de ubicación, no como fuente de offsets RAM.
5. Verificar por separado objetos visibles, ocultos, bayas, regalos y recompensas.
6. Confirmar si cada registro es exclusivo de Esmeralda o compartido con Rubí/Zafiro.
7. Conservar una URL/fuente y un nivel de confianza por registro.
8. No mostrar “encontrado” si solo sabemos que el objeto existe en el mapa.
9. Para entrenadores, diferenciar flag de derrota de visibilidad/actividad del NPC.
10. No escribir en RAM ni modificar el guardado nativo durante las pruebas del lector.

---

## 8. Plan de trabajo para completar el catálogo

### Fase A — completar inventario documental
- Recuperar y cotejar las 109 entradas completas de la FAQ de Liquefy.
- Extraer de GameFAQs los entrenadores por ruta y sus equipos.
- Completar objetos visibles, bayas, regalos y recompensas con guías secundarias.
- Resolver diferencias de nombres entre inglés y español.

### Fase B — datos internos de mapas
- Obtener los archivos de mapas, eventos y scripts de la revisión de Esmeralda de referencia.
- Extraer eventos de objetos ocultos: mapa, coordenadas, objeto, cantidad y flag.
- Extraer objetos/NPCs entrenadores: coordenadas, local ID, trainer ID, radio y script.
- Extraer condiciones de aparición y scripts de progreso.

### Fase C — validar contra BPES Rev 0
ROM objetivo reportada para el proyecto:
- Región/idioma: español.
- Revisión: BPES Rev 0.
- Tamaño: 16 MiB.
- SHA-1: `FE1558A3DCB0360AB558969E09B690888B846DD9`.

Comprobar que el contenido de mapas/scripts coincide con la ROM. No asumir que offsets, IDs o estructuras de una ROM inglesa se aplican sin verificación.

### Fase D — lector de mundo V10
- Leer los seis slots del equipo.
- Leer mapa y coordenadas actuales.
- Leer eventos activos del mapa.
- Leer flags de entrenadores y objetos ocultos.
- Emitir un log de solo lectura con conteos y ejemplos.
- Medir el coste del lector por separado del tiempo de CPU del emulador.
- Mantener intacta la base FAST+GPU, vídeo, audio y controles.

---

## 9. Limitaciones conocidas

- Las FAQs de GameFAQs pueden ser antiguas, contener errores o describir referencias espaciales ambiguas.
- Guías Nintendo es útil para el recorrido en español, pero no es un volcado exhaustivo de todos los eventos de cada mapa.
- El índice de zonas no equivale a un listado de eventos.
- Los nombres ingleses de la FAQ deben localizarse con la ROM española antes de mostrarlos al usuario.
- La implementación de `pret/pokeemerald` es una referencia técnica de la misma familia de juego, pero sus identificadores/offsets no se deben trasladar directamente a la ROM BPES sin auditoría.
- La lista de 109 objetos ocultos necesita una verificación de integridad antes de declararse completa.

---

## 10. Próximo entregable técnico

El siguiente documento derivado debería ser un catálogo estructurado (JSON/CSV) generado a partir de los datos internos de mapas, no transcrito manualmente de guías. Campos mínimos:

```json
{
  "game": "Pokemon Emerald",
  "rom_sha1": "FE1558A3DCB0360AB558969E09B690888B846DD9",
  "map": {
    "map_group": null,
    "map_num": null,
    "guide_name_es": null
  },
  "events": [
    {
      "type": "HIDDEN_ITEM",
      "x": null,
      "y": null,
      "elevation": null,
      "item": null,
      "quantity": null,
      "flag_id": null,
      "guide_description": null,
      "source_url": null,
      "verification": "PENDING_ROM"
    }
  ]
}
```

Este esquema es ilustrativo; los valores `null` indican datos que todavía no fueron verificados y no deben sustituirse por estimaciones.


---

## 11. Nueva fuente prioritaria: listas de entrenadores extraídas de la ROM

**Actualización de investigación: 2026-12-30.**

Se incorpora [Almar's Guides — Pokémon Emerald Trainer Lists](https://almarsguides.com/retro/walkthroughs/gba/games/pokemonemerald/misc/lists/). La propia web explica que muchas entradas se obtuvieron examinando directamente los archivos de la ROM y que se verificaron con fuentes adicionales. Es una fuente de mucho mayor valor para el catálogo de entrenadores que una guía narrativa, aunque no reemplaza la auditoría de BPES Rev 0.

Páginas alfabéticas consultadas:

- [Trainers A](https://almarsguides.com/retro/walkthroughs/gba/games/pokemonemerald/misc/lists/trainers-a/)
- [Trainers B-C](https://almarsguides.com/retro/walkthroughs/gba/games/pokemonemerald/misc/lists/trainers-b-c/)
- [Trainers D-E](https://almarsguides.com/retro/walkthroughs/gba/games/pokemonemerald/misc/lists/trainers-d-e/)
- [Trainers F-G](https://almarsguides.com/retro/walkthroughs/gba/games/pokemonemerald/misc/lists/trainers-f-g/)
- [Trainers H-I](https://almarsguides.com/retro/walkthroughs/gba/games/pokemonemerald/misc/lists/trainers-h-i/)
- [Trainers J-L](https://almarsguides.com/retro/walkthroughs/gba/games/pokemonemerald/misc/lists/trainers-j-l/)
- [Trainers M-O](https://almarsguides.com/retro/walkthroughs/gba/games/pokemonemerald/misc/lists/trainers-m-o/)
- [Trainers P-S](https://almarsguides.com/retro/walkthroughs/gba/games/pokemonemerald/misc/lists/trainers-p-s/)
- [Trainers T-Z](https://almarsguides.com/retro/walkthroughs/gba/games/pokemonemerald/misc/lists/trainers-t-z/)

### Muestra inicial: Ruta 102

La lista ROM-mined permite identificar al menos estos cuatro registros de entrenadores para Ruta 102:

| Nombre | Clase | Equipo publicado | Fuente |
|---|---|---|---|
| Calvin | Joven (Youngster) | Poochyena Nv. 5 | [B-C](https://almarsguides.com/retro/walkthroughs/gba/games/pokemonemerald/misc/lists/trainers-b-c/) |
| Allen | Joven (Youngster) | Zigzagoon Nv. 4; Taillow Nv. 3 | [A](https://almarsguides.com/retro/walkthroughs/gba/games/pokemonemerald/misc/lists/trainers-a/) |
| Rick | Cazabichos (Bug Catcher) | Wurmple Nv. 4; Wurmple Nv. 4 | [P-S](https://almarsguides.com/retro/walkthroughs/gba/games/pokemonemerald/misc/lists/trainers-p-s/) |
| Tiana | Chica (Lass) | Zigzagoon Nv. 4; Shroomish Nv. 4 | [T-Z](https://almarsguides.com/retro/walkthroughs/gba/games/pokemonemerald/misc/lists/trainers-t-z/) |

Esta muestra coincide con el objetivo de la primera zona de prueba: la partida de referencia ya permitió observar a Treecko como Pokémon del jugador y a Zigzagoon/Wurmple en encuentros. Sin embargo, la coincidencia de especies no identifica por sí sola al entrenador ni prueba su flag; la identificación debe hacerse por el ID de entrenador/script y el estado del mapa.

### Cómo interpretar las entradas repetidas

La notación `#1`, `#2`, etc. que aparece en algunos nombres representa equipos/etapas de revancha publicados para ese entrenador. No deben convertirse en NPCs distintos. El catálogo debe separar:

- identidad del entrenador/NPC;
- equipo de primer combate;
- niveles/equipo de revancha según el estado de Match Call;
- flag de derrota inicial;
- datos/flag o condición de revancha.

No asumir que el entrenador reaparece físicamente en el mapa solo porque su entrada tenga un equipo #2–#5. La disponibilidad de revancha debe tratarse como una función distinta de la presencia del NPC original.

### Complemento: PokéNav / Trainer's Eye

- [GameFAQs — Trainer's Eye FAQ](https://gamefaqs.gamespot.com/gba/921905-pokemon-emerald-version/faqs/22417)
- [GameFAQs — Match Call FAQ](https://gamefaqs.gamespot.com/gba/921905-pokemon-emerald-version/faqs/44825)

Estas guías describen la lista de entrenadores registrados y la posibilidad de revancha. Son útiles para diseñar la sección de “rematches”, pero no equivalen al listado completo de todos los NPC entrenadores del mundo.

### Limitaciones de la fuente Almar

- La ubicación suele estar expresada como ruta, ciudad o instalación, no como coordenada.
- Algunos registros no incluyen ubicación.
- Los equipos repetidos son variantes de progresión/revancha, no necesariamente personajes diferentes.
- La página no ofrece por sí sola `mapGroup/mapNum`, `localObjectId`, `trainerId` ni número de flag.
- Los nombres están en inglés y deben mapearse a la localización española de BPES.
- Aunque se indica minería de ROM, no se afirma que la ROM examinada sea exactamente la revisión española BPES Rev 0.

Por eso la clasificación correcta para estos registros es **ROM-REFERENCE / PENDING-BPES**, no “verificado en nuestra ROM”.

### Próximo lote de extracción

1. Convertir las nueve listas alfabéticas en un inventario normalizado, sin duplicar entrenadores por cada nivel de revancha.
2. Agrupar por ubicación y contrastar con los eventos de cada mapa.
3. Añadir las listas de objetos de Almar como contraste independiente del inventario de GameFAQs.
4. Obtener de los datos de mapas/scripts los IDs y coordenadas reales.
5. Verificar el resultado contra BPES Rev 0 antes de generar los datos consumidos por el lector V10.


---

## 12. Extracción de eventos internos: Ruta 102 y Ruta 104

**Actualización técnica: 2026-12-30.** Se inspeccionaron los archivos `data/maps/Route102/map.json`, `data/maps/Route102/scripts.inc`, `data/maps/Route104/map.json`, `data/maps/Route104/scripts.inc` y `data/scripts/item_ball_scripts.inc` de `pret/pokeemerald`. Son datos de referencia de la versión decompilada; aún no son una validación de la ROM española BPES Rev 0.

### Ruta 102 — eventos de mapa

El mapa de referencia contiene nueve plantillas de objetos/NPC:

| Índice de plantilla (0-based) | Evento | Trainer ID de referencia | Coordenadas X,Y | Elevación | Script / dato |
|---:|---|---:|---:|---:|---|
| 1 | Calvin, entrenador | 318 (`TRAINER_CALVIN_1`) | 33,14 | 3 | `Route102_EventScript_Calvin`; trainer sight/tree ID 3 |
| 2 | Rick, entrenador | 615 (`TRAINER_RICK`) | 25,15 | 3 | `Route102_EventScript_Rick`; ID 2 |
| 3 | Tiana, entrenadora | 603 (`TRAINER_TIANA`) | 8,7 | 3 | `Route102_EventScript_Tiana`; ID 3 |
| 8 | Allen, entrenador | 333 (`TRAINER_ALLEN`) | 19,4 | 3 | `Route102_EventScript_Allen`; ID 3 |
| 5 | Objeto visible Potion | — | 11,15 | 3 | `FLAG_ITEM_ROUTE_102_POTION` |
| 6–7 | Dos árboles de bayas | — | 24,2 y 25,2 | 3 | Oran y Pecha |
| 0 y 4 | NPCs no entrenadores | — | 18,11 y 37,4 | 3 | Diálogo |

Los índices de la tabla son posiciones dentro de `object_events`, no IDs globales de entrenador. La herramienta de generación de mapas emite el índice de objeto como `i + 1`; aun así, no se debe confundir ese local ID de objeto con `trainerId`, número de flag o coordenada.

**Objetos ocultos:** `bg_events` solo contiene dos carteles; no hay entradas `hidden_item` en el mapa Route102 de esta referencia. Esto coincide con la FAQ que indica que no lista objetos ocultos para Ruta 102. Sí hay un objeto visible y dos árboles de bayas.

### Ruta 104 — entrenadores, pickups y objetos ocultos

En el archivo de referencia aparecen estos entrenadores con `trainer_type = TRAINER_TYPE_NORMAL`:

| Entrenador / script | Trainer ID de referencia | Coordenadas X,Y | Elevación | Nota |
|---|---:|---:|---:|---|
| Haley | 604 (`TRAINER_HALEY_1`) | 31,24 | 3 | Lass; tiene lógica de revancha/Match Call |
| Ivan | 337 (`TRAINER_IVAN`) | 29,8 | 3 | Fisherman |
| Gina y Mia | 483 (`TRAINER_GINA_AND_MIA_1`) | 27,15 y 28,15 | 3 | Dos NPCs del mismo combate doble; no son dos trainer IDs |
| Winston | 136 (`TRAINER_WINSTON_1`) | 21,25 | 3 | Rich Boy; lógica de revancha/Match Call |
| Cindy | 114 (`TRAINER_CINDY_1`) | 11,44 | 3 | Lógica de revancha/Match Call |
| Billy | 319 (`TRAINER_BILLY`) | 18,67 | 3 | Youngster |
| Darian | 696 (`TRAINER_DARIAN`) | 15,59 | 3 | Fisherman |

La plantilla con gráfico de Bug Catcher en (15,60) está marcada como `TRAINER_TYPE_NONE` y su script es de interacción normal en esta referencia. Esto demuestra que no basta con clasificar por el gráfico/sprite: se debe consultar el tipo de entrenador y el script.

**Objetos visibles (plantillas ITEM_BALL):**

| Objeto | Coordenadas X,Y | Flag |
|---|---:|---|
| PP Up | 39,15 | `FLAG_ITEM_ROUTE_104_PP_UP` |
| Poké Ball | 29,53 | `FLAG_ITEM_ROUTE_104_POKE_BALL` |
| X Accuracy | 37,22 | `FLAG_ITEM_ROUTE_104_X_ACCURACY` |
| Potion | 5,8 | `FLAG_ITEM_ROUTE_104_POTION` |

**Objetos ocultos (eventos de fondo):**

| Objeto | Coordenadas X,Y | Elevación | Flag |
|---|---:|---:|---|
| Super Potion | 7,6 | 3 | `FLAG_HIDDEN_ITEM_ROUTE_104_SUPER_POTION` |
| Poké Ball | 3,9 | 3 | `FLAG_HIDDEN_ITEM_ROUTE_104_POKE_BALL` |
| Potion | 14,55 | 3 | `FLAG_HIDDEN_ITEM_ROUTE_104_POTION` |
| Antidote | 16,72 | 3 | `FLAG_HIDDEN_ITEM_ROUTE_104_ANTIDOTE` |
| Heart Scale | 16,64 | 3 | `FLAG_HIDDEN_ITEM_ROUTE_104_HEART_SCALE` |

El mapa contiene además diez árboles/parcelas de bayas con IDs separados; no son objetos ocultos y deben alimentar una categoría distinta del DexNav.

### Discrepancia con el inventario de la FAQ

La tabla de la sección 4 transcribía tres objetos ocultos de Ruta 104 (Antidote, Heart Scale y Potion), pero el mapa de referencia de `pret/pokeemerald` declara cinco. Los dos registros adicionales son Super Potion (7,6) y Poké Ball (3,9). Se conservan ambos conjuntos como evidencia separada; la tabla de la FAQ no debe considerarse completa para Ruta 104 hasta resolver la discrepancia. Las coordenadas anteriores son tiles del mapa de referencia, no ubicaciones confirmadas en BPES Rev 0.

### IDs simbólicos de entrenadores y flags

Se consultó también `include/constants/opponents.h` de la misma referencia. Los valores numéricos de trainer ID para Ruta 102 y Ruta 104 se incorporaron a las tablas anteriores. Son IDs de oponente de `pret/pokeemerald`, no números de flag de guardado ni IDs confirmados para BPES Rev 0. Para calcular/leer flags de derrota hay que resolver la constante base `TRAINER_FLAGS_START` y verificar el comportamiento de la ROM objetivo; no sumar ni asumir valores en el lector sin esa comprobación.

### Resolución de flags numéricos en la referencia

La referencia define `FLAG_HIDDEN_ITEMS_START = 0x1F4` y `TRAINER_FLAGS_START = 0x500`. En `src/battle_setup.c`, las consultas de entrenadores usan `FlagGet(TRAINER_FLAGS_START + trainerId)`; los eventos ocultos usan el ID relativo más `FLAG_HIDDEN_ITEMS_START`. Por tanto, los siguientes números se pueden calcular para esta referencia, pero **no deben tratarse como validados en BPES Rev 0**.

| Elemento | Constante | Número de flag de referencia |
|---|---|---:|
| Ruta 102 — Calvin | `TRAINER_FLAGS_START + 318` | `0x63E` |
| Ruta 102 — Rick | `TRAINER_FLAGS_START + 615` | `0x767` |
| Ruta 102 — Tiana | `TRAINER_FLAGS_START + 603` | `0x75B` |
| Ruta 102 — Allen | `TRAINER_FLAGS_START + 333` | `0x64D` |
| Ruta 104 — Haley | `TRAINER_FLAGS_START + 604` | `0x75C` |
| Ruta 104 — Ivan | `TRAINER_FLAGS_START + 337` | `0x651` |
| Ruta 104 — Gina/Mia | `TRAINER_FLAGS_START + 483` | `0x6E3` |
| Ruta 104 — Winston | `TRAINER_FLAGS_START + 136` | `0x588` |
| Ruta 104 — Cindy | `TRAINER_FLAGS_START + 114` | `0x572` |
| Ruta 104 — Billy | `TRAINER_FLAGS_START + 319` | `0x63F` |
| Ruta 104 — Darian | `TRAINER_FLAGS_START + 696` | `0x7B8` |
| Ruta 104 — Super Potion oculta | `FLAG_HIDDEN_ITEMS_START + 0x2C` | `0x220` |
| Ruta 104 — Poké Ball oculta | `FLAG_HIDDEN_ITEMS_START + 0x3E` | `0x232` |
| Ruta 104 — Potion oculta | `FLAG_HIDDEN_ITEMS_START + 0x25` | `0x219` |
| Ruta 104 — Antidote oculto | `FLAG_HIDDEN_ITEMS_START + 0x55` | `0x249` |
| Ruta 104 — Heart Scale oculta | `FLAG_HIDDEN_ITEMS_START + 0x58` | `0x24C` |

Estos valores son identificadores lógicos de flags, no offsets de bytes dentro de SaveBlock1. Para leerlos desde RAM todavía hay que localizar y validar el array de flags y la rutina de indexación/bitmask exacta en la ROM objetivo.

### Consecuencia para el lector DexNav

1. Enumerar por separado `object_events` y `bg_events`.
2. Los entrenadores salen de `object_events` con `TRAINER_TYPE_NORMAL`; no inferirlos por sprite ni por el nombre del NPC.
3. Los objetos visibles salen de objetos `ITEM_BALL` y usan flags `FLAG_ITEM_...`.
4. Los objetos ocultos salen de `bg_events` de tipo `hidden_item` y usan flags `FLAG_HIDDEN_ITEM_...`.
5. Los árboles de bayas usan `BERRY_TREE_...` y una lógica independiente.
6. La presencia de un evento en los datos del mapa no basta para afirmar que está activo: hay que aplicar flags de ocultación, estado del mapa y condiciones de historia.
7. No derivar todavía direcciones RAM ni números absolutos de flags de estos nombres simbólicos. Deben resolverse con las tablas/constantes compiladas de la revisión objetivo.

### Fuentes técnicas consultadas

- `pret/pokeemerald/data/maps/Route102/map.json`
- `pret/pokeemerald/data/maps/Route102/scripts.inc`
- `pret/pokeemerald/data/maps/Route104/map.json`
- `pret/pokeemerald/data/maps/Route104/scripts.inc`
- `pret/pokeemerald/data/scripts/item_ball_scripts.inc`
- `pret/pokeemerald/asm/macros/map.inc`
- `pret/pokeemerald/tools/mapjson/mapjson.cpp`

La macro `bg_hidden_item_event` guarda el ID del objeto y el flag relativo a `FLAG_HIDDEN_ITEMS_START`; la herramienta `mapjson` genera las plantillas de objetos y los eventos de fondo desde el JSON. Esto confirma el formato lógico de la fuente, pero no autoriza a copiar directamente esos offsets o IDs a la RAM del emulador.


### Cómo se representan los flags en SaveBlock1 (referencia)

La estructura `SaveBlock1` de `include/global.h` sitúa `flags[NUM_FLAG_BYTES]` en el desplazamiento `0x1270`. En `src/event_data.c`, `GetFlagPointer(id)` devuelve `&gSaveBlock1Ptr->flags[id / 8]` para flags normales (antes de `SPECIAL_FLAGS_START`), y `FlagGet` comprueba el bit `id & 7`.

Por tanto, para esta referencia, el cálculo lógico es:

```c
byte_offset = 0x1270 + (flag_id / 8);
bit_mask    = 1u << (flag_id & 7);
is_set      = (saveblock1[byte_offset] & bit_mask) != 0;
```

Ejemplos calculados:
- Hidden Potion de Ruta 104, flag `0x219`: byte relativo a SaveBlock1 `0x12B3`, bit 1.
- Hidden Super Potion, flag `0x220`: byte `0x12B4`, bit 0.
- Hidden Poké Ball, flag `0x232`: byte `0x12B6`, bit 2.
- Calvin, flag de entrenador `0x63E`: byte `0x1337`, bit 6.
- Rick, flag de entrenador `0x767`: byte `0x135C`, bit 7.

Estos son desplazamientos relativos al SaveBlock1 dinámico, no direcciones EWRAM absolutas. Se deben aplicar únicamente después de resolver el puntero actual de SaveBlock1 y verificar que la estructura/constantes coinciden con BPES Rev 0. El lector PS3 debe leer bytes y aplicar la máscara explícitamente, sin casts de estructuras ni asumir endianess del host.


---

## 13. Especificación de lectura V10: equipo, flags y árboles de bayas

**Actualización técnica: 2026-12-30.** Se amplió la inspección de las estructuras de referencia para definir una prueba integral de lectura. Esta sección es una especificación; todavía no introduce código ni un PKG.

### A. Equipo completo: seis espacios

En `SaveBlock1`, `playerPartyCount` está en `+0x234` y el array `playerParty[PARTY_SIZE]` comienza en `+0x238`. La prueba debe leer como máximo seis registros, pero interpretar el contador como límite lógico:

- Validar `partyCount <= 6`.
- Para los índices menores que `partyCount`, validar cada Pokémon con species, checksum y datos coherentes antes de mostrarlo.
- Para índices iguales o mayores que `partyCount`, informar espacio vacío; no decodificar residuos como Pokémon.
- Si un registro activo falla su checksum, marcarlo como inválido/inestable, no inventar especie o nivel.
- Mantener la decodificación little-endian explícita.

Esto evita el error de leer los seis slots sin distinguir los que están fuera del equipo actual.

### B. Flags de objetos y entrenadores

Los flags normales están en `SaveBlock1 + 0x1270`. La fórmula de referencia es:

```c
byteOffset = 0x1270 + (flagId / 8);
mask       = 1u << (flagId & 7);
set        = (saveBlock1[byteOffset] & mask) != 0;
```

Offsets relativos ya calculados para las zonas iniciales:

| Zona | Evento | Flag ID | Byte SaveBlock1 | Bit |
|---|---|---:|---:|---:|
| Ruta 102 | Potion visible | 0x3E8 | 0x12ED | 0 |
| Ruta 104 | PP Up visible | 0x3EA | 0x12ED | 2 |
| Ruta 104 | Poké Ball visible | 0x421 | 0x12F4 | 1 |
| Ruta 104 | X Accuracy visible | 0x45B | 0x12FB | 3 |
| Ruta 104 | Potion visible | 0x46F | 0x12FD | 7 |
| Ruta 104 | Super Potion oculta | 0x220 | 0x12B4 | 0 |
| Ruta 104 | Poké Ball oculta | 0x232 | 0x12B6 | 2 |
| Ruta 104 | Potion oculta | 0x219 | 0x12B3 | 1 |
| Ruta 104 | Antidote oculto | 0x249 | 0x12B9 | 1 |
| Ruta 104 | Heart Scale oculta | 0x24C | 0x12B9 | 4 |

Para entrenadores, se aplican los IDs y offsets de la sección 12. El flag indica si el juego registra al entrenador como derrotado; no indica por sí solo si el NPC está actualmente cargado en el mapa o si puede iniciar un combate de revancha. Esos estados deben mantenerse separados.

### C. Árboles de bayas

En la referencia, `SaveBlock1.berryTrees` comienza en `+0x169C`, contiene 128 registros y cada `struct BerryTree` ocupa seis bytes:

| Offset del registro | Campo |
|---:|---|
| +0 | Berry ID |
| +1 | Stage (7 bits) y stopGrowth (1 bit) |
| +2 | minutesUntilNextStage (u16 little-endian) |
| +4 | berryYield |
| +5 | regrowthCount (4 bits) y cuatro bits de riego |

IDs de árboles/parcelas de las rutas analizadas:

| Zona | ID de árbol | Constante |
|---|---:|---|
| Ruta 102 | 1 | `BERRY_TREE_ROUTE_102_PECHA` |
| Ruta 102 | 2 | `BERRY_TREE_ROUTE_102_ORAN` |
| Ruta 104 | 3 | `BERRY_TREE_ROUTE_104_SOIL_1` |
| Ruta 104 | 4 | `BERRY_TREE_ROUTE_104_ORAN_1` |
| Ruta 104 | 8 | `BERRY_TREE_ROUTE_104_CHERI_1` |
| Ruta 104 | 9 | `BERRY_TREE_ROUTE_104_SOIL_2` |
| Ruta 104 | 10 | `BERRY_TREE_ROUTE_104_LEPPA` |
| Ruta 104 | 11 | `BERRY_TREE_ROUTE_104_ORAN_2` |
| Ruta 104 | 12 | `BERRY_TREE_ROUTE_104_SOIL_3` |
| Ruta 104 | 13 | `BERRY_TREE_ROUTE_104_PECHA` |
| Ruta 104 | 75 | `BERRY_TREE_ROUTE_104_SOIL_4` |
| Ruta 104 | 76 | `BERRY_TREE_ROUTE_104_CHERI_2` |

Los IDs de árbol son índices del array, no flags. Las constantes `SOIL` identifican parcelas y no implican que exista una baya plantada. El estado debe derivarse del contenido del registro: Berry ID, stage, tiempo y demás campos; no inferirlo del nombre de la constante.

**Cálculo de dirección relativa:** para treeId `n`, el registro empieza en `SaveBlock1 + 0x169C + 6*n`. Por ejemplo, Ruta 102 Pecha (ID 1) empieza en `+0x16A2`; Ruta 104 Oran 1 (ID 4), en `+0x16B4`; Ruta 104 Cheri 2 (ID 76), en `+0x187C`.

### D. Estados que puede presentar el DexNav

No mezclar los estados del juego con los marcadores propios de la interfaz:

- **Entrenador — Disponible:** plantilla presente y activa en el mapa, flag de derrota apagado y condiciones de historia satisfechas.
- **Entrenador — Derrotado:** flag de derrota encendido. Si admite revancha, mostrarla como condición separada; no etiquetarlo simplemente como disponible.
- **Objeto — Disponible:** evento válido para el mapa actual y flag de recogida apagado.
- **Objeto — Recogido:** flag de recogida encendido.
- **Objeto — Encontrado:** descubrimiento registrado por la función de búsqueda del DexNav. Si el juego no guarda este estado, será un marcador local propio de la interfaz y no una modificación del guardado.
- **Baya — Parcela vacía / plantada / creciendo / lista / marchita:** derivar del registro real de BerryTree y sus campos; validar transiciones antes de asignar nombres definitivos.

La mera presencia en el catálogo no demuestra que un evento esté activo ahora. Se deben comprobar mapa actual, flags, condiciones de historia y estado de la entidad.

### E. Límites y criterios de aceptación de V10

1. Reutilizar la base FAST+GPU; no cambiar el renderizador ni la ruta de audio.
2. Ejecutar la lectura en el hilo de emulación después de `core->runFrame()`.
3. Leer una copia acotada de SaveBlock1 y decodificarla fuera del acceso directo al core, si el diseño actual lo permite.
4. No escribir RAM, SaveBlock1, SaveBlock2 ni el archivo de guardado.
5. No cambiar el formato ni la ubicación del guardado nativo.
6. Validar seis slots, flags de Ruta 102/104 y registros de bayas con muestras repetidas.
7. Registrar cada prueba en un archivo con nombre único, versión, objetivo y Run ID; no reutilizar nombres de logs anteriores.
8. Comparar FPS/CORE/DRAW con V9 para detectar cualquier impacto de la lectura.

**Bloqueo antes de generar V10:** los offsets anteriores proceden de `pret/pokeemerald`. La ROM objetivo es BPES Rev 0 (SHA1 `FE1558A3DCB0360AB558969E09B690888B846DD9`). Antes de usar los offsets como definitivos, hay que contrastar las estructuras y constantes contra esa revisión concreta. Hasta entonces, la implementación debe quedar en modo de investigación o lectura protegida, no activar etiquetas de usuario como si ya estuvieran verificadas.

### Fuentes técnicas añadidas

- `pret/pokeemerald/include/global.h` — offsets de SaveBlock1 y array berryTrees.
- `pret/pokeemerald/include/global.berry.h` — estructura BerryTree.
- `pret/pokeemerald/include/constants/berry.h` — índices de árboles.
- `pret/pokeemerald/include/constants/flags.h` — flags de items y objetos ocultos.
- `pret/pokeemerald/src/event_data.c` — lectura de flags.
- `pret/pokeemerald/src/berry.c` — acceso a registros de árboles de bayas.


### F. Implementación experimental V10 en rama separada

Se creó la rama `experiment/pokemon-dexnav-world-reader-v10-20261230` a partir de la base V9, sin modificar la rama estable FAST+GPU ni mezclar este experimento con el frontend principal.

Cambios preparados:
- Extensión del lector RAM para registrar el mapa/posición actual, flags de derrota de los 11 entrenadores de Ruta 102/104, flags de recogida de objetos visibles y ocultos, y registros BerryTree de los IDs catalogados.
- Reporte de los seis espacios del equipo: los slots fuera de `partyCount` se informan explícitamente como vacíos; los slots ocupados agregan estado, PS actuales y PS máximos a los datos ya decodificados.
- El escaneo de mundo solo se ejecuta después de validar el perfil exacto BPES Rev 0 por game code, revisión, tamaño y SHA1, y se mantiene de solo lectura.
- Se conserva el audit V9 de registros de combate adyacentes como diagnóstico independiente; no se declara validación de `gBattleMons` global.
- APPID experimental previsto: `MGBA00029`. Log previsto: `/dev_hdd0/tmp/mgba_ps3_pokemon_dexnav_world_reader_v10_20261230_<timestamp>.txt`.

Workflow: `.github/workflows/pokemon-dexnav-world-reader-v10-20261230.yml`.

**Estado al documentar:** código y workflow escritos en la rama experimental. Todavía no hay una ejecución de GitHub Actions confirmada ni un PKG verificado. No instalar ni probar hasta que la compilación finalice correctamente y se revisen los artefactos.
