"""Pack a private import_sector.py directory for the optional CYD column renderer.

Call with --dir build/map41. Requires Pillow and numpy. Generated output
contains user assets, keep it in the same private directory as map.json.
"""
import argparse
import json
import math
from pathlib import Path
import numpy as np
from PIL import Image


def inside(tri, x, y):
    a, b, c, d, e, f = tri
    return ((c-a)*(y-b) >= (d-b)*(x-a) and (e-c)*(y-d) >= (f-d)*(x-c)
            and (a-e)*(y-f) >= (b-f)*(x-e))


def braces(values):
    return '{' + ','.join(map(str, values)) + '}'


def geometry(data):
    sectors, lines = data['sectors'], data['lines']
    edges, walls, declarations = [], [], []
    x, y, z, yaw = data['spawn']
    spawn = next(i for i, s in enumerate(sectors) if any(inside(t, x, y) for t in s['tris']))
    size = 0

    def table(cls, name, rows, row_size):
        nonlocal size
        size += len(rows)*row_size
        declarations.append(f'inline constexpr {cls} {name}[]={{\n' + ',\n'.join(rows) + '\n};')

    rows = []
    for i, sec in enumerate(sectors):
        first = len(edges)
        for j, line in enumerate(lines):
            if line['front'] == line['back']:
                continue
            if line['front'] == i:
                edges.append(j)
            if line['back'] == i:
                edges.append(~j)
        f, c = sec['floor'], sec['ceil']
        rows.append(braces([f, c, c if sec['target'] is None else sec['target'],
                            f if sec['floorTarget'] is None else sec['floorTarget'],
                            sec['light'], sec['special'], sec['tag'], first, len(edges)-first,
                            sec['flat'], sec['top']]))
    table('Sector', 'sectors', rows, 20)
    table('int16_t', 'edges', list(map(str, edges)), 2)
    rows = []
    for i, line in enumerate(lines):
        first = len(walls)
        for w in data['walls']:
            if w['line'] != i:
                continue
            tex = w['tex']
            alt = w.get('alternate')
            walls.append(braces([w['sector'], tex, tex if alt is None else alt,
                                 ['middle','upper','lower'].index(w['part']),
                                 w['offset'][0], w['offset'][1]+w['ref'],
                                 w['follow'], w['floorFollow']]))
        length = math.dist(line['a'], line['b'])
        rows.append(braces([*line['a'], *line['b'], line['front'], line['back'], line['flags'],
                            line['special'], line['tag'], first, len(walls)-first, f'{length:.7f}f']))
    table('Wall', 'walls', walls, 10)
    table('Line', 'lines', rows, 28)
    assert len(lines) < 32768 and len(sectors) < 128 and len(data['materials']) < 256
    code = f"""#pragma once
#include <cstdint>
namespace atlas::sector {{
inline constexpr int SectorCount={len(sectors)}, LineCount={len(lines)}, WallCount={len(walls)};
inline constexpr float SpawnX={float(x)}f, SpawnY={float(y)}f, SpawnZ={float(z)}f, SpawnYaw={float(yaw)}f;
inline constexpr int SpawnSector={spawn}, Sky={data['sky']};
struct Line {{ int16_t x1,y1,x2,y2,front,back; uint16_t flags,special,tag,first,count; float length; }};
struct Sector {{ int16_t floor,ceil,target,floorTarget,light,special,tag; uint16_t first,count; uint8_t flat,top; }};
struct Wall {{ uint8_t sector,tex,alt,part; int16_t u,ref; int8_t follow,floorFollow; }};
""" + '\n'.join(declarations)
    return size, code


def texture(src, mat):
    # A fixed grazing light bakes the supplied normal and ORM detail before
    # reduction. The panel retains the surface response without needing a
    # fragment shader or three runtime texture reads per pixel.
    def read(k):
        with Image.open(src / mat[k]) as im:
            return im.convert('RGBA' if k == 'color' else 'RGB')
    base = read('color')
    def dimension(n):
        return 1 << max(2, min(7, round(math.log2(n))-1))
    width, height = dimension(mat['w']), dimension(mat['h'])
    normal, orm = read('normal'), read('orm')
    size = normal.size
    colors = np.asarray(base.resize(size, Image.Resampling.NEAREST), np.float32)[:, :, :3]
    nx, ny, nz = np.moveaxis(np.asarray(normal, np.float32)/127.5-1, -1, 0)
    ao, rough, metal = np.moveaxis(np.asarray(orm.resize(size), np.float32)/255, -1, 0)
    light = np.maximum(0, nx*.47 + ny*.70 + nz*.54)
    half = np.clip(nx*.27 + ny*.40 + nz*.87, 0, 1)
    spec = (10+50*metal)*np.power(half, 4+24*(1-rough))
    gain = (.45+.55*ao)*(.69+light*.94)
    c = colors*gain[:,:,None] + spec[:,:,None]
    image = Image.fromarray(np.clip(c, 0, 255).astype(np.uint8))
    image = image.resize((width,height), Image.Resampling.LANCZOS)
    alpha = np.asarray(base.getchannel('A').resize((width,height), Image.Resampling.BOX))
    # Index zero is reserved for a hole only on grates and masked walls.
    masked = bool(np.any(alpha < 112))
    q = image.quantize(colors=16-int(masked), dither=Image.Dither.NONE)
    rgb = q.getpalette()
    palette = [0] if masked else []
    for i in range(0,len(rgb),3):
        r,g,b = rgb[i:i+3]
        palette.append(max(1, (r>>3)<<11 | (g>>2)<<5 | b>>3))
    palette = (palette+[0]*16)[:16]
    # Column-major storage puts an entire vertical run in one cache line.
    idx = np.asarray(q) + int(masked)
    idx[alpha < 112] = 0
    idx = idx.T.flatten()
    return width, height, palette, (idx[0::2] | idx[1::2]<<4).tobytes()


def pack(src):
    data = json.loads((src / 'map.json').read_text())
    size, code = geometry(data)
    rows = []
    bits = bytearray()
    for mat in data['materials']:
        w, h, palette, pixels = texture(src, mat)
        pulse = len(mat.get('frames', []))
        # Width maps onto source pixels by a simple bit shift. Height can
        # be non-power-of-two, so the renderer uses a fixed point ratio.
        assert mat['w'] % w == 0 and mat['w'] // w in (1,2,4,8)
        rows.append(braces([len(bits), f'{h / mat["h"]:.9f}f', w-1, h-1, h.bit_length()-1,
                            (mat['w']//w).bit_length()-1, pulse, braces(palette)]))
        bits.extend(pixels)
    size += len(rows)*48+len(bits)
    if size > 170*1024:
        raise ValueError(f'Packed sector data exceeds budget ({size} bytes)')
    code += """
struct Surface {
  uint32_t offset;
  float vertical;
  uint8_t maskU,maskV,shiftV,scaleU,frames;
  uint16_t palette[16];
};
inline constexpr Surface surfaces[]={
""" + ',\n'.join(rows)+'\n};\ninline constexpr uint8_t texels[]={\n'
    code += ',\n'.join(','.join(map(str, bits[i:i+40])) for i in range(0,len(bits),40))
    code += '\n};\n}\n'
    header = src/'sector_data.h'
    tmp = src/'sector_data.h.tmp'
    tmp.write_text(code, encoding='ascii', newline='\n')
    tmp.replace(header)
    print(f'{header.name}: {size} bytes max, {len(rows)} surfaces, {len(bits)} packed texture bytes')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--dir', type=Path, default=Path('build/map41'))
    pack(cli.parse_args().dir)
