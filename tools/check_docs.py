"""Local links and native-image integrity. No network requests."""
from zipfile import ZipFile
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

# Published Thicket panel proofs are deliberately separate from timings.
# Recheck the packaged chart against the receipts without rerunning a board.
report=json.loads((ship/'dispatch-com14.json').read_bytes())
def checked_drop(report):
    rev=report['source']
    drop=root/'evaluation'/rev[:7]
    names=set()
    for line in (drop/'SHA256SUMS.txt').read_text().splitlines():
        digest,name=line.split()
        assert name not in names and Path(name).name==name
        names.add(name)
        assert hashlib.sha256((drop/name).read_bytes()).hexdigest()==digest
        assert (drop/(name+'.sha256')).read_text().strip()==line
    assert names=={p.name for p in drop.glob('*.zip')} and len(names)==4
    for mode in ('stone','neon','hybrid'):
        with ZipFile(drop/f'roof-atlas-cyd-010-dev-{mode}.zip') as kit:
            app=kit.read(f'roof-atlas-{mode}-APP.bin')
            assert rev.encode() in app and rev.encode()+b'-dirty' not in app
    return rev,drop

rev,drop=checked_drop(report)
with ZipFile(drop/f'Thicket-COM14-{rev[:7]}.zip') as kit:
    html=kit.read('Thicket-COM14.html').decode()
    chart=json.loads(html.split('id="data">',1)[1].split('</script>',1)[0])
assert chart['source']==rev[:7] and chart['default']==report['default'] and chart['baseline']==0
timed=report['runs']['COM14']
assert all('panel_fnv32' not in r and len(r['render_us'])==24 for r in timed)
for method in ('native','weave'):
    series=[]
    for route in (5,6,7):
        def select(records):
            return [r for r in records if r['method']==method and r['route']==route]
        pair=[]
        for mask in (0,report['default']):
            run,=[r for r in select(timed) if r['tuning']==mask and r['dma_pixels']==23040]
            pair.append(run['render_us'])
        series.extend(map(list,zip(*pair)))
        if route==7:
            continue
        proofs=select(report['checks'])
        expected={(0,23040),(report['default'],23040)}
        if route==5:
            expected.add((report['default'],2560))
        assert {(p['tuning'],p['dma_pixels']) for p in proofs}==expected
        assert len(proofs)==len(expected) and len(proofs[0]['panel_fnv32'])==24
        assert all(p['panel_fnv32']==proofs[0]['panel_fnv32'] for p in proofs)
    assert chart['budgets']['thicket'+method]==series
print('COM14 panel signatures, timing charts and four archive checksums verified')

# A timed series may not include hashing. All on-board output checks
# compare to the independent 54b9870 signatures above, including small DMA.
for file in ('cadence-transfer.json','cadence-projection.json','cadence.json'):
    trial=json.loads((ship/file).read_bytes())
    assert trial['reference']==report['source']
    for proof in trial['checks']:
        assert any(all(ref[k]==proof[k] for k in ('route','method','panel_fnv32'))
                   for ref in report['checks'])
    for port,runs in trial['runs'].items():
        for r in runs:
            assert 'panel_fnv32' not in r and len(r['period_us'])==len(r['render_us'])==24
            # First completion precedes wallStart by a few microseconds
            # on a drained prime. Otherwise its transfer is still in flight.
            assert -100<r['wall_us']-sum(r['period_us'])<17000
            assert not any(r[k] for k in ('contacts','input_drops','dropped','overflows','fallbacks'))
            assert all(not part['replay_frames'] for part in r['parts'])

rev,drop=checked_drop(trial)
with ZipFile(drop/f'Cadence-{rev[:7]}.zip') as kit:
    html=kit.read('Cadence.html').decode()
    chart=json.loads(html.split('id="data">',1)[1].split('</script>',1)[0])
