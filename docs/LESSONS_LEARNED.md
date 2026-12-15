# Lecciones aprendidas / Lessons learned (1.0)

## Español
- **Mods sin modificar:** el runtime implementa la API de mods; no hay que tocar cada mod. El instalador renombra por `info.lua`, convierte PNG y acepta `.zip` en `mods_in/`.
- **Mod sin `script.lua` ni `modes/`** rompe el juego (`mods.lua:509`); `lang/` solo no cuenta. Se aparta a `mods_in/rejected/`.
- **Contornos de movimiento invisibles con mods:** el mod añade un color y el tablero usa el índice de paleta 3, igual que el contorno. Se corrigió en `rect()` del runtime (público), no con parche Lua.
- **Reproducir en PC exige los datos completos** (SGK Extra completo y el guardado); con una descarga parcial no se veía el fallo.
- **Medir antes de afirmar:** comparar PC, captura de Vita y Vita sin mods separó presentador, mod y juego.
- **Parches Lua privados:** dan ~5 fps pero nunca se publican; el VPK público lleva 0 parches.
- **Vita:** `app install` puede fallar (0x80010002) tras borrar el mismo nombre; usar un nombre nuevo. Verificar subidas con `cmp`. Una sola sesión de agente y reservar la consola.
- **Scripts de edición:** no insertar `\r\n` literales en heredocs (rompió `ITERATIONS.md` en 00.89); revisar el diff tras editar.
- **Limpieza de versiones:** usar `git grep`, no `grep -r` sobre todo el repo.

## English
- **Mods run unmodified:** the runtime implements the mod API; the installer renames by `info.lua`, converts PNGs and accepts `.zip` in `mods_in/`.
- A mod with neither `script.lua` nor `modes/` crashes the game (`mods.lua:509`); `lang/` alone does not count. It is moved to `mods_in/rejected/`.
- **Invisible move outlines under mods:** the mod board fills with palette index 3, the same as the outline. Fixed in the public runtime `rect()`, not a Lua patch.
- **PC reproduction needs complete data** (full SGK Extra plus the save); partial downloads hid the bug.
- **Measure before claiming:** PC vs Vita screenshot vs Vita without mods separated presenter, mod and game.
- Private Lua patches give ~5 fps but are never published; the public VPK has 0 patches.
- Vita: `app install` may fail (0x80010002) right after deleting the same name; use a fresh name. Verify uploads with `cmp`.
- Don't put literal `\r\n` in heredoc edit scripts (it corrupted `ITERATIONS.md`); review the diff after editing.
