#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""El simulador hace de SMK-37 con el USB a su paso (48 bytes/ms) y esto, de ordenador: la pantalla que se
reconstruye con la franja (SysEx 44..46 + banda) tiene que ser la del aparato, y llegar antes que en pixeles.

    python3 tools/banda/probar.py SIMULADOR BANDA SERVIDOR_DIR [pantalla|pixeles|franja]
(SIMULADOR y BANDA, de build.py, los dos del mismo aparato; con los del FM-1, FM1B_BOARD=fm1 delante; SERVIDOR_DIR, obs-animatek/pantalla-smk37)"""
import os
import sys
import tempfile
import subprocess
from pathlib import Path

AQUI = Path(__file__).resolve().parent
sys.path[:0] = [str(AQUI.parent.parent / "base" / "tools"), sys.argv[3]]
import servidor as V                                                    # noqa: E402
from fm1_mirror import Screen                                           # noqa: E402

B_SEL, B_LFO, B_EDIT, B_GLO, B_HOME, B_ARP, B_SEQ, B_PLAY = 1, 3, 4, 5, 6, 8, 9, 10
if os.environ.get('FM1B_BOARD') == 'fm1':              # los mismos sitios, con sus botones
    B_ARP, B_SEQ = B_LFO, B_EDIT
Y, H = 32, 80


class Aparato:
    def __init__(self, franja):
        self.p = subprocess.Popen([sys.argv[1], "--serve", tempfile.gettempdir()], stdin=subprocess.PIPE,
                                  stdout=subprocess.PIPE, text=True)
        self.t, self.franja, self.bytes, self.avisos = 0, franja, 0, 0
        self.scr, self.banda = Screen(), V.Banda(Path(sys.argv[2]))
        self.fb = Path(tempfile.mkdtemp()) / "fb"
        self.oir = False
        self.corre(4200)                                                # la intro
        self.oir = True
        self.sx(V.trama(0x50, b"\0"))
        if franja:
            self.sx(V.orden_app(44, 1))
        self.sx(V.trama(0x50, b"\2"))
        self.vivo = self.t

    def di(self, s):
        self.p.stdin.write(s + "\n")
        self.p.stdin.flush()

    def sx(self, b):
        self.di("sx " + b.hex().upper())

    def corre(self, ms, paso=5):
        fin = self.t + ms
        while self.t < fin:
            if self.oir and self.t - self.vivo >= 2000:
                self.vivo = self.t
                self.sx(V.trama(0x50, b"\1"))
                if self.franja:
                    self.sx(V.orden_app(44, 1))
            n = min(paso, fin - self.t) if self.oir else ms
            self.di(f"run {n}")
            self.t += n
            while not (l := self.p.stdout.readline()).startswith("ok"):
                if not l:
                    raise SystemExit("el simulador ha muerto")
                if l.startswith("sx ") and self.oir:
                    m = bytes.fromhex(l[3:])
                    self.bytes += len(m)
                    if m[1:4] == b"\x7D\x41\x54":
                        if m[4] in (45, 46):
                            self.avisos += 1
                            self.banda.mensaje(m[4], m[5:-1], self.t / 1000)
                    else:
                        self.scr.frame(m)

    def boton(self, *b):
        self.di(f"buttons {sum(1 << i for i in b)}")
        self.p.stdout.readline()
        self.corre(60)
        self.di("buttons 0")
        self.p.stdout.readline()
        self.corre(60)

    def gira(self, k, n):
        self.di(f"turn {k} {n}")
        self.p.stdout.readline()

    def suya(self):
        self.di(f"fbdump {self.fb}")
        self.p.stdout.readline()
        d = self.fb.read_bytes()
        # (fb guarda los bytes como el panel: el alto primero)
        return [d[i] << 8 | d[i + 1] for i in range(0, len(d), 2)]

    def nuestra(self):
        px = list(self.scr.px)
        q = self.banda.cuadro(self.t / 1000) if self.franja else None
        if q:
            px[Y * 240:(Y + H) * 240] = [q[i] << 8 | q[i + 1] for i in range(0, len(q), 2)]
        return px

    def distintos(self, a=0, b=240):
        x, y = self.suya(), self.nuestra()
        return sum(p != q for p, q in zip(x[a * 240:b * 240], y[a * 240:b * 240]))


fallos = 0


def en_marcha(a, veces=12):
    """La franja en movimiento: el aparato la dibuja cada 60 o 100 ms y aquí se dibuja siempre, así que la suya tiene
    que ser la nuestra de hace un momento. El paisaje y la tira de pasos (de la fila 70) van cada uno con su reloj, y
    se miran aparte. El peor de varios instantes: (píxeles distintos, ms atrás, ms entre los dos)."""
    peor, lejos, entre = 0, 0, 0
    for _ in range(veces):
        a.corre(83)
        suya = a.suya()[Y * 240:(Y + H) * 240]
        nuestras = [(d, a.banda.cuadro((a.t + d) / 1000)) for d in range(-160, 41)]
        nuestras = [(d, [q[i] << 8 | q[i + 1] for i in range(0, len(q), 2)]) for d, q in nuestras]
        cual = []
        for y0, y1 in ((0, 70), (70, H)):
            n, _, d = min((sum(p != q for p, q in zip(suya[y0 * 240:y1 * 240], v[y0 * 240:y1 * 240])), abs(d), d)
                          for d, v in nuestras)
            peor, lejos = max(peor, n), max(lejos, abs(d))
            cual.append(d)
        entre = max(entre, abs(cual[0] - cual[1]))
    return peor, lejos, entre


def ver(que, n, tope=0):
    global fallos
    fallos += n > tope
    print("  ok  " if n <= tope else "FALLA ", que, "·", n, "píxeles distintos" + (f" (tope {tope})" if tope else ""))


def retraso(a):
    """de girar CUTOFF a ver el mando como lo ensena el aparato, con el secuenciador en marcha (ms)"""
    out = []
    for i in range(12):
        a.gira(0, 3 if i % 2 else -3)
        a.corre(20)
        t0, quiere = a.t - 20, a.suya()[112 * 240:]
        while a.nuestra()[112 * 240:] != quiere and a.t - t0 < 1500:
            a.corre(5)
            quiere = a.suya()[112 * 240:]
        out.append(a.t - t0)
        a.corre(137)
    out.sort()
    return out[len(out) // 2], out[-1]


parte = sys.argv[4] if len(sys.argv) > 4 else ""
if parte in ("", "pantalla"):
    a = Aparato(True)
    a.corre(1500)
    ver("parado, la página principal", a.distintos())
    a.gira(0, 4)
    a.corre(1500)
    ver("parado, CUTOFF girado", a.distintos())
    for nombre, b in (("PLAY y STOP", (B_PLAY,)),):
        a.boton(*b)
        a.corre(2000)
        ver("en marcha, lo que no es la franja", min(a.distintos(0, 32) + a.distintos(112, 240) for _ in range(1)))
        n, ms, e = en_marcha(a)
        ver(f"en marcha, la franja (la del aparato, a {ms} ms como mucho; la tira, a {e} del paisaje)", n, 12)
        a.boton(*b)
        a.corre(1500)
    for nombre, b in (("presets", B_SEL), ("opciones", B_GLO), ("secuenciador", B_SEQ), ("LFO", B_ARP)):
        a.boton(b)
        a.corre(250)
        fr = a.banda.cuadro(a.t / 1000)
        ver(f"{nombre} (franja {'sí' if fr else 'no'}), fuera de la franja", a.distintos(0, 32) + a.distintos(112, 240))
        if fr:
            n, ms, e = en_marcha(a)
            ver(f"{nombre}, la franja (la del aparato, a {ms} ms como mucho; la tira, a {e} del paisaje)", n, 12)
        else:
            ver(f"{nombre}, la zona de la franja", a.distintos(32, 112))
        a.boton(B_HOME)
        a.corre(4000)
        ver(f"de vuelta de {nombre}", a.distintos(0, 32) + a.distintos(112, 240))
    a.sx(V.orden_app(44, 0))
    a.franja = False
    a.corre(1500)
    ver("franja quitada: vuelve en píxeles", a.distintos())
for franja in (False, True):
    if parte not in ("", "franja" if franja else "pixeles"):
        continue
    a = Aparato(franja)
    a.corre(1500)
    a.boton(B_PLAY)
    a.corre(1000)
    a.bytes, t0, f0 = 0, a.t, a.scr.frames
    a.corre(4000)
    print(("con franja " if franja else "en píxeles "), f"{a.bytes / 4000:.1f} KB/s", "· mando: mediana %d ms, peor %d ms" % retraso(a))
print("\nfallos:", fallos)
sys.exit(fallos > 0)
