"""Pack 30 offline WebView2 catalogs in the native resource."""
import json,sys,re
from pathlib import Path
base=Path(__file__).resolve().parents[1]
root=base/'dashboard'
def read(p):return json.loads(p.read_text(encoding='utf8'))
en=read(root/'en.json')
names='English Persian Arabic Russian Turkish German French Spanish Italian Portuguese Dutch Polish Ukrainian Greek Hebrew Bulgarian Romanian Czech Swedish Danish Norwegian Finnish Hungarian Serbian Croatian Urdu Azerbaijani Armenian Georgian Hindi'.split()
downloads=read(root/'downloads.json')
assert len(downloads)==30 and all(len(v)==11 and all(v) for v in downloads.values())
data=[]
for k in re.findall(r'\{L"(\w+)",0x',(base/'src/locales.h').read_text(encoding='utf8')):
 d=read(root/(k+'.json'))
 info=read(base/'locales'/(k+'.json'))
 assert d.keys()==en.keys() and all(v.strip() for v in d.values()),k
 data.append(dict(downloads=downloads[k],name=info['name'],code=k,rtl=info['rtl'],english=names[len(data)],text=[d[x] for x in en]))
assert len(data)==30 and len(en)==76
html=(root/'index.html').read_text(encoding='utf8').replace('__DATA__',json.dumps(data,ensure_ascii=False).replace('<',r'\u003c')).replace('__SCRIPT__',(root/'advanced.js').read_text(encoding='utf8')+'\n'+(root/'dashboard.js').read_text(encoding='utf8'))
p=base/'resources/dashboard.html'
if '--check' in sys.argv:
 if p.read_text(encoding='utf8')!=html:sys.exit('Regenerate resources/dashboard.html')
else:p.write_text(html,encoding='utf8',newline='\n')
print(len(data),len(en),len(html))
