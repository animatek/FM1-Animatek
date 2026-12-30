#!/usr/bin/env python3
"""Saca los mensajes MIDI de un pcap de usbmon (USB-MIDI, endpoints 0x04 y 0x84).

Uso: usbmidi.py captura.pcap > captura.txt
Cada línea: tiempo, sentido (PC>SMK o SMK>PC), cable y los bytes MIDI.
Los SysEx salen ya juntos. Lee el pcap directamente (cabecera usbmon de 48 bytes):
tshark cambia de campo según haya visto o no la conexión inicial del aparato.
"""
import struct, sys

NB = {0x4: 3, 0x5: 1, 0x6: 2, 0x7: 3}   # CIN de SysEx: bytes útiles del paquete
buf = {}
t0 = None
with open(sys.argv[1], "rb") as f:
    f.read(24)
    while True:
        rec = f.read(16)
        if len(rec) < 16:
            break
        sec, usec, incl, _orig = struct.unpack("<IIII", rec)
        pkt = f.read(incl)
        if len(pkt) < 48:
            continue
        t = sec + usec / 1e6
        t0 = t if t0 is None else t0
        tipo, ep = chr(pkt[8]), pkt[10]
        data = pkt[48:]
        # Lo que sale del PC tiene los datos al enviarse ('S'); lo que entra, al completarse ('C')
        if not data or not ((ep == 0x04 and tipo == "S") or (ep == 0x84 and tipo == "C")):
            continue
        dirn = "PC>SMK" if ep == 0x04 else "SMK>PC"
        for i in range(0, len(data) - 3, 4):
            cin, cable = data[i] & 0xF, data[i] >> 4
            if cin in NB:
                buf.setdefault((dirn, cable), bytearray()).extend(data[i + 1:i + 1 + NB[cin]])
                if cin != 0x4:
                    m = bytes(buf.pop((dirn, cable)))
                    print(f"{t - t0:8.3f} {dirn} c{cable} {m.hex(' ')}")
            elif cin in (0x8, 0x9, 0xA, 0xB, 0xE):
                print(f"{t - t0:8.3f} {dirn} c{cable} {data[i + 1:i + 4].hex(' ')}")
