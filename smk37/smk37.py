#!/usr/bin/env python3
"""Lee el SMK-37 PRO de M-VAVE desde Linux, por el mismo SysEx que Midi Suite.

    smk37.py globales          # los 100 bytes de la zona 04, con los campos que se conocen
    smk37.py globales --crudo  # además, todos los bytes en hexadecimal

    smk37.py colores --aleatorio            # color al azar en los 16 pads del preset activo
    smk37.py colores --restaurar COPIA.json # deja los colores de una copia

`globales` solo lee (orden 0x23). `colores` escribe (orden 0x22) los 3 bytes de color de
cada pad, como Midi Suite, pero antes guarda los de ahora en backups/smk37/. No manda Save.
El protocolo está en docs/06-smk37-pro.md. Usa `amidi` (alsa-utils), sin dependencias de Python.
"""
import argparse, json, random, re, subprocess, sys, time
from pathlib import Path

LEER = 0x23
ESCRIBIR = 0x22
ZONA_PRESETS = 0x05
TAM_PRESET = 0x49E3
PAD0, TAM_PAD = 0x117, 74   # pad n en PAD0 + TAM_PAD*(n-1); +4 +5 +6 = R G B
COPIAS = Path(__file__).resolve().parent.parent / "backups" / "smk37"
ZONA_GLOBALES = 0x04


def pack7(data):
    """8 bits -> flujo de 7 bits, el bit bajo primero (como pack7 del FM-1)."""
    out, bits, valor = [], 0, 0
    for b in data:
        valor |= b << bits
        bits += 8
        while bits >= 7:
            out.append(valor & 0x7F)
            valor >>= 7
            bits -= 7
    if bits:
        out.append(valor & 0x7F)
    return out


def unpack7(data):
    raw, bits, valor = [], 0, 0
    for b in data:
        valor |= b << bits
        bits += 7
        if bits >= 8:
            raw.append(valor & 0xFF)
            valor >>= 8
            bits -= 8
    return raw


def trama(orden, datos):
    suma = sum(datos) & 0xFF
    cuerpo = [0x00, 0x59, orden, len(datos) & 0xFF, len(datos) >> 8, 0x00, *datos, (~suma) & 0xFF]
    return bytes([0xF0, *pack7(cuerpo), 0xF7])


def leer_trama(sysex):
    """Devuelve (orden, datos) si es un SysEx 00 59 con la suma bien; si no, None."""
    raw = unpack7(sysex[1:-1])
    if len(raw) < 7 or raw[0] != 0x00 or raw[1] != 0x59:
        return None
    n = raw[3] | (raw[4] << 8)
    datos = raw[6:6 + n]
    if len(datos) != n or (sum(raw[6:6 + n + 1]) & 0xFF) != 0xFF:
        return None
    return raw[2], datos


def puerto():
    """El puerto Private del SMK-37 (el que usa Midi Suite: cable 0)."""
    salida = subprocess.run(["amidi", "-l"], capture_output=True, text=True, check=True).stdout
    for linea in salida.splitlines():
        m = re.search(r"(hw:\d+,\d+,\d+)\s+SMK-37 Pro-Private", linea)
        if m:
            return m.group(1)
    sys.exit("No encuentro el SMK-37 PRO (amidi -l). ¿Está enchufado y no lo tiene la VM?")


def leer(zona, direccion, longitud, port):
    datos = [zona, *direccion.to_bytes(4, "little"), *longitud.to_bytes(3, "little")]
    r = subprocess.run(["amidi", "-p", port, "-S", trama(LEER, datos).hex(), "-d", "-t", "0.5"],
                       capture_output=True, text=True)
    if r.returncode != 0 and not r.stdout:
        sys.exit(f"amidi falló: {r.stderr.strip()}")
    recibido = bytes.fromhex("".join(r.stdout.split()))
    for m in re.finditer(rb"\xF0[\x00-\x7F]*\xF7", recibido):
        t = leer_trama(m.group(0))
        if t and t[0] == LEER and t[1][:8] == datos:
            return bytes(t[1][8:])
    sys.exit("El teclado no ha contestado a la lectura (o la respuesta no cuadra).")


