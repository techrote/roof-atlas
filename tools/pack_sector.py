"""Pack a local sector walk and its textures into an offline page."""
import argparse
import base64
import json
from pathlib import Path

web = Path(__file__).resolve().parents[1] / 'web'
ap = argparse.ArgumentParser(description=__doc__)
ap.add_argument('folder', type=Path)
ap.add_argument('output', type=Path)
ap.add_argument('--wad', type=Path, help='Read optional scenery and key sprites from the supplied WAD')
ap.add_argument('--dress', action='store_true', help='Place additional lamps at the landing and gates')
args = ap.parse_args()
if args.dress and not args.wad:
    ap.error('--dress requires --wad')
model = json.loads((args.folder / 'map.json').read_bytes())
images = {}
for mat in model['materials']:
    for key in ('color', 'normal', 'orm'):
        name = mat[key]
        file = (args.folder / name).resolve()
        if file.parent != args.folder.resolve() or file.suffix != '.png':
            raise ValueError('Expected a PNG inside the import directory')
        images[name] = 'data:image/png;base64,' + base64.b64encode(file.read_bytes()).decode()

frames = {}
if not args.wad and any(t[3] in (5, 6, 13, 38, 39, 40) for t in model['things']):
    ap.error('Pass --wad for a map with key sprites')
if args.wad:
    from import_sector import Wad
    from sector_props import atlas, dress
    if args.dress:
        model["decor"] = dress(model)
    frames, pixels = atlas(Wad(args.wad))
    images['sprites'] = 'data:image/png;base64,' + base64.b64encode(pixels).decode()

def script_value(obj):
    return json.dumps(obj, separators=(',', ':')).replace('<', r'\u003c')

engine = '\n'.join((web / name).read_text(encoding='utf8') for name in ('sector_walk.js', 'sector.js', 'sector_props.js'))
page = (web / 'sector.html').read_text(encoding='utf8')
page = page.replace('/*ART*/', script_value(frames)).replace('/*ENGINE*/', engine).replace('/*LAYOUT*/', script_value(model))
args.output.write_text(page.replace('/*TEXTURES*/', script_value(images)), encoding='utf8')
print(args.output, len(model['materials']), 'materials')
