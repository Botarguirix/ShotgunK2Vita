# Build 00.87 — Steam (SGKV00002), entrega privada

Base: 00.86 + dos parches Lua privados nuevos (29 en total) elegidos con el perfil de líneas en consola.

## Hallazgos del perfil (consola, `profile_lines`)
- La partida activa tiene ~176 entidades: 63 botones de casilla (`mk_but`, hover del ratón), ~64 casillas, ~20 decorativas y las piezas. Ninguna se mueve, tiene tween ni contadores: el coste está en llamadas por entidad.
- Los picos de turno (50–240 ms, 14 en 12 700 fotogramas) suman <1 % del tiempo: no mueven la media. Los dominan `init_new_turn`, `get_range`, `score_grid`.
- Un `dre` nativo ya se midió más lento en Vita (00.82): no se repite. Las rutas nativas por entidad no compensan el coste de la API de C; se optimizó en Lua.

## Cambios (parches privados 28 → 29 trozos; el juego sigue sin tocarse en disco)
1. `upe`: si `vx,vy,we,dcx,dcy` son 0 y no hay `vz`, sólo `e.t=e.t+1` (equivalente exacto; evita la llamada nativa).
2. `mk_but`: se calcula primero la geometría; si el ratón no está dentro ni lo estaba, retorna sin llamar a `btn"force_aim"` (mismo estado final).

## Pruebas
- PC (MinGW UCRT64, sin sanitizers): `check_iteration_mingw.sh` PASS; repetición con 29 parches = mismo hash (`9c794bde2f2cf228`). No se ejecutó Linux/ASan/UBSan.
- Consola (Vita .63, misma repetición de 12 719 fotogramas, 500 MHz, `lua_jit=1`, `profile=0`): FPS medios del log nativo tras el título **50,9 → 52,4**, mediana 52 → 55, p10 45 → 47. Pantalla final idéntica a la de 00.86 (mismo estado de partida). Una pasada por variante (±1 fps de ruido). **No se alcanzan 60 fps.**
- Una primera pasada quedó inválida (el `performance.cfg` no existía en la consola y la repetición no arrancó): se descartó y se repitió con verificación byte a byte del cfg.

## Aviso
Contiene fragmentos del script del juego: **entrega privada, no publicar**.

## Recorrido para el usuario
1. Instalar sobre SGKV00002 (conserva datos, saves y mods).
2. Jugar un piso con ratón táctil y con mando: los botones de casilla deben seguir respondiendo (hover y clic).
3. Si algo falla: `lua_jit=0` en `performance.cfg`.
