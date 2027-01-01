"""Real DOM round trips, no desktop interaction. Use only generated test data."""
import ctypes as c
import html,json,subprocess,threading,tempfile
from http.server import BaseHTTPRequestHandler,ThreadingHTTPServer
from pathlib import Path
from playwright.sync_api import sync_playwright

f=c.CDLL(str(Path('dist/html_bridge.dll').resolve())).convert_html
f.argtypes=[c.c_char_p,c.c_wchar_p,c.c_wchar_p,c.c_char_p,c.c_size_t]
header=b"StartHTML:%010d\r\nEndHTML:%010d\r\nStartFragment:%010d\r\nEndFragment:%010d\r\n"
start=len(header%(0,0,0,0))
def convert(node,before,after):
    raw=node.encode('utf8')
    stop=start+len(raw)
    buf=c.create_string_buffer(12000)
    if not f(header%(start,stop,start,stop)+raw,before,after,buf,len(buf)):
        raise ValueError('Native conversion failed')
    return buf.value.split(b'\r\n')[-1].decode('utf8')

samples={}
for line in Path('tests/v6_cases.tsv').read_text(encoding='utf8').splitlines():
    code,_,_,word=line.split('\t')
    samples[code]=word
assert len(samples)==30
cases=[]
for word in samples.values():
    suffix=' <x> "&" 👩‍💻 😀 🇩🇪 e\u0301'
    before=word+' x'+suffix
    after=word+' y'+suffix
    cases.append((before,after))
    convert('<b>'+html.escape(before)+'</b>',before,after)

script="""async function check(cases){
 for(const [before,after] of cases){
  const a=document.createElement('a');a.setAttribute('href','#ksf');
  const b=document.createElement('b');a.appendChild(b);b.textContent=before;
  const data=await fetch('/convert',{method:'POST',body:JSON.stringify([a.outerHTML,before,after])});
  if(!data.ok)throw Error('native conversion');
  const div=document.createElement('div');div.innerHTML=await data.text();
  if(div.textContent!==after || div.querySelector('a[href="#ksf"] > b')?.textContent!==after)
   throw Error('DOM changed');
 }
 return cases.length
}"""
done=threading.Event()
page=('<meta charset=utf-8><script>'+script+';check('+json.dumps(cases)+').then(n=>fetch("/pass/"+n));</script>').encode()
class Handler(BaseHTTPRequestHandler):
    def log_message(self,*args):pass
    def do_GET(self):
        if self.path=='/pass/30':done.set()
        self.send_response(200)
        self.send_header('Content-Type','text/html; charset=utf-8')
        self.end_headers()
        if self.path=='/':self.wfile.write(page)
    def do_POST(self):
        if self.path!='/convert' or self.headers.get('Origin')!=url or int(self.headers['Content-Length'])>8192:
            return self.send_error(400)
        data=json.loads(self.rfile.read(int(self.headers['Content-Length'])))
        if tuple(data[1:]) not in cases:return self.send_error(400)
        converted=convert(*data)
        self.send_response(200);self.end_headers();self.wfile.write(converted.encode())
with ThreadingHTTPServer(('127.0.0.1',0),Handler) as srv:
    url='http://127.0.0.1:'+str(srv.server_port)
    threading.Thread(target=srv.serve_forever,daemon=True).start()
    with sync_playwright() as pw:
        for channel in ('chrome','msedge'):
            browser=pw.chromium.launch(channel=channel,headless=True)
            p=browser.new_page();done.clear();p.goto(url)
            assert done.wait(20),channel
            browser.close()
            print('PASS',channel,len(cases),flush=True)
    done.clear()
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as profile:
        proc=subprocess.Popen([r'C:\Program Files\Mozilla Firefox\firefox.exe','-headless','-no-remote','-profile',profile,url],creationflags=subprocess.CREATE_NO_WINDOW)
        try:assert done.wait(35),'Firefox'
        finally:
            if proc.poll() is None:proc.terminate()
            proc.wait(15)
    print('PASS Firefox',len(cases))
    srv.shutdown()
