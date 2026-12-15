# Build 00.88 — Steam (SGKV00002): mods en .zip

Base 00.87 (29 parches privados, sin cambios de rendimiento). Novedad: instalar mods copiando un `.zip`.

## Cambio
- Al arrancar, la app crea `ux0:data/shotgunk2vita_steam/mods_in/` y desempaqueta ahí cada `*.zip` en `mods/`. Zip con carpeta superior: se conserva. Zip con `info.lua` en la raíz: va a `mods/<nombre del zip>`. Después se renombra la carpeta según `name=` de `info.lua` (lógica existente) y se convierten sus PNG a `.sgimg`. Los zips instalados pasan a `mods_in/done/`.
- Seguridad: se valida todo el zip antes de escribir (rechaza `..`, rutas absolutas, `\`, `:`); límite 48 MB por archivo; no sobrescribe un mod ya instalado; ignora `__MACOSX`.
- Protección: un mod sin `script.lua`, `lang/` ni `modes/` **tumba el juego** en `mods.lua:509` (fallo del propio juego, reproducido en la Vita con un `info.lua` solo). El instalador lo rechaza y lo deja en `mods_in/` con `steam_mod_zip_empty` en el log. Una carpeta sin contenido copiada a mano sigue provocando ese fallo.
- La conversión de `data.sgr` ya existía y no cambia (`steam_install=current` en el log).

## Pruebas
- PC (MinGW): `check_iteration_mingw.sh` PASS, con el nuevo `mod-zip` (carpeta, raíz plana, zip-slip, vacío, corrupto, duplicado) y el mismo hash de repetición con 29 parches.
- Consola (Vita .63): zip con carpeta + `info.lua` + `script.lua` + PNG → `steam_mod_zip files=3`, carpeta renombrada a `zip drop test`, PNG convertido (1 imagen), arranque normal hasta el título con los mods activos ("MODDED: ON"). Zip vacío rechazado. No se midió FPS ni se jugó un piso con un mod nuevo. Mods de prueba retirados de la consola.

## Recorrido para el usuario
1. Instala el VPK (conserva datos, saves y mods).
2. Arranca una vez: aparece `mods_in/`. Copia ahí el `.zip` del mod y vuelve a abrir el juego.
3. Comprueba en el menú de mods que aparece y actívalo; mira `logs/*/runtime.log` (`steam_mod_zip=`).
Entrega privada (lleva parches del script del juego): no publicar.
