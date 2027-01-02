"""Turn local classic WAD sectors and a GLDEFS PBR set into browser assets.

Requires Python 3.10+, Pillow and Shapely >= 2.1. Only classic map format is
supported. Input stays local. Keep the generated folder out of source control.
"""
import argparse
from collections import defaultdict
from io import BytesIO
import json
import math
from pathlib import Path
import re
import struct
from zipfile import ZipFile

from PIL import Image
from shapely import constrained_delaunay_triangles
from shapely.geometry.polygon import orient
from shapely.ops import polygonize


def name(raw):
    return raw.split(b'\0', 1)[0].decode('ascii').upper()


class Wad:
    def __init__(self, path):
        self.data = path.read_bytes()
        magic, n, offset = struct.unpack_from('<4sII', self.data)
        if magic not in (b'IWAD', b'PWAD') or offset + 16*n > len(self.data):
            raise ValueError('Invalid WAD directory')
        self.entries = []
        self.index = {}
        for pos, length, label in struct.iter_unpack('<II8s', self.data[offset:offset+16*n]):
            if length and pos + length > len(self.data):
                raise ValueError('Lump outside WAD')
            self.index[name(label)] = len(self.entries)
            self.entries.append((name(label), pos, length))
        self.palette = self['PLAYPAL'][:768]
        p = self['PNAMES']
        self.patches = [name(v[0]) for v in struct.iter_unpack('<8s', p[4:])]
        self.textures = {}
        for lump in ('TEXTURE1', 'TEXTURE2'):
            if lump not in self.index:
                continue
            data = self[lump]
            n, = struct.unpack_from('<I', data)
            for pos, in struct.iter_unpack('<I', data[4:4+n*4]):
                label, w, h, count = struct.unpack_from('<8s4xHH4xH', data, pos)
                patches = [struct.unpack_from('<hhH4x', data, pos+22+i*10) for i in range(count)]
                self.textures[name(label)] = (w, h, patches)

    def __getitem__(self, key):
        _, offset, length = self.entries[self.index[key] if isinstance(key, str) else key]
        return self.data[offset:offset+length]

    def level(self, marker):
        i = self.index[marker]+1
        return {self.entries[k][0]: self[k] for k in range(i, i+10)}

    def flat(self, label):
        data = self[label]
        if len(data) != 4096:
            raise ValueError(f'Expected a 64 by 64 flat in {label}')
        image = Image.frombytes('P', (64, 64), data)
        image.putpalette(self.palette)
        return image.convert('RGBA')

    def texture(self, label):
        w, h, patches = self.textures[label]
        if not 0 < w <= 4096 or not 0 < h <= 4096:
            raise ValueError(f'Invalid texture size in {label}')
        out = Image.new('RGBA', (w, h))
        px = out.load()
        for ox, oy, idx in patches:
            data = self[self.patches[idx]]
            width, = struct.unpack_from('<H', data)
            for col in range(width):
                x = ox + col
                if not 0 <= x < w:
                    continue
                p, = struct.unpack_from('<I', data, 8+col*4)
                # Classic patch posts retain transparent holes. The first
                # and last bytes surrounding each post are unused padding.
                while data[p] != 255:
                    top, count = data[p:p+2]
                    for j, value in enumerate(data[p+3:p+3+count]):
                        y = oy + top + j
                        if 0 <= y < h:
                            i = 3*value
                            px[x, y] = (*self.palette[i:i+3], 255)
                    p += count + 4
        return out


# Classic texture animation cycles. Frame selection is relative to the
# authored image so differently phased surfaces remain out of phase.
def animation_groups():
    result = {}
    for prefix, suffix in (
            ('NUKAGE','123'), ('FWATER','1234'), ('LAVA','1234'), ('BLOOD','123'),
            ('RROCK0','56'), ('SLIME0','1234'), ('SLIME0','5678'),
            ('SLIME','09 10 11 12'), ('BFALL','1234'), ('SFALL','1234'),
            ('BLODRIP','1234'), ('DBRAIN','1234'), ('FIREBLU','12'),
            ('FIRELAV','A23'), ('FIREMAG','123'), ('FIREWAL','LAB'),
            ('GSTFONT','123'), ('ROCKRED','123')):
        names = [prefix+c for c in (suffix.split() if ' ' in suffix else suffix)]
        for i, k in enumerate(names):
            result[k] = names[i:] + names[:i]
    return result


