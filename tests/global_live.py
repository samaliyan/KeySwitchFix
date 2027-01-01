"""Authorized interactive test only, from repo root with pywin32 installed."""
import os,sys,time,subprocess,hashlib,winreg,ctypes
from pathlib import Path
import win32api as api,win32gui as gui,win32process as proc,win32clipboard as clip
import win32com.client as com
fast=sys.argv[1:]==['--allow-desktop','--rapid']
multi=sys.argv[1:]==["--allow-desktop","--languages"]
if not fast and not multi and sys.argv[1:]!=['--allow-desktop']:
    raise SystemExit('Requires --allow-desktop and an idle desktop')
def require(test,reason):
    if not test: raise RuntimeError(reason)
def wait(t):
    until=time.monotonic()+t
    while time.monotonic()<until:
        gui.PumpWaitingMessages()
        time.sleep(.015)
def find():
    return gui.FindWindow('KeySwitchFix.MainWindow.2',None)
def pid(w):
    return proc.GetWindowThreadProcessId(w)[1]
def stop(w):
    handle=api.OpenProcess(0x100000,False,pid(w))
    gui.PostMessage(w,0x8009,0,0)
    import win32event
    require(win32event.WaitForSingleObject(handle,20000)==0,'Exit timed out')
def path(w):
    h=api.OpenProcess(0x410,False,pid(w))
    return Path(proc.GetModuleFileNameEx(h,0))
def readclip():
    for i in range(20):
        try:clip.OpenClipboard();break
        except Exception:wait(.05)
    else: raise RuntimeError('Clipboard busy')
    try:
        f=0;values={}
        while (f:=clip.EnumClipboardFormats(f)):
            if f in (1,7,16):continue
            require(f==13 or f>=49152,'Unsupported prior format')
            x=clip.GetClipboardData(f)
            require(isinstance(x,(str,bytes)),'Cannot back up format')
            values[f]=x
        return values
    finally:clip.CloseClipboard()
def fire(w,key,blocked=False):
    wait(.45)
    if blocked:
        activate(w);gui.SetFocus(w);gui.SendMessage(w,0xb1,0,-1)
        u.NotifyWinEvent(0x8027,ctypes.c_void_p(w),-4,0)
        wait(.4)
    require(gui.GetForegroundWindow()==w,'Test target not foreground')
    require(not any(api.GetAsyncKeyState(k)&32768 for k in (16,17,18,91,92)),'Modifiers active')
    before=readclip()
    require(before.get(13,'').strip()=='KSF-test','Clipboard changed')
    seq=clip.GetClipboardSequenceNumber()
    require(gui.GetForegroundWindow()==w,'Focus changed')
    original_text=gui.GetWindowText(w) if blocked else None
    keys=[17,91,ord(key)]
    try:
        for k in keys:
            api.keybd_event(k,api.MapVirtualKey(k,0),1 if k==91 else 0,0)
            wait(0 if fast else .08)
    finally:
        for k in reversed(keys):
            api.keybd_event(k,api.MapVirtualKey(k,0),3 if k==91 else 2,0)
            wait(0 if fast else .06)
    wait(2.6)
    after=readclip()
    if any(after.get(f)!=x for f,x in before.items()):
        if after.get(13) in ['sghl','سلام','كي','کی','sghl\r\n','سلام\r\n']:
            end=clip.GetClipboardSequenceNumber()
            clip.OpenClipboard(holder)
            try:
                require(clip.GetClipboardSequenceNumber()==end,'Clipboard changed')
                clip.EmptyClipboard()
                for f,x in before.items():clip.SetClipboardData(f,x)
            finally:clip.CloseClipboard()
        raise RuntimeError('Clipboard not restored automatically')
    if blocked:
        print('IME unchanged',gui.GetWindowText(w)==original_text,'clipboard delta',clip.GetClipboardSequenceNumber()-seq,flush=True)
        require(seq==clip.GetClipboardSequenceNumber(),'Selection copied during IME')
        return
    if seq==clip.GetClipboardSequenceNumber():
        gui.ShowWindow(find(),5);wait(.7)
        print('Application status:',gui.GetWindowText(gui.GetDlgItem(find(),113)))
    require(seq!=clip.GetClipboardSequenceNumber(),'No copy detected')
    print('PASS Ctrl+Win+'+key+' clipboard cycle',flush=True)
