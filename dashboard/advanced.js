// Advanced settings stay in the dashboard. Native responses use tab-separated
// fields, never markup. Only request personal data on its own page.
let section=0,rows={},pending=false,selectedRule='',sourceWord='',unsaved=null;
const val=id=>$(id).value;
const label=id=>esc((rows[id]?.[0]||'').replace(/&&/g,'\0').replace(/&/g,'').replace(/\0/g,'&'));
const raw=id=>esc(rows[id]?.[0]||'');
const optionsFor=id=>rows[id]?.slice(3)||[];
const opts=(id,index)=>optionsFor(id).map((v,i)=>'<option value="'+i+'" '+(i===index?'selected':'')+'>'+esc(v)+'</option>').join('');
function changes(action){
 if(!dirty){action();return}
 unsaved=action;
 clearTimeout(timer);
 $('note').innerHTML=t(72)+' '+btn(t(73),'discard()','primary')+' '+btn(t(66),'stay()','secondary');
}
function stay(){clearTimeout(timer);unsaved=null;$('note').textContent=''}
function discard(){let action=unsaved;stay();dirty=false;if(action)action()}
function advanced(n=0){
 if(pending)return;
 changes(()=>{
  stay();rows={};section=n;page=6;sourceWord='';selectedRule='';query='';
  render();scrollTo(0,0);requestAdvanced()
 })
}
function requestAdvanced(id=0,arg=''){
 if(pending)return;
 if(dirty && section===0 && id!==103){changes(()=>requestAdvanced(id,arg));return}
 pending=true;
 const body=$('advanced-body');
 if(body)body.inert=true;
 send('adv '+section+' '+id+' '+arg)
}
function advancedReply(data){
 pending=false;
 if(page!==6||+data[3]!==section)return;
 const next=Object.fromEntries(data.split('\n').slice(1).map(line=>{
  const [id,...parts]=line.split('\t');return [id,parts]
 }));
 rows=next;dirty=false;sourceWord='';
 if(!rows[900]){notify(49);return}
 const focus=document.activeElement?.id;
 render();
 if(focus&&$(focus))$(focus).focus({preventScroll:true});
 if(rows[0][0]){
  clearTimeout(timer);$('note').textContent=rows[0][0];
  timer=setTimeout(()=>stay(),4800)
 }
}
function advSelect(id,text,instant=true){
 const row=rows[id],change=instant?'requestAdvanced('+id+',this.value)':'dirty=true';
 return '<label class="line adv-line"><span>'+text+'</span><select id="a'+id+'" '+(+row[1]?'':'disabled')+' onchange="'+change+'">'+opts(id,+row[2])+'</select></label>'
}
function advSwitch(id,instant=true){
 const row=rows[id],on=!!+row[2];
 return '<div class="line adv-line"><span id="l'+id+'">'+label(id)+'</span><button id="a'+id+'" class="toggle '+(on?'on':'')+'" role="switch" aria-labelledby="l'+id+'" aria-checked="'+on+'" '+(+row[1]?'':'disabled')+' onclick="'+(instant?'requestAdvanced('+id+','+(on?0:1)+')':'flip(this)')+'"></button></div>'
}
function flip(el){
 el.setAttribute('aria-checked',el.classList.toggle('on'));dirty=true;
 if(el.id==='a602')$('a632').disabled=!el.classList.contains('on')
}
const flag=id=>$('a'+id).classList.contains('on')?'1':'0';
const advButtons=(...ids)=>'<div class="actions">'+ids.map(id=>btn(label(id),'requestAdvanced('+id+')',id===162?'danger':'secondary')).join('')+'</div>';
const hint=()=>rows[950]?'<p>'+raw(950)+'</p>':'';
const toggles=(ids,instant=true)=>ids.map(id=>advSwitch(id,instant)).join('');
function savePreferences(){
 requestAdvanced(600,[601,602,603,604,606,607,608,632].map(flag).join('')+val('a609')+val('a631'))
}
function profileRows(){return Object.keys(rows).filter(i=>+i>=1000&&+i<1064).map(i=>rows[i])}
function fillRule(name){
 const rule=profileRows().find(r=>r[0].toLowerCase()===name.toLowerCase())||['',0,0,0,0];
 for(let i=0;i<3;i++)$('a'+(611+i)).value=rule[i+1];
 $('a614').classList.toggle('on',!!+rule[4]);$('a614').setAttribute('aria-checked',!!+rule[4]);
 $('delete-rule').disabled=!rule[0];selectedRule=name
}
function pickRule(i){
 const name=profileRows()[i][0];
 changes(()=>{$('rule').value=name;fillRule(name)})
}
function commitRule(id){
 const name=val('rule').trim();
 if(!/^[^=;\[\]\\/:*?"<>|\x00-\x1f]{1,123}\.exe$/i.test(name)){notify(47);return}
 selectedRule=id===616?'':name;
 requestAdvanced(id,val('a611')+val('a612')+val('a613')+flag(614)+name)
}
function filterWords(){
 const search=val('term').toLowerCase();
 $('words').innerHTML=Object.keys(rows).filter(k=>+k>=2000&&rows[k][0].toLowerCase().includes(search)).map(k=>'<option value="'+k+'">'+raw(k)+'</option>').join('')
}
function chooseWord(){
 const k=val('words');if(k){sourceWord=rows[k][0];$('term').value=sourceWord;$('rename').disabled=false;dirty=true}
}
function editWords(id){
 const word=val('term').trim();
 const items=[...$('words').selectedOptions].map(o=>rows[o.value][0]);
 let arg=id===624?items.join('\t'):id===623?sourceWord+'\t'+word:word;
 if(!arg||arg.length>4000||id===623&&(!sourceWord||!word)){notify(49);return}
 requestAdvanced(id,arg)
}
function advContent(){
 switch(section){
 case 0:return box(title('settings',label(900))+advSelect(101,label(800))+advSelect(104,label(802))+advSelect(107,label(803)))+
 box(title('globe',t(60))+advSelect(142,label(801)+' 1')+advSelect(143,label(801)+' 2')+btn(t(61),'go(1)','secondary'))+
 box(toggles([102,144,145,108]))+
 box('<label>'+t(62)+'<input class=field dir=ltr id=excluded maxlength=511 value="'+raw(103)+'" oninput="dirty=true"></label>'+hint()+btn(t(33),"requestAdvanced(103,val('excluded'))",'primary'));
 case 1:return box(title('type',label(901))+advSelect(109,label(805))+toggles([114,115,116,117])+advButtons(118)+hint());
 case 2:return box(title('settings',label(810))+advSwitch(140)+hint()+'<p>'+raw(163)+'</p>'+advButtons(161,162))+
 box(title('type',label(811))+advSwitch(141)+btn(label(905),'advanced(5)','primary'));
 case 3:return box(title('settings',label(700))+toggles([601,602,632,603,604],false)+'<p>'+raw(930)+'</p>'+btn(label(605),'changes(()=>requestAdvanced(605))','secondary'))+
 box(title('type',label(702))+toggles([606,607,608],false)+advSelect(609,label(703),false)+advSelect(631,'<bdi dir=ltr>Ctrl + Win +</bdi>',false)+
 (state.key<0?'<p>'+label(907)+'</p>':'')+btn(label(1),'savePreferences()','primary'));
 case 4:return box(title('app',label(704))+'<p>'+raw(708)+'</p><div class=actions>'+profileRows().map((r,i)=>btn(esc(r[0]),'pickRule('+i+')','secondary')).join('')+'</div>'+
 '<label>'+t(47)+'<input class=field dir=ltr id=rule placeholder="WINWORD.EXE" value="'+esc(selectedRule)+'" maxlength=127></label>'+
 advSelect(611,label(705),false)+advSelect(612,label(706),false)+advSelect(613,label(707),false)+advSwitch(614,false)+
 '<div class=actions>'+btn(label(615),'commitRule(615)','primary')+'<button id=delete-rule class="secondary danger" onclick="commitRule(616)">'+label(616)+'</button></div>');
 case 5:return box(title('type',label(709))+'<label>'+label(710)+'<input class=field id=term maxlength=32 dir=auto oninput="dirty=true;filterWords()"></label>'+
 '<p>'+raw(931)+'</p><select id=words class=field multiple size=8 aria-label="'+label(709)+'" ondblclick="chooseWord()" onkeydown="if(event.key===\'Enter\')chooseWord()"></select>'+
 '<div class=actions>'+btn(label(622),'editWords(622)','primary')+'<button id=rename disabled class=secondary onclick="editWords(623)">'+label(623)+'</button>'+btn(label(624),'editWords(624)','secondary')+'</div><p>'+raw(711)+'</p>'+advButtons(625,626,627));
 case 6:return box(title('stats',label(903))+[110,113,111,112,119,165].map(k=>'<p dir=auto>'+raw(k)+'</p>').join('')+advButtons(160)+btn(t(4),'go(4)','secondary'));
 }
}
function advancedView(){
 if(!rows[900])return '<div class=box role=status>…</div>';
 const names=[label(900),label(901),label(902),t(63),label(904),label(905),label(903)];
 return '<div id=advanced-body><nav class="actions adv-tabs">'+names.map((name,i)=>btn(name,'advanced('+i+')',i===section?'primary':'secondary')).join('')+'</nav>'+advContent()+'</div>'
}
function bindAdvanced(){
 if($('words'))filterWords();
 if($('a632'))$('a632').disabled=flag(602)==='0';
 if($('rule')){
  fillRule(selectedRule);
  $('rule').oninput=e=>{
   const name=e.target.value;
   if(dirty){e.target.value=selectedRule;changes(()=>{$('rule').value=name;fillRule(name)})}
   else fillRule(name)
  }
 }
}
