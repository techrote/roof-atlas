"""Local links and native-image integrity. No network requests."""
import hashlib
import json
from pathlib import Path
import re
from urllib.parse import unquote

root=Path(__file__).resolve().parents[1]
gallery=root/'docs/gallery'
for p in [root/'README.md',*(root/'docs').rglob('*.md'),*(root/'evaluation').rglob('*.md')]:
    for link in re.findall(r'\]\(([^)]+)\)',p.read_text(encoding='utf8')):
        if link.startswith(('https://','http://','#')):
            continue
        target=(p.parent/unquote(link.split('#')[0])).resolve()
        assert root in target.parents and target.exists(),(p,link)
manifest=json.loads((gallery/'manifest.json').read_bytes())
assert len(manifest)==81
assert {p.name for p in gallery.glob('*.png')}=={r['file'] for r in manifest}
for record in manifest:
    data=(gallery/record['file']).read_bytes()
    assert data.startswith(bytes.fromhex('89504e470d0a1a0a'))
    assert hashlib.sha256(data).hexdigest()==record['sha256']
    assert record['contacts']=='0'
    if record['file'] in ('journal.png','atlas.png','map.png'):
        assert record['faces']==record['segments']=='0'
    else:
        assert record['divisor']=='1'
assert all((gallery/f'open-well-{mode}.png').read_bytes()!=(gallery/f'glass-walk-{mode}.png').read_bytes()
           for mode in ('stone','neon','hybrid'))
assert (gallery/'walk.gif').read_bytes().startswith(b'GIF')
print('Local Markdown links, movie and 81 stills verified')
finishes=root/'docs/finishes'
records=json.loads((finishes/'manifest.json').read_bytes())
packs=json.loads((root/'materials/packs.json').read_bytes())['packs']
assert len(records)==31+len(packs)
assert {p.name for p in finishes.glob('*.png')}=={'tiles.png',*(r['file'] for r in records)}
for r in records:
    data=(finishes/r['file']).read_bytes()
    assert data.startswith(bytes.fromhex('89504e470d0a1a0a'))
    assert hashlib.sha256(data).hexdigest()==r['sha256']
    assert r['contacts']=='0' and r['divisor']=='1'
print(f"{len(records)} material studies verified")
district=root/'docs/tideworks'
views=json.loads((district/'manifest.json').read_bytes())
assert len(views)==30 and {v['file'] for v in views}=={p.name for p in district.glob('*.png')}
for v in views:
    assert '--tideworks' in v['args'] and v['contacts']=='0' and v['divisor']=='1'
    assert hashlib.sha256((district/v['file']).read_bytes()).hexdigest()==v['sha256']
print('30 Tideworks views verified')

ship=root/'docs/salt-choir'
views=json.loads((ship/'manifest.json').read_bytes())
assert {v['file'] for v in views}=={p.name for p in ship.glob('*.png')}
assert {v['wing'] for v in views}=={1,2,3}
assert len({v['sha256'] for v in views})==len(views)
for v in views:
    assert '--wing' in v['args'] and v['contacts']=='0' and v['divisor']=='1'
    assert hashlib.sha256((ship/v['file']).read_bytes()).hexdigest()==v['sha256']
for clip in ('grow-ladder','greenglass','instrument-wells','walk','reopen'):
    with (ship/(clip+'.mp4')).open('rb') as stream:
        assert stream.read(8)[4:]==b'ftyp'
print(f"{len(views)} Salt Choir views and five movie headers verified")

bloom=ship/'bloom'
study=json.loads((bloom/'stills.json').read_bytes())
assert {v['file'] for v in study}=={p.name for p in bloom.glob('*.png')}
for v in study:
    assert v['contacts']=='0' and v['divisor']=='1'
    assert hashlib.sha256((bloom/v['file']).read_bytes()).hexdigest()==v['sha256']
for before in (v for v in study if v['file'].startswith('before-')):
    after=next(v for v in study if v['file']==before['file'].removeprefix('before-'))
    assert before['sha256']!=after['sha256']
    args=before['args'].copy()
    mask=args.index('--mask')+1
    assert args[mask]==15
    args[mask]=63
    assert args==after['args']
clip=json.loads((bloom/'flowering.json').read_bytes())
with (bloom/clip['video']).open('rb') as stream:
    assert stream.read(8)[4:]==b'ftyp'
frame=0
for shot in clip['shots']:
    assert shot['start_frame']==frame
    assert shot['frames']==sum(int(move.split()[0]) for move in shot['replay'])
    frame+=shot['frames']
assert frame==clip['frames']==339
print(f"{len(study)} west crossing views, matched controls and {frame} replay frames verified")