ANIMATIONS = animation_groups()


class Materials:
    def __init__(self, wad, archive, out):
        self.wad, self.archive, self.out = wad, archive, out
        self.maps = {}
        self.ids = {}
        self.items = []
        # Treat GLDEFS strictly as a directory of texture names. Nothing
        # from a package is executed or used as an output file path.
        for line in archive.read('GLDEFS').decode('latin1').splitlines():
            match = re.match(r'\s*material\s+(flat|texture)\s+(\S+)', line, re.I)
            if match:
                key = (match[1].lower(), match[2].upper())
                self.maps[key] = dict(re.findall(r'(normal|ao|roughness|metallic)\s+"([^"]+)"', line))

    def use(self, label, flat=False):
        if label == 'F_SKY1':
            label, flat = self.sky, False
        key = ('flat' if flat else 'texture', label)
        if key in self.ids:
            return self.ids[key]
        i = self.ids[key] = len(self.items)
        base = self.wad.flat(label) if flat else self.wad.texture(label)

        def save(im, kind):
            path = f'{i:03d}-{kind}.png'
            im.save(self.out / path, compress_level=3)
            return path

        record = dict(name=label, w=base.width, h=base.height, color=save(base, 'base'))
        if key in self.maps:
            def image(layer):
                return Image.open(BytesIO(self.archive.read(self.maps[key][layer])))
            normal = image('normal').convert('RGB')
            orm = Image.merge('RGB', [image(k).convert('L') for k in ('ao', 'roughness', 'metallic')])
        else:
            # Skies and surfaces absent from GLDEFS get a neutral response.
            normal = Image.new('RGB', (1, 1), (128, 128, 255))
            orm = Image.new('RGB', (1, 1), (255, 255, 0))
        record.update(normal=save(normal, 'normal'), orm=save(orm, 'orm'), pbr=key in self.maps)
        self.items.append(record)
        if self.campaign and label in ANIMATIONS:
            record['frames'] = [self.use(k, flat) for k in ANIMATIONS[label]]
        elif label == 'FWATER4':
            record['frames'] = [i] + [self.use(f'FWATER{k}', True) for k in (1, 2, 3)]
        return i


def triangles(edges):
    # Sector area is always on the right side of a directed boundary.
    # Polygonizing a nested loop yields a hole plus the region inside it.
    # Only the region whose clockwise shell agrees with that side belongs
    # to this sector. The constrained triangulation respects inner rings.
    directed = set(edges)
    result = []
    area = 0
    for polygon in polygonize(edges):
        polygon = orient(polygon, sign=-1)
        ring = list(polygon.exterior.coords)
        if (ring[0], ring[1]) not in directed:
            continue
        area += polygon.area
        for tri in constrained_delaunay_triangles(polygon).geoms:
            a, b, c, _ = orient(tri, sign=1).exterior.coords
            result.append([int(v) for v in (*a, *b, *c)])
    expected = sum(x2*y1-y2*x1 for (x1, y1), (x2, y2) in edges)
    covered = sum((c-a)*(f-b)-(d-b)*(e-a) for a,b,c,d,e,f in result)
    if covered != expected or covered != 2*area:
        raise ValueError(f'Sector area mismatch {covered}/{expected}')
    return result


def split_sectors(read, sectors, verts, sides):
    """Follow original partition and directed seg half-planes for open sectors.

    Some authored sectors have T-junctions or unclosed edges. Do not invent
    connectors. The map's node tree states which side encloses each point.
    """
    nodes = read('NODES', 'hhhh16xHH')
    leaves = read('SSECTORS', 'HH')
    segs = read('SEGS', '6H')
    lines = read('LINEDEFS', '7H')
    xs, ys = zip(*verts)
    bounds = [(min(xs), min(ys)), (max(xs), min(ys)),
              (max(xs), max(ys)), (min(xs), max(ys))]

    def clip(poly, x, y, dx, dy):
        if not poly:
            return poly
        out = []
        u, v = poly[-1]
        prev = (u-x)*dy - (v-y)*dx
        for a, b in poly:
            cross = (a-x)*dy - (b-y)*dx
            if cross*prev < 0:
                t = prev / (prev - cross)
                out.append((u+(a-u)*t, v+(b-v)*t))
            if cross >= 0:
                out.append((a, b))
            u, v, prev = a, b, cross
        return out

    for sector in sectors:
        sector['tris'] = []
    stack = [(len(nodes)-1, bounds)]
    while stack:
        child, poly = stack.pop()
        if len(poly) < 3:
            continue
        if child < 32768:
            x, y, dx, dy, right, left = nodes[child]
            stack.append((left, clip(poly, x, y, -dx, -dy)))
            stack.append((right, clip(poly, x, y, dx, dy)))
            continue
        count, start = leaves[child-32768]
        edge, direction = segs[start][3:5]
        owner = sides[lines[edge][5+direction]][-1]
        for _, _, _, edge, direction, _ in segs[start:start+count]:
            l = lines[edge]
            x, y = verts[l[direction]]
            u, v = verts[l[1-direction]]
            poly = clip(poly, x, y, u-x, v-y)
        if len(poly) < 3:
            continue
        a, b = poly[0]
        for (c, d), (e, f) in zip(poly[1:], poly[2:]):
            if (c-a)*(f-b)-(d-b)*(e-a) > .002:
                coords = (a, b, c, d, e, f)
                sectors[owner]['tris'].append([int(v) if round(v, 4) == int(v) else round(v, 4)
                                               for v in coords])


