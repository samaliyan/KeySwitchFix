"""Verify reproducible per-language indexes and build independent offline ZIPs."""
import hashlib,struct,sys,zipfile,zlib
from pathlib import Path

out=Path('dist/packs')
out.mkdir(exist_ok=True)
indexes=[]
checks=[]
for path in sorted(Path('dist/languages').glob('*.kslang')):
    data=path.read_bytes()
    count,=struct.unpack_from('<I',data,128)
    tables=[struct.unpack_from('<III',data,132+12*i) for i in range(count)]
    (_,pos,length),=[row for row in tables if row[0]==7]
    block=data[pos:pos+length]
    if len(block)!=length or block[:4]!=b'KSX2' or zlib.crc32(block[8:])!=struct.unpack_from('<I',block,4)[0]:
        raise SystemExit('Broken index: '+path.name)
    indexes.append(hashlib.sha256(block).hexdigest()+'  '+path.stem+'\n')
    archive=out/(path.stem+'.zip')
    with zipfile.ZipFile(archive,'w') as z:
        for source in (path,Path('third-party/README.txt'),Path('third-party/wordfreq-LICENSE.txt'),Path('third-party/wordfreq-NOTICE.txt'),Path('LICENSE.txt')):
            z.writestr(zipfile.ZipInfo(source.name),source.read_bytes(),compress_type=zipfile.ZIP_DEFLATED,compresslevel=9)
    with zipfile.ZipFile(archive) as z:
        if z.testzip() or z.read(path.name)!=data:raise SystemExit(path.name)
    checks.append(hashlib.sha256(archive.read_bytes()).hexdigest()+'  '+archive.name+'\n')
manifest=Path('tests/pack-index.sha256')
if '--record' in sys.argv and len(indexes)==28:
    manifest.write_text(''.join(indexes),encoding='ascii',newline='\n')
if indexes and ''.join(indexes)!=manifest.read_text(encoding='ascii'):
    raise SystemExit('Spelling indexes changed. Review sources and rerun --record if intended.')
(out/'SHA256SUMS.txt').write_text(''.join(checks),encoding='ascii',newline='\n')
print(len(indexes),'language indexes and archives verified')
