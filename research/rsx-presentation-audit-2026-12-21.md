# Auditoría de presentación de vídeo RSX para mGBA-to-PS3

**Fecha:** 2026-12-21  
**Objetivo:** elegir un camino de bajo riesgo para presentar el framebuffer GBA 240×160 generado por mGBA en PS3HEN.

## Estado de partida confirmado

El core GBA ya ejecuta un fotograma en PPU y `getPixels()` devuelve un framebuffer válido con stride 240. El renderer actual es software en CPU. El siguiente problema aislado es la inicialización RSX, la transferencia de la imagen y el flip de pantalla.

## Fuentes primarias y referencias técnicas

1. [PSL1GHT — guía rápida de RSX](https://bucanero.github.io/PSL1GHT/rsxqk.html): el ciclo básico requiere crear contexto RSX, configurar modo de vídeo, seleccionar flip VSYNC y reservar buffers en memoria de vídeo. La guía también describe doble buffering.
2. [PSL1GHT — rsx.h](https://github.com/ps3dev/PSL1GHT/blob/master/ppu/include/rsx/rsx.h): documentación del SDK para gestión de display y RSX.
3. [PSL1GHT — commands.h](https://bucanero.github.io/PSL1GHT/commands_8h.html): incluye viewport y transferencias DMA como `rsxSetTransferData` y `rsxSetTransferImage`.
4. [PSL1GHT upstream](https://github.com/ps3dev/PSL1GHT): el SDK incluye muestras organizadas por subsistema, entre ellas `samples/graphics`, y explica el proceso de compilación con el toolchain PS3.
5. [rsxkit](https://github.com/ricowp81/rsxkit): biblioteca gráfica genérica para PSL1GHT, licencia MIT, creada dentro de Salsa64. Su README describe inicialización RSX, vídeo con doble buffer y vsync, subida de framebuffer 2D y escalado nearest/linear.
6. [rsxkit v0.1.0](https://github.com/ricowp81/rsxkit/releases/tag/v0.1.0): publica un ejemplo PKG y un paquete de biblioteca estática para PSL1GHT. La release declara que la API funciona en hardware real, pero puede cambiar antes de 1.0.

## Candidato preferido para evaluación: rsxkit

La API 2D de rsxkit encaja directamente con nuestro caso:

- `rsxkit_init(NULL)`: inicializa RSX y salida de vídeo.
- `rsxkit_fb_create(240, 160)`: reserva framebuffer de presentación.
- `rsxkit_frame_begin(0x000000)`: comienza el cuadro.
- `rsxkit_fb_upload(fb, pixels, 240, 160, stride_bytes, RSXKIT_RGB565)`: transfiere los píxeles CPU al recurso de textura RSX.
- `rsxkit_fb_draw(fb, &view, NULL)`: dibuja la imagen escalada.
- `rsxkit_frame_end()`: programa el flip.
- `rsxkit_shutdown()`: libera recursos.

**Advertencia de formato:** antes de usar `RSXKIT_RGB565` hay que confirmar el tipo real de `mColor` y el orden de canales configurado en esta compilación mGBA (`COLOR_16_BIT`, `COLOR_5_6_5`). El stride de `getPixels()` está expresado en píxeles según la API de mGBA, por lo que el pitch en bytes debe calcularse con `stride * sizeof(mColor)`, no asumirse como 240 bytes.

## Riesgos / condiciones antes de integrarlo

- La versión v0.1.0 documenta dependencia de `cgcomp`/Cg Toolkit para compilar sus shaders; la release también ofrece una biblioteca estática precompilada. Hay que verificar si la CI actual tiene un compilador Cg compatible o consumir el artefacto precompilado con hash fijado.
- El artefacto precompilado debe enlazar contra la revisión PSL1GHT que usa el proyecto y pasar una compilación CI antes de incorporarlo.
- El README de rsxkit exige que todas las llamadas de su API se hagan desde un solo hilo.
- El ejemplo registra callback de salida del sistema y atiende callbacks; nuestro frontend debe hacerlo para evitar una aplicación que no responda al XMB.
- Hay reportes de problemas RSX dependientes del hardware incluso cuando una muestra funciona en RPCS3; por eso la aprobación requiere prueba en la PS3 real, no solo CI o emulador.
- No incorporar el conjunto completo de funciones 3D/posprocesado si solo necesitamos el blit 2D.

## Plan de validación incremental

1. RSX smoke test independiente: inicializar salida, limpiar pantalla a un color fijo, flip VSYNC y salir correctamente.
2. Test de patrón: dibujar una imagen de prueba con bloques de color y bordes para verificar formato, orientación, pitch y escala.
3. Integración: enviar el framebuffer de mGBA al blit 2D; empezar con nearest-neighbor y aspecto 3:2, centrado.
4. Bucle: ejecutar `runFrame`, subir y presentar en cada iteración con limitación a la frecuencia objetivo.
5. Medir tiempo de emulación, upload y espera de flip por separado.

## Decisión

No se modifica todavía el frontend que ya pasó el test de primer fotograma. El RSX se desarrolla primero como prueba separada, para que un fallo de vídeo no vuelva a poner en duda el core GBA que ya está validado. rsxkit es el candidato principal por tener una API de framebuffer 2D y licencia MIT, pero queda sujeto a validación de toolchain y consola.
