# Build 01.02 — Steam (SGKV00002): acentos y ñ en la fuente pixel + traducción al español

Base: 01.01 (1.0.1). Cambios de runtime nativo, públicos y sin parches Lua. La traducción es un archivo aparte (no va dentro del VPK); se publica como archivo del release 1.0.2.

## Problema
- El juego sólo trae `safe_english.txt`; los demás idiomas se activan si hay `lang/<idioma>.txt` (el menú Idioma los lista; los vacíos caen al inglés).
- La fuente de texto en pantalla (`pico`, 3–5 px) no tiene á í ó ú ñ ü ¿ ¡. Además el juego reserva los códigos de é è ê ô û para iconos de menú, así que un «é» saldría como icono. El TTF HD (Terminus) a 320×180 no se lee.

## Cambios
1. `src/graphics.c`: las letras acentuadas se componen con la letra mayúscula base (el juego pone el texto pico en mayúsculas) más una marca de 1 px en la fila libre sobre la letra (el paso de línea de 6 px la deja vacía); ¿ y ¡ son ? y ! volteados; ñ lleva una raya.
2. `src/runtime.c`: al leer `lang/*.txt`, é è ê ô û pasan a U+E0xx, que la fuente dibuja como letras; los iconos de menú no cambian.
3. Pruebas: `tests/test_text_accents.c/.py` (nuevo `ok text-accents` en `check_iteration_mingw.sh`).
4. Traducción: `private/translations/es/spanish.txt` (901 claves, español neutro, tuteo; «vos» en los diálogos del tutorial). Cartas, logros, descripciones, finales y reglas de plural; mismos marcadores ($0, <piece>, (s), |).

## Pruebas
- PC (MinGW): `check_iteration_mingw.sh` PASS (hash de repetición sin cambios, `mod-zip`, `text-accents`). Comprobado además que el español carga (`play=Jugar`, 902 líneas, `lang_endonym=Español`) y que el menú y el HUD muestran el texto; las marcas de acento son de 1 píxel y se comprobaron por píxeles.
- Comprobadas las 901 claves y los marcadores de la traducción frente al inglés con un script (claves iguales, sin duplicados).
- **Consola (Vita .73, 2026-12-21):** VPK instalado, `spanish.txt` copiado y el español aplicado; en el Códice se ven «CÓDICE», «CARIÑO», «LÍDER», «ATRÁS» con tilde y ñ y la descripción de una carta cabe en su recuadro. No revisados: partida, tutorial, cartas al subir de piso, finales, FPS.

## Limitaciones conocidas
- Una marca de 1 px es pequeña; ñ se ve como N con raya.
- No se revisó pantalla por pantalla el desbordamiento de textos largos (códice, descripciones de cartas); las etiquetas cortas del HUD sí caben.
- La traducción no es oficial ni está revisada por nativos; 4 piezas tienen género mixto («$0 de las negras»).

## Recorrido que debe verificar el usuario
1. Instala el VPK 01.02 sobre `SGKV00002` (datos, saves y mods se conservan).
2. Copia `spanish.txt` a `ux0:data/shotgunk2vita_steam/lang/` y abre el juego.
3. Opciones → Idioma: elige **Español** (el botón muestra «Español»; los idiomas vacíos muestran inglés).
4. Revisa menú, Códice, una partida (HUD, cartas al subir de piso) y el tutorial; busca textos cortados o iconos donde debería haber una vocal con tilde.
