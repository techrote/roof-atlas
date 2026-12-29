"""Board Salt Choir from a 009 save and operate irrigation with browser keys."""
import hashlib
import json
import os
from pathlib import Path
import sys

from playwright.sync_api import sync_playwright
from tideworks_browser import CLOCK, legacy_checkpoint


def walkthrough(page, url):
    def witness(name):
        if folder := os.getenv('CHOIR_WITNESS'):
            target = Path(folder)
            target.mkdir(parents=True, exist_ok=True)
            page.screenshot(path=str(target / f'{name}.png'), animations='disabled')

    def ticks(n=12):
        page.evaluate('n => advanceTicks(n)', n)

    def ready():
        page.wait_for_function("document.querySelector('#status').hidden", polling=25)
        ticks()

    def text(selector):
        return page.locator(selector).text_content()

    def picture():
        ticks()
        png = page.locator('canvas').evaluate('c => c.toDataURL()')
        return hashlib.sha256(png.encode()).digest()

    def saves():
        return page.evaluate("Object.fromEntries(Object.entries(localStorage)"
                             ".filter(([k]) => k.startsWith('roof-atlas.')))")

    def walk(key, cells):
        page.keyboard.down(key)
        ticks(round(cells * 60 / 2.1))
        page.keyboard.up(key)
        if key == 'w':
            ticks(18)  # coast to rest after forward input

    def expedition():
        assert text('#title') == 'Neon Metropolis' and text('#score') == '1 / 8 moons'
        assert page.locator('#seed').input_value() == '93'
        assert page.locator('#lights').is_hidden()

    page.goto(url)
    ready()
    expedition()
    original = saves()
    for edition in ('009', '010'):
        assert original[f'roof-atlas.{edition}.last'] == '93'
        assert bytes(json.loads(original[f'roof-atlas.{edition}.93'])) == legacy_checkpoint()
    ship = 'roof-atlas.010.93.ship'
    assert ship not in original
    page.locator('#motion').click()
    checkpoint = picture()
    witness("01-checkpoint")
    walk('e', 1)
    held = picture()
    assert held != checkpoint
    page.get_by_role('button', name='Board Salt Choir').click()
    assert text('#title') == 'Grow Ladder' and 'Deck 2' in text('#areaNo')
    assert page.locator('#watches .done').count() == 0

    # Compare the same frozen camera after the arrival banner has cleared.
    ticks(180)
    fx = page.locator('#fx')
    assert fx.input_value() == 'Auto'
    fx.select_option(label='Full')
    lit = picture()
    fx.select_option(label='Off')
    assert picture() != lit
    fx.select_option(label='Full')
    assert picture() == lit
    page.locator('#lights summary').click()
    growth = page.get_by_label('Flowers and spillway detail')
    assert growth.is_checked()
    growth.uncheck()
    assert picture() != lit
    growth.check()
    assert picture() == lit
    pollen = page.get_by_label('Worklight and pollen')
    pollen.uncheck()
    assert picture() != lit
    pollen.check()
    assert picture() == lit
    mist = page.get_by_label('Mist and cascades')
    mist.uncheck()
    assert picture() != lit
    mist.check()
    assert picture() == lit
    # The in-world FX hold and the two page switches share one mask.
    # Changing another light must not silently restore hidden flowers.
    menu = page.get_by_role('button', name='Menu', exact=True)
    menu.click()
    assert menu.get_attribute('aria-pressed') == 'true'
    ticks()
    box = page.locator('canvas').bounding_box()
    page.mouse.move(box['x'] + box['width'] * .75, box['y'] + box['height'] * .94)
    page.mouse.down()
    ticks(42)
    page.mouse.up()
    ticks()
    assert not growth.is_checked() and not pollen.is_checked()
    assert fx.input_value() == 'Full'
    menu.click()
    assert menu.get_attribute('aria-pressed') == 'false'
    mist.uncheck()
    mist.check()
    assert picture() != lit
    growth.check()
    pollen.check()
    assert picture() == lit
    for width in (320, 820, 1200):
        page.set_viewport_size({'width': width, 'height': 900})
        page.wait_for_function("""() => {
          const c = document.querySelector('canvas'), r = c.getBoundingClientRect();
          const s = c.parentElement;
          const fit = Math.min(s.clientWidth / c.width, s.clientHeight / c.height);
          return document.documentElement.scrollWidth <= innerWidth &&
            r.left >= 0 && r.right <= innerWidth && r.width === Math.floor(fit * c.width);
        }""", polling=25)
        assert picture() == lit

    # Cross west before the torn grille, then ride down. The lift turns
    # east on arrival, so Q follows the grating north to the root valve.
    page.locator('canvas').focus()
    walk('w', 7)
    walk('q', 9)
    walk('w', 1)
    assert 'Freight lift' in text('#prompt'), text('#prompt')
    page.keyboard.press('Space')
    assert 'reverse' in text('#prompt')
    ticks(156)
    assert 'Deck 1' in text('#areaNo') and text('#deck') == 'Facing E'
    walk('q', 11)
    walk('w', 9)
    walk('q', 3)
    assert 'Prime irrigation' in text('#prompt'), text('#prompt')
    assert saves() == original
    witness("02-valve")
    page.keyboard.press('Space')
    ticks()
    expected = {**original, ship: '1'}
    assert text('#watches .done') == 'Orchard shutters · Open' and saves() == expected
    witness('03-irrigation')
    page.get_by_role('button', name='Leave Salt Choir').click()
    expedition()
    assert picture() == held and saves() == expected

    # Exercise same-document hash navigation and a cold deep link.
    # Both board at the entrance with the orchard already running.
    page.goto(url + '#salt-choir')
    page.wait_for_function("document.querySelector('#title').textContent === 'Grow Ladder'",
                           polling=25)
    assert 'Deck 2' in text('#areaNo') and text('#watches .done') == 'Orchard shutters · Open'
    page.reload()
    ready()
    assert text('#title') == 'Grow Ladder' and 'Deck 2' in text('#areaNo')
    assert text('#watches .done') == 'Orchard shutters · Open'
    witness('04-reopened')
    page.locator('#city').click()
    assert '#' not in page.url
    page.reload()
    ready()
    expedition()
    page.locator('#motion').click()
    assert picture() == checkpoint and saves() == expected
    witness('05-return')


def main():
    base = (sys.argv[1].rstrip('/') if len(sys.argv) > 1 else
            (Path(__file__).resolve().parents[1] / 'dist/web').as_uri())
    errors = []
    with sync_playwright() as pw:
        browser = pw.chromium.launch(channel=os.getenv('CHROME_CHANNEL') or None)
        page = browser.new_page(viewport={'width': 1200, 'height': 900})
        page.set_default_timeout(10000)
        page.on('pageerror', lambda error: errors.append(str(error)))
        page.add_init_script(CLOCK)
        # Never reseed on reload. The test must detect accidental save deletion.
        page.add_init_script("""
          if (!sessionStorage.seeded) {
            localStorage.setItem('roof-atlas.009.93', JSON.stringify(%s));
            localStorage.setItem('roof-atlas.009.last', '93');
            sessionStorage.seeded = 'true';
          }
        """ % json.dumps(list(legacy_checkpoint())))
        walkthrough(page, base if base.endswith('.html') else base + '/index.html')
        assert not errors, errors
        browser.close()
    print('PASS: 009 import, ship FX, resize, irrigation, held walk, deep link and separate saves')


if __name__ == '__main__':
    main()
