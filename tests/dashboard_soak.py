"""Exercise only a disposable, hook-free WebView2 host. No personal browser profile."""
import ctypes
import os
from pathlib import Path
import subprocess
import tempfile
import time
from playwright.sync_api import sync_playwright
from dashboard import matrix


def awake():
    ticks = ctypes.c_ulonglong()
    if not ctypes.windll.kernel32.QueryUnbiasedInterruptTime(ctypes.byref(ticks)):
        raise ctypes.WinError()
    return ticks.value / 10_000_000


def isolated_host(binary, exercise):
    host = Path(binary).resolve()
    root = Path(tempfile.mkdtemp(dir=host.parent))
    profile = root / "isolated"
    env = dict(os.environ, LOCALAPPDATA=str(root), KSF_UI_SOAK="1",
               WEBVIEW2_USER_DATA_FOLDER=str(profile),
               WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS="--remote-debugging-port=0")
    proc = subprocess.Popen([host], env=env, cwd=root, creationflags=subprocess.CREATE_NO_WINDOW)
    try:
        with sync_playwright() as pw:
            deadline = time.monotonic() + 60
            while time.monotonic() < deadline:
                assert proc.poll() is None
                paths = list(profile.rglob("DevToolsActivePort"))
                if paths:
                    port = int(paths[0].read_text().splitlines()[0])
                    browser = pw.chromium.connect_over_cdp(f"http://127.0.0.1:{port}")
                    break
                time.sleep(.3)
            else:
                raise RuntimeError("Missing isolated WebView2 port")
            page = None
            while not page and time.monotonic() < deadline:
                for ctx in browser.contexts:
                    for tab in ctx.pages:
                        if tab.title() == "KeySwitchFix" and tab.locator("aside button").count() == 6:
                            page = tab
                time.sleep(.2)
            assert page
            errors = []
            page.on("pageerror", lambda e: errors.append(str(e)))
            page.on("crash", lambda _: errors.append("renderer crashed"))
            exercise(page, root)
            assert not errors and proc.poll() is None, errors
    finally:
        (root / "done.signal").touch()
        try:
            proc.wait(timeout=20)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait()
            raise
    assert proc.returncode == 0, proc.returncode


def run(smoke=False):
    def exercise(page, root):
        start = awake()
        count = 0
        while True:
            matrix(page, True)
            count += 1
            elapsed = awake() - start
            print(f"round={count} seconds={elapsed:.1f} checks={count*360}", flush=True)
            if (smoke and count >= 2) or elapsed >= 10800:
                break
            page.wait_for_timeout(60000)
    isolated_host("dist/qa/longhost.exe", exercise)
    print("PASS WebView2 shutdown smoke test" if smoke else "PASS three hours of WebView2 checks")


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument("--smoke", action="store_true")
    run(parser.parse_args().smoke)
