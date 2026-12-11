#!/usr/bin/env python3
"""Reconstruye los presets (zona 05) de las lecturas que hace Midi Suite y
enseña los 16 pads de los presets 1 y 2. Uso: dump.py captura.txt"""
import sys
def unpack(b):
    raw=[];bits=0;v=0
    for x in b[1:-1]:
        v|=x<<bits;bits+=7
        if bits>=8: raw.append(v&255);v>>=8;bits-=8
    return raw
mem={}
for l in open(sys.argv[1]):
    p=l.split()
    if 'f0' not in p or p[1]!='SMK>PC': continue
    r=unpack(bytes.fromhex(''.join(p[p.index('f0'):])))
    if r[2]!=0x23 or r[6]!=5: continue
    a=int.from_bytes(bytes(r[7:11]),'little'); n=int.from_bytes(bytes(r[11:14]),'little')
    for i,x in enumerate(r[14:14+n]): mem[a+i]=x
for base,name in ((0,'preset1'),(0x49e3,'preset2')):
    print(name)
    for k in range(16):
        o=base+0x117+74*k
        print(f" pad{k+1:2d} @{o-base:#06x}:", bytes(mem.get(o+j,0) for j in range(10)).hex(' '))
