'use strict';
const $=id=>document.getElementById(id), bridge=window.chrome.webview;
const send=cmd=>{
 if(pending && !cmd.startsWith('adv '))return;
 if(page===6 && dirty && !cmd.startsWith('adv ')){changes(()=>send(cmd));return}
 bridge.postMessage(cmd)
};
const esc=v=>String(v).replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;').replaceAll('"','&quot;');
const I=k=>'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+icons[k]+'"/></svg>';
const btn=(s,a,c='')=>'<button class="'+c+'" onclick="'+a+'">'+s+'</button>';
const box=s=>'<section class="box">'+s+'</section>',title=(k,s)=>'<h2 class=title>'+I(k)+s+'</h2>';
const t=i=>esc(catalog[state.ui].text[i]);
const chip=i=>'<span class=code>'+catalog[i].code.toUpperCase()+'</span>';
const name=i=>'<bdi>'+esc(catalog[i].name)+'</bdi>';
const choices=m=>catalog.map((_,i)=>i).filter(i=>m&(1<<i));
const examples=[['kezboard','keyboard'],['szstem','system'],['zellow','yellow']];
let state,page=0,sample=0,mask=0,dirty=false,appName='',timer,query='';
function notify(i){
 clearTimeout(timer);$('note').textContent=catalog[state.ui].text[i];
 timer=setTimeout(()=>$('note').textContent='',3500);
}
function initialMask(){
 return page===3?(state.apps.get(appName.trim().toLowerCase())??state.mask??0):state.mask;
}
function go(n){
 if(pending)return;
 changes(()=>{stay();rows={};page=n;appName='';mask=initialMask()||state.pair;query='';render();scrollTo(0,0)})
}
function setting(i,k,desc=true){
 const on=!!(state.bits&(1<<i));
 return '<div class=line><div>'+t(k)+(desc?'<p>'+t(k+1)+'</p>':'')+'</div><button role=switch aria-label="'+t(k)+'" aria-checked="'+on+'" class="toggle '+(on?'on':'')+'" onclick="send(\'toggle '+i+'\')"></button></div>'
}
function choose(i){
 mask^=1<<i;dirty=true;grid()
}
function grid(){
 let all=catalog.map((x,i)=>[x,i]).filter(([x])=>(x.code+' '+x.name+' '+x.english).toLowerCase().includes(query.toLowerCase()));
 if(page===1 && filter)all=all.filter(([,i])=>[0,state.installed,available,state.found][filter]&(1<<i));
 $('chips').innerHTML=all.map(([x,i])=>{
  let on=!!(mask&(1<<i)),ok=!!(state.found&(1<<i));
  const pick='<button class="pick '+(on?'on':'')+'" aria-pressed="'+on+'" '+(!ok&&!on?'disabled':'')+' onclick="choose('+i+')">'+chip(i)+'<span>'+name(i)+(!ok?'<br><small>'+t(48)+'</small>':'')+'</span>'+(on?' ✓':'')+'</button>'
  if(page===3)return pick;
  const bit=1<<i,installed=state.installed&bit,bytes=packSizes[i];
  const label=i<2?'✓ '+dl(10):current&bit?'✓ '+dl(2):installed?dl(10):'—';
  return '<article id="lang'+i+'" class="language">'+pick+'<div class="row wrap"><small>Windows '+(ok?'✓':'—')+'</small>'+
   (ok?'':btn('+ Windows','keyboard('+i+')','secondary'))+'</div><small>'+label+(bytes?' · '+(bytes/1e6).toFixed(2)+' MB':'')+'</small>'+
   (i<2?'':'<div id="actions'+i+'" class="actions">'+packControls(i)+'</div>')+'</article>'
 }).join('')||t(71);
 $('count').textContent=choices(mask).length+' / 30';
}
function save(reset){
 if(page===3&&!/^[^=;\[\]\\/:*?"<>|\x00-\x1f]{1,123}\.exe$/i.test(appName.trim())){notify(47);$('exe').focus();return}
 if(!reset&&choices(mask&state.found).length<2){notify(31);return}
 pending=true;$('app').inert=true;bridge.postMessage('mask '+(reset?0:mask)+(page===3?' '+appName.trim():''))
}
function selectProfile(index){
 if(dirty){changes(()=>selectProfile(index));return}
 const next=[...state.apps.keys()][index];
 if(!next)return;
 appName=next;query='';dirty=false;mask=initialMask()||state.pair;render()
}
let packId=5;
const dl=i=>esc(catalog[state.ui].downloads[i]);
let job={busy:false,kind:0,id:0,status:6,pct:0,tag:'',bytes:0};
function netStatus(pack){
 if(job.kind===3 && !job.busy && job.status===1)return "";
 if(pack!==(job.kind===2) || (pack && job.id!==packId))return '';
 if(job.busy)return '<div class="actions"><progress max="100" '+(job.pct?'value="'+job.pct+'"':'')+'></progress><bdi>'+job.pct+'%'+(job.speed?' · '+job.speed+' KiB/s':'')+'</bdi>'+btn(t(66),"send('stop-download')",'link')+'</div>';
 if(job.status===2)return '<bdi>'+esc(job.tag)+' · '+(job.bytes/1000000).toFixed(2)+' MB</bdi>';
 if(!pack && job.status===3)return '<small>'+dl(1)+'…</small>';
 const msg=[7,2,-1,10,8,9,-1][job.status];
 const reason=job.http>=400?'HTTP '+job.http:job.winerr?'Windows '+job.winerr:'';
 return msg>=0?'<small role="status">'+dl(msg)+(reason?' · '+reason:'')+'</small>':''
}
let current=0,available=0,packSizes=[],queue=[],filter=0;
let requestedKeyboard=-1,enableAfter=-1;
function keyboard(i,withPack=false){
 if(!job.busy)changes(()=>{requestedKeyboard=withPack?i:-1;send('keyboard '+catalog[i].code)})
}
function packControls(i){
 if(job.busy)return '';
 const bit=1<<i,installed=state.installed&bit;
 const action=(label,op,style)=>btn(label,"packChange('"+op+"',"+i+")",style);
 return (!installed?action(dl(3),'get','primary'):available&bit?action(dl(4),'get','primary'):'')+
 (!installed && !(state.found&bit)?btn(dl(3)+" + Windows","keyboard("+i+",true)","secondary"):"")+action(dl(6),'+','secondary')+(installed?action(dl(5),'-','link'):'')
}
function batch(bits){
 if(job.busy||!bits)return;
 changes(()=>{queue=choices(bits&~3);nextPack()})
}
function nextPack(){
 if(!queue.length)return;
 packId=queue.shift();send('fetch-pack '+catalog[packId].code)
}
function packPanel(){
 return box(title('globe',t(61))+'<div id=manager class="actions"></div>')
}
function refreshManager(){
 if(!$('manager'))return;
 $('manager').innerHTML=btn(dl(0),"send('catalog')",'secondary')+
 (available?btn(dl(4)+' ('+choices(available).length+')','batch(available)','primary'):'')+
 ((state.found&~state.installed&~3)?btn(dl(3)+' · Windows','batch(state.found&~state.installed)','primary'):'')+
 ['30',dl(10),dl(4),'Windows ✓'].map((s,i)=>btn(s,'filter='+i+';refreshManager();grid()',filter===i?'secondary':'link')).join('');
 $('manager').innerHTML+=btn('Windows ↗',"send('windows-settings')",'link');
 $('manager').inert=job.busy
}
function packChange(op,i){
 packId=i;
 if(job.busy)return;
 const id=packId;
 changes(()=>{current&=~(1<<id);available&=~(1<<id);job.status=6;send(op==='get'?'fetch-pack '+catalog[id].code:'pack'+op+' '+id)})
}
function releaseControls(){
 const ready=job.tag && job.kind<2 && job.status!==1 && job.status!==3;
 return '<div class="row wrap"><strong dir="ltr">KeySwitchFix · 6.5.0</strong><small>GitHub</small></div>'+
 netStatus(false)+'<div class="actions">'+(job.busy?'':btn(dl(0),"send('check-release')",ready?'secondary':'primary')+
 (ready?btn(dl(1)+' · '+esc(job.tag),"send('apply-release')",'primary'):''))+'</div>'
}
function refreshNet(){
 let bar=$('transfer');
 if(!bar){bar=document.createElement('div');bar.id='transfer';bar.setAttribute('role','status');document.body.appendChild(bar)}
 bar.innerHTML=job.busy?(job.kind===2?name(job.id):'GitHub')+netStatus(job.kind===2):
   job.kind===3?(job.status===1?dl(10)+' · '+choices(current).length+' / '+dl(4)+' · '+choices(available).length:netStatus(false)):
   job.kind===2?name(job.id)+' '+netStatus(true):'';
 if(!job.busy && bar.innerHTML)bar.innerHTML+=btn('×',"this.parentNode.replaceChildren()",'link');
 if(page===1 && $('chips')){refreshManager();grid()}
 if($('releaseActions'))$('releaseActions').innerHTML=releaseControls();
}
function diagnostics(){
 const rows=[[state.hook?t(7):t(53),state.hook?'✓':'⚠'],['Windows',choices(state.found).length+'/30'],[t(61),choices(state.installed).length+'/30'],['WebView2','✓'],['Ctrl + Win',state.registered===3&&state.key>=0?'✓':'⚠']];
 return box(rows.map(([label,v])=>'<div class="row wrap">'+label+'<bdi>'+v+'</bdi></div>').join(''))
}
function localTools(){
 const words=['Export|Import|Clean selection','پشتیبان‌گیری|بازیابی|پاک‌سازی متن','تصدير|استيراد|تنظيف النص','Экспорт|Импорт|Очистить текст','Dışa aktar|İçe aktar|Metni temizle','Exportieren|Importieren|Text bereinigen','Exporter|Importer|Nettoyer le texte','Exportar|Importar|Limpiar texto','Esporta|Importa|Pulisci testo','Exportar|Importar|Limpar texto','Exporteren|Importeren|Tekst opschonen','Eksportuj|Importuj|Oczyść tekst','Експорт|Імпорт|Очистити текст','Εξαγωγή|Εισαγωγή|Καθαρισμός κειμένου','ייצוא|ייבוא|ניקוי טקסט','Експорт|Импорт|Почистване на текст','Exportă|Importă|Curăță textul','Exportovat|Importovat|Vyčistit text','Exportera|Importera|Rensa text','Eksportér|Importér|Rens tekst','Eksporter|Importer|Rens tekst','Vie|Tuo|Siisti teksti','Exportálás|Importálás|Szöveg tisztítása','Извоз|Увоз|Очисти текст','Izvoz|Uvoz|Očisti tekst','برآمد|درآمد|متن صاف کریں','İxrac|İdxal|Mətni təmizlə','Արտահանել|Ներմուծել|Մաքրել տեքստը','ექსპორტი|იმპორტი|ტექსტის გასუფთავება','निर्यात|आयात|पाठ साफ़ करें'];
 return words[state.ui].split('|')
}
function shortcuts(){
 return box(title('type','Ctrl + Win')+[t(12)+' / '+t(13),localTools()[2]].map((label,i)=>
   '<label class="row wrap">'+label+' '+((state.registered&(1<<i))?'✓':'⚠')+
   '<select dir=ltr aria-label="'+label+'" onchange="send(\'shortcut '+i+'\'+this.value)">'+
   [...'ABCDEFGHIJKLMNOPQRSTUVWX'].filter(k=>!['J','U',state.letters[1-i]].includes(k)).map(k=>'<option '+(k===state.letters[i]?'selected':'')+'>'+k+'</option>').join('')+
   '</select></label>').join('')+
   '<div class="row wrap">'+t(18)+'<bdi>Ctrl + Win + '+('ZYJU'[state.key]||'⚠')+'</bdi>'+btn(t(63),'advanced(3)','link')+'</div>')
}
function threshold(){
 if(!(state.bits&4))return '';
 return '<div class="row wrap"><span>'+t(21)+'</span><select class="field" aria-label="'+t(21)+'" onchange="send(\'threshold \'+this.value)">'+
 [75,90,100,101].map(n=>'<option value="'+n+'" '+((state.bits>>8)===n?'selected':'')+'>'+(n===101?t(21):'&lt; '+n+' / 100')+'</option>').join('')+'</select></div>'
}
function langSettings(){
 let profile=page===3;
 const profiles=[...state.apps.keys()].map((v,i)=>btn(esc(v),'selectProfile('+i+')',v===appName.trim().toLowerCase()?'primary':'secondary')).join('');
 const appInput=profile?'<div class="actions subhead">'+profiles+'</div><label>'+t(47)+'<input id=exe class=field dir=ltr maxlength=127 placeholder="notepad.exe" list=apps value="'+esc(appName)+'"></label><datalist id=apps>'+[...state.apps.keys()].map(v=>'<option value="'+esc(v)+'"></option>').join('')+'</datalist>':'';
 return (profile?'':packPanel())+box(appInput+'<div class="row wrap"><span>'+t(31)+'</span><span id=count class=code></span></div><input id=q class=field aria-label="'+t(32)+'" placeholder="'+t(32)+'…" value="'+esc(query)+'"><div class=actions>'+btn(t(33),'save(false)','primary')+btn(t(35),"changes(()=>send('detect'))",'secondary')+btn(t(profile?75:34),'save(true)','link')+'</div><div class=chips id=chips></div>')+(!profile?box(setting(7,56,false)):'')
}
function overview(){
 const pair=examples[sample],enabled=state.bits&1;
 const list=choices((state.mask||state.pair)&state.found);
 return '<section class="hero row"><div><h2>'+t(!state.hook?53:enabled?9:10)+'</h2><p>'+t(11)+'</p><div class=actions style="margin-top:15px">'+btn(I(enabled?'pause':'play')+t(enabled?12:13),"send('toggle 0')")+btn(t(14),'sample=(sample+1)%3;render()')+'</div></div><div class=demo><div class=key>'+pair[0]+'</div>'+I('arrow')+'<div class=key>'+(enabled&&(state.bits&2)?pair[1]:pair[0])+'</div></div></section><div class=cards>'+
 box(title('settings',t(15))+setting(1,19)+setting(2,21)+threshold()+setting(3,23))+
 box('<div class="row subhead">'+title('globe',t(16))+btn(t(17),'go(1)','link')+'</div>'+list.slice(0,3).map(i=>'<div class=line>'+chip(i)+name(i)+'</div>').join('')+(list.length>3?btn('+'+(list.length-3),'go(1)','link'):'')+(list.length<2?'<p>'+t(31)+'</p>':''))+'</div>'+
 box('<div class="row wrap">'+title('type',t(18))+'<div dir=ltr><kbd>Ctrl</kbd> + <kbd>Win</kbd> + <kbd>'+(['Z','Y','J','U'][state.key]??'×')+'</kbd></div></div>')
}
function stats(){
 const [layout,spell,total,keys,days,minutes,...week]=state.stats,max=Math.max(1,...week);
 return '<div class=cards>'+box(t(42)+'<div class=stat>'+total+'</div>')+box(t(58)+'<div class=stat>'+minutes+' <small>'+t(59)+'</small></div>')+'</div>'+box(title('stats',t(57))+'<div class=chart dir=ltr>'+week.map((n,i)=>'<i title="'+new Date(Date.now()-(6-i)*86400000).toLocaleDateString(catalog[state.ui].code)+'" style="height:'+n*85/max+'%"><b>'+n+'</b></i>').join('')+'</div><small>'+t(41)+' · '+t(43)+' '+layout+' · '+t(44)+' '+spell+' · '+t(45)+' '+keys+' · '+t(46)+' '+days+'</small>')
}
function render(){
 const l=catalog[state.ui],enabled=!!(state.bits&1);
 document.documentElement.dir=l.rtl?'rtl':'ltr';document.documentElement.lang=l.code;
 document.body.className=state.dark?'dark':'';
 const picker='<select aria-label="'+t(36)+'" onchange="send(\'ui \'+this.value)">'+catalog.map((x,i)=>'<option value="'+i+'" '+(i===state.ui?'selected':'')+'>'+esc(x.name)+'</option>').join('')+'</select>';
 const theme=btn(I(state.dark?'sun':'moon')+'<span style="position:absolute;clip-path:inset(100%)">'+t(37)+'</span>',"send('dark')",'secondary');
 const top='<div class=row><h1>'+t(page===6?39:page)+'</h1><span class="badge '+(enabled&&state.hook?'':'off')+'">'+t(!state.hook?53:enabled?7:8)+'</span></div>';
 let content=page===6?advancedView():page===0?overview():page===1||page===3?langSettings():page===2?
 box(setting(1,19)+setting(2,21)+threshold()+setting(3,23)+setting(4,25)+setting(6,29)+setting(7,56,false))+box(btn(t(63),"advanced(3)",'secondary')):page===4?stats()+diagnostics():
 box('<div id="releaseActions">'+releaseControls()+'</div>'+btn('GitHub ↗',"send('release-notes')",'link')) +shortcuts()+box(title('settings',t(5))+'<div class=actions>'+btn(localTools()[0],"send('profile-backup')",'secondary')+btn(localTools()[1],"send('profile-restore')",'secondary')+'</div>')+box('<div class="row line">'+t(36)+picker+btn('Windows',"send('ui -1')",'secondary')+'</div><div class="row line">'+t(37)+theme+'</div>'+setting(5,27)+setting(6,29))+box('<div class=actions>'+btn(t(39),"advanced(0)",'secondary')+btn(t(61),"go(1)",'secondary')+btn(t(63),"advanced(3)",'secondary')+'</div>');
 $('app').innerHTML='<header><div class=title dir=ltr><span class=mark>'+I('logo')+'</span>KeySwitchFix</div><div class=actions>'+I('globe')+picker+theme+'</div></header><div class=shell><aside><small>'+t(6)+'</small>'+['home','globe','type','app','stats','settings'].map((k,i)=>btn(I(k)+t(i),'go('+i+')',(i===page||page===6&&i===5)?'on':'')).join('')+'<div class=end><small>KeySwitchFix · 6.5.0</small></div></aside><main>'+top+content+'</main></div><footer><div class=title>'+I('shield')+t(40)+'</div>'+btn(t(39),"advanced(0)",'link')+'</footer>';
 if(page===6)bindAdvanced();
 if($('chips')){
  refreshManager();grid();$('q').oninput=e=>{query=e.target.value;grid()};
  if($('exe'))$('exe').oninput=e=>{const next=e.target.value;
   if(dirty)e.target.value=appName;
   changes(()=>{appName=next;$('exe').value=next;mask=initialMask()||state.pair;grid()})}
 }
}
bridge.addEventListener('message',e=>{
 if(e.data.startsWith('PACKS|')){
  const [,a,b,...sizes]=e.data.split('|').map(Number);
  current=a;available=b;packSizes=sizes;return
 }
 if(e.data.startsWith('NET|')){
  const [,kind,id,status,pct,tag,bytes,speed,http,winerr]=e.data.split('|');
  job={busy:+status===-1,kind:+kind,id:+id,status:+status,pct:+pct,tag,bytes:+bytes,speed:+speed,http:+http,winerr:+winerr};
  for(const el of document.querySelectorAll('aside,header,footer,main > section:not(:has(#releaseActions))'))el.inert=job.kind===1 && job.busy;
  if(job.kind===2 && !job.busy){
   if(job.status===3){current|=1<<job.id;available&=~(1<<job.id)}
   else queue=[];
   if(enableAfter===job.id){
    if(job.status===3 && page===1){mask|=1<<job.id;dirty=true}
    enableAfter=-1;
   }
  }
  refreshNet();if(!job.busy && queue.length)nextPack();return
 }
 if(e.data.startsWith('ADV')){advancedReply(e.data);return}
 const [ui,dark,bits,maskVal,found,pair,key,hook,statsVal,apps,result,installed,letters,registered]=e.data.split('|');
 const next={letters:letters||'KX',registered:+registered||0,installed:+installed,ui:+ui,dark:!!+dark,bits:+bits,mask:+maskVal,found:+found,pair:+pair,key:+key,hook:+hook,stats:statsVal.split(',').map(Number),apps:new Map(apps.split(';').filter(Boolean).map(v=>{const [a,b]=v.split('=');return [a.toLowerCase(),+b]}))};
 if(result==='tick'&&state&&state.bits===next.bits&&state.ui===next.ui&&state.hook===next.hook&&state.mask===next.mask&&state.found===next.found&&state.key===next.key&&state.pair===next.pair&&page!==4)return;
 const old=state;
 state=next;
 if(result==='updates'){go(5);if(!job.busy)send('check-release');return}
 if(result==='preferences'){advanced(3);return}
 if(['keyboard','cancel','error'].includes(result)){
  const id=requestedKeyboard;requestedKeyboard=-1;
  if(result==='keyboard' && id>=2 && (state.found&(1<<id))){
   enableAfter=id;packChange('get',id)
  }
 }
 if(result==='languages'){go(1);return}
 if(page===6){
  if(result==='error'){pending=false;notify(49);return}
  if(!pending && (!old||old.ui!==state.ui||old.dark!==state.dark||result===''))advanced(section);
  return
 }
 if(result==='mask'||result==='error'){pending=false;$('app').inert=false}
 if(result==='mask'){dirty=false;job.status=6}
 if(!dirty)mask=initialMask()||state.pair;
 if(result==='detect'){mask=state.found;dirty=true;query=''}
 render();
 if(result==='error')notify(49);
 if(result==='mask')notify(50)
});
document.addEventListener('keydown',e=>{
 if(pending)return;
 if(e.key==='Escape'){e.preventDefault();if(unsaved)stay();else changes(()=>send('hide'))}
 if(e.ctrlKey && e.key==='Tab'){
  e.preventDefault();
  const step=e.shiftKey?-1:1;
  if(page===6)advanced((section+step+7)%7);else go((page+step+6)%6)
 }
});
send('ready');