def escribir(zona, direccion, valores, port):
    """Un mensaje 0x22 por byte, como Midi Suite; cada uno tiene que volver con OK (00)."""
    # Uno por envío: si van varios seguidos en el mismo envío, el teclado no contesta a ninguno.
    for i, v in enumerate(valores):
        msg = trama(ESCRIBIR, [zona, *(direccion + i).to_bytes(4, "little"), 1, 0, 0, v])
        r = subprocess.run(["amidi", "-p", port, "-S", msg.hex(), "-d", "-t", "0.3"],
                           capture_output=True, text=True)
        recibido = bytes.fromhex("".join(r.stdout.split()))
        oks = [t for m in re.finditer(rb"\xF0[\x00-\x7F]*\xF7", recibido)
               if (t := leer_trama(m.group(0))) and t[0] == 0x00]
        if len(oks) != 1 or oks[0][1] != [0]:
            sys.exit(f"Escritura en {direccion + i:#x}: el teclado no la ha confirmado. Paro.")


def leer_pads(base, port):
    crudo = leer(ZONA_PRESETS, base + PAD0, 8 * TAM_PAD, port) + \
            leer(ZONA_PRESETS, base + PAD0 + 8 * TAM_PAD, 8 * TAM_PAD, port)
    return [crudo[i * TAM_PAD:(i + 1) * TAM_PAD] for i in range(16)]


def cmd_colores(args):
    port = puerto()
    preset = leer(ZONA_GLOBALES, 0, 1, port)[0]
    base = preset * TAM_PRESET
    pads = leer_pads(base, port)
    antes = [list(p[4:7]) for p in pads]
    if args.restaurar:
        copia = json.loads(Path(args.restaurar).read_text())
        if copia["preset"] != preset:
            sys.exit(f"La copia es del preset {copia['preset'] + 1} y el activo es el {preset + 1}.")
        nuevos = copia["colores"]
    else:
        COPIAS.mkdir(parents=True, exist_ok=True)
        f = COPIAS / f"colores-preset{preset + 1}-{time.strftime('%Y%m%d-%H%M%S')}.json"
        f.write_text(json.dumps({"preset": preset, "colores": antes}))
        print(f"Colores de ahora guardados en {f}")
        nuevos = [[random.randrange(256) for _ in range(3)] for _ in range(16)]
    for n, (a, c) in enumerate(zip(antes, nuevos), 1):
        escribir(ZONA_PRESETS, base + PAD0 + TAM_PAD * (n - 1) + 4, c, port)
        print(f"  Pad {n:2d}: {bytes(a).hex()} -> {bytes(c).hex()}")
    despues = [list(p[4:7]) for p in leer_pads(base, port)]
    print("Comprobado al releer: " + ("todo igual que lo enviado." if despues == nuevos
                                      else "NO coincide con lo enviado."))


GLOBALES = [  # byte, nombre, cómo se enseña
    (0, "Preset activo", lambda v: f"Presets {v + 1}"),
    (1, "PadCurve", lambda v: str(v + 1)),
    (2, "KeyCurve", lambda v: str(v + 1)),
    (3, "PitchStep", str),
    (4, "PadAftertouch", lambda v: "sí" if v else "no"),
]


def cmd_globales(args):
    port = puerto()
    g = leer(ZONA_GLOBALES, 0, 100, port)
    print(f"SMK-37 PRO en {port}: {len(g)} bytes de globales\n")
    for i, nombre, ver in GLOBALES:
        print(f"  {nombre:<14} {ver(g[i]):<10} (byte {i}: {g[i]:#04x})")
    print("\n  El resto de bytes aún no se sabe qué son (docs/06-smk37-pro.md).")
    if args.crudo:
        print()
        for i in range(0, len(g), 16):
            print(f"  {i:3d}  {g[i:i + 16].hex(' ')}")


def main():
    ap = argparse.ArgumentParser(description="Lee el SMK-37 PRO y cambia el color de los pads.")
    sub = ap.add_subparsers(dest="orden", required=True)
    p = sub.add_parser("globales", help="lee los ajustes globales (zona 04)")
    p.add_argument("--crudo", action="store_true", help="enseña también los 100 bytes")
    p.set_defaults(func=cmd_globales)
    p = sub.add_parser("colores", help="cambia el color de los 16 pads del preset activo")
    g = p.add_mutually_exclusive_group(required=True)
    g.add_argument("--aleatorio", action="store_true", help="un color al azar por pad")
    g.add_argument("--restaurar", metavar="COPIA", help="los colores de una copia .json")
    p.set_defaults(func=cmd_colores)
    args = ap.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
