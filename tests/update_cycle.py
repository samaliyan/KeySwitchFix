"""Use a local release fixture with hashes of the actual build outputs."""
from pathlib import Path
import json,hashlib,subprocess,tempfile,shutil
dist=Path('dist').resolve()
with tempfile.TemporaryDirectory(dir=dist,prefix='update test ') as td:
    root=Path(td)
    exe=root/'Programs/KeySwitchFix/KeySwitchFix.exe'
    exe.parent.mkdir(parents=True)
    shutil.copyfile(dist/'cycle64.exe',exe)
    (root/'test-only.flag').write_bytes(b'original')
    release=dict(draft=False,prerelease=False,tag_name='v99.1.2',
                 body='not metadata "assets": []',assets=[])
    for p in [dist/'KeySwitchFix-Base.exe',*sorted((dist/'packs').glob('??.zip'))]:
        shutil.copyfile(p,root/p.name)
        release['assets'].append(dict(name=p.name,state='uploaded',size=p.stat().st_size,
            digest='sha256:'+hashlib.sha256(p.read_bytes()).hexdigest()))
    (root/'release.json').write_text(json.dumps(release),encoding='utf8')
    subprocess.run([exe],cwd=root,check=True)
    assert next(root.glob('portable.exe.previous-*')).read_bytes()==b'original'
    assert (root/'portable.exe').read_bytes()==(dist/'KeySwitchFix.exe').read_bytes()
    print('PASS portable bytes and previous file')
