# Informe de roadmap — iteración 00.85

**Base:** Steam 1.623b (SGKV00002), rama `steam/main-0.78`. APK 1.5 retirada.

**Hecho:** audio con hilo decodificador, presentación indexada P8, `fflush` fuera del hilo principal, watchdog nativo, regresión de PC con datos Steam.

**Pendiente (orden):**
1. Medir 00.85 en consola con la repetición grabada y comparar con la línea base 00.78 (44,7 fps; `lua_jit=1` 47,4).
2. Decidir `lua_jit=1` por defecto (el watchdog ya existe).
3. Hito de mods: instalar mods copiando a `mods/`, menú de mods y conversión de datos Steam desde el VPK en la propia Vita.
4. Rutas rápidas de Lua en datos Steam (`steam_fast_paths.diff`, privado) si la medición lo justifica.

60 fps no está garantizado; se informará con mediciones de consola.
