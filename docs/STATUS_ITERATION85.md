# Build 00.85 — Steam (SGKV00002)

Base: `steam/main-0.78` (origin/main, Steam 1.623b). La variante APK 1.5 (SGKV00001) ya no forma parte del proyecto ni de la entrega.

## Cambios
- **Audio:** motor con hilo decodificador (stb_vorbis) y cola de bloques; corrige los cortes de música. El usuario confirmó "ya suena sin cortes" en consola durante la iteración previa.
- **Presentación indexada (P8):** el GPU aplica la paleta; se omite la conversión RGBA en CPU y se sube 1 byte por píxel. Interruptor `indexed_present` en `performance.cfg` (por defecto 1) y retroceso automático a RGBA si falla.
- **Diagnósticos:** el `fflush` de CSV y log sale del hilo principal (causaba ~441 fotogramas lentos cada 250 ms en la línea base).
- **Watchdog nativo:** si el bucle principal no avanza 30 s, registra `watchdog_hang` y sale al LiveArea. Protege ante mods en bucle infinito, necesario antes de poder usar `lua_jit=1` por defecto.
- Sondas y scripts de PC traídos de la rama experimental (`check_iteration_mingw.sh`, replay, fast-paths). El parche privado `steam_fast_paths.diff` no se aplica en la entrega pública (cero parches privados).

## Validación
- PASS PC (MinGW UCRT64, sin sanitizers): `scripts/check_iteration_mingw.sh`, incluidas repetición y repetición con parche (mismo hash). Linux/ASan/UBSan y `sg_diagnostics_probe` no ejecutados.
- PASS estático: VPK validado por `tools/validate_vpk.py` (ARM, SFO 00.85, SGKV00002).

## Hardware: PENDIENTE
**La 00.85 no se ha medido en la Vita.** Las pasadas de `reports/iterations/00.85/console/` (A_jit0 44,7 fps, B_lines 43,5, C_jit1 47,4 con `lua_jit=1`) se tomaron con el build 00.78 como línea base. No se declara mejora de FPS ni de fluidez. El objetivo de 60 fps sigue sin alcanzarse (la línea base ronda 45 fps en la repetición grabada).

## Recorrido para el usuario
1. Instalar el VPK sobre SGKV00002 (conserva `ux0:data/shotgunk2vita_steam/`, saves y mods).
2. Abrir, pasar al tablero y jugar unos minutos con música: comprobar que no hay cortes ni imagen rota.
3. Si hay `indexed_present=0` en `performance.cfg`, la presentación vuelve a RGBA para comparar.
4. Enviar `logs/` y `performance.csv` para medir FPS reales.