assert chart['cadence'] and chart['source']==rev[:7] and chart['default']==trial['default']
for port,method in (('COM14','weave'),('COM15','native')):
    stride=trial['stride'][port]
    assert stride['method']==method and stride['frames']==len(stride['period_us'])==240
    assert stride['ticks']==1440 and stride['pipeline']==trial['default']
    assert not any(stride[k] for k in ('contacts','input_drops','dropped','overflows','fallbacks','wrong_mode'))
    assert stride['parts'][0]['worker_frames']==240 and not stride['parts'][0]['replay_frames']
    proofs={(p['method'],p['route'],p['dma_pixels']) for p in trial['checks']
            if p['board']==port and p['pipeline']==trial['default']}
    assert proofs=={(m,5,23040) for m in ('weave','native')}|{(method,6,23040),(method,5,2560)}
    series=[]
    for route in (5,6,7):
        matched=[r for r in trial['runs'][port] if r['route']==route and
                 r['method']==method and r['dma_pixels']==23040]
        pair=[]
        for mask in (0,trial['default']):
            run,=[r for r in matched if r['pipeline']==mask]
            pair.append(run['period_us'])
        series.extend(map(list,zip(*pair)))
    assert chart['budgets']['thicket'+method]==series
print('Cadence packages, paired transfer intervals, signatures and continuous walks verified')

# Check each trial against the last published firmware. The crossover
# before the Native trial swapped roles, later boards kept those roles.
previous=trial
for filename in ('native-trial.json','native.json','cores-trial.json','cores.json'):
    result=json.loads((ship/filename).read_bytes())
    assert result['reference']==previous['source'] and result['baseline']==previous['default']
    for port,method in (('COM14','native'),('COM15','weave')):
        a=result['previous_stride'][port]
        b=result['stride'][port]
        assert (a['pipeline'],b['pipeline'])==(result['baseline'],result['default'])
        if 'schedule' in result:
            assert a==previous['stride'][port]
        assert a['end']==b['end'] and a['method']==b['method']==method
        assert a['dma_pixels']==b['dma_pixels']==23040 and a['ticks']==b['ticks']==1440
        for r in [a,b,*result['runs'][port]]:
            assert 'panel_fnv32' not in r and r['flora']==3 and r['fx']==1
            assert -100<r['wall_us']-sum(r['period_us'])<17000
            assert not any(r[k] for k in ('contacts','input_drops','dropped','overflows','fallbacks'))
            assert all(not part['replay_frames'] for part in r['parts'])
            if 'schedule' in result and r is not a:
                for part in r['parts']:
                    assert len(part['schedule'])==6 and min(part['schedule'])>=0
                    assert part['schedule'][0]+part['schedule'][2]<=part['face_us'][0]
            if 'frames' in r:
                assert r['frames']==len(r['period_us'])==240 and not r['wrong_mode']
            else:
                assert len(r['render_us'])==len(r['period_us'])==24 and r['ticks']==144
        proof=[r for r in result['checks'] if r['board']==port]
        required={(m,5,23040,result['default']) for m in ('native','weave')}
        required.add((method,5,2560,result['default']))
        if port=='COM14':
            required.update(('native',7,23040,m) for m in (result['baseline'],result['default']))
        else:
            required.update((m,6,23040,result['default']) for m in ('native','weave'))
        assert len(proof)==len(required)
        assert {(r['method'],r['route'],r['dma_pixels'],r['pipeline']) for r in proof}==required
        for r in proof:
            refs=report['checks'] if r['route']!=7 else [q for q in proof if q['pipeline']==result['baseline']]
            assert len(r['panel_fnv32'])==24
            assert any(all(q[k]==r[k] for k in ('method','route','panel_fnv32')) for q in refs)

    if filename.endswith('-trial.json'):
        continue
    label='Native' if filename=='native.json' else 'Cores'
    rev,drop=checked_drop(result)
    with ZipFile(drop/f'{label}-{rev[:7]}.zip') as kit:
        html=kit.read(f'{label}.html').decode()
        chart=json.loads(html.split('id="data">',1)[1].split('</script>',1)[0])
    assert chart['native'] and chart['source']==rev[:7] and chart['default']==result['default']
    assert chart['baseline']==result['baseline']
    for method in ('native','weave'):
        series=[]
        for route in (5,6,7):
            port='COM14' if method=='native' and route!=6 else 'COM15'
            pair=[]
            for mask in (chart['baseline'],chart['default']):
                r,=[q for q in result['runs'][port] if q['dma_pixels']==23040 and
                    q['method']==method and q['route']==route and q['pipeline']==mask]
                pair.append(r['period_us'])
            series.extend(map(list,zip(*pair)))
        assert chart['budgets']['thicket'+method]==series
        assert len(chart['frames']['thicket'+method])==len(series)==72
    previous=result
print('Native and dual-core timings, paired controls, panel checks and offline viewer verified')
