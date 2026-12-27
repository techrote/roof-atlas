"""Draw or verify the README material chart from the compiled four-bit tiles."""
import argparse
import re
import string

from PIL import Image, ImageDraw

from texture_pack import RESERVED, ROOT, SLOTS, SOURCE, compile_tiles, parse


OUTPUT = ROOT / 'docs/finishes/tiles.png'
COLUMNS = [key for key in SLOTS if key not in RESERVED]
BG, PAPER, MINT, GOLD = '#0c1014', '#f2f1e7', '#90ecce', '#fbc577'
MUTED, RULE = '#a2b1b6', '#2e393d'


def swatch(tile, material):
    """Match swatch(slot, 0) in web/bridge.cpp, with world +Y at the top."""
    rgb = bytes.fromhex(material['color'][1:])
    colors = []
    for level in range(16):
        brightness = 96 + (level - 8) * material['contrast']
        colors.append(tuple(min(255, (c * brightness + 64) // 128) for c in rgb))
    pixels = []
    for y in reversed(range(32)):
        for value in tile[16*y:16*y+16]:
            pixels.extend((colors[value & 15], colors[value >> 4]))
    image = Image.new('RGB', (32, 32))
    image.putdata(pixels)
    return image


def hud_font():
    """Use the game's 5 by 7 bitmap, independent of installed fonts."""
    source = (ROOT / 'src/app.cpp').read_text(encoding='utf-8')
    block = re.search(r'font\[\]\[5\]\s*=\s*\{([^;]+)\};', source)
    if not block:
        raise ValueError('expected HUD font in src/app.cpp')
    glyphs = re.findall(r'\{([^{}]+)\}', block[1])
    letters = string.ascii_uppercase + string.digits + '-/.: '
    if len(glyphs) != len(letters):
        raise ValueError('unexpected HUD font layout')
    return {key: tuple(map(int, glyph.split(','))) for key, glyph in zip(letters, glyphs)}


def chart(doc):
    tiles, _ = compile_tiles(doc)
    packs = doc['packs']
    pad, grid, stride, first, row = 24, 192, 72, 112, 100
    width = grid + stride * len(COLUMNS) - 8 + pad
    image = Image.new('RGB', (width, first + row * len(packs)), BG)
    draw = ImageDraw.Draw(image)
    font = hud_font()

    def label(x, y, text, color, scale=2, center=False):
        # Taller stems at caption size, keeping the crossbars one pixel deep.
        rows = (0, 1, 3, 4, 5, 6, 8, 9) if scale == 1 else range(0, 8*scale, scale)
        pitch = 7 if scale == 1 else 6 * scale
        if center:
            x -= (len(text) * pitch - 2) // 2
        for ch in text.upper():
            for i, column in enumerate(font[ch]):
                for j in range(7):
                    if column & (1 << j):
                        a = x + i * scale
                        draw.rectangle((a, y + rows[j], a + scale - 1, y + rows[j+1] - 1), fill=color)
            x += pitch

    # The three arches and colour accents follow the browser masthead.
    for i in range(3):
        a, b = pad + 6*i, pad + 34 - 6*i
        top, shoulder = 19 + i*7, 30 + i*3
        draw.line([(a, 47), (a, shoulder), (pad + 17, top), (b, shoulder), (b, 47)], MINT, 2)
    draw.line((pad, 47, pad + 34, 47), GOLD, 2)
    label(76, 23, 'Roof Atlas', PAPER, 3)
    label(278, 28, 'Material studies', MINT)
    facts = f'{len(tiles)} patterns   /   32 x 32 px   /   2 x 2 repeats'
    label(width - pad - len(facts)*7, 29, facts, MUTED, 1)
    draw.line((pad, 66, width - pad - 1, 66), RULE)
    label(pad, 84, 'Pack', MUTED)
    for i, name in enumerate(COLUMNS):
        label(grid + stride*i + 32, 84, name, MUTED, center=True)

    for index, pack in enumerate(packs):
        y = first + row * index
        materials = pack['materials']
        if index:
            draw.line((pad, y - 11, width - pad - 1, y - 11), RULE)
        name = pack['name']
        label(pad, y + 18, name, PAPER, 2 if len(name) <= 13 else 1)
        label(pad, y + 45, f'Pack {index + 2}', GOLD, 1)
        for i, key in enumerate(COLUMNS):
            x = grid + stride * i
            item = materials[key]
            motif = item['pattern']
            # Small chips show the unshaded base colours in material order.
            chip = pad + 67 + i * 10
            draw.rectangle((chip, y + 46, chip + 7, y + 53), fill=item['color'])
            tile = swatch(tiles[motif], item)
            for dy in (0, 32):
                for dx in (0, 32):
                    image.paste(tile, (x + dx, y + dy))
            label(x + 32, y + 71, motif, PAPER, 1, center=True)
    return image


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true', help='compare decoded pixels without writing')
    args = parser.parse_args()
    try:
        expected = chart(parse(SOURCE.read_text(encoding='utf-8')))
        if args.check:
            with Image.open(OUTPUT) as saved:
                if (saved.format != 'PNG' or saved.mode != 'RGB' or saved.size != expected.size
                        or saved.tobytes() != expected.tobytes()):
                    parser.error('stale chart, run python tools/material_chart.py')
        else:
            OUTPUT.parent.mkdir(parents=True, exist_ok=True)
            expected.save(OUTPUT, optimize=True)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    print(f'{OUTPUT.relative_to(ROOT).as_posix()}  {expected.width} x {expected.height}')


if __name__ == '__main__':
    main()
