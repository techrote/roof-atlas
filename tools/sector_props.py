"""Pack local scenery, pickups and access cards for the browser or CYD.

The optional CLI writes an independent sector_sprites.h beside sector_data.h.
Only mapped sprite patches are read. The generated sheet, art and coordinates
belong to the local import, never to the distributed source tree.
"""
import argparse
from io import BytesIO
import json
import math
from pathlib import Path
import struct

from PIL import Image

KEYS = {5, 6, 13, 38, 39, 40}
PICKUPS = {
    8: 'BPAK', 17: 'CELP', 82: 'SGN2', 83: 'MEGA',
    2001: 'SHOT', 2002: 'MGUN', 2003: 'LAUN', 2004: 'PLAS', 2005: 'CSAW',
    2006: 'BFUG', 2007: 'CLIP', 2008: 'SHEL', 2010: 'ROCK', 2011: 'STIM',
    2012: 'MEDI', 2013: 'SOUL', 2014: 'BON1', 2015: 'BON2', 2018: 'ARM1',
    2019: 'ARM2', 2022: 'PINV', 2023: 'PSTR', 2024: 'PINS', 2025: 'SUIT',
    2026: 'PMAP', 2045: 'PVIS', 2046: 'BROK', 2047: 'CELL', 2048: 'AMMO',
    2049: 'SBOX',
}
LIT = KEYS | {34, 35, 41, 42, 44, 45, 46, 55, 56, 57, 70, 85, 86, 2028,
              83, 2013, 2022, 2024, 2045}
SPRITES = {
    5: 'BKEY', 6: 'YKEY', 13: 'RKEY', 38: 'RSKU', 39: 'YSKU', 40: 'BSKU',
    30: 'COL1', 31: 'COL2', 32: 'COL3', 33: 'COL4', 34: 'CAND', 35: 'CBRA',
    36: 'COL5', 37: 'COL6', 41: 'CEYE', 42: 'FSKU', 43: 'TRE1',
    44: 'TBLU', 45: 'TGRN', 46: 'TRED', 47: 'SMIT', 48: 'ELEC',
    54: 'TRE2', 55: 'SMBT', 56: 'SMGT', 57: 'SMRT', 70: 'FCAN',
    85: 'TLMP', 86: 'TLP2', 2028: 'COLU', 2035: 'BAR1',
    **PICKUPS,
}


def patch(wad, lump):
    """Decode the column posts, preserving palette index zero and holes."""
    data = wad[lump]
    w, h, left, top = struct.unpack_from('<HHhh', data)
    if not (1 <= w <= 512 and 1 <= h <= 512):
        raise ValueError(lump)
    pixels = [None] * (w*h)
    for col in range(w):
        off, = struct.unpack_from('<I', data, 8 + col*4)
        while data[off] != 255:
            start, count = data[off:off+2]
            if off + count + 4 > len(data):
                raise ValueError(f'Truncated sprite {lump}')
            for y, c in enumerate(data[off+3:off+3+count], start):
                if y < h:
                    pixels[col*h+y] = c
            off += count + 4
    return w, h, left, top, pixels


def picture(wad, lump):
    w, h, _, _, pixels = patch(wad, lump)
    art = Image.new('RGBA', (w, h))
    for i, c in enumerate(pixels):
        if c is not None:
            art.putpixel(divmod(i, h), (*wad.palette[3*c:3*c+3], 255))
    return art


def atlas(wad):
    sheet = Image.new('RGBA', (1024, 1024))
    frames = {}
    x, y, row = 1, 1, 0
    for number, prefix in SPRITES.items():
        for frame in 'ABCD':
            lump = prefix + frame + '0'
            if lump not in wad.index:
                break
            img = picture(wad, lump)
            if x+img.width+2 >= sheet.width:
                x, y, row = 1, y+row+2, 0
            if y+img.height >= sheet.height:
                raise ValueError('Sprite sheet overflow')
            sheet.paste(img, (x, y))
            frames.setdefault(number, []).append([x, y, img.width, img.height])
            x += img.width+2
            row = max(row, img.height)
    if not all(k in frames for k in (5, 6, 13, 38, 39, 40)):
        raise ValueError('Missing key sprites')
    out = BytesIO()
    sheet.save(out, 'PNG')
    return frames, out.getvalue()


