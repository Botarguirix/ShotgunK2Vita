# Build 00.86 — Steam (SGKV00002), entrega privada

Base: `steam/main-0.78` (Steam 1.623b). APK 1.5 retirada del proyecto.

## Causa del retroceso de la 00.85
La 00.85 se empaquetó sin medir en consola y **rindió peor que la línea base** (37,7 fps medios frente a 42,0 en la misma repetición). El registro de la base mostraba `vita_code_patches=28/28` y el de la 00.85 `0/0`: el paquete público lleva cero parches y perdía las optimizaciones de `code.lua` (BFS nativo, contadores y física en C, caché de `parse_effect`, listas de profundidad). Se descartaron como causa el hilo de audio (música silenciada: igual), el volcado del CSV en otro hilo y la presentación indexada.

## Cambios
- **Parches privados restaurados** para Steam: 27 trozos generados desde `private/patches/steam_code_optimized.lua` (no se publica). Repetición de PC con y sin parches: mismo hash de fotogramas.
- **Valores por defecto** (`performance.cfg`): `lua_jit=1` (el watchdog protege la ausencia del límite de instrucciones), `profile=0` (el CSV por fotograma costaba ~1,5 ms), `indexed_present=1`, `draw_skip=0`.
- Audio con hilo decodificador, presentación indexada P8, `fflush` fuera del hilo principal y watchdog (ya existían en 00.85; el watchdog ahora se crea: antes la prioridad era inválida y `watchdog=0`).
- Medición: fases del bucle (`phases_us`) en `runtime.log` y claves de diagnóstico `debug` (bit 0: volcado en hilo principal; bit 1: sin música).
- `draw_skip=1` (salta `_draw` cuando va retrasado; prueba de PC: estado idéntico). **Resultado en consola: empeora** (52 pasos/s pero ~26 dibujos/s). Queda desactivado.

## Hardware (Vita .63, repetición grabada de 12 719 fotogramas, reloj 500 MHz; una pasada por variante)
FPS medios del registro nativo tras el título:

| Variante | FPS medio | p10 |
|---|---|---|
| 00.78 línea base (28 parches), `lua_jit=0` | 42,0 | 37 |
| 00.78, `lua_jit=1` | 45,1 | 40 |
| 00.85 sin parches, `lua_jit=0` | 37,7 | 34 |
| 00.86 parches, `profile=1`, `lua_jit=0` | 46,7 | 41 |
| 00.86 parches, `profile=0`, `lua_jit=0` | 47,4 | 43 |
| **00.86 parches, `profile=0`, `lua_jit=1` (por defecto)** | **50,8** | **45** |

Audio en la repetición: `late_blocks` 18 → 0 (sin cortes). **No se alcanzan 60 fps.** Cada variante se midió una vez; hay ruido de ±1 fps.

## Pruebas de PC (MinGW UCRT64, sin sanitizers)
`scripts/check_iteration_mingw.sh`: PASS, incluidas `draw-skip` (estado idéntico) y `replay-patched` (27 parches, mismo hash). No se ejecutó Linux/ASan/UBSan.

## Aviso
Este VPK incluye fragmentos del script del juego (parches). **Entrega privada: no publicar.**

## Recorrido para el usuario
1. Instalar sobre SGKV00002 (conserva datos, saves y mods).
2. Jugar un piso con música y con el menú de mods: sin cortes de audio, imagen correcta.
3. Si el juego se cuelga más de 30 s, el watchdog devuelve al LiveArea y deja `watchdog_hang` en `logs/`.
4. Para volver a la configuración anterior: `lua_jit=0` en `performance.cfg`.
