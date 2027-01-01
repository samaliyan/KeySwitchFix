"""Verify the dashboard renderer in isolation and with a live WebView2 host."""
from pathlib import Path
import json,sys
from playwright.sync_api import sync_playwright
def matrix(page,live=False):
    failures=[]
    def wait_js(code,value):
        for _ in range(150):
            if page.evaluate(code)==value:return
            page.wait_for_timeout(50)
        raise AssertionError((code,page.evaluate(code),value))
    page.set_default_timeout(10000)
    page.wait_for_selector('aside button')
    sizes=[(1050,765),(860,650),(420,650)] if not live else [None]
    for size in sizes:
        if size:page.set_viewport_size(dict(width=size[0],height=size[1]))
        for lang in range(30):
            page.locator('header select').select_option(str(lang))
            wait_js("state.ui",lang)
            for dark in [False,True]:
                if page.evaluate("state.dark")!=dark:
                    page.locator('header button').click()
                    if not live and page.evaluate('state.dark')!=dark:print('mismatch',size,lang,dark,page.evaluate('state.dark'))
                    wait_js("state.dark",dark)
                r=page.evaluate("""() => {
                  const errs=[];
                  for(let n=0;n<6;n++){
                    go(n);
                    const check=(cond,reason)=>{if(!cond)errs.push([n,reason])};
                    check(document.documentElement.lang===catalog[state.ui].code,'locale');
                    check(document.documentElement.dir===(catalog[state.ui].rtl?'rtl':'ltr'),'direction');
                    check(document.body.classList.contains('dark')===state.dark,'theme');
                    check(document.querySelector('h1').textContent===catalog[state.ui].text[n],'title');
                    if(n===1||n===3)check(document.querySelectorAll('.pick').length===30,'grid');
                    check(document.documentElement.scrollWidth<=innerWidth+1,'viewport');
                    for(let e of document.querySelectorAll('button,.box,aside,.hero,.pick,.key')){
                      if(e.clientWidth&&e.scrollWidth>e.clientWidth+2)errs.push([n,e.className,e.scrollWidth-e.clientWidth]);
                    }
                  }
                  return errs
                }""")
                if r:failures.append([size,lang,dark,r[:4]])
        print("CHECK",size,360,"failures",len(failures),flush=True)
    if failures:print("ERR",failures[:10],flush=True)
    assert not failures
    page.evaluate("go(1)")
    page.locator('#q').fill('Deutsch')
    assert page.locator('.pick').count()==1
    page.locator('#q').fill('')
    page.evaluate("go(0)")
if __name__=='__main__':
    with sync_playwright() as pw:
        b=pw.chromium.launch(channel='chrome',headless=True)
        p=b.new_page()
        errors=[]
        p.on("pageerror",lambda e:(print(e),errors.append(str(e))))
        p.add_init_script("""let cb;
        const data=['0','0','79','63','1073741823','3','0','1','8,6,187,3024,8,3,4,5,10,23,6,3,14','word.exe=3',''];
        window.chrome.webview={addEventListener:(_,f)=>window.testReply=cb=f,postMessage:m=>{
          if(m.startsWith('ui '))data[0]=m.slice(3);
          if(m==='dark')data[1]=1-data[1];
          if(m.startsWith('toggle '))data[2]^=1<<Number(m.slice(7));
          cb({data:data.join('|')});
        }}""")
        p.goto(Path("resources/dashboard.html").resolve().as_uri())
        matrix(p)
        # Never fetch or execute an installer. Exercise exactly what the
        # dashboard asks its native host to do for every translated label.
        checked=p.evaluate("""() => {
          const requests=[];
          bridge.postMessage=cmd=>requests.push(cmd);
          const response=data=>window.testReply({data});
          const click=(id,index,cmd)=>{
            const button=document.querySelectorAll('#'+id+' button')[index];
            if (!button||!button.textContent.trim())throw Error(cmd);
            button.click();
            if(requests.pop()!==cmd)throw Error('Unexpected command: '+cmd);
          };
          let count=0;
          for(let ui=0;ui<30;ui++)for(let dark of [false,true]){
            state.ui=ui;state.dark=dark;
            go(5);
            response('NET|0|0|1|0||0');
            click('releaseActions',0,'check-release');
            response('NET|0|0|2|0|v99.0.0|16000000');
            click('releaseActions',1,'apply-release');
            response('NET|1|0|-1|58|v99.0.0|16000000');
            if(!document.querySelector('aside').inert)throw Error('editing unlocked');
            click('releaseActions',0,'stop-download');
            response('NET|1|0|6|58|v99.0.0|16000000');
            if(document.querySelector('aside').inert)throw Error('editing locked');
            go(1);
            for(let i=2;i<30;i++){
               packId=i;state.installed=3;current=available=0;refreshNet();
               click('actions'+i,0,'fetch-pack '+catalog[i].code);
               response('NET|2|'+i+'|-1|50||0');
               click('transfer',0,'stop-download');
               state.installed|=1<<i;
               response('NET|2|'+i+'|3|100||0');
               if(document.querySelectorAll('#actions'+i+' button').length!==2)throw Error('redundant update');
               response('PACKS|0|'+(1<<i));response('NET|3|0|1|0||0');
               click('actions'+i,0,'fetch-pack '+catalog[i].code);
               click('actions'+i,1,'pack+ '+i);
               click('actions'+i,2,'pack- '+i);
               count++;
            }
          }
          return count
        }""")
        assert checked==1680
        print('PASS dashboard command routes',checked)
        assert not errors,errors
        b.close()

