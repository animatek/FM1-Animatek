#!/usr/bin/env python3
"""Saca los mensajes MIDI de un pcap de usbmon (USB-MIDI, endpoints 0x04 y 0x84).

Uso: usbmidi.py captura.pcap > captura.txt
Cada línea: tiempo, sentido (PC>SMK o SMK>PC), cable y los bytes MIDI.
Los SysEx salen ya juntos. Necesita tshark.
"""
import subprocess, sys

out = subprocess.run(["tshark", "-r", sys.argv[1], "-T", "fields",
                      "-e", "frame.time_relative", "-e", "usb.endpoint_address",
                      "-e", "usb.urb_type", "-e", "usb.capdata"],
                     capture_output=True, text=True, check=True).stdout
NB = {0x4: 3, 0x5: 1, 0x6: 2, 0x7: 3}   # CIN de SysEx: bytes útiles del paquete
buf = {}
for line in out.splitlines():
    p = line.split("\t")
    if len(p) < 4 or not p[3]:
        continue
    t, ep, urb, d = float(p[0]), p[1], p[2], bytes.fromhex(p[3])
    # Lo que sale del PC tiene los datos al enviarse ('S'); lo que entra, al completarse ('C')
    if (ep == "0x04" and urb != "'S'") or (ep == "0x84" and urb != "'C'"):
        continue
    dirn = "PC>SMK" if ep == "0x04" else "SMK>PC"
    for i in range(0, len(d) - 3, 4):
        cin, cable = d[i] & 0xF, d[i] >> 4
        if cin in NB:
            buf.setdefault((dirn, cable), bytearray()).extend(d[i + 1:i + 1 + NB[cin]])
            if cin != 0x4:
                m = bytes(buf.pop((dirn, cable)))
                print(f"{t:8.3f} {dirn} c{cable} {m.hex(' ')}")
        elif cin in (0x8, 0x9, 0xA, 0xB, 0xE):
            print(f"{t:8.3f} {dirn} c{cable} {d[i + 1:i + 4].hex(' ')}")
