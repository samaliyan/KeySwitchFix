"""Render the native CF_HTML fixture in a fresh headless Chrome profile."""
import os, subprocess, tempfile
from pathlib import Path
dist=Path(__file__).resolve().parents[1]/"dist"
page=dist/"converted.html"
html=page.read_text(encoding="utf-8")
if html!='<html><head><meta charset="utf-8"></head><body><!--StartFragment--><table><tr><td><b>سلام</b></td></tr></table><!--EndFragment--></body></html>':
    raise RuntimeError('Unexpected fixture')
test=dist/"format-test.html"
test.write_text(html.replace("</body>", """<script>
const el=document.querySelector('td');
el.contentEditable='true';
let range=document.createRange();range.selectNodeContents(el);
getSelection().removeAllRanges();getSelection().addRange(range);
if(getSelection().toString()==='سلام' && +getComputedStyle(el.firstChild).fontWeight>=600)
    document.title='CF_HTML_PASS';
</script></body>"""),encoding="utf-8")
profile=tempfile.mkdtemp(dir=dist,prefix="test-profile-")
chrome=Path(os.environ["ProgramFiles"])/"Google/Chrome/Application/chrome.exe"
result=subprocess.run([str(chrome),"--headless","--disable-background-networking","--no-first-run",
    "--no-default-browser-check","--user-data-dir="+profile,"--dump-dom",test.as_uri()],
    capture_output=True,timeout=30)
if result.returncode or b'<title>CF_HTML_PASS</title>' not in result.stdout:
    raise RuntimeError("Browser did not confirm formatted RTL selection")
print("PASS Chrome headless, editable DOM selection, Persian Unicode and computed bold style")
