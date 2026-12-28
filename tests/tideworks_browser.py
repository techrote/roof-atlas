"""Play the Tideworks route in dist/web or a deployed copy. Uses real browser keys."""
import hashlib
import json
import os
from pathlib import Path
import struct
import sys
import zlib

from playwright.sync_api import sync_playwright


def legacy_checkpoint():
    # 008, Neon Metropolis, with Resonance Hall's moon already awake.
    data = bytearray(128)
    struct.pack_into('<4sBBBBI', data, 0, b'RAT7', 1, 2, 5, 0, 93)
    data[12], data[20] = 1, 3
    struct.pack_into('<5f', data, 28, 16.5, 1, 12.5, 0, .3)
    struct.pack_into('<I', data, 124, zlib.crc32(data[:124]))
    return data


# Drive the application's own animation callbacks. The first idle frame
# saturates its 200 ms cap. Thereafter deliver at most twelve 60 Hz steps
# per frame, rounding partial frames up to the next whole microsecond.
CLOCK = """
(() => {
  let frames = [], time;
  window.requestAnimationFrame = fn => frames.push(fn);
  window.advanceTicks = ticks => {
    if (time === undefined) time = performance.now() + 500;
    while (ticks > 0) {
      const n = Math.min(ticks, 12);
      time += Math.ceil(n * 1000000 / 60) / 1000;
      if (!frames.length) throw Error('Missing animation frame');
      for (const fn of frames.splice(0)) fn(time);
      ticks -= n;
    }
  };
})();
"""


def walkthrough(page):
    def ticks(n):
        page.evaluate('n => advanceTicks(n)', n)

    def text(selector):
        return page.locator(selector).text_content()

    def picture():
        png = page.locator('canvas').evaluate('c => c.toDataURL()')
        return hashlib.sha256(png.encode()).digest()

    def saves():
        return page.evaluate("Object.fromEntries(Object.entries(localStorage)"
                             ".filter(([k]) => k.startsWith('roof-atlas.')))")

    def walk(key, cells):
        # A 2.1 cells/s drive takes 18 ticks to accelerate and the same
        # time to coast to rest. Side steps stop immediately.
        page.keyboard.down(key)
        ticks(round(cells * 60 / 2.1))
        page.keyboard.up(key)
        if key in ('w', 's'):
            ticks(18)

    def ride(destination):
        assert 'Freight lift' in text('#prompt'), text('#prompt')
        page.keyboard.press('Space')
        assert 'reverse' in text('#prompt')
        ticks(156)
        assert destination in text('#areaNo'), text('#areaNo')
        assert 'Freight lift' in text('#prompt')

    def expedition():
        page.wait_for_function("document.querySelector('#status').hidden", polling=25)
        ticks(12)
        assert text('#title') == 'Neon Metropolis'
        assert text('#score') == '1 / 8 moons'
        assert page.locator('#seed').input_value() == '93'

    expedition()
    original = saves()
    for edition in ('008', '009'):
        assert bytes(json.loads(original[f'roof-atlas.{edition}.93'])) == legacy_checkpoint()
    page.locator('#motion').click()
    ticks(12)
    checkpoint = picture()
    walk('e', 1)
    held = picture()
    assert held != checkpoint
    page.locator('#city').click()
    ticks(12)
    assert text('#title') == 'Tideworks' and text('#finish') == 'Floodline'
    assert 'Pumps offline' in text('#district')

    # North under the arch, west into the concourse and up to the viaduct.
    # Freight lifts reorient the player toward the centre of the district.
    walk('w', 19)
    walk('q', 9)
    walk('w', 1)
    ride('Freight viaduct')
    walk('e', 1)
    walk('w', 10)
    assert '1 / 3 freight logs' in text('#district')
    walk('s', 10)
    walk('q', 1)
    ride('Flood street')

    # Face east, return along the street to the western service lift,
    # then follow the turns around the closed bulkhead to the pumps.
    walk('e', 1)
    walk('w', 9)
    walk('e', 10)
    walk('s', 9)
    ride('Buried works')
    walk('q', 8)
    walk('w', 10)
    walk('q', 4)
    walk('w', 4)
    walk('q', 4)
    walk('s', 4)
    assert 'Flood pumps' in text('#prompt'), text('#prompt')
    page.keyboard.press('Space')
    ticks(12)
    assert 'Pumps running' in text('#district')
    assert saves() == original

    # The straight line east passes through the newly opened bulkhead.
    # Ride back to street level and leave through the actual south gate.
    walk('w', 9)
    walk('q', 7)
    ride('Flood street')
    walk('w', 10)
    walk('q', 34)
    assert 'South gate' in text('#prompt'), text('#prompt')
    page.keyboard.press('Space')
    ticks(12)
    assert text('#title') == 'Neon Metropolis'
    assert picture() == held and saves() == original
    page.reload()
    expedition()
    assert picture() == checkpoint and saves() == original


def main():
    base = (sys.argv[1].rstrip('/') if len(sys.argv) > 1 else
            (Path(__file__).resolve().parents[1] / 'dist/web').as_uri())
    url = base if base.endswith('.html') else base + '/index.html'
    errors = []
    with sync_playwright() as pw:
        browser = pw.chromium.launch(channel=os.getenv('CHROME_CHANNEL') or None)
        page = browser.new_page(viewport={'width': 1200, 'height': 900})
        page.on('pageerror', lambda error: errors.append(str(error)))
        page.add_init_script(CLOCK)
        page.add_init_script("""
          if (!localStorage.getItem('roof-atlas.008.93')) {
            localStorage.setItem('roof-atlas.008.93', JSON.stringify(%s));
            localStorage.setItem('roof-atlas.008.last', '93');
          }
        """ % json.dumps(list(legacy_checkpoint())))
        page.goto(url)
        walkthrough(page)
        assert not errors, errors
        browser.close()
    print('PASS: 008 import, viaduct log, pumps, bulkhead shortcut, south gate, held view and save reload')


if __name__ == '__main__':
    main()