def import_map(wad, materials, level, campaign=False):
    def read(key, fmt):
        return list(struct.iter_unpack('<'+fmt, m[key]))

    m = wad.level(level)
    verts = read('VERTEXES', 'hh')
    sides = read('SIDEDEFS', 'hh8s8s8sH')
    sectors, lines, walls = [], [], []
    boundaries, neighbors = defaultdict(list), defaultdict(set)
    # Keep the compact MAP01 microcontroller input stable. A standalone
    # later map needs the same animation cycles and trigger metadata as
    # the campaign, just with a locally numbered material table.
    materials.campaign = campaign or level != 'MAP01'
    number = int(level[-2:]) if level.startswith('MAP') else 1
    materials.sky = 'SKY1' if number <= 11 else 'SKY2' if number <= 20 else 'SKY3'
    sky = materials.use(materials.sky)
    for floor, ceil, flat, top, light, special, tag in read('SECTORS', 'hh8s8shHH'):
        sectors.append(dict(floor=floor, ceil=ceil, flat=materials.use(name(flat), True),
                            top=materials.use(name(top), True), light=light, special=special,
                            tag=tag, target=None, floorTarget=None))
    for i, (v, w, flags, special, tag, right, left) in enumerate(read('LINEDEFS', '7H')):
        a, b = verts[v], verts[w]
        front = sides[right][-1]
        back = -1 if left == 65535 else sides[left][-1]
        line = dict(a=a, b=b, front=front, back=back, flags=flags, special=special,
                    tag=tag, doors=[], floors=[], lowerHeight=None)
        lines.append(line)
        for start, end, side, sector, other in ((a, b, right, front, back), (b, a, left, back, front)):
            if sector < 0:
                continue
            if sector != other:
                boundaries[sector].append((start, end))
                if other >= 0:
                    neighbors[sector].add(other)
            x, y, top, bottom, middle, _ = sides[side]
            for part, raw in (('upper', top), ('lower', bottom), ('middle', middle)):
                label = name(raw)
                if label == '-' or (other < 0 and part != 'middle'):
                    continue
                if part == 'upper' and sectors[sector]['top'] == sectors[other]['top'] == sky:
                    continue
                tex = materials.use(label)
                h = materials.items[tex]['h']
                if part == 'lower':
                    line['lowerHeight'] = min(h, line['lowerHeight'] or h)
                follow = floor_follow = -1
                # Store the vertical texture origin and its moving owner.
                # This also covers a sliding middle on a two-sided portal.
                if part == 'upper':
                    follow = sector if flags & 8 else other
                    ref = sectors[follow]['ceil'] + (0 if flags & 8 else h)
                elif part == 'lower':
                    if flags & 16:
                        follow = sector
                        ref = sectors[sector]['ceil']
                    else:
                        floor_follow = other
                        ref = sectors[other]['floor']
                elif flags & 16:
                    floor_follow = sector if other < 0 else max((sector, other), key=lambda k: sectors[k]['floor'])
                    ref = sectors[floor_follow]['floor'] + h
                else:
                    follow = sector if other < 0 else min((sector, other), key=lambda k: sectors[k]['ceil'])
                    ref = sectors[follow]['ceil']
                switch = ('SW1' if label.startswith('SW2') else 'SW2') + label[3:]
                alternate = None
                if label.startswith(('SW1', 'SW2')) and switch in wad.textures:
                    alternate = materials.use(switch)
                walls.append(dict(line=i, sector=sector, other=other, a=start, b=end, part=part,
                                  tex=tex, offset=[x,y], ref=ref, follow=follow, floorFollow=floor_follow,
                                  alternate=alternate))

    # Normal sectors are exact authored polygon rings. A handful of maps
    # use intentionally open sidedefs. Resolve those via original BSP
    # subsectors rather than silently discarding them.
    try:
        for i, sector in enumerate(sectors):
            sector['tris'] = triangles(boundaries[i])
    except ValueError:
        split_sectors(read, sectors, verts, sides)
    if not all(s['tris'] for s in sectors):
        raise ValueError(f'{level}: sector with no surface')
    for line in lines:
        key = line['special']
        tagged = [k for k, sector in enumerate(sectors) if line['tag'] and sector['tag'] == line['tag']]
        if key in (1, 31) and line['back'] >= 0:
            line['doors'] = [line['back']]
        elif key in (2, 103):
            line['doors'] = tagged
        elif key in (62, 102):
            line['floors'] = tagged
        if campaign:
            continue
        for k in line['doors']:
            sectors[k]['target'] = min(sectors[n]['ceil'] for n in neighbors[k]) - 4
        for k in line['floors']:
            heights = [sectors[n]['floor'] for n in neighbors[k]]
            sectors[k]['floorTarget'] = min(heights) if key == 62 else max(heights)

    # Match the engine's point-in-subsector lookup even for vertices
    # shared between rooms. The same query locates teleport landings.
    nodes = read('NODES', 'hhhh16xHH')
    leaves = read('SSECTORS', 'HH')
    segs = read('SEGS', '6H')
    raw_lines = read('LINEDEFS', '7H')

    def locate(px, py):
        i = len(nodes)-1 if nodes else 32768
        while i < 32768:
            x, y, dx, dy, right, left = nodes[i]
            i = left if dx*(py-y) > dy*(px-x) else right
        edge, reverse = segs[leaves[i-32768][1]][3:5]
        return sides[raw_lines[edge][5+reverse]][-1]

    things = read('THINGS', 'hhHHH')
    x, y, angle = next(t[:3] for t in things if t[3] == 1)
    start = locate(x, y)
    spawn = [x, y, sectors[start]['floor'], math.radians(angle)]
    result = dict(name=level, spawn=spawn, sectors=sectors, lines=lines, walls=walls,
                  sky=sky, materials=materials.items, things=things)
    if campaign or level != 'MAP01':
        result['things'] = [(*t, locate(*t[:2])) for t in things]
        result['start'] = start
        used = {sky}
        for s in sectors:
            used.update((s['flat'], s['top']))
        for w in walls:
            used.add(w['tex'])
            if w['alternate'] is not None:
                used.add(w['alternate'])
        for idx in list(used):
            used.update(materials.items[idx].get('frames', []))
        result['used'] = sorted(used)
    return result


