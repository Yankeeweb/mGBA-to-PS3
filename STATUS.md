# Estado del proyecto

**Actualizado:** 2026-12-24  
**Fase actual:** mGBA ejecuta FFTA en PS3 real con vídeo RSX/GPU visible, controles integrados y audio audible. La velocidad percibida sigue por debajo del objetivo. La persistencia de guardados tiene un candidato compilado, pendiente de validación en consola.

## Hechos confirmados en PS3 física

- Consola objetivo: PS3 Super Slim con PS3HEN 3.6.0.
- Core mGBA GBA compilado para PPU, ROM cargada y fotogramas ejecutados.
- Se obtuvo imagen visible en TV con la ruta de presentación RSX/GPU y escalado por GPU.
- FFTA alcanzó la pantalla de título/selección; el usuario confirmó movimiento/avance mediante controles.
- La ruta CPU de blit no debe sustituir a la ruta GPU visible: fue considerablemente más lenta en las mediciones comparativas.
- El diagnóstico aislado de tono se escuchó correctamente, confirmando que el mecanismo de salida de audio de PS3 funciona.
- La integración de audio en mGBA produjo sonido audible en la prueba del usuario.
- El usuario reporta que el juego integrado todavía se siente lento. No considerar resuelto el rendimiento.

## Rendimiento: interpretar las métricas correctamente

Las pruebas FAST + GPU y VIDEO-B GPU registraron aproximadamente 59.9 FPS en las ventanas medidas. En la comparación aportada:
- FAST + GPU: promedio aproximado 59.922 FPS; CORE promedio ~11.0 ms; DRAW ~72 µs; WAIT_FLIP ~5.5 ms.
- VIDEO-B GPU: promedio aproximado 59.933 FPS; CORE promedio ~10.9 ms; DRAW ~70 µs; WAIT_FLIP ~5.6 ms.
- CPU/blit y audio baseline mostraron tasas inferiores y DRAW alrededor de 5 ms.
- El usuario corrigió el recuento de bloques: FAST + GPU escribió 79.092 bloques de audio en su TXT, no 23.999. La prueba duró aproximadamente 421 s. No reutilizar el recuento erróneo.
- El FPS de presentación cercano a 60 no demuestra que el juego avance a velocidad GBA completa. Hace falta medir ciclos/frames de core, tiempo de juego y sincronización de audio en una escena comparable.

## Decisiones vigentes

- Preservar la ruta RSX/GPU que ya presentó imagen en la TV.
- Mantener FAST + GPU como base experimental de audio/vídeo; no volver a baseline por el análisis incorrecto de bloques.
- No incorporar todavía un controlador adaptativo de tasa de audio sin instrumentar ocupación de cola y comparar pruebas de igual duración/escena.
- Añadir métricas de ocupación de cola (mínimo, máximo y promedio), muestras producidas/consumidas/descartadas y ajustar gradualmente el reloj de audio.
- Priorizar velocidad real de emulación antes de extras.
- Mantener Start + Select como combinación de salida deseada.

## Guardados persistentes — candidato V1, no validado

Rama: `feature/persistent-gba-save-v1`.

- Se añadió apertura de `/dev_hdd0/ROMS/mgba_test.sav` mediante `core->loadSave`.
- En salida, el candidato usa `core->savedataClone`, escribe un archivo temporal, comprueba los bytes y renombra el archivo exportado.
- La compilación CI generó ELF, SELF y PKG.
- Esto confirma que el código candidato compila y que existe un paquete para probar; **no confirma que FFTA pueda restaurar una partida**.
- No hay partida previa del usuario. La validación debe comenzar con una partida nueva y usar el guardado interno de FFTA.
- Prueba de aceptación: guardar dentro del juego, salir con Start + Select, verificar archivo/log por FTP, relanzar y comprobar que FFTA ofrece/recupera el progreso.

ROM configurada en esta compilación: `/dev_hdd0/ROMS/mgba_test.gba`  
Save configurado: `/dev_hdd0/ROMS/mgba_test.sav`  
Log: `/dev_hdd0/tmp/mgba_ps3_save_persistence_test.txt`

## No considerar completado

- Velocidad GBA al 100% sostenida.
- Sincronización de audio sin cortes/latencia y sin ralentizar el juego.
- Guardado/restauración tras relanzar.
- Compatibilidad general con el catálogo GBA.
- RTC, bezels, RetroAchievements y conectividad/link.

## Próximos pasos

1. Validar el PKG de guardados en la PS3 real, sin reemplazar la instalación anterior.
2. Confirmar la ruta real de la ROM y ejecutar el ciclo guardar/salir/relanzar/continuar.
3. Analizar por qué 59.9 FPS de presentación coexisten con velocidad de juego percibida como lenta.
4. Perfilar el core y la espera de sincronización; cambiar una variable por build.
5. Instrumentar cola de audio y probar el control de reloj en una rama aislada.


## Frontend ROM Browser V1 — compilación CI completada

- Rama: `feature/minimal-rom-browser-v1`.
- Workflow: [mGBA PS3 minimal ROM browser V1](https://github.com/Yankeeweb/mGBA-to-PS3/actions/runs/51602911004), resultado CI: **success**.
- Commit compilado: `3f210e3d0d86fcb38956a1cd8f1ee6a169c2808e`.
- El código fuente `tests/mgba-first-image/source/main.c` del artefacto coincide byte por byte (mismo blob SHA) con el código actual de la rama. Los tres commits posteriores solo actualizaron README, ROADMAP y el estudio del bezel.
- Artifact: `mgba-ps3-rom-browser-v1`, incluye ELF, SELF, PKG y GNPDRM PKG.
- APPID de compilación: `MGBA00016`.
- **Pendiente:** instalar y validar en PS3 física: menú visible, listado HDD, listado USB, navegación, carga de FFTA, vídeo y audio.
- La compilación conserva las macros `MGBA_AUDIO_FAST` y `MGBA_RSX_SCALE`; esto no equivale a una nueva validación física de esa combinación.

**Guardados:** el navegador asigna nombres separados por ROM/origen, pero el código todavía usa `rename()` al finalizar la exportación. La prueba previa de persistencia en PS3 terminó en `STAGE=SAVE_RENAME_FAILED`; no confiar en la persistencia de esta build ni usarla para una sesión con progreso importante. La corrección y prueba de guardado siguen pendientes.

**Bezel:** no está incluido en este PKG. El escalado actual sigue usando el mayor factor entero; el modo de marco Pokémon Box será una función separada, con un rectángulo de destino menor y sin cambiar el core.
