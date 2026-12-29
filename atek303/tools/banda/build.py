#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Compila banda.c con las mismas opciones que el simulador (base/tools/build.py --host).

    FM1B_BOARD=smk37 FM1B_MODEL=pro python3 tools/banda/build.py SALIDA     (el servidor la busca como `banda`)
    FM1B_BOARD=fm1 python3 tools/banda/build.py SALIDA                      (la del FM-1: `banda-fm1`)
    ... build.py --simulador SALIDA     el simulador, con el SysEx de la app en --serve (para probar.py)
"""
import runpy
import subprocess
import sys
from pathlib import Path

AQUI = Path(__file__).resolve().parent
RAIZ = AQUI.parent.parent
sim = sys.argv[1] == "--simulador"
salida = str(Path(sys.argv[-1]).resolve())
ejecutar = subprocess.run


def run(cmd, *a, **k):
    fuente = str(RAIZ / "base" / "host" / "plat_host.c")
    if isinstance(cmd, list) and fuente in cmd:
        cmd = list(cmd)
        cmd[cmd.index("-o") + 1] = salida
        if sim:
            # --serve junta en un solo búfer los trozos del espejo y los SysEx de la app, y al final de un "run" uno
            # corta al otro (el aparato no: usb.c manda cada uno entero). Cada uno con el suyo, en una copia
            texto = Path(fuente).read_text()
            corte = texto.index("            for (uint32_t i = 0; i < hsx_n; i++) {    /* the SysEx ring's frames")
            fin = texto.index("            hsx_n = hsx_lost = 0;", corte)
            texto = (texto[:corte] + "            {\n            static uint8_t part[1 << 16];\n            static size_t pn;\n"
                     + texto[corte:fin] + "            }\n" + texto[fin:])
            copia = Path(salida + ".c")
            copia.write_text(texto)
            cmd[cmd.index(fuente)] = str(copia)
            cmd[1:1] = ["-DFM1B_COMPANION=1", "-I" + str(RAIZ / "base" / "host")]
        else:
            cmd[cmd.index(fuente)] = str(AQUI / "banda.c")
            cmd[1:1] = ["-DPLAT_WEB", "-I" + str(RAIZ / "base" / "host")]
    return ejecutar(cmd, *a, **k)


subprocess.run = run
script = RAIZ / "base" / "tools" / "build.py"
sys.path.insert(0, str(script.parent))
sys.argv = [str(script), str(RAIZ / "app"), "--host"]
try:
    runpy.run_path(str(script), run_name="__main__")
except SystemExit as e:
    if e.code:
        raise
print("hecho   ", salida)
