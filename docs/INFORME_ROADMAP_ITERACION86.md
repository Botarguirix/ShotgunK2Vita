# Informe de roadmap — iteración 00.86

**Hecho:** diagnóstico del retroceso de la 00.85 (faltaban los parches privados), parches Steam restaurados y verificados en PC, `lua_jit=1` y `profile=0` por defecto, watchdog funcional, fases del bucle medibles. Medido en consola: 42,0 → 50,8 fps medios en la repetición grabada.

**Descartado con datos:** salto de `_draw` (peor), hilo de audio y volcado de CSV como causa.

**Siguiente:**
1. Reducir `step` (≈17,8 ms en escenas pesadas): más rutas nativas para `upe`/`dre` y dibujo de casillas.
2. Mods: instalación por copia y menú de mods; conversión de datos Steam desde el VPK en la Vita.
3. Linux/ASan/UBSan y repetición larga (≥60 min) para fugas.