def dress(model):
    """Optional visual landmarks. No actor slots or collision are changed.

    Work relative to the landing, locks and transfer pad. Reject anything
    outside the triangulated floor, under a low lintel or on an item.
    """
    if model.get('name') != 'MAP02':
        return []
    extras = []
    occupied = [(t[0], t[1]) for t in model['things']
                if t[3] in SPRITES and t[4] & 2 and not t[4] & 16]

    def place(x, y, kind, height):
        x, y = round(x), round(y)
        if any(math.hypot(x-u, y-v) < 30 for u, v in occupied):
            return
        for i, sec in enumerate(model['sectors']):
            if sec['ceil']-sec['floor'] < height:
                continue
            for a, b, c, d, e, f in sec['tris']:
                if ((c-a)*(y-b) >= (d-b)*(x-a) and (e-c)*(y-d) >= (f-d)*(x-c)
                        and (a-e)*(y-f) >= (b-f)*(x-e)):
                    extras.append([x, y, 0, kind, 7, i])
                    occupied.append((x, y))
                    return

    x, y, _, yaw = model['spawn']
    c, s = math.cos(yaw), math.sin(yaw)
    # Floodlights mark the deep channel. A second, lower pair picks out
    # the raised curb across it and leaves the central steps clear.
    for side in (-1, 1):
        for ahead, lateral, kind, height in ((160, 108, 85, 80), (252, 148, 2028, 48)):
            u = 44+side*lateral
            place(x+c*ahead+s*u, y+s*ahead-c*u, kind, height)
    for l in model['lines']:
        kind = l['special']
        if kind not in (32, 97, 114, 135):
            continue
        ax, ay = l['a']
        bx, by = l['b']
        span = math.hypot(bx-ax, by-ay)
        if not span:
            continue
        dx, dy = (bx-ax)/span, (by-ay)/span
        if kind == 135 and dy == 0 and dx < 0:
            # A single red flame beside each outer end of the grating.
            for x, sign in ((ax, 1), (bx, -1)):
                if not any(q['special'] == 135 and q['a'][1] == ay and
                           0 < sign*(q['a'][0]-x) < 40 for q in model['lines']):
                    place(x+sign*17, ay+28, 57, 72)
        elif kind == 32 and span >= 100:
            place(ax+dx*16+dy*20, ay+dy*16-dx*20, 55, 72)
        elif kind == 97:
            for t in (0, 1):
                place(ax+(bx-ax)*t+dy*16, ay+(by-ay)*t-dx*16, 34, 15)
        elif kind == 114 and dx < 0 and span == 64:
            for u in (-22, span+22):
                place(ax+dx*u+dy*22, ay+dy*u-dx*22, 2028, 48)
    return extras


def pack(wad, model, out, dressed=False):
    """Native-size, column-major frames with one shared RGB565 palette."""
    extras = dress(model) if dressed else []
    frames, tiles, props, texels = {}, [], [], bytearray()
    colors = {}
    for x, y, _, kind, flags, sector in model['things'] + extras:
        if kind not in SPRITES or not flags & 2 or flags & 16:
            continue
        if not 0 <= sector < len(model['sectors']):
            raise ValueError('Invalid object sector')
        if kind not in frames:
            first = len(tiles)
            for letter in 'ABCD':
                lump = SPRITES[kind]+letter+'0'
                if lump not in wad.index:
                    break
                w, h, left, top, pixels = patch(wad, lump)
                tiles.append([len(texels), w, h, left, top])
                for index in pixels:
                    if index is None:
                        texels.append(0)
                        continue
                    r, g, b = wad.palette[3*index:3*index+3]
                    rgb = (r >> 3) << 11 | (g >> 2) << 5 | b >> 3
                    texels.append(colors.setdefault(rgb, len(colors)+1))
            if len(tiles) == first:
                raise ValueError(f'Missing sprite {SPRITES[kind]}')
            frames[kind] = (first, len(tiles)-first)
        flags = ((1 if kind in KEYS else 0) | (2 if kind in PICKUPS else 0) |
                 (4 if kind == 2035 else 0) | (8 if kind in LIT else 0))
        props.append([x, y, sector, kind, *frames[kind], flags])

    if len(tiles) > 255 or not props:
        raise ValueError('Expected 1 to 255 sprite frames')
    size = 12*(len(props)+len(tiles)) + 512 + len(texels)
    if size > 80*1024:
        raise ValueError(f'Packed object art exceeds budget: {size}')

    def rows(entries):
        return ',\n'.join('{' + ','.join(map(str, e)) + '}' for e in entries)

    code = f"""#pragma once
#include <cstdint>
namespace atlas::sector {{
inline constexpr int SpriteMap={int(model['name'][-2:])}, PropCount={len(props)}, SpriteCount={len(tiles)};
struct Prop {{ int16_t x,y,sector,type; uint8_t first,count,flags; }};
struct Sprite {{ uint32_t offset; int16_t w,h,left,top; }};
inline constexpr Prop props[]={{
{rows(props)}
}};
inline constexpr Sprite sprites[]={{
{rows(tiles)}
}};
inline constexpr uint16_t spritePalette[256]={{0,{','.join(map(str, colors))}}};
inline constexpr uint8_t spritePixels[]={{
"""
    code += ',\n'.join(','.join(map(str, texels[i:i+40])) for i in range(0, len(texels), 40))
    code += '\n};\n}\n'
    out.mkdir(exist_ok=True, parents=True)
    temp = out / 'sector_sprites.h.tmp'
    temp.write_text(code, encoding='ascii', newline='\n')
    temp.replace(out / 'sector_sprites.h')
    print(model['name'], f'{len(props)} props incl. {len(extras)} optional lights, '
          f'{len(tiles)} frames, {len(colors)} colors, {size} bytes')


if __name__ == '__main__':
    from import_sector import Wad

    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--wad', type=Path, required=True)
    cli.add_argument('--dir', type=Path, default=Path('build/map41'))
    cli.add_argument('--campaign', type=Path, default=Path('build/campaign'))
    cli.add_argument('--level', choices=('MAP01', 'MAP02'), default='MAP02')
    cli.add_argument('--dress', action='store_true', help='Add optional visual landmarks')
    args = cli.parse_args()
    model = json.loads((args.campaign / f'{args.level}.json').read_bytes())
    if model['name'] != args.level:
        cli.error('Campaign level mismatch')
    pack(Wad(args.wad), model, args.dir, args.dress)
