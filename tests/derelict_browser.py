"""Keyboard boarding, drive, hull walk and expedition preservation on the built HTML."""
import os
from pathlib import Path
import sys
from playwright.sync_api import sync_playwright
from tideworks_browser import CLOCK


def walk(page, url):
    def ready():
        page.wait_for_function("document.querySelector('#status').hidden", polling=25)
        tick(12)

    def tick(count):
        page.evaluate('n => advanceTicks(n)', count)

    def text(element):
        return page.locator('#' + element).inner_text()

    def saves():
        return page.evaluate("Object.fromEntries(Object.entries(localStorage)"
                             ".filter(([k]) => k.startsWith('roof-atlas.')))")

    def move(path):
        for leg in path.split():
            key, distance = leg[0], float(leg[1:])
            page.keyboard.down(key)
            tick(round(distance * 60 / 2.1))
            page.keyboard.up(key)
            if key in 'ws':
                tick(18)

    def use(tag):
        assert tag in text('prompt'), (tag, text('areaNo'), text('prompt'))
        page.keyboard.press('Space')
        tick(156 if tag == 'Lift' else 15)

    page.goto(url)
    ready()
    original = text('title')
    saved = saves()
    page.click('#derelict')
    tick(120)
    assert text('title') == 'Last Watch'
    # Starboard bypass. The east lift faces west at both stops.
    move('w16.5 e11 w10 q3')
    use('Lift')
    move('w5 e5 w3 e2')
    use('Wake')
    move('q2 s3 q5 s5')
    use('Lift')
    move('s2 e15')
    use('Lift')
    move('e2 s4 e5')
    use('Begin spacewalk')
    assert text('title') == 'Last Watch / EVA'
    # Walk up the spar. The aerial lift faces east after the ride.
    move('w9 q13 w10')
    use('Lift')
    assert 'array' in text('areaNo').lower()
    use('Lift')
    move('e10 w13 e11')
    use('Repressurise')
    assert text('title') == 'Last Watch'
    move('w3.5 e4 s2 e10 s3')
    use('Disembark')
    assert text('title') == original and saves() == saved
    page.goto(url + '#derelict')
    ready()
    assert text('title') == 'Last Watch'
    page.reload()
    ready()
    assert 'emergency power' in text('areaNo').lower()
    page.set_viewport_size({'width': 390, 'height': 760})
    tick(12)
    assert page.evaluate('document.documentElement.scrollWidth <= innerWidth')
    page.click('#city')
    tick(12)
    assert text('title') == original and saves() == saved

    for place, name, hint in [('monsoon', 'Monsoon Crown', 'winch'),
                              ('mangrove', 'Night Mangrove', 'beacon'),
                              ('heliograph', 'Heliograph', 'gold line')]:
        page.click('#' + place)
        tick(24)
        assert text('title') == name and hint in text('prompt')
        assert page.url.endswith('#' + place)
        move('w2')
        assert '0 overflows' in text('sceneStats')
        page.reload()
        ready()
        assert text('title') == name and hint in text('prompt')
        assert page.evaluate('document.documentElement.scrollWidth <= innerWidth')
        page.click('#city')
        tick(12)
        assert text('title') == original and saves() == saved and '#' not in page.url


if __name__ == '__main__':
    address = sys.argv[1] if len(sys.argv) > 1 else (Path(__file__).resolve().parents[1] / 'dist/web/index.html').as_uri()
    errors = []
    with sync_playwright() as pw:
        browser = pw.chromium.launch(channel=os.getenv('CHROME_CHANNEL') or None)
        tab = browser.new_page(viewport={'width': 1200, 'height': 900})
        tab.on('pageerror', lambda error: errors.append(str(error)))
        tab.add_init_script(CLOCK)
        walk(tab, address)
        assert not errors, errors
        browser.close()
    print('Last Watch drive, EVA, array, re-entry, fresh boarding and three field visits passed')
