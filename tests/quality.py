"""Reproducible frequency samples. Unknown tokens are not labelled errors."""
import sys
from pathlib import Path
sys.path.insert(0,'tools')
from build_language_pack import wordfreq_source
codes='en fa ar ru tr de fr es it pt nl pl uk el he bg ro cs sv da nb fi hu sr hr ur az hy ka hi'.split()
rare='--rare' in sys.argv
with Path('dist/rare.tsv' if rare else 'dist/quality.tsv').open('w',encoding='utf8',newline='\n') as out:
    for i,code in enumerate(codes):
        seen=set()
        for line,w in enumerate(wordfreq_source(code)):
            # Rare tokens may be typos. Measure interventions separately.
            if rare and i>=2 and (line<150000 or line>=700000):
                if line>=700000:break
                continue
            if not 3<=len(w)<=24 or max(map(ord,w))>=65536 or w in seen or not w.isalpha() or w.lower()!=w:continue
            seen.add(w)
            j=next((j for j in range(1,len(w)-1) if w[j]!=w[j+1]),0)
            bad=w[:j]+w[j+1]+w[j]+w[j+2:]
            out.write(f"{i}\t{w}\t{bad}\n")
            if len(seen)==(2000 if rare and i<2 else 50000 if rare else 100000):break
        if rare and len(seen)<1000:
            for w in wordfreq_source(code):
                if not 3<=len(w)<=24 or max(map(ord,w))>=65536 or w in seen or not w.isalpha() or w.lower()!=w:continue
                seen.add(w)
                out.write(f"{i}\t{w}\t{w}\n")
                if len(seen)>=2000:break
        print(code,len(seen),flush=True)
