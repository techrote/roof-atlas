"""Pack a local sector walk and its textures into an offline page."""
import argparse
import base64
import json
from pathlib import Path

web = Path(__file__).resolve().parents[1] / 'web'
ap = argparse.ArgumentParser(description=__doc__)
ap.add_argument('folder', type=Path)
ap.add_argument('output', type=Path)
args = ap.parse_args()
model = json.loads((args.folder / 'map.json').read_bytes())
images = {}
for mat in model['materials']:
    for key in ('color', 'normal', 'orm'):
        name = mat[key]
        file = (args.folder / name).resolve()
        if file.parent != args.folder.resolve() or file.suffix != '.png':
            raise ValueError('Expected a PNG inside the import directory')
        images[name] = 'data:image/png;base64,' + base64.b64encode(file.read_bytes()).decode()

def script_value(obj):
    return json.dumps(obj, separators=(',', ':')).replace('<', r'\u003c')

engine = '\n'.join((web / name).read_text(encoding='utf8') for name in ('sector_walk.js', 'sector.js'))
page = (web / 'sector.html').read_text(encoding='utf8')
page = page.replace('/*ENGINE*/', engine).replace('/*LAYOUT*/', script_value(model))
args.output.write_text(page.replace('/*TEXTURES*/', script_value(images)), encoding='utf8')
print(args.output, len(model['materials']), 'materials')
