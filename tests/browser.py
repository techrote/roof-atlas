"""Playwright smoke tests. Run after building dist/web or pass a public directory URL."""
import os
import sys
import json
import struct
import zlib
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
        # The command changes DOM labels synchronously. The renderer submits
        # the resulting pixels on its next animation frame.
        return canvas.evaluate('''c=>new Promise(resolve=>requestAnimationFrame(
            ()=>requestAnimationFrame(()=>resolve(c.toDataURL()))))''')
    def fits():
        # The canvas is sized by ResizeObserver. After a viewport change
        # wait for a layout and a paint before inspecting the new bounds.
        page.evaluate('() => new Promise(done => requestAnimationFrame(() => requestAnimationFrame(() => done(true))))')
        assert page.evaluate('document.documentElement.scrollWidth<=innerWidth')
        bounds=canvas.evaluate('c=>{const r=c.getBoundingClientRect();return [r.left,r.right,innerWidth]}')
        assert 0<=bounds[0]<bounds[1]<=bounds[2],bounds
    def choose(selector):
        page.locator(selector).click()
        page.wait_for_timeout(100)
    fits()
    choose('#motion')
    first = data()
    # At one fixed pose the active pack should change pixels without a reload.
    pack=page.locator('#pack')
    names=pack.locator('option').all_text_contents()[2:]
    assert names and pack.input_value()=='By district'
    assert page.locator('#finish').text_content() in names
    choose('#inspect summary')
    assert page.locator('#swatches button').count()==9
    choose('#swatches button:nth-child(3)')
    assert page.locator('#tileName').text_content().startswith('Brass')
    images=set()
    for i in range(4):
        page.locator('#mip').select_option(index=i)
        images.add(page.locator('#repeat').evaluate('e=>e.style.backgroundImage'))
    assert len(images)==4
    for width in (320,820,1200):
        page.set_viewport_size({'width':width,'height':870})
        fits()
    choose('#inspect summary')
    for i,name in enumerate(names,2):
        pack.select_option(index=i)
        assert page.locator('#finish').text_content()==name
    last=data()
    page.keyboard.press('b')
    assert data()!=last and pack.input_value()=='Classic'
    choose('#trip')
    pack.select_option(index=1)
    choose('#trip')
    assert pack.input_value()=='Classic'
    page.keyboard.press('b')
    assert data()==last
    pack.select_option(index=1)
    assert data()==first
    choose('[data-style="1"]')
    assert pack.is_disabled() and page.locator('#inspect').is_hidden()
    choose('[data-style="2"]')
    assert data()==first
    def storage():
        return page.evaluate("Object.fromEntries(Object.entries(localStorage).filter(([key])=>key.startsWith('roof-atlas.')))")
    def tap(x,y):
        canvas.scroll_into_view_if_needed()
        r=canvas.bounding_box()
        page.mouse.click(r['x']+x*r['width'],r['y']+y*r['height'])
        page.wait_for_timeout(150)
    def journal():
        page.keyboard.press('j')
        page.wait_for_timeout(140)
        assert page.locator('[data-cmd="11"]').get_attribute('aria-pressed')=='true'
        assert 'Atlas opens' in page.locator('#prompt').inner_text()
        tap(.16,.91)
        assert 'Choose a district' in page.locator('#prompt').inner_text()
        tap(.73,.21)
        assert 'Atlas opens' in page.locator('#prompt').inner_text()
        page.keyboard.press('Escape')
        page.wait_for_timeout(140)
        assert page.locator('[data-cmd="11"]').get_attribute('aria-pressed')=='false'
    journal()
    assert data()==first
    saved=storage()
    choose('#city')
    assert page.locator('h1').inner_text()=='Tideworks'
    assert page.locator('#finish').text_content()=='Floodline'
    assert page.locator('#trip').is_disabled()
    city=data()
    assert city!=first
    page.keyboard.press('b')
    assert data()!=city
    page.keyboard.press('b')
    assert data()==city
    page.keyboard.press('j')
    assert data()!=city
    page.keyboard.press('Escape')
    choose('#city')
    assert data()==first and saved==storage()
    choose('#trip')
    assert page.locator('h1').inner_text()=='The Orrery'
    assert page.locator('#finish').text_content() in names
    pack.select_option(index=2)
    shots=set()
    for stage in (1,4,8):
        choose(f'[data-stage="{stage}"]')
        assert page.locator('#moons .on').count()==stage
        shots.add(data())
    assert len(shots)==3
    page.keyboard.press('Space')
    page.wait_for_function("document.querySelector('#score').textContent==='Orrery aligned'")
    assert data() not in shots
    choose('[data-cmd="2"]')
    journal()
    choose('#areas button:nth-child(5)')
    assert saved==storage()
    choose('#trip')
    assert saved==storage() and first==data() and canvas.get_attribute('width')=='320'
    assert pack.input_value()=='By district'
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
    # Import the prior edition's independently encoded RAT7 record only once.
    legacy=bytearray(128)
    struct.pack_into('<4sBBBBI',legacy,0,b'RAT7',1,0,1,0,93)
    legacy[12]=1
    legacy[20]=3
    struct.pack_into('<5f',legacy,28,16.5,1,12.5,0,.3)
    struct.pack_into('<I',legacy,124,zlib.crc32(legacy[:124]))
    previous=json.dumps(list(legacy))
    page.evaluate("s=>localStorage.setItem('roof-atlas.007.93',s)",previous)
    page.locator('#seed').fill('93')
    choose('#seedForm button')
    assert page.locator('#moons .on').count()==1
    choose('#areas button:nth-child(2)')
    assert storage()['roof-atlas.007.93']==previous
    page.reload()
    page.wait_for_function("document.querySelector('h1').textContent==='Undercroft'")
    saved=storage()
    page.goto(base+'/index.html#orrery')
    page.reload()
    page.wait_for_function("document.querySelector('h1').textContent==='The Orrery'")
    for width in (320,390,820,851,1200):
        page.set_viewport_size({'width':width,'height':880})
        page.wait_for_timeout(150)
        fits()
        assert page.locator('[data-stage]').evaluate_all(
            'buttons=>new Set(buttons.map(b=>b.offsetTop)).size===1')
    choose('[data-stage="9"]')
    assert page.locator('#score').text_content()=='Orrery aligned'
    choose('#trip')
    assert saved==storage() and page.locator('h1').inner_text()=='Undercroft' and '#' not in page.url
    # A fresh visitor can sample the roof without creating a save.
    guest=browser.new_page()
    guest.goto(base+'/index.html#orrery')
    guest.wait_for_function("document.querySelector('h1').textContent==='The Orrery'")
    guest.keyboard.press('Space')
    guest.wait_for_function("document.querySelector('#score').textContent==='Orrery aligned'")
    assert guest.evaluate('localStorage.length')==0
    guest.close()
    port=browser.new_page(viewport={'width':1200,'height':920})
    port.goto(base+'/index.html#tideworks')
    port.wait_for_function("document.querySelector('#title').textContent==='Tideworks' && parseInt(document.querySelector('#sceneStats').textContent)>2000")
    scene=port.locator('#sceneStats').text_content()
    assert scene.endswith('· 0 overflows') and port.evaluate('localStorage.length')==0
    assert 'Flood Street' in port.locator('#line [aria-current="true"]').text_content()
    print('Tideworks street in browser:',scene)
    for width in (320,390,820,1200):
        port.set_viewport_size({'width':width,'height':870})
        assert port.evaluate('document.documentElement.scrollWidth<=innerWidth')
    port.locator('#city').click()
    port.wait_for_function("document.querySelector('#title').textContent==='Resonance Hall'")
    assert '#' not in port.url
    port.close()
    # A normal campaign saved at the lectern must persist a touch action.
    roof=bytearray(128)
    struct.pack_into('<4sBBBBI',roof,0,b'RAT7',1,0,255,0,1)
    roof[12:20]=bytes([1,7,1,1,1,1,1,1])
    roof[20:28]=bytes([3]*8)
    struct.pack_into('<5f',roof,28,16.5,9,13.5,0,.21)
    struct.pack_into('<I',roof,124,zlib.crc32(roof[:124]))
    # file:// readers can have separate storage. Test the actual portable
    # reload directly, then test the preview as a second same-origin tab.
    def touch_checkpoint(url, shared=False):
        touch=browser.new_context(has_touch=True,viewport={'width':390,'height':844})
        if shared and base.startswith('file:'):
            # Cross-tab storage needs a common origin. Serve the actual offline
            # bytes to both tabs via Playwright, with no network or storage mock.
            touch.route('**/*',lambda route: route.fulfill(
                path=Path(__file__).resolve().parents[1]/'dist/web/index.html',
                content_type='text/html; charset=utf-8') if route.request.resource_type=='document'
                else route.abort())
        player=touch.new_page()
        # Only the player imports legacy data. Neither tab seeds a 010 record.
        player.add_init_script("""
            window.incoming010=localStorage.getItem('roof-atlas.010.1');
            if (!sessionStorage.getItem('seeded')) {
                localStorage.setItem('roof-atlas.008.1', JSON.stringify(%s));
                localStorage.setItem('roof-atlas.009.1', '{bad');
                sessionStorage.setItem('seeded','1');
            }
        """ % json.dumps(list(roof)))
        player.goto(url)
        player.wait_for_function("document.querySelector('#status').hidden",polling=50)
        assert player.locator('#score').text_content()=='8 / 8 moons', player.locator('#score').text_content()
        assert player.evaluate('window.incoming010') is None
        assert player.locator('#visit').is_hidden()
        player.locator('canvas').tap()
        player.wait_for_function("JSON.parse(localStorage.getItem('roof-atlas.010.1'))[48]===1")
        assert player.evaluate("JSON.parse(localStorage.getItem('roof-atlas.008.1'))")==list(roof)
        aligned=player.evaluate("JSON.parse(localStorage.getItem('roof-atlas.010.1'))")
        assert len(aligned)==128 and aligned[48]==1
        assert zlib.crc32(bytes(aligned[:124]))==int.from_bytes(bytes(aligned[124:]),'little')
        assert player.locator('#score').text_content()=='Orrery aligned'
        if shared:
            reader=touch.new_page()
            reader.goto(url+'#orrery')
            reader.wait_for_function("document.querySelector('#status').hidden",polling=50)
            reader.wait_for_function("s=>localStorage.getItem('roof-atlas.010.1')===s",
                                     arg=json.dumps(aligned,separators=(',',':')),polling=25)
            assert reader.evaluate("JSON.parse(localStorage.getItem('roof-atlas.008.1'))")==list(roof)
            player.bring_to_front()
        player.reload()
        # Startup restores the player and synchronously updates the display
        # before hiding the loading panel. Check both the data and the result.
        player.wait_for_function("document.querySelector('#status').hidden",polling=50)
        def verify_checkpoint(stage, record):
            assert record is not None, f'Missing checkpoint {stage}'
            assert len(record)==128, f'Checkpoint length {len(record)} {stage}'
            changed=[i for i in range(128) if record[i]!=aligned[i]]
            assert not changed, f'Changed checkpoint offsets {stage}: {changed}'
        verify_checkpoint('before engine startup', player.evaluate("JSON.parse(window.incoming010)"))
        verify_checkpoint('after engine startup', player.evaluate("JSON.parse(localStorage.getItem('roof-atlas.010.1'))"))
        assert player.evaluate("JSON.parse(localStorage.getItem('roof-atlas.008.1'))")==list(roof)
        if shared:
            verify_checkpoint('in preview after reload', reader.evaluate("JSON.parse(localStorage.getItem('roof-atlas.010.1'))"))
        score=player.locator('#score').text_content()
        assert score=='Orrery aligned', score
        assert player.locator('h1').inner_text()=='The Orrery'
        touch.close()
    touch_checkpoint(base+'/index.html')
    if base.startswith('file:'):
        touch_checkpoint('https://roof-atlas.test/index.html', shared=True)
    else:
        touch_checkpoint(base+'/index.html', shared=True)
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
    print('PASS: pack comparison, four mips, eight areas, 007/008 imports, 010 save/reload, Orrery preview isolation, finale, journals, rotation, map, keyboard, pointer, layout, 36 concept selections and return')
    browser.close()