def write(path, data):
    path.write_text(json.dumps(data, separators=(',', ':')), encoding='utf-8')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--wad', type=Path, required=True)
    parser.add_argument('--pk3', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    group = parser.add_mutually_exclusive_group()
    group.add_argument('--level', default='MAP01')
    group.add_argument('--campaign', action='store_true', help='Export MAP01 to MAP32 with shared textures')
    args = parser.parse_args()
    wad = Wad(args.wad)
    args.out.mkdir(parents=True, exist_ok=True)
    with ZipFile(args.pk3) as archive:
        mats = Materials(wad, archive, args.out)
        levels = [f'MAP{i:02}' for i in range(1,33)] if args.campaign else [args.level.upper()]
        for level in levels:
            data = import_map(wad, mats, level, args.campaign)
            if args.campaign:
                del data['materials']
            write(args.out / (f'{level}.json' if args.campaign else 'map.json'), data)
            print(level, 'spawn', data['spawn'], 'sectors', len(data['sectors']), 'triangles',
                  sum(len(s['tris']) for s in data['sectors']), 'walls', len(data['walls']), flush=True)
        if args.campaign:
            write(args.out / 'materials.json', mats.items)
    print('Materials', len(mats.items), 'without GLDEFS', [m['name'] for m in mats.items if not m['pbr']])


if __name__ == '__main__':
    main()
