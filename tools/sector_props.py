"""Pack scenery and access cards from a local map archive."""
from io import BytesIO
import struct

from PIL import Image

# Only scenery and access tokens. No actor, sound or music lumps.
SPRITES = {
    5: 'BKEY', 6: 'YKEY', 13: 'RKEY', 38: 'RSKU', 39: 'YSKU', 40: 'BSKU',
    30: 'COL1', 31: 'COL2', 32: 'COL3', 33: 'COL4', 34: 'CAND', 35: 'CBRA',
    36: 'COL5', 37: 'COL6', 41: 'CEYE', 42: 'FSKU', 43: 'TRE1',
    44: 'TBLU', 45: 'TGRN', 46: 'TRED', 47: 'SMIT', 48: 'ELEC',
    54: 'TRE2', 55: 'SMBT', 56: 'SMGT', 57: 'SMRT', 70: 'FCAN',
    85: 'TLMP', 86: 'TLP2', 2028: 'COLU', 2035: 'BAR1',
}


def picture(wad, lump):
    data = wad[lump]
    w, h = struct.unpack_from('<HH', data)
    if not (1 <= w <= 512 and 1 <= h <= 512):
        raise ValueError(lump)
    art = Image.new('RGBA', (w, h))
    for col in range(w):
        off, = struct.unpack_from('<I', data, 8 + col*4)
        while data[off] != 255:
            start, count = data[off:off+2]
            for y, c in enumerate(data[off+3:off+3+count], start):
                if y < h:
                    art.putpixel((col, y), (*wad.palette[3*c:3*c+3], 255))
            off += count + 4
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
