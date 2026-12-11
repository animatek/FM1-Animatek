#!/usr/bin/env python3
"""Lee /dev/usbmonN (API binaria, read()) y guarda un pcap LINKTYPE_USB_LINUX (189).
Uso: usbcap.py BUS DEVNUM salida.pcap"""
import os, struct, sys, time

bus, dev, out = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
fd = os.open(f"/dev/usbmon{bus}", os.O_RDONLY)
with open(out, "wb") as f:
    f.write(struct.pack("<IHHiIII", 0xA1B2C3D4, 2, 4, 0, 0, 65535, 189))
    f.flush()
    n = 0
    while True:
        buf = os.read(fd, 1 << 20)
        if len(buf) < 48 or buf[11] != dev:
            continue
        sec, usec = struct.unpack_from("<qi", buf, 16)
        f.write(struct.pack("<IIII", sec & 0xFFFFFFFF, usec, len(buf), len(buf)))
        f.write(buf)
        f.flush()
        n += 1
