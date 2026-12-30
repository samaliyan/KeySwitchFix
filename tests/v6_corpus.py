"""Generate a deterministic in-vocabulary stress corpus, separate from the hand tests."""
import random,sys
from pathlib import Path
sys.path.insert(0,'tools')
from build_language_pack import wordfreq_source
from itertools import islice
codes='en fa ar ru tr de fr es it pt nl pl uk el he bg ro cs sv da nb fi hu sr hr ur az hy ka hi'.split()
with Path('dist/v6-corpus.tsv').open('w',encoding='utf8') as out:
    for i,code in enumerate(codes):
        rng=random.Random(6000+i)
        vocab=list(dict.fromkeys(t for t in islice(wordfreq_source(code),15000)
            if 5<=len(t)<=14 and max(map(ord,t))<65536 and all(c.isalpha() or 0x900<=ord(c)<=0x963 for c in t) and t==t.lower()))
        for n,t in enumerate(rng.sample(vocab,1000)):
            j=rng.randrange(1,len(t)-1)
            typo=t[:j]+[t[j+1]+t[j]+t[j+2:],t[j:][1:],t[j]+t[j:],t[j-1]+t[j+1:]][n%4]
            out.write(f'{i}\t{t}\t{typo}\n')
        print(code,flush=True)
