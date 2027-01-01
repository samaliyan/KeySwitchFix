"""Block spelling regressions on both common and rare sample sets."""
from pathlib import Path
import sys

def read(path):
    rows={}
    for line in Path(path).read_text(encoding="utf-8-sig").splitlines():
        code,*v=line.split()
        if code in rows or len(v)!=10:raise ValueError(line)
        rows[code]=list(map(int,v))
    if len(rows)!=30:raise ValueError(path)
    return rows

def check(kind,path):
    reference=read('tests/'+kind+'.baseline')
    actual=read(path)
    for code,b in reference.items():
        a=actual[code]
        if (a[:2]!=b[:2] or a[6]!=b[6] or a[7]<b[7] or a[8]>b[8] or
            any(a[k]>b[k] for k in (3,4,5)) or a[9]<b[9]):
            raise SystemExit(f"{kind} regression {code}: {b} -> {a}")
    print(kind, "records",sum(row[0] for row in actual.values()),
          "short",sum(row[1] for row in actual.values()),
          "pack balanced",sum(v[4] for k,v in actual.items() if k not in ("en","fa")))
check("quality",sys.argv[1])
check("rare",sys.argv[2])
