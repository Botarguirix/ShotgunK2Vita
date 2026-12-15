#!/usr/bin/env python3
"""Aplica (o comprueba) el parche de rutas rapidas C sobre code.lua.

El parche (tools/patches/code_fast_paths.diff) hace que el juego llame a
sg_trace_dist, sg_depth_lists, sg_upe_phys y sg_tick_counters cuando el runtime
las registra. Sin el parche esas rutas existen pero nunca se usan.

Uso: apply_fast_paths.py ARCHIVO.LUA [--patch DIFF] [--check] [--out DESTINO]
 Parches: code_fast_paths.diff (code.lua), no_hdtext_data.diff (code/data.lua),
 no_hdtext_save.diff (code/save.lua): quitan la opcion HD TEXT.
 --check  no escribe; sale 0 si ya esta parcheado o si el parche encaja.
Es idempotente y conserva el fin de linea (LF/CRLF) del archivo.
"""
import argparse, hashlib, pathlib, re, sys

PATCH = pathlib.Path(__file__).with_name("patches") / "code_fast_paths.diff"


def marker(text):
    for line in text.split("\n"):
        if line.startswith("+") and not line.startswith("+++") and line[1:].strip():
            return line[1:]
    return None


def parse(text):
    hunks, cur = [], None
    for line in text.split("\n"):
        m = re.match(r"@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@", line)
        if m:
            cur = {"old": int(m.group(1)), "lines": []}
            hunks.append(cur)
        elif cur is not None and line[:1] in (" ", "+", "-"):
            cur["lines"].append((line[0], line[1:]))
    return hunks


def apply(src_lines, hunks):
    out, pos = [], 0
    for h in hunks:
        old = [t for k, t in h["lines"] if k in " -"]
        new = [t for k, t in h["lines"] if k in " +"]
        start = h["old"] - 1
        # Busca el contexto exacto cerca de la posicion declarada.
        found = None
        for delta in sorted(range(-40, 41), key=abs):
            s = start + delta
            if s >= pos and src_lines[s:s + len(old)] == old:
                found = s
                break
        if found is None:
            raise SystemExit(f"el hunk en la linea {h['old']} no encaja: code.lua no es la base esperada")
        out += src_lines[pos:found] + new
        pos = found + len(old)
    return out + src_lines[pos:]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("code")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--out")
    ap.add_argument("--patch", default=str(PATCH), help="diff a aplicar (por defecto code_fast_paths.diff; tambien no_hdtext_data.diff y no_hdtext_save.diff)")
    a = ap.parse_args()
    raw = pathlib.Path(a.code).read_bytes()
    crlf = b"\r\n" in raw
    text = raw.decode("utf-8").replace("\r\n", "\n")
    patch_text = pathlib.Path(a.patch).read_text(encoding="utf-8")
    mark = marker(patch_text)
    if mark and mark in text:
        print("ya parcheado")
        if a.out and not a.check:
            pathlib.Path(a.out).write_bytes(raw)
        return 0
    lines = text.split("\n")
    result = apply(lines, parse(patch_text))
    final = "\n".join(result)
    if a.check:
        print("el parche encaja")
        return 0
    data = (final.replace("\n", "\r\n") if crlf else final).encode("utf-8")
    pathlib.Path(a.out or a.code).write_bytes(data)
    print("parcheado sha256", hashlib.sha256(data).hexdigest())
    return 0


if __name__ == "__main__":
    sys.exit(main())
