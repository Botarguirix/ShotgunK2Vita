# ShotgunKing2Vita — 1.0.2

> **Aviso legal:** proyecto no oficial, sin relación con los autores del juego. No incluye ni distribuye archivos del juego. Requiere una copia **legal y propia** de Steam «The Final Checkmate» **1.623b**. No se da soporte a copias piratas ni a otras versiones.
>
> **Disclaimer:** unofficial project, not affiliated with the game authors. It does not include or distribute game files. You need your **own legally obtained copy** of Steam “The Final Checkmate” **1.623b**. Pirated copies and other versions are not supported.

[Español](#español) · [English](#english)

## Español

### Versión

**1.0.2** (build **01.02**, app `SGKV00002`, título de LiveArea **ShotgunK2Vita**). Runtime homebrew en C que ejecuta Lua/LuaJIT con una implementación parcial de SUGAR para PS Vita. No ejecuta el EXE de Windows. Los datos del usuario viven en `ux0:data/shotgunk2vita_steam/`. El VPK no incluye recursos comerciales.

**Soporta MODS:** los mods de Workshop de The Final Checkmate funcionan sin modificarlos (probados: SGK Extra, Better Codex, Glacies' Extra Features, Royal Card Lab, Glacies' Collection y Glac Terminal).

### Novedades de la 1.0.2

- La fuente de texto del juego ahora dibuja á é í ó ú ü ñ ¿ ¡ (probado en PC y en la Vita en el Códice; falta revisar el resto de pantallas). Con ello se pueden usar traducciones con acentos: copia un `<idioma>.txt` a `ux0:data/shotgunk2vita_steam/lang/` y elígelo en Opciones → Idioma. La traducción al español (`spanish.txt`) se publica como archivo aparte en el release 1.0.2.

### Novedades de la 1.0.1

- Menos coste fijo por fotograma: el registro `runtime.log` ya no se escribe de forma síncrona en el hilo principal y la capa HD de texto usa una textura indexada en la GPU con detección de filas cambiadas.
- Medido en la Vita (repetición grabada de 12 719 fotogramas, 500 MHz): la compilación privada con optimizaciones Lua pasa de 52,9 a 57,8 FPS medios. El **VPK público** (sin parches del script del juego) midió **47,9 FPS medios** en la misma prueba; no llega a 60 FPS. Una sola pasada por variante (±1 FPS).
- Nuevas opciones de `performance.cfg` (por defecto activas): `indexed_present=1`, `overlay_p8=1`. Si el texto HD falla, pon `overlay_p8=0`.

### Instalación

1. Instala `ShotgunKing2Vita-steam.vpk` con VitaShell.
2. Crea `ux0:data/shotgunk2vita_steam/` y copia **solo `data.sgr`** desde tu instalación legal de Steam 1.623b.
3. Abre la app: extrae los recursos y prepara las imágenes en el primer arranque. Espera a que termine; no necesitas Python ni FFmpeg.
4. Para actualizar, instala el VPK conservando la carpeta de datos, `save/` y `mods/`. Respalda tus partidas; no importes saves cifrados de PC.

### Controles y touch

![Mapa de controles en español](docs/images/controls_es.png)

L/R físicos envían L2/R2; R dispara. El panel trasero usa L1/R1 para páginas. Un dedo mueve el cursor; mantenerlo quieto 20 frames y luego moverlo arrastra (~0.33 s a 60 FPS); dos dedos hacen clic izquierdo. No hay gesto de clic derecho. Touch frontal está activo por defecto en Steam y se configura con `front_touch=1`.

### Mods

- **Fácil:** copia el `.zip` del mod (o su carpeta de Workshop) a `ux0:data/shotgunk2vita_steam/mods_in/` y abre el juego. La app lo instala en `mods/`, nombra la carpeta según `info.lua`, convierte sus imágenes y mueve los zips ya instalados a `mods_in/done/`. También sirve copiar la carpeta directamente a `mods/`.
- Actívalos desde el menú de mods del juego. Para **SGK Extra**, instala también **glac terminal**, **extra features** y **glacies collection**.
- Usa las versiones de The Final Checkmate. Un mod necesita `script.lua` o una carpeta `modes/`; si no, el juego se cierra al cargarlo, y la app lo aparta a `mods_in/rejected/`.
- Si un mod falla, envía el `runtime.log` de `logs/`: indica qué función falta o qué línea del mod falló.

### Estado

Hay instalador SGR, audio Vorbis, gráficos, fuentes, controles, touch, mods y guardado. La cobertura de SUGAR es parcial: servicios online, saves cifrados de Steam, teclado y clic derecho no están soportados. Quedan sin comprobar apuntar/disparar con todos los mods a la vez y sesiones muy largas. Los resultados de PC no demuestran estabilidad ni FPS en consola. Las optimizaciones Lua privadas no forman parte del VPK público (unos 10 FPS menos en la prueba de la 1.0.1); su generación opcional está en [BUILDING](docs/BUILDING.md).

[Compilación](docs/BUILDING.md) · [Instalación](docs/INSTALLATION.md) · [Estado](docs/STATUS_ITERATION101.md) · [Roadmap](docs/ROADMAP.md) · [Diagnóstico](docs/CRASH_LOGS.md) · [Herramientas y dependencias](third_party/README.md)

## English

### Version

**1.0.2** (build **01.02**, app `SGKV00002`, LiveArea title **ShotgunK2Vita**). A homebrew C runtime for PS Vita that runs Lua/LuaJIT with a partial SUGAR implementation. It does not run the Windows EXE. User data lives in `ux0:data/shotgunk2vita_steam/`. The VPK ships no commercial assets.

**Supports MODS:** Workshop mods for The Final Checkmate run unmodified (tested: SGK Extra, Better Codex, Glacies' Extra Features, Royal Card Lab, Glacies' Collection and Glac Terminal).

### What's new in 1.0.2

- The in-game text font now draws á é í ó ú ü ñ ¿ ¡ (tested on PC and on the Vita in the Codex; other screens not yet reviewed). Translations with accents therefore work: copy a `<language>.txt` into `ux0:data/shotgunk2vita_steam/lang/` and pick it in Options → Language. The Spanish translation (`spanish.txt`) is published as a separate file in the 1.0.2 release.

### What's new in 1.0.1

- Lower fixed per-frame cost: `runtime.log` is no longer written synchronously on the main thread, and the HD text layer uses a GPU indexed texture with changed-row detection.
- Measured on a Vita (recorded replay of 12,719 frames, 500 MHz): the private build with Lua optimizations goes from 52.9 to 57.8 mean FPS. The **public VPK** (no game-script patches) measured **47.9 mean FPS** in the same test; it does not reach 60 FPS. One pass per variant (±1 FPS).
- New `performance.cfg` options (on by default): `indexed_present=1`, `overlay_p8=1`. If HD text misbehaves, set `overlay_p8=0`.

### Installation

1. Install `ShotgunKing2Vita-steam.vpk` with VitaShell.
2. Create `ux0:data/shotgunk2vita_steam/` and copy **only `data.sgr`** from your legal Steam 1.623b install.
3. Launch the app: the first boot extracts resources and prepares images. Wait until it finishes; Python and FFmpeg are not needed.
4. To update, install the VPK keeping the data folder, `save/` and `mods/`. Back up saves; do not import encrypted PC saves.

### Controls and touch

![English control map](docs/images/controls_en.png)

Physical L/R send L2/R2; R shoots. Rear touch sends L1/R1 for pages. Move one finger to move the cursor; hold still for 20 frames then move to drag (~0.33 s at 60 FPS); two fingers perform a left click. No right-click gesture. Front touch is enabled by default in Steam and configured with `front_touch=1`.

### Mods

- **Easy:** copy the mod's `.zip` (or its Workshop folder) into `ux0:data/shotgunk2vita_steam/mods_in/` and start the game. The app installs it into `mods/`, names the folder from `info.lua`, converts its images and moves installed zips to `mods_in/done/`. Copying the folder straight into `mods/` also works.
- Enable them from the in-game mods menu. For **SGK Extra**, also install **glac terminal**, **extra features** and **glacies collection**.
- Use The Final Checkmate versions. A mod needs `script.lua` or a `modes/` folder; otherwise the game crashes loading it, and the app moves it to `mods_in/rejected/`.
- If a mod fails, send the `runtime.log` from `logs/`: it names the missing function or the failing mod line.

### Status

Includes SGR installation, Vorbis audio, graphics/fonts, controls, touch, mods and saving. SUGAR coverage is partial: online services, Steam encrypted saves, keyboard input and right-click are unsupported. Aiming/shooting with every mod enabled at once and very long sessions are untested. PC results do not establish console stability or FPS. Private Lua optimizations are excluded from the public VPK (about 10 FPS lower in the 1.0.1 test); optional local generation is described in [BUILDING](docs/BUILDING.md).

[Building](docs/BUILDING.md) · [Installation](docs/INSTALLATION.md) · [Status](docs/STATUS_ITERATION101.md) · [Roadmap](docs/ROADMAP.md) · [Diagnostics](docs/CRASH_LOGS.md) · [Tools and dependencies](third_party/README.md)