def activate(w):
    wait(.2)
    if gui.GetForegroundWindow()!=w:
        try:gui.SetForegroundWindow(w)
        except Exception:pass
    if gui.GetForegroundWindow()!=w:
        shell=com.Dispatch('WScript.Shell')
        shell.SendKeys('%')
        wait(.15)
        gui.SetForegroundWindow(w)
    wait(.25)
    require(gui.GetForegroundWindow()==w,'Test window activation')
def native():
    w=gui.CreateWindow('EDIT','sghl',0x10cf0084,120,120,440,140,0,0,0,None)
    try:
        activate(w);gui.SetFocus(w)
        for key,text,result in [('Z','sghl','سلام'),('Z','سلام','sghl'),('X','كي','کی')]:
            gui.SetWindowText(w,text);gui.SendMessage(w,0xb1,0,-1)
            fire(w,key)
            require(gui.GetWindowText(w)==result,'Native result '+key)
            print('PASS installed native editor '+key,flush=True)
    finally:gui.DestroyWindow(w)
def focus_cancel():
    other=gui.CreateWindow('EDIT','keep',0x10cf0084,120,280,440,140,0,0,0,None)
    w=gui.CreateWindow('EDIT','sghl',0x10cf0084,120,120,440,140,0,0,0,None)
    try:
        activate(w);gui.SetFocus(w);gui.SendMessage(w,0xb1,0,-1)
        wait(.5)
        require(gui.GetForegroundWindow()==w,'Test target not foreground')
        require(not any(api.GetAsyncKeyState(k)&32768 for k in (16,17,18,91,92)),'Modifiers active')
        seq=clip.GetClipboardSequenceNumber()
        keys=[17,91,90]
        try:
            for k in keys:
                api.keybd_event(k,api.MapVirtualKey(k,0),1 if k==91 else 0,0)
                wait(.1)
            gui.SetForegroundWindow(other);gui.SetFocus(other)
            wait(.18)
        finally:
            for k in reversed(keys):
                api.keybd_event(k,api.MapVirtualKey(k,0),3 if k==91 else 2,0)
                wait(.05)
        wait(1.6)
        require(gui.GetForegroundWindow()==other and gui.GetWindowText(other)=='keep'
                and gui.GetWindowText(w)=='sghl' and seq==clip.GetClipboardSequenceNumber(),
                'Focus change did not cancel safely')
        print('PASS focus change protected both fields and clipboard',flush=True)
    finally:
        gui.DestroyWindow(w);gui.DestroyWindow(other)
def set_source(w,src):
    if not src:return
    h=next(h for h in layouts() if h&65535==(0x419 if src=='ru' else 0x409))
    thread=proc.GetWindowThreadProcessId(w)[0]
    gui.PostMessage(w,0x0050,0,h if h<2**63 else h-2**64)
    wait(.6)
    require(u.GetKeyboardLayout(thread)==h,'Source layout for '+src)
def office(excel,text='sghl',result='سلام',src=None):
    app=com.DispatchEx('Excel.Application' if excel else 'Word.Application')
    doc=None
    try:
        app.DisplayAlerts=0
        doc=app.Workbooks.Add() if excel else app.Documents.Add()
        app.Visible=True
        if excel:
            cell=doc.Worksheets(1).Range('A1')
            cell.Value2=text;cell.Font.Bold=True;cell.Select()
            w=app.Hwnd
        else:
            doc.Range(0,0).Text=text;doc.Range(0,len(text)).Bold=-1;doc.Range(0,len(text)).Font.BoldBi=-1;doc.Range(0,len(text)).Select()
            w=app.ActiveWindow.Hwnd
        activate(w);set_source(w,src)
        if excel:
            wait(2)
            cell.Select();activate(w)
            require(app.ActiveCell.Address=='$A$1','Excel selection changed')
        fire(w,'Z')
        actual=cell.Value2 if excel else doc.Content.Text.rstrip('\r')
        bold=cell.Font.Bold if excel else doc.Range(0,len(result)).Bold==-1
        if actual!=result or not bold:
            print('Office result length',len(actual or ''),'expected',len(result),'input unchanged',actual==text,'bold',bold,
                  'first difference',next((i for i,(a,b) in enumerate(zip(actual or '',result)) if a!=b),None),flush=True)
            gui.ShowWindow(find(),5);wait(.8)
            print('Test application status:',gui.GetWindowText(gui.GetDlgItem(find(),113)),flush=True)
        require(actual==result and bold,'Office conversion')
        print('PASS installed hotkey '+('Excel' if excel else 'Word')+' bold',flush=True)
    finally:
        if doc is not None:doc.Close(False)
        app.Quit()
