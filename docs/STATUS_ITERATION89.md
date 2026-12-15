# Build 00.89 — Steam (SGKV00002): protección de carpetas de mods

Base 00.88 (mods por .zip) + 29 parches privados. Sin cambios de rendimiento.

## Cambio
- El juego falla en `mods.lua:509` si un mod no tiene `script.lua` ni carpeta `modes/` (`mod.lang` nunca se asigna, así que `lang/` solo tampoco basta). Corrección respecto a 00.88, que aceptaba `lang/`.
- Al arrancar, toda carpeta de `mods/` con `info.lua` pero sin `script.lua` ni `modes/` se mueve a `mods_in/rejected/` (log `steam_mod_rejected=`). Los zips con ese contenido se rechazan igual (`steam_mod_zip_empty`).

## Pruebas
- PC (MinGW): `check_iteration_mingw.sh` PASS con `mod-zip` ampliado (carpeta a mano rechazada, carpeta con `modes/` conservada, zips). No se corrió Linux/ASan/UBSan.
- Consola (Vita .63): carpeta `hand bad` (solo `info.lua`) copiada a mano → movida a `mods_in/rejected/`; los 6 mods existentes intactos; título con "MODDED: ON". Retirada tras la prueba. No se jugó un piso ni se midió FPS.

## Recorrido
Instala el VPK; copia una carpeta de mod sin `script.lua`/`modes/` a `mods/`, abre el juego: debe arrancar y la carpeta aparece en `mods_in/rejected/`. Entrega privada: no publicar.
