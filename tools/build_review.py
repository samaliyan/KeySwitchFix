"""Build the offline review sheet from this checkout, without network access."""
from pathlib import Path
import json,re,sys,hashlib
root=Path(__file__).resolve().parents[1]
def labels(lang):
    path=root/'locales'/f'{lang}.json'
    base=json.loads(path.read_text(encoding='utf8'))
    ui=json.loads((path.parent/'ui'/path.name).read_text(encoding='utf8'))
    return base,{**{'base.'+k:v for k,v in base.items() if k not in ('code','klid','rtl')},**ui}
samples=(root/'tests/v6_native.c').read_text(encoding='utf8').split('samples[]={')[1].split('};')[0]
langs='en fa ar ru tr de fr es it pt nl pl uk el he bg ro cs sv da nb fi hu sr hr ur az hy ka hi'.split()
data={}
src=labels('en')[1]
for lang,sample in zip(langs,re.findall(r'L"([^"]+)"',samples),strict=True):
    base,text=labels(lang)
    assert src.keys()==text.keys() and base['code']==lang
    data[lang]=[base['name'],base['rtl'],sample,[text[k] for k in src]]
payload=json.dumps(data,ensure_ascii=False).replace('<',r'\u003c')
revision=hashlib.sha256(payload.encode()).hexdigest()[:16]
page=r'''<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; script-src 'unsafe-inline';style-src 'unsafe-inline'">
<title>KeySwitchFix • Review</title>
<style>
body{max-width:1060px;margin:2rem auto;font:16px/1.6 system-ui;color:#172848;background:#f4f6fb;padding:0 12px}
h1,h2{line-height:1.2}section,header{background:white;padding:18px;border-radius:14px;margin:12px 0}
input,select,button{box-sizing:border-box;font:inherit;max-width:100%;padding:5px;border:1px solid #93aac0;border-radius:6px}
button{color:white;background:#225588;cursor:pointer}article{display:grid;grid-template-columns:2em 1fr 1fr 8em 1fr;gap:12px;padding:12px 0;border-top:1px solid #dde}
span{white-space:pre-wrap;overflow-wrap:anywhere}#prompt{font-size:24px;color:#17554a}
label{display:block}#msg{color:#995500}#typing{width:100%}nav{margin:8px 0}
@media(max-width:750px){article{grid-template-columns:1fr}}
</style>
<h1>KeySwitchFix 6.2.1 · Language review</h1>
<header><select id="lang"></select> <button id="save">Export JSON</button> Import <input id="load" type="file" accept=".json">
<div id="msg" role="status"></div>
Offline. Save progress with Export before closing. Import replaces your current review. Notes are included in exports. Practice text is discarded. Use only the example below.</header>
<section><h2>Keyboard practice</h2>Choose the matching Windows layout and type this sample. Events alone cannot confirm physical typing.
<p id="prompt"></p><input id="typing" autocomplete="off" spellcheck="false"><p id="result" aria-live="polite"></p>
<div id="checks"></div></section>
<section><h2>Translation review</h2>Compare English with the localized string. Check meaning, placeholders, mnemonics, direction and length. Flag problems with a suggested edit.
<nav><button id="prev">Previous</button> <button id="next">Next</button> <b id="stats"></b></nav>
<div id="rows"></div></section>
<script>
const data=PAYLOAD,revision="REVISION",$=x=>document.getElementById(x),langs=Object.keys(data);
const tasks=["I typed the sample using a physical keyboard and verified the committed text.",
"I checked typing, delimiters, undo and a wrong-layout correction in the installed application.",
"I checked composition, cancellation, accents and AltGr where available.",
"I checked settings, installer and dialogs at 100%, 125%, 150% and 200% including text direction and clipping."];
const count=data.en[3].length,blank=()=>Object.fromEntries(langs.map(l=>[l,{items:Array.from({length:count},()=>[0,""]),checks:tasks.map(()=>false)}]));
let state=blank(),page=0,keys=false,editing=false,composed=false;
for(const [l,[name]] of Object.entries(data))$('lang').add(new Option(l+" · "+name,l));
function stats(){
 const a=state[$('lang').value].items;
 $('stats').textContent=(page+1)+" / "+Math.ceil(count/20)+" pages · "+a.filter(x=>x[0]).length+" / "+count+" reviewed · "+a.filter(x=>x[0]==2).length+" flagged";
 $('prev').disabled=!page;$('next').disabled=(page+1)*20>=count
}
function draw(){
 const l=$('lang').value,arr=state[l].items;
 $('rows').replaceChildren();stats();
 for(let i=page*20;i<Math.min(count,page*20+20);i++){
  const row=document.createElement("article");
  for(const [v,lang] of [[i+1,"en"],[data.en[3][i],"en"],[data[l][3][i],l]]){
   const el=document.createElement("span");el.textContent=v;el.lang=lang;el.dir=data[lang][1]?"rtl":"ltr";row.append(el)
  }
  const sel=document.createElement("select"),note=document.createElement("input");
  for(const t of ["Pending","Approved","Flagged"])sel.add(new Option(t));
  sel.selectedIndex=arr[i][0];sel.onchange=()=>{arr[i][0]=sel.selectedIndex;stats()};
  note.dir="auto";note.placeholder="Suggested edit";note.maxLength=2000;note.value=arr[i][1];note.oninput=()=>arr[i][1]=note.value;
  row.append(sel,note);$('rows').append(row)
 }
}
function refresh(){
 page=0;keys=editing=composed=false;
 const l=$('lang').value; $('typing').value=$('result').textContent="";$('prompt').textContent=data[l][2];
 for(const el of [$('typing'),$('prompt')]){el.lang=l;el.dir=data[l][1]?"rtl":"ltr"}
 $('checks').replaceChildren();
 tasks.forEach((s,i)=>{const a=document.createElement("label"),c=document.createElement("input");c.type="checkbox";c.checked=state[l].checks[i];c.onchange=()=>state[l].checks[i]=c.checked;a.append(c," "+s);$('checks').append(a)});
 draw()
}
$('lang').onchange=refresh;$('prev').onclick=()=>{page--;draw()};$('next').onclick=()=>{page++;draw()};
const t=$('typing');t.onpaste=t.ondrop=e=>e.preventDefault();
t.onkeydown=e=>{if(e.isTrusted)keys=true};
t.oncompositionstart=()=>{editing=composed=true};t.oncompositionend=()=>{editing=false;compare()};
function compare(){
 $('result').textContent=(editing?"Composing":t.value.normalize()!==$('prompt').textContent.normalize()?"Try again":"Exact match")+(keys?" · Key event observed":"")+(composed?" · Composition event observed":"")
}
t.oninput=compare;
$('save').onclick=()=>{
 const a=document.createElement("a");a.href=URL.createObjectURL(new Blob([JSON.stringify({revision,state})],{type:"application/json"}));
 a.download="review-"+revision+".json";a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000)
};
$('load').onchange=async e=>{
 try{
  const file=e.target.files[0];if(file.size>110000000)throw Error();
  const b=JSON.parse(await file.text()),clean=blank();if(b.revision!==revision)throw Error();
  for(const l of langs){
   const {items,checks}=b.state[l];
   if(!Array.isArray(checks)||checks.length!==tasks.length||checks.some(x=>typeof x!=="boolean")||
   !Array.isArray(items)||items.length!==count||items.some(x=>!Array.isArray(x)||x.length!==2||![0,1,2].includes(x[0])||typeof x[1]!=="string"||x[1].length>2000))throw Error();
   clean[l]={items,checks}
  }
  state=clean;refresh();$('msg').textContent="Review imported."
 }catch{$('msg').textContent="Invalid or incompatible review."}
 e.target.value=""
};refresh()
</script></html>'''
out=Path(sys.argv[1])
out.parent.mkdir(parents=True,exist_ok=True)
out.write_text(page.replace('REVISION',revision).replace('PAYLOAD',payload),encoding='utf8')
print(len(data),len(src),revision)
