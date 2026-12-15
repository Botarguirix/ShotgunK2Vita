# Informe de roadmap — iteración 00.87

**Hecho:** perfil de líneas con los parches; 2 parches Lua nuevos (física estática y botones de casilla); +1,5 fps medios en consola (50,9 → 52,4).

**Descartado con datos:** más rutas nativas por entidad (`dre` nativo ya fue más lento; la API de C cuesta más que el intérprete en campos sueltos), contadores por lotes (cambia el orden de ticks).

**Siguiente:** coste fijo por fotograma fuera de Lua (pantalla ≈2 ms, escritura de registro ≈1,5 ms, `phases_us`), dibujo de casillas (caché de capa), picos de turno (`get_range`, `score_grid`), y después mods y conversión de datos desde el VPK.
