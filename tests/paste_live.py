"""Opt-in only. Run after building clipboard_live.dll, using pywin32 and Playwright."""
import ctypes, sys
from pathlib import Path
import pywintypes
import win32com.client as com
from playwright.sync_api import sync_playwright
if sys.argv[1:] != ["--allow-clipboard"]:
    raise SystemExit("Requires --allow-clipboard and an idle clipboard")
dll=ctypes.CDLL(str(Path("dist/clipboard_live.dll").resolve()))
def verify(ok, msg):
    if not ok: raise RuntimeError(msg)
def paste(rtf, action, copy=None):
    verify(dll.start_test()==1,"Cannot guarantee a restorable clipboard")
    try:
        if copy:
            import time
            copy()
            time.sleep(0.25)
            rc=dll.from_selection()
            verify(rc==1,f"Native selection stage {rc}")
            print("PASS application copy and native selection conversion",flush=True)
        else:
            rc=dll.convert_test(rtf)
        verify(rc==1,f"Native conversion stage {rc}")
        action()
    finally:
        rc=dll.restore_test()
        verify(rc==1,f"Clipboard restore stage {rc}")
        print("PASS original clipboard formats restored byte for byte",flush=True)
def word():
    app=com.DispatchEx("Word.Application")
    doc=None
    try:
        app.Visible=False
        app.DisplayAlerts=0
        doc=app.Documents.Add()
        app.Selection.TypeText("sghl")
        doc.Range(0,4).Select()
        def insert():
            app.Selection.Paste()
            verify(doc.Content.Text.rstrip("\r")=="سلام" and doc.Range(0,4).Bold==-1,"Word content or bold")
        paste(1,insert)
        doc.Range(0,4).Text="sghl"
        doc.Range(0,4).Bold=-1
        doc.Range(0,4).Select()
        paste(1,insert,app.Selection.Copy)
        print("PASS Word live typing, selection, RTF paste and bold",flush=True)
    finally:
        if doc is not None: doc.Close(0)
        app.Quit(0)
def excel():
    app=com.DispatchEx("Excel.Application")
    book=None
    try:
        app.Visible=False
        app.DisplayAlerts=False
        book=app.Workbooks.Add()
        sheet=book.Worksheets(1)
        cell=sheet.Range("A1")
        cell.Value2="sghl"
        cell.Select()
        def insert():
            import time
            time.sleep(0.35)
            try:
                sheet.Paste()
                print("PASS Excel default paste",flush=True)
            except pywintypes.com_error:
                sheet.PasteSpecial("HTML")
                print("Excel required explicit HTML paste",flush=True)
            verify(cell.Value2=="سلام" and cell.Font.Bold,"Excel content or bold")
        paste(0,insert)
        cell.Value2="sghl"
        cell.Font.Bold=True
        cell.Select()
        paste(0,insert,cell.Copy)
        print("PASS Excel live cell selection, HTML paste and bold",flush=True)
    finally:
        if book is not None: book.Close(False)
        app.Quit()
def chrome():
    with sync_playwright() as pw:
        browser=pw.chromium.launch(channel="chrome",headless=False,args=["--disable-background-networking"])
        try:
            page=browser.new_page()
            page.set_content('<div id="editor" contenteditable="true"></div>')
            editor=page.locator("#editor")
            editor.click()
            page.keyboard.type("sghl")
            verify(editor.inner_text()=="sghl","Chrome initial typing")
            page.keyboard.press("Control+a")
            def insert():
                page.keyboard.press("Control+v")
                verify(editor.inner_text()=="سلام","Chrome paste")
                verify(editor.evaluate("e=>+getComputedStyle(e.firstElementChild).fontWeight>=600"),"Chrome bold")
            paste(0,insert)
            editor.evaluate('e=>e.innerHTML="<b>sghl</b>"')
            page.keyboard.press("Control+a")
            paste(0,insert,lambda:page.keyboard.press("Control+c"))
            print("PASS Chrome live typing, selection, Ctrl+V and bold",flush=True)
        finally: browser.close()
for run in [word,excel,chrome]:
    run()
