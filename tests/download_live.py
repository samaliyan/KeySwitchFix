"""Run only with a fresh testhost next to an empty languages directory."""
from dashboard_soak import isolated_host
from pathlib import Path

def exercise(page, root):
    js=page.evaluate
    def until(expr,timeout=90000):
        for _ in range(timeout//200):
            if js(expr):return
            page.wait_for_timeout(200)
        raise AssertionError((expr,js("job")))
    js("go(5)")
    page.locator('#releaseActions button').first.click()
    until("!job.busy && [0,1,2,4].includes(job.status)")
    print("check",js('job'),flush=True)
    assert js("job.status===1||job.status===2")
    js("go(1)")
    page.select_option('#packChoice','5')
    page.locator('#packActions button').first.click()
    until("job.busy")
    page.locator('#packActions button').first.click()
    until("!job.busy && job.status===6")
    print("PASS cancel",flush=True)
    for op in ("install","update"):
        page.locator('#packActions button').first.click()
        until("job.busy")
        until("!job.busy",900000)
        print(op,js("job"),flush=True)
        assert js("job.status===3 && !!(state.installed & 32)")
        assert (root.parent/"languages/de.kslang").read_bytes()==Path("dist/languages/de.kslang").read_bytes()
    print("PASS live check, install and replace",flush=True)

if __name__=='__main__':
    isolated_host("dist/netui64/testhost.exe",exercise)
