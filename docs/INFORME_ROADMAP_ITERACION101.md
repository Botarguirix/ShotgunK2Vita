# Informe de roadmap — iteración 01.01

**Hecho:** coste fijo por fotograma fuera de Lua reducido ≈3,3 ms (log síncrono 2,1 ms; capa HD 1,7 → 0,9 ms). Consola: 52,9 → 57,8 fps medios en la repetición grabada.

**Descartado con datos:** ninguna ruta nativa nueva por entidad (ya medido en 00.82/00.87). El `memcmp` de newlib es lento, pero el límite real era el ancho de banda de memoria: el hash de fila (una lectura) rindió más que comparar por palabras (dos lecturas).

**Siguiente:** (1) marcar filas sucias de `hdtext` al dibujar para no leer la capa entera (≈0,5 ms); (2) presentar en otro hilo para solapar `disp` (1,3 ms) con el siguiente `step`; (3) cuerpo Lua (≈14 ms): dibujo de casillas con caché de capa y picos de turno (`get_range`, `score_grid`). Con 1–2 el margen para 60 fps estables es de ≈1 ms.
