"""Read FLORES-200 devtest (CC BY-SA 4.0) without extracting a tar tree.
https://github.com/facebookresearch/flores/tree/main/flores200
Archive URL https://dl.fbaipublicfiles.com/nllb/flores200_dataset.tar.gz
Run from the root with a local copy. No product resources are generated.
"""
from pathlib import Path
import sys,tarfile,unicodedata as ud,random,hashlib
codes='eng_Latn pes_Arab arb_Arab rus_Cyrl tur_Latn deu_Latn fra_Latn spa_Latn ita_Latn por_Latn nld_Latn pol_Latn ukr_Cyrl ell_Grek heb_Hebr bul_Cyrl ron_Latn ces_Latn swe_Latn dan_Latn nob_Latn fin_Latn hun_Latn srp_Cyrl hrv_Latn urd_Arab azj_Latn hye_Armn kat_Geor hin_Deva'.split()
def words(text):
    accum=''
    for c in ud.normalize('NFC',text.lower())+' ':
        if ord(c)<65536 and (c.isalpha() or (accum and ud.category(c).startswith('M'))):
            accum+=c
        else:
            if 5<=len(accum)<=16:yield accum
            accum=''
archive=Path(sys.argv[1])
print('FLORES-200 sha256',hashlib.sha256(archive.read_bytes()).hexdigest())
fresh='--fresh' in sys.argv
seen=set()
if fresh:
    for row in Path('dist/flores-test.tsv').read_text(encoding='utf8').splitlines():
        code,word,_=row.split('\t')
        seen.add((int(code),word))
dest='dist/flores-fresh.tsv' if fresh else 'dist/flores-test.tsv'
with tarfile.open(archive) as tf, Path(dest).open('w',encoding='utf8') as out:
    names={m.name.split('/')[-1]:m for m in tf if m.isfile() and m.size<2000000}
    for i,tag in enumerate(codes):
        data=tf.extractfile(names[tag+('.dev' if fresh else '.devtest')]).read().decode('utf8')
        terms=sorted(w for w in set(words(data)) if (i,w) not in seen)
        r=random.Random(9206+i)
        assert len(terms)>=1000,(tag,len(terms))
        for j,s in enumerate(r.sample(terms,1000)):
            p=r.randrange(1,len(s)-1)
            err=s[:p]+[s[p+1]+s[p]+s[p+2:],s[p+1:],s[p]+s[p:],s[p-1]+s[p+1:]][j%4]
            out.write(f'{i}\t{s}\t{err}\n')
        print(tag,len(terms),len(data.splitlines()))
