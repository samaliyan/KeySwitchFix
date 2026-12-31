"""Only the test WebView and a disposable data directory, no system hooks."""
from dashboard_soak import isolated_host
import sys


def exercise(p, root):
    p.set_default_timeout(9000)
    js = p.evaluate
    def wait(code="true"):
        for _ in range(100):
            if js("!pending && ("+code+")"):return
            p.wait_for_timeout(65)
        raise AssertionError((code,js("[pending,section,document.getElementById('note').textContent]")))
    def section(n):
        js(f"advanced({n})")
        wait(f"page===6 && section==={n} && !!rows[900]")
        assert p.locator(".adv-tabs button").count() == 7
    p.on("pageerror", lambda e: print("JS ERROR", e, flush=True))
    js("send('ui 0')")
    wait("state.ui===0")
    p.locator("footer button").click()
    wait("page===6 && !!rows[900]")
    assert js("!!rows[101] && !!rows[143] && !!rows[145]")
    p.screenshot(path="dist/advanced-en.png",full_page=True)
    for n in range(7):
        section(n)
        assert js("document.querySelectorAll('#advanced-body .box').length>0")
    section(0)
    p.select_option("#a101","2")
    wait("+rows[101][2]===2")
    p.fill("#excluded","KSF-Example.exe:slow")
    js("go(1);go(1)")
    assert js("dirty && page===6 && !!unsaved")
    p.click("#note button.secondary")
    assert js("dirty && !unsaved && val('excluded')==='KSF-Example.exe:slow'")
    p.locator("main .box button.primary").last.click()
    wait("rows[103][0]==='KSF-Example.exe:slow'")
    section(1)
    old=js("rows[117][2]")
    p.click("#a117")
    wait(f"rows[117][2]!=='{old}'")
    section(3)
    before = js("rows[603][2]")
    p.click("#a603")
    p.locator("main .box button.primary").last.click()
    wait()
    assert js("rows[603][2]")!=before
    assert (root/"KeySwitchFix"/"preferences-v5.txt").exists()
    section(4)
    p.fill("#rule","KSF-Example.exe")
    p.select_option("#a611","1")
    p.locator("main .box button.primary").last.click()
    wait("rows[1000]?.[0]==='KSF-Example.exe' && +rows[1000][1]===1")
    p.click("#delete-rule");wait("!rows[1000]")
    section(5)
    p.fill("#term","ksfexample")
    p.locator("main .box button.primary").first.click()
    wait("rows[2000]?.[0]==='ksfexample'")
    p.select_option("#words","2000")
    p.press("#words","Enter")
    p.fill("#term","ksfchanged")
    p.click("#rename");wait("rows[2000]?.[0]==='ksfchanged'")
    p.select_option("#words","2000")
    js("editWords(624)");wait("!rows[2000]")
    js("go(3);state.apps=new Map([['a.exe',3],['b.exe',9]]);selectProfile(0);choose(2);selectProfile(1)")
    assert js("dirty && appName==='a.exe' && mask===7 && !!unsaved")
    js("discard()")
    assert js("!dirty && appName==='b.exe' && mask===9")
    js("go(0)")
    print("PASS settings, profile, dictionary, preferences and discard guards",flush=True)
    if "--matrix" not in sys.argv:return
    for i in range(30):
        js("go(0)")
        js(f"send('ui {i}')")
        wait(f"state.ui==={i}")
        for dark in (False,True):
            if js("state.dark")!=dark:
                js("send('dark')")
                wait(f"state.dark==={str(dark).lower()}")
            for n in range(7):
                section(n)
                bad=js("""[...document.querySelectorAll('main button,.box,main select,main input')].filter(x=>x.clientWidth&&x.getBoundingClientRect().right>innerWidth+1||x.getBoundingClientRect().left< -1).map(x=>x.id||x.className)""")
                assert not bad,(i,n,dark,bad)
                assert js("document.documentElement.lang===catalog[state.ui].code && document.documentElement.scrollWidth<=innerWidth+1")
                if i==1 and dark and n==3:p.screenshot(path="dist/advanced-fa.png",full_page=True)
        print("PASS locale",i,flush=True)


if __name__=="__main__":
    isolated_host("dist/qa/unified.exe",exercise)
    print("PASS closed cleanly")
