#!/usr/bin/env python3
"""Decodifica los SysEx de M-VAVE (cabecera 00 59) de la salida de usbmidi.py.

Uso: decode.py captura.txt — una línea por mensaje distinto, con orden, longitud,
suma comprobada y los datos ya desempaquetados de 7 a 8 bits."""
import sys
def unpack(b):
    raw=[];bits=0;v=0
    for x in b[1:-1]:
        v|=x<<bits;bits+=7
        if bits>=8: raw.append(v&255);v>>=8;bits-=8
    return raw
seen=set()
for l in open(sys.argv[1]):
    p=l.split()
    if 'f0' not in p: continue
    t,dn=p[0],p[1]; m=bytes.fromhex(''.join(p[p.index('f0'):]))
    r=unpack(m)
    key=(dn,bytes(r))
    if key in seen: continue
    seen.add(key)
    L=r[3]|(r[4]<<8); pay=r[6:-1]; ok=(sum(r[6:])&255)==255
    print(f"{t:>8} {dn} cmd={r[2]:02x} len={L:3d}/{len(pay):3d} sumOK={ok} hdr={bytes(r[:6]).hex(' ')} | {bytes(pay).hex(' ')}")
