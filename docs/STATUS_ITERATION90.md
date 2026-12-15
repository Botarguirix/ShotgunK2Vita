# Build 00.90 — Steam (SGKV00002): cuadros de movimiento con mods

Base 00.89 + 30 parches privados (uno nuevo).

## Causa
El juego dibuja el contorno de los cuadros de movimiento con el color de paleta `3+sq.cl` suponiendo las baldosas originales (crema/lila). Con los mods (SGK Extra cambia el arte del tablero a azul marino/lila) la baldosa `cl=0` se rellena con el índice 3 y el contorno sale del mismo color: **invisible**. Se ve sólo en las baldosas de una paridad, por eso con la cruceta/stick aparecían la mitad de los cuadros (turno 1: ortogonales; turno 2: diagonales). La flecha y el botón sí existían. Reproducido en PC con los 6 mods y el guardado de la Vita (el color del contorno de las baldosas lila = 83769c = relleno) y en hardware; sin mods no ocurre. No era el presentador indexado (`indexed_present=0` igual).

## Cambio
Parche privado nº 30 de `code.lua`: si `pget(x+3,y+3)` ya vale el color del contorno, se usa el otro (`7-oc`: 3↔4). Con baldosas originales no cambia nada (mismo hash de repetición `9c794bde2f2cf228`).

## Pruebas
- PC (MinGW): `check_iteration_mingw.sh` PASS, 30/30 parches, hash idéntico. Sonda `tests/test_move_hints.c` (con mods privados): antes 3 de 5 contornos por turno, después 5 de 5. No se ejecutó Linux/ASan/UBSan.
- Consola (Vita .63, 6 mods activos: SGK Extra, Better Codex, Extra Features, Royal Card Lab, Glacies' Collection, Glac Terminal): con la 00.89 faltaban contornos; con la 00.90 salen los cinco, con cruceta, en los turnos 1 y 2. Se jugó un piso ~10 turnos con entrada inyectada (sólo botones): el héroe murió, Game Over, nueva partida; `runtime.log` sin errores Lua. No se probó apuntar/disparar (el agente no inyecta stick analógico) ni se midieron FPS de partida.


## Aviso
Entrega privada (parches con fragmentos del script): no publicar. Un VPK público (0 parches) seguiría mostrando el fallo con mods.

## Recorrido
Instala el VPK, activa los mods, empieza Throne, mueve con la cruceta/stick izquierdo: deben verse los cinco contornos alrededor del rey en todos los turnos (también tras mover).
