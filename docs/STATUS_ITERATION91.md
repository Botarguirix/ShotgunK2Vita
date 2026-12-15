# Build 00.91 — Steam (SGKV00002): corrección pública de los contornos con mods

Base 00.90. La corrección pasa del parche privado al runtime, así que **funciona en el VPK público (0 parches)**.

## Cambio
`rect()` de `src/graphics.c`: el juego dibuja los contornos de movimiento como un rect de 10x10 con el color 3+cl. Si el píxel de la esquina ya tiene ese color (tablero de SGK Extra azul marino/lila), se usa el otro (3↔4). Regla estrecha (tamaño 10x10 y color 3 ó 4): no toca otros dibujos. No contiene texto del juego. El parche privado nº 30 se retira (quedan 29).

## Pruebas
- PC (MinGW): `check_iteration_mingw.sh` PASS, mismo hash de repetición (`9c794bde2f2cf228`) con 0 y 29 parches. Sonda `sg_move_hints_probe` con los 6 mods (privados) y build sin parches: cinco contornos por turno.
- Consola (Vita .63): VPK público (`vita_code_patches=0/0`), 6 mods activos, Throne, cruceta en turnos 1 y 2: los cinco contornos visibles; `runtime.log` sin errores Lua. No se probó apuntar/disparar ni se midieron FPS (el VPK público va ~5 fps por debajo del privado con parches).

## Recorrido
Instala el VPK, activa mods, juega Throne y mueve con cruceta/stick izquierdo: cinco contornos alrededor del rey en cada turno.