def browser(text='sghl',result='سلام',src=None):
    from playwright.sync_api import sync_playwright
    with sync_playwright() as pw:
        browser=pw.chromium.launch(channel='chrome',headless=False)
        try:
            page=browser.new_page()
            page.set_content('<title>KSF-live-synthetic</title><div contenteditable="true"><b>sghl</b></div>')
            page.locator('b').evaluate('(e,t)=>e.textContent=t',text)
            page.bring_to_front()
            handles=[]
            def collect(w,_):
                if gui.IsWindowVisible(w) and gui.GetWindowText(w).startswith('KSF-live-synthetic') and gui.GetClassName(w).startswith('Chrome_WidgetWin'):
                    handles.append(w)
                return True
            for _ in range(20):
                wait(.15);gui.EnumWindows(collect,None)
                if handles:break
            require(len(handles)==1,'Unique test Chrome window')
            activate(handles[0])
            e=page.locator('div');e.click();page.keyboard.press("Control+a")
            w=gui.GetForegroundWindow()
            require('KSF-live-synthetic' in gui.GetWindowText(w),'Browser focus')
            set_source(w,src);fire(w,'Z')
            require(e.inner_text()==result and e.evaluate('e=>+getComputedStyle(e.firstElementChild).fontWeight>=600'),'Chrome conversion')
            print('PASS installed hotkey Chrome bold',flush=True)
        finally:browser.close()
def startup():
    try:return winreg.QueryValueEx(run,'KeySwitchFix')
    except FileNotFoundError:return None
run=winreg.OpenKey(winreg.HKEY_CURRENT_USER,r'Software\Microsoft\Windows\CurrentVersion\Run',0,winreg.KEY_QUERY_VALUE|winreg.KEY_SET_VALUE)
saved=startup()
holder=gui.CreateWindow('STATIC','',0,0,0,1,1,0,0,0,None)
prior=find()
old=Path(os.environ['LOCALAPPDATA'])/'Programs/KeySwitchFix/KeySwitchFix.exe'
if prior:require(path(prior)==old,'Unexpected installed path')
test=None
added=[]
u=ctypes.windll.user32
hkl=ctypes.c_void_p
u.GetKeyboardLayout.restype=u.LoadKeyboardLayoutW.restype=hkl
initial=u.GetKeyboardLayout(0)
def layouts():
    a=(hkl*128)()
    return set(a[:u.GetKeyboardLayoutList(128,a)])
original=layouts()
def prepare():
    import json
    w=gui.CreateWindow('EDIT','KeySwitchFix layout checks',0x10cf0084,120,120,440,140,0,0,0,None)
    try:
        activate(w)
        for f in Path("locales").glob("*.json"):
            code=json.loads(f.read_text(encoding="utf8"))["klid"]
            handle=u.LoadKeyboardLayoutW('0000'+('040a' if code=='0c0a' else code),128)
            require(handle,'Load layout '+code)
            if handle not in original:added.append(handle)
        require(len(layouts())>=30,'Missing Windows layouts')
    finally:gui.DestroyWindow(w)
    (root/'KeySwitchFix/languages-v6.ini').write_text('[Manager]\nMask=1073741823\n',encoding='utf-16')
