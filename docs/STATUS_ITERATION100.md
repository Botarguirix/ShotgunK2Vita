# Build 01.00 — versión 1.0 (Steam SGKV00002)

Primera versión estable pública. Código igual que 00.91 más la limpieza del proyecto (README, documentación y herramientas sólo Steam) y la versión 1.0. El VPK público no lleva parches del juego.

## Contenido
- Instalación desde `data.sgr` en la consola; mods de Workshop sin modificar; instalación de mods por `.zip` en `mods_in/`; protección de mods sin `script.lua` ni `modes/`; contornos de movimiento visibles con mods (corrección en el runtime); audio con hilo, presentación indexada, vigilante, LuaJIT por defecto.

## Pruebas
- PC (MinGW): `check_iteration_mingw.sh` PASS (hash de repetición `9c794bde2f2cf228`, `mod-zip`); 4 pruebas Python de `prepare_mod`. No se ejecutó Linux/ASan/UBSan.
- Consola (Vita .63, VPK público `vita_code_patches=0/0`, 6 mods activos): arranque, Throne y cruceta en los turnos 1 y 2 con los cinco contornos visibles; `runtime.log` sin errores Lua. No se probó apuntar/disparar con todos los mods ni sesiones largas; sin medición de FPS (el VPK público va ~5 fps por debajo del privado).

## Recorrido
Instala el VPK sobre `SGKV00002` conservando datos, saves y mods; activa mods, juega Throne con la cruceta y comprueba los contornos de movimiento en cada turno.
