# Build 01.01 — Steam (SGKV00002), entrega privada con parches Lua

Base: 1.0 (01.00). Cambios solo de runtime nativo (públicos, sin parches) más los 29 parches Lua privados de siempre.

## Medición de partida (consola .63, repetición grabada de 12 719 fotogramas, 500 MHz, `lua_jit=1`, `profile=0`)
Por fotograma de tablero (≈18,9 ms, 52,9 fps medios): Lua `step` 14,6 ms, presentación 2,1 ms (de ellos 1,7 ms de la capa HD de texto), **«cola» 2,1 ms**.
- La «cola» era el log: `runtime.log` iba con búfer de línea y cada línea cada 250 ms era una escritura síncrona a la tarjeta en el hilo principal.
- La capa HD (`hdtext`, 640×360) se convertía a RGBA y se comparaba con una copia del fotograma anterior (dos lecturas de 230 KB; `memcmp` de newlib es un bucle por bytes).

## Cambios
1. `runtime.log` con búfer completo; el hilo de diagnósticos ya lo volcaba cada 250 ms (`debug` bit0 restaura el modo anterior).
2. Capa HD indexada: textura P8 con paleta en GPU (`overlay_p8=1`, por defecto) en vez de convertir a RGBA; la paleta cambia sin reescribir píxeles.
3. Detección de filas cambiadas por hash de fila (una lectura) en lugar de copia + comparación; sólo se escriben las filas distintas.
4. Contadores nuevos en `runtime.log`: `scene_us`, `overlay_us`, `ov_rows/ov_calls/ov_clean`.

## Resultados en consola (misma repetición, una pasada por variante, ±1 fps de ruido)
| Variante | fps medios (log nativo) | overlay µs | disp µs | tail µs |
|---|---|---|---|---|
| 01.00 equivalente (base) | 52,9 | 1694 | 2108 | 2134 |
| + log con búfer + P8 | 57,2 | 1671 | 2065 | 14 |
| + `rows_equal` por palabras | 57,5 | 1500 | 1898 | 14 |
| + hash de filas (**01.01**) | **57,8** | 913 | 1297 | 14 |

Pantalla final idéntica a la de la base (mismo estado de partida, texto HD correcto). Audio: `late_blocks=0`, `underruns` 2–3 (iguales a la base), sin `lua_error` ni `watchdog_hang`. **Aún no se garantizan 60 fps**: el cuerpo Lua (≈14 ms) casi llena el fotograma de 16,7 ms.

## Pruebas
- PC (MinGW UCRT64, sin sanitizers): `check_iteration_mingw.sh` PASS; el sondeo `present` compara el overlay P8 con el RGBA píxel a píxel (incl. cambio posterior de contenido). Repetición con 29 parches = mismo hash. No se ejecutó Linux/ASan/UBSan.
- Consola (Vita .63): medición descrita arriba; instalación sobre SGKV00002 conservando datos, saves y mods. El `performance.cfg` de la consola se restauró al por defecto y se retiraron los VPK temporales.

## VPK público (sin parches Lua), misma repetición
47,9 fps medios (71 % → 3 % de ventanas a ≥59 fps), `vita_code_patches=0/0`, audio `late_blocks=0`. Es el binario del release v1.0.1.

## Aviso
Contiene fragmentos del script del juego: **entrega privada, no publicar**. Los cambios nativos (1–4) no dependen de los parches y pueden ir en el VPK público.

## Recorrido para el usuario
1. Instalar `ShotgunKing2Vita-steam.vpk` sobre SGKV00002 (conserva datos, saves y mods).
2. Jugar un piso: el texto HD (Floor, Turn, estadísticas, tooltips) debe verse nítido y actualizarse; revisar el menú de mods.
3. Si el texto HD falla: `overlay_p8=0` en `performance.cfg`; si algo más falla: `indexed_present=0` y/o `lua_jit=0`.
