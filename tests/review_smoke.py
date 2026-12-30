from playwright.sync_api import sync_playwright
from pathlib import Path
import json,sys
with sync_playwright() as pw:
    browser=pw.chromium.launch(channel='chrome',headless=True)
    page=browser.new_page()
    errors=[]
    page.on("pageerror",lambda e: errors.append(e))
    page.goto(Path(sys.argv[1]).resolve().as_uri())
    assert page.locator('#lang option').count()==30
    for i in range(30):
        page.select_option('#lang',index=i)
        assert page.locator('article').count()==20
        assert '398 reviewed' in page.inner_text('#stats')
        page.fill('#typing',page.inner_text('#prompt'))
        assert page.inner_text('#result')=='Exact match'
    page.locator('article select').first.select_option(index=2)
    page.locator('article input').first.fill('reviewed')
    page.fill('#typing','do-not-export-this')
    page.click('#next')
    assert page.locator('article').first.inner_text().startswith('21')
    with page.expect_download() as dl:page.click('#save')
    f=dl.value.path()
    assert 'do-not-export-this' not in f.read_text(encoding="utf-8")
    page.reload()
    page.set_input_files('#load',f)
    page.wait_for_function("document.querySelector('#msg').textContent==='Review imported.'")
    page.select_option('#lang','hi')
    assert page.locator('article input').first.input_value()=='reviewed'
    assert page.locator('article select').first.input_value()=='Flagged'
    assert not errors,errors
    browser.close()
    print('PASS 30 practice prompts, 398 rows per language, pagination, flags, JSON export/import, no practice text in export')
