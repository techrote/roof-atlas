"""Playwright smoke tests. Run after building dist/web or pass a public directory URL."""
import os
import sys
from pathlib import Path
from playwright.sync_api import sync_playwright

base = (sys.argv[1].rstrip('/') if len(sys.argv)>1 else
        (Path(__file__).resolve().parents[1]/'dist/web').as_uri())
# The release demo is fully local. All navigation stays within the two documents.
errors = []
with sync_playwright() as pw:
    browser = pw.chromium.launch(channel=os.getenv('CHROME_CHANNEL') or None, headless=True)
    page = browser.new_page(viewport={'width':1200, 'height':870})
    page.on('pageerror', lambda error: errors.append(str(error)))
    page.set_default_timeout(10000)
    page.goto(base+'/index.html')
    page.locator('#status').wait_for(state='hidden')
    page.wait_for_function("document.querySelectorAll('#areas button').length===8")
    canvas = page.locator('canvas')
    def data():
        return canvas.evaluate('c=>c.toDataURL()')
    def fits():
        assert page.evaluate('document.documentElement.scrollWidth<=innerWidth')
        assert canvas.evaluate('c=>c.getBoundingClientRect().right<=innerWidth')
    def choose(selector):
        page.locator(selector).click()
        page.wait_for_timeout(100)
    fits()
    choose('#motion')
    first = data()
    page.keyboard.down('d')
    page.wait_for_timeout(400)
    page.keyboard.up('d')
    assert data()!=first
    choose('[data-cmd="2"]')
    assert canvas.get_attribute('width')=='240'
    choose('[data-cmd="3"]')
    chart=data()
    page.keyboard.press('m')
    page.wait_for_timeout(150)
    assert chart!=data()
    choose('[data-cmd="2"]')
    for i in range(8):
        choose('#areas button:nth-child('+str(i+1)+')')
        assert page.locator('#areas [aria-current="true"]').inner_text().find(page.locator('h1').inner_text())>=0
        page.wait_for_timeout(120)
    page.reload()
    page.wait_for_function("document.querySelector('h1').textContent==='The Convergence'")
    choose('#motion')
    views=set()
    for mode in range(3):
        choose('[data-style="'+str(mode)+'"]')
        views.add(data())
    assert len(views)==3
    page.locator('#seed').fill('77')
    choose('#seedForm button')
    assert page.locator('h1').inner_text()=='Resonance Hall'
    choose('#motion')
    for width in (320,390,820,1200):
        page.set_viewport_size({'width':width,'height':880})
        page.wait_for_timeout(170)
        fits()
    before=data()
    rect=canvas.bounding_box()
    x,y=rect['x']+.5*rect['width'],rect['y']+.5*rect['height']
    page.mouse.move(x,y)
    page.mouse.down()
    page.mouse.move(x+100,y,steps=6)
    page.wait_for_timeout(300)
    page.mouse.up()
    page.wait_for_timeout(150)
    assert before!=data()
    choose('a[href="concept.html"]')
    assert page.url.endswith('concept.html')
    combinations=set()
    for mode in range(3):
        page.locator('[data-mode="'+str(mode)+'"]').click()
        for v in range(3):
            page.locator('#hall-view').select_option(index=v)
            for art in range(4):
                page.locator('#hall-art').select_option(index=art)
                combinations.add(canvas.get_attribute('aria-label'))
    assert len(combinations)==36
    page.set_viewport_size({'width':320,'height':780})
    fits()
    page.locator('a[href="index.html"]').first.click()
    page.locator('#status').wait_for(state='hidden')
    assert not errors, errors
    print('PASS: eight areas, save/reload, seed, three styles, rotation, map, keyboard, pointer, responsive layout, 36 concept selections and return')
    browser.close()
