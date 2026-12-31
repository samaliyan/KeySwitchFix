"""Isolated installation only. Started by global_live with explicit consent."""
import os, time
from pathlib import Path
from playwright.sync_api import sync_playwright
from dashboard import matrix

def verify_dashboard(exe,root,launch,stop,find):
    # The ephemeral debugging port belongs to this isolated test profile only.
    assert root.parent==Path("dist").resolve()
    env=dict(os.environ,LOCALAPPDATA=str(root),WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS="--remote-debugging-port=0")
    with sync_playwright() as pw:
        for run in range(2):
            env["WEBVIEW2_USER_DATA_FOLDER"]=str(root/("test-profile-"+str(run)))
            launch([exe,"--show"],env)
            deadline=time.monotonic()+40
            page=None
            while time.monotonic()<deadline:
                files=list(root.rglob("DevToolsActivePort"))
                files=[p for p in files if f"test-profile-{run}" in p.parts]
                if files:
                    try:
                        port=int(files[0].read_text().splitlines()[0])
                        browser=pw.chromium.connect_over_cdp(f"http://127.0.0.1:{port}",timeout=5000)
                        break
                    except Exception:pass
                time.sleep(.25)
            else:raise RuntimeError("Dashboard WebView did not initialize")
            while time.monotonic()<deadline and not page:
                for ctx in browser.contexts:
                    for tab in ctx.pages:
                        if tab.title()=='KeySwitchFix' and tab.locator('aside button').count()==6:page=tab
                if not page:time.sleep(.25)
            assert page,'No dashboard page'
            errors=[]
            page.on("pageerror",lambda e:errors.append(str(e)))
            def check(code):
                for _ in range(120):
                    if page.evaluate(code):return
                    page.wait_for_timeout(75)
                raise AssertionError(code)
            print("PASS WebView2 loaded",run,flush=True)
            if run==0:
                matrix(page,live=True)
                print("PASS 360 installed page layouts",flush=True)
                page.locator('header select').select_option('1')
                check("state.ui===1")
                if page.evaluate('state.dark'):page.locator('header button').click()
                check("!state.dark")
                page.screenshot(path="dist/dashboard-fa.png")
                page.locator("header select").select_option('0')
                check("state.ui===0")
                page.locator("header button").click()
                check("state.dark")
                page.screenshot(path="dist/dashboard-en.png")
                page.locator("header select").select_option('5')
                check("state.ui===5")
                page.evaluate("go(2)")
                for pos,i in enumerate([1,2,3,4,6,7]):
                    old=page.evaluate("state.bits")
                    page.locator(".toggle").nth(pos).click()
                    check("state.bits==="+str(old^(1<<i)))
                bits=page.evaluate("state.bits")
                page.evaluate("go(3)")
                page.locator('#exe').fill('KSF-sample.exe')
                page.evaluate("mask=3;grid()")
                page.locator('main button.primary').click()
                check("state.apps.get('ksf-sample.exe')===3")
                page.evaluate("go(1)")
                page.evaluate("mask=1;grid()")
                page.locator('main button.primary').click()
                check("state.mask===1073741823 && document.getElementById('note').textContent===catalog[state.ui].text[31]")
                page.evaluate("mask=3;grid()")
                page.locator('#chips button').nth(5).click()
                check('mask===35')
                page.locator('main button.primary').click()
                check("state.mask===35")
            else:
                check("state.dark && state.ui===5 && state.mask===35 && state.apps.get('ksf-sample.exe')===3")
                check("state.bits==="+str(bits))
                print('PASS persisted theme, language, keyboard sets, profile and six switches',flush=True)
                page.evaluate("go(1)")
                page.locator("main button.secondary").click()
                check("mask===1073741823")
                page.locator("main button.primary").click()
                check("state.mask===1073741823")
                page.evaluate("go(0)")
                for _ in range(2):
                    old=page.evaluate('state.bits')
                    page.locator('.hero button').first.click()
                    check("state.bits==="+str(old^1))
                print("PASS detect, save and pause/resume",flush=True)
            assert not errors,errors
            stop(find())
            time.sleep(1)

