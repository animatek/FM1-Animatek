#!/usr/bin/env python3
# python3 -I app/tests/names.py (desde atek303/): falla si hay
# variables static de archivo sin valor inicial que esten a la vez en la app y en la base: en la misma unidad son UNA
import re,glob,sys
def names(fs):
    d={}
    for f in fs:
        t=open(f,errors='replace').read(); t=re.sub(r'/\*.*?\*/',lambda m:'\n'*m[0].count('\n'),t,flags=re.S); t=re.sub(r'//.*','',t)
        for m in re.finditer(r'^static\s+(?!inline)([^;{}()=]*(?:\{[^}]*\}[^;{}()=]*)?);',t,re.M|re.S):
            b=re.sub(r'\{.*?\}','',m[1],flags=re.S)
            for x in b.split(','):
                n=re.search(r'(\w+)\s*(?:\[[^\]]*\]\s*)*$',x.strip())
                if n: d.setdefault(n[1],set()).add(f)
    return d
a=names([f for f in glob.glob('app/**/*.[ch]',recursive=True) if '/build/' not in f]); b=names([f for f in glob.glob('base/**/*.[ch]',recursive=True) if '/base/bsp/' in '/'+f or '/base/device/' in '/'+f or '/base/lib/' in '/'+f if '/tests/' not in f])
c=sorted(set(a)&set(b)); print(len(a),len(b)); [print(n,a[n],sorted(b[n])[:4]) for n in c]
sys.exit(1 if c else 0)