def multilingual():
    batches=[]
    cases={}
    for line in Path('tests/v6_cases.tsv').read_text(encoding='utf8').splitlines():
        lang,src,text,result=line.split('\t')
        cases.setdefault(lang,[]).append((src,text,result))
    w=gui.CreateWindow('EDIT','',0x10cf0084,120,120,440,140,0,0,0,None)
    failed=[]
    try:
        activate(w);gui.SetFocus(w)
        for src in ['ru','en']:
            activate(w);gui.SetFocus(w)
            groups={lang:entries for lang,entries in cases.items() if entries[0][0]==src}
            text=' '.join(bad for group in groups.values() for _,bad,_ in group)
            result=' '.join(good for group in groups.values() for _,_,good in group)
            batches.append((text,result,src,len(groups)))
            if os.environ.get('KSF_OFFICE_ONLY')=='1':continue
            source=next(h for h in layouts() if h&65535==(0x419 if src=='ru' else 0x409))
            u.ActivateKeyboardLayout(hkl(source),0)
            wait(.15)
            require(u.GetKeyboardLayout(0)==source,'Source layout')
            gui.SetWindowText(w,text);gui.SendMessage(w,0xb1,0,-1)
            # Deliver actual WinEvents from this isolated editor to the installed app.
            # The IME window itself is simulated. No composition contents are queried.
            wait(.4)
            try:
                fire(w,'Z',blocked=True)
                require(gui.GetWindowText(w)==text,'IME text changed')
            finally:
                u.NotifyWinEvent(0x8028,ctypes.c_void_p(w),-4,0)
            print('PASS installed IME inhibition',src,len(groups),flush=True)
            activate(w);gui.SetFocus(w);gui.SendMessage(w,0xb1,0,-1)
            require(u.GetKeyboardLayout(0)==source,'Source layout changed during IME')
            fire(w,'Z')
            actual=gui.GetWindowText(w)
            words=iter(actual.split(' '))
            for lang,group in groups.items():
                ok=all([next(words,None)==good for _,_,good in group])
                print('PASS' if ok else 'FAIL','installed selection',lang,len(group),flush=True)
                if not ok:failed.append(lang)
            if actual!=result:failed.append('mixed text or spacing')
    finally:gui.DestroyWindow(w)
    require(len(cases)==30 and not failed,'Languages failed '+str(failed))
    for app,check in [('Word',lambda *args:office(False,*args)),('Excel',lambda *args:office(True,*args)),('Chrome',browser)]:
        if os.environ.get('KSF_MATRIX_APP') and os.environ['KSF_MATRIX_APP']!=app:continue
        for text,result,src,n in batches:
            require(readclip().get(13,'').strip()=='KSF-test','Clipboard changed')
            try:
                check(text,result,src)
                print('PASS matrix',app,src,n,'languages',flush=True)
            except Exception as exc:
                print('FAIL matrix',app,src,type(exc).__name__,str(exc)[:100],flush=True)
                failed.append(app)
    require(not failed,'Office/browser failed '+str(failed))
require(readclip().get(13,'').strip()=='KSF-test','Copy KSF-test first')
try:
    if prior:stop(prior)
    out=subprocess.check_output(['dist/live_setup.exe'],env=dict(os.environ,KSF_HOTKEY_TEST='1'),text=True)
    root=(Path('dist')/out.split('ROOT ')[1].strip()).resolve()
    exe=root/'Programs/KeySwitchFix/KeySwitchFix.exe'
    require(root.parent==Path('dist').resolve() and exe.read_bytes()==Path('dist/KeySwitchFix.exe').read_bytes(),'Installed file mismatch')
    print('PASS installed executable SHA256',hashlib.sha256(exe.read_bytes()).hexdigest(),flush=True)
    if multi:prepare()
    if multi and os.environ.get("KSF_DASHBOARD")=="1":
        sys.path.insert(0,str(Path("tests").resolve()))
        from dashboard_live import verify_dashboard
        def launch(cmd,env):
            global test
            test=subprocess.Popen(cmd,env=env)
        verify_dashboard(exe,root,launch,stop,find)
        # Reset only the test installation. Preserve the language matrix.
        (root/'KeySwitchFix/languages-v6.ini').write_text('[Manager]\nMask=1073741823\n',encoding='utf-16')
    test=subprocess.Popen([exe],env=dict(os.environ,LOCALAPPDATA=str(root)))
    require(u.WaitForInputIdle(ctypes.c_void_p(int(test._handle)),60000)==0,'Test app did not become idle')
    wait(2)
    require(find() and pid(find())==test.pid,'Test application did not start')
    if multi:multilingual()
    else:
        for _ in range(3 if fast else 1):native()
    if not fast and not multi:
        focus_cancel()
        office(False)
        office(True)
        browser()
finally:
    try:
        if test and find() and pid(find())==test.pid:
            try:stop(find())
            except RuntimeError:
                if test.poll() is None:test.terminate();test.wait(10)
                raise
    finally:
        if multi:
            u.ActivateKeyboardLayout(hkl(initial),0)
            for handle in reversed(added):u.UnloadKeyboardLayout(hkl(handle))
            print("Layout set restored",layouts()==original,flush=True)
    if startup()!=saved and saved is not None and startup() is None:winreg.SetValueEx(run,'KeySwitchFix',0,saved[1],saved[0])
    if prior and not find():
        subprocess.Popen([old]);wait(2)
    if prior:require(find() and path(find())==old,'Original application did not resume')
    require(saved==startup(),'Startup setting changed')
    print('PASS restored prior application state and startup setting',flush=True)
