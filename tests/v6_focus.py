"""Bring only the test process's synthetic edit control to the front."""
import sys,subprocess,time,ctypes
import win32gui as gui, win32process as proc,win32com.client as com
if sys.argv[1:]!=['--allow-desktop']:raise SystemExit('Requires --allow-desktop')
p=subprocess.Popen(['dist/v6_native.exe','--allow-desktop'])
while p.poll() is None:
    windows=[]
    def select(w,_):
        if gui.IsWindowVisible(w) and proc.GetWindowThreadProcessId(w)[1]==p.pid and gui.GetClassName(w).lower()=="edit":
            windows.append(w)
        return True
    gui.EnumWindows(select,None)
    for w in windows:
        if gui.GetForegroundWindow()==w:
            info=ctypes.create_string_buffer(8+6*ctypes.sizeof(ctypes.c_void_p)+16)
            ctypes.c_uint.from_buffer(info).value=len(info)
            if ctypes.windll.user32.GetGUIThreadInfo(0,info) and info.raw[4]&12:
                gui.PostMessage(w,0x001f,0,0)
            continue
        try:gui.SetForegroundWindow(w)
        except Exception:pass
        if gui.GetForegroundWindow()!=w and gui.IsWindow(w) and proc.GetWindowThreadProcessId(w)[1]==p.pid:
            com.Dispatch('WScript.Shell').SendKeys('%')
            time.sleep(.15)
            if gui.IsWindow(w) and proc.GetWindowThreadProcessId(w)[1]==p.pid:
                gui.SetForegroundWindow(w)
                gui.PostMessage(w,0x001f,0,0)  # cancel any Alt menu on the test control
    time.sleep(.15)
sys.exit(p.wait())
