# Informe de roadmap — iteración 01.01

**Hecho:** coste fijo por fotograma fuera de Lua reducido ≈3,3 ms (log síncrono 2,1 ms; capa HD 1,7 → 0,9 ms). Consola: 52,9 → 57,8 fps medios en la repetición grabada.

**Descartado con datos:** ninguna ruta nativa nueva por entidad (ya medido en 00.82/00.87). El `memcmp` de newlib es lento, pero el límite real era el ancho de banda de memoria: el hash de fila (una lectura) rindió más que comparar por palabras (dos lecturas).

**Siguiente:** (1) marcar filas sucias de `hdtext` al dibujar para no leer la capa entera (≈0,5 ms); (2) presentar en otro hilo para solapar `disp` (1,3 ms) con el siguiente `step`; (3) cuerpo Lua (≈14 ms): dibujo de casillas con caché de capa y picos de turno (`get_range`, `score_grid`). Con 1–2 el margen para 60 fps estables es de ≈1 ms.

## Intento 01.02 (descartado, sin cambio de versión)
Hipótesis: las ventanas lentas (≈10 % bajo 55 fps, `step` 17,5 ms frente a 13,4 ms) eran pausas del recolector de basura de Lua (el heap baja justo en ellas). Prueba en consola, misma repetición: `gc_pause=400` dio 57,5 fps frente a 57,8 (dentro del ruido), más ventanas a 59 fps (81 % frente a 71 %) pero también más ventanas bajo 55 fps (14 % frente a 10 %), y el heap llegó a 16,6 MB (10,5 MB antes). No es la causa; no se adopta y se retiró el código. No se probó `gc_pause=600`. La causa de las ventanas lentas sigue sin identificar: el siguiente paso es `profile_lines` limitado a esas ventanas (turnos enemigos/animaciones).

