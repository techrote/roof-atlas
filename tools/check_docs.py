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

# The long cave series measures two independent stretches. Keep the
# short RGB565 checks separate so hashes cannot bias the timing samples.
deep=ship/'blackwater'
walk=json.loads((deep/'timings.json').read_bytes())
assert walk['grow_reference']==previous['source']
rev,drop=checked_drop(walk)
with ZipFile(drop/'Salt-Choir-010-web.zip') as kit:
    assert kit.read('SOURCE.txt').decode().splitlines()[0]==rev
    assert b'Enter Blackwater Deep' in kit.read('index.html') and kit.read('concept.html')
assert len(walk['gallery_frames'])==8
assert set(walk['gallery_frames'])=={p.name for p in deep.glob('*.png')}
for name,frame in walk['gallery_frames'].items():
    assert 0<=frame<1725 and (deep/name).read_bytes()[16:24]==bytes.fromhex('00000140000000f0')
assert (deep/'tour.mp4').read_bytes()[4:8]==b'ftyp'
for row in walk['runs']+walk['checks']:
    assert row['revision'] in (rev,walk['prototype'])
    assert row['ticks']==row['frames']*6 and row['width']==320
    assert row['fx']==1 and row['mask']==63 and row['flora']==3
    assert not any(row.get(k) for k in ('contacts','dropped','input_drops','overflows','fallbacks','wrong_mode'))
for row in walk['runs']:
    assert len(row['period_us'])==row['frames'] and 'panel_fnv32' not in row
    assert 0<=row['wall_us']-sum(row['period_us'])<17000
    assert all(not part['replay_frames'] for part in row['parts'])
    if row['frames']==24:
        method=row['method']
        assert row['tiers']==('1' if method=='native' else '2')*24
        assert row['samples']==dict(native='0',weave='2',contour='5',current='6')[method]*24
    else:
        assert row['frames']==240 and row['pipeline']==32767
        assert (row['quality'],row['sampling'])=={'stride1':(3,0),'stride':(2,2)}[row['method']]
for version in (walk['prototype'],rev):
    checks=[r for r in walk['checks'] if r['revision']==version]
    cave=[r for r in checks if r['route']==8]
    assert {(r['board'],r['dma_pixels']) for r in cave}=={
        (p,size) for p in ('COM14','COM15') for size in (23040,2560)}
    assert all(r['method']=='native' and r['panel_fnv32']==cave[0]['panel_fnv32'] for r in cave)
    assert len(checks)==11 and all(len(r['panel_fnv32'])==24 for r in checks)
    for r in checks:
        if r['route']<8:
            assert any(all(r[k]==q[k] for k in ('method','route','panel_fnv32')) for q in previous['checks'])
for port,route,on_time in (('COM14',8,232),('COM15',9,226),('COM14',5,0),('COM15',5,240)):
    old,new=[r for r in walk['runs'] if r['route']==route and r['board']==port and r['frames']==240]
    assert old['revision']==walk['prototype'] and new['revision']==rev
    assert all(old[k]==new[k] for k in ('end','method','dma_pixels'))
    assert sum(t*15<=1000000 for t in new['period_us'])==on_time
    if route==5:
        assert new['end']==previous['stride'][port]['end']
    else:
        assert new['method']=='stride1'
        assert all(sum(new['period_us'][i:i+48])*15<48000000 for i in range(0,240,48))
print('Blackwater downloads, gallery, two-board timings and buffer checks verified')

# Seven fixed motion samples on the same two boards. The original four
# walks live in the cave report. The supplemental e3bf075 capture adds
# two Half walks and Blue Organ, plus a second look at the garden.
strips=json.loads((ship/'lighting-strips.json').read_bytes())
assert strips['reference']==walk['source']
rev,drop=checked_drop(strips)
with ZipFile(drop/f'Walks-{rev[:7]}.zip') as kit:
    assert kit.read('SOURCE.txt').decode().splitlines()[0]==rev
    viewer=kit.read('Walks.html').decode()
    series=json.loads(viewer.split('id="measurements">',1)[1].split('</script>',1)[0])
assert set(series)=={'5native','5weave','8native','8weave','9native','9weave','10native'}
for r in strips['runs']+strips['checks']:
    assert r['revision'] in (strips['reference'],strips['trial'],rev)
    assert r['ticks']==r['frames']*6 and r['width']==320
    assert r['fx']==1 and r['mask']==63 and r['flora']==3
    assert not any(r.get(k) for k in ('contacts','dropped','input_drops','overflows','fallbacks','wrong_mode'))
for r in strips['runs']:
    assert len(r['period_us'])==r['frames'] and 'panel_fnv32' not in r
    assert 0<=r['wall_us']-sum(r['period_us'])<17000
    assert sum(p['worker_frames'] for p in r['parts'])==r['frames']
    assert not any(p['replay_frames'] for p in r['parts'])
    if r['frames']==24:
        assert r['tiers']==('1' if r['method']=='native' else '2')*24
        assert r['samples']==dict(native='0',weave='2',contour='5',current='6')[r['method']]*24
for name,view in series.items():
    route=int(re.match(r'\d+',name).group())
    native=name.endswith('native')
    method='stride1' if native else 'stride'
    assert len(view['series'])==3 and view['image'].startswith('data:image/png;base64,')
    end=None
    for key,line in zip(('reference','trial','source'),view['series']):
        r=next(r for r in walk['runs']+strips['runs'] if r['revision']==strips[key] and
               r['board']==view['port'] and r['method']==method and r['route']==route)
        assert line==dict(rev=strips[key][:7],wall=r['wall_us'],us=r['period_us'])
        assert r['frames']==240 and r['dma_pixels']==23040 and r['pipeline']==32767
        assert (r['quality'],r['sampling'])==((3,0) if native else (2,2))
        assert end is None or r['end']==end
        end=r['end']
    assert line['wall']<view['series'][0]['wall']
    if name!='5native':
        assert max(line['us'])*15<=1000000
for version in (strips['trial'],rev):
    current=[r for r in strips['checks'] if r['revision']==version]
    assert len(current)==20
    for r in current:
        assert len(r['panel_fnv32'])==24
        refs=[q for q in walk['checks']+strips['checks'] if q['revision']==strips['reference']]
        if r['method'] in ('contour','current'):
            refs=[q for q in current if q['pipeline']!=r['pipeline']]
        assert any(all(q[k]==r[k] for k in ('route','method','panel_fnv32')) for q in refs)
print('Lighting, display buffers, seven moving comparisons and checksums verified')

# Keep Last Watch's short ship samples separate from the seven sustained
# walks. RGB signatures belong to untimed checks of the older routes.
sleeper=json.loads((ship/'last-watch/timings.json').read_bytes())
rev,drop=checked_drop(sleeper)
with ZipFile(drop/'Salt-Choir-010-web.zip') as kit:
    assert kit.read('SOURCE.txt').decode().splitlines()[0]==rev
    page=kit.read('index.html')
    assert b'Board Last Watch' in page and b'#derelict' in page and b'<!--engine-->' not in page
    assert hashlib.sha256(page).hexdigest()==sleeper['html_sha256']
for version in ('first','second','source'):
    timed=[r for r in sleeper['runs'] if r['revision']==sleeper[version]]
    assert all('panel_fnv32' not in r and r['frames']==len(r['period_us']) for r in timed)
    for r in timed:
        assert not any(r[k] for k in ('contacts','dropped','input_drops','overflows','fallbacks'))
    walks=[r for r in timed if r['frames']==240]
    assert len(walks)==7
    for r in walks:
        base=next(b for b in sleeper['runs'] if b['revision']==sleeper['reference'] and
                  all(r[k]==b[k] for k in ('board','method','route','end','pipeline','ticks','dma_pixels')))
        if version=='source':
            assert r['wall_us']<base['wall_us']
            if r['route']!=5 or r['method']!='stride1':
                assert max(r['period_us'])*15<=1000000
    for route in (11,12,13):
        short=[r for r in timed if r['route']==route]
        assert len(short)==2 and {r['method'] for r in short}=={'native','weave'}
        assert all(r['frames']==24 for r in short) and short[0]['end']==short[1]['end']
    checks=[r for r in sleeper['checks'] if r['revision']==sleeper[version]]
    assert len(checks)>=20
    for r in checks:
        assert len(r['panel_fnv32'])==24
        assert any(b['revision']==sleeper['reference'] and all(b[k]==r[k] for k in
                   ('route','method','panel_fnv32')) for b in sleeper['checks'])
print('Last Watch browser, three kits, seven walks, panel signatures and ship samples verified')

lights=json.loads((ship/'native-lights.json').read_bytes())
rev,drop=checked_drop(lights)
assert lights['reference']==sleeper['source']
with ZipFile(drop/'Salt-Choir-010-web.zip') as kit:
    assert kit.read('SOURCE.txt').decode().splitlines()[0]==rev
    assert hashlib.sha256(kit.read('index.html')).hexdigest()==lights['html_sha256']
for version in ('first','source'):
    timed=[r for r in lights['runs'] if r['revision']==lights[version]]
    for r in timed:
        assert 'panel_fnv32' not in r and len(r['period_us'])==r['frames']==r['ticks']//6
        assert not any(r[k] for k in ('contacts','dropped','input_drops','overflows','fallbacks'))
        assert all(not part['replay_frames'] for part in r['parts'])
    walks=[r for r in timed if r['frames']==240]
    assert len(walks)==9 and {(r['route'],r['method']) for r in walks}=={
        (i,mode) for i in (5,8,9,10,11) for mode in ('stride','stride1') if i!=10 or mode!='stride'}
    for r in walks:
        native=r['method']=='stride1'
        assert (r['quality'],r['sampling'])==((3,0) if native else (2,2))
        assert not r['wrong_mode'] and r['dma_pixels']==23040
        if not (native and r['route'] in (5,11)):
            assert max(r['period_us'])*15<=1000000
        if r['route']!=11:
            assert any(b['revision']==lights['reference'] and all(r[k]==b[k] for k in
                       ('route','method','board','pipeline','end','ticks','dma_pixels')) for b in lights['runs'])
    for route in (11,12,13):
        views=[r for r in timed if r['route']==route and r['frames']==24 and r['dma_pixels']==23040]
        assert len(views)==2 and {r['method'] for r in views}=={'native','weave'}
        for r in views:
            old=next(b for b in lights['runs'] if b['revision']==lights['reference'] and
                     all(r[k]==b[k] for k in ('board','route','method','end','ticks','dma_pixels')))
            if version=='source':
                assert r['wall_us']<old['wall_us']
                if route==12 or r['method']=='weave':
                    assert max(r['period_us'])*15<=1000000
    checks=[r for r in lights['checks'] if r['revision']==lights[version]]
    assert len(checks)==28
    assert any(r['route']==11 and r['dma_pixels']==2560 and r['method']=='native' for r in checks)
    for r in checks:
        assert len(r['panel_fnv32'])==24 and 'period_us' not in r
        assert any(b['revision']==lights['reference'] and all(b[k]==r[k] for k in
                   ('route','method','panel_fnv32')) for b in lights['checks'])
print('Native lights packages, nine walks, paired ship views and panel signatures verified')

fields=json.loads((ship/'field-visits.json').read_bytes())
rev,drop=checked_drop(fields)
assert fields['reference']==lights['source']
with ZipFile(drop/'Salt-Choir-010-web.zip') as kit:
    assert kit.read('SOURCE.txt').decode().splitlines()[0]==rev
    html=kit.read('index.html')
    assert hashlib.sha256(html).hexdigest()==fields['html_sha256']
    for place in ('monsoon','mangrove','heliograph'):
        assert f'id="{place}"'.encode() in html
        assert (ship/'field-visits'/(place+'.png')).read_bytes().startswith(b'\x89PNG')
for path in drop.glob('*.zip'):
    with ZipFile(path) as kit:
        assert all(b'local-map' not in kit.read(name) for name in kit.namelist())
timed=[r for r in fields['runs'] if r['revision']==rev]
prior=[r for r in fields['runs'] if r['revision']==fields['reference']]
assert len(timed)==45 and len(prior)==33
for r in timed:
    assert len(r['period_us'])==r['frames']==r['ticks']//6
    assert not any(r[k] for k in ('contacts','dropped','input_drops','overflows','fallbacks'))
    assert not any(part['replay_frames'] for part in r['parts'])
    if r['frames']==240:
        native=r['method']=='stride1'
        assert (r['quality'],r['sampling'])==((3,0) if native else (2,2))
        assert not r['wrong_mode'] and r['dma_pixels']==23040
        misses=sum(us*15>1000000 for us in r['period_us'])
        assert misses==(240 if native and r['route'] in (5,11,14) else 0)
        if r['route']<14:
            assert any(all(r[k]==b[k] for k in ('board','route','end','ticks','method','pipeline','dma_pixels')) for b in prior)
walks=[r for r in timed if r['frames']==240]
assert len(walks)==15
assert {(r['route'],r['method']) for r in walks if r['route']>=14}=={
    (i,m) for i in (14,15,16) for m in ('stride','stride1')}
checks=[r for r in fields['checks'] if r['revision']==rev]
assert len(checks)==34
for r in checks:
    assert len(r['panel_fnv32'])==24 and 'period_us' not in r
    if r['route']>=14:
        other=[b for b in checks if b['board']!=r['board']]
    else:
        other=[b for b in fields['checks'] if b['revision']==fields['reference']]
    assert any(all(r[k]==b[k] for k in ('route','method','panel_fnv32')) for b in other)
print('Field Visits public builds, 15 walks, paired reference frames and gallery verified')

canopy=json.loads((ship/'canopy.json').read_bytes())
rev,drop=checked_drop(canopy)
assert canopy['reference']==fields['source']
with ZipFile(drop/'Salt-Choir-010-web.zip') as kit:
    assert kit.read('SOURCE.txt').decode().splitlines()[0]==rev
    assert hashlib.sha256(kit.read('index.html')).hexdigest()==canopy['html_sha256']==fields['html_sha256']
for path in drop.glob('*.zip'):
    with ZipFile(path) as kit:
        assert all(b'local-map' not in kit.read(name) for name in kit.namelist())
timed,checks=canopy['runs'],canopy['checks']
assert len(timed)==30 and len(checks)==20
for r in timed+checks:
    assert r['ticks']==6*r['frames']
    assert not any(r[k] for k in ('contacts','dropped','input_drops','overflows','fallbacks'))
for r in timed:
    assert len(r['period_us'])==r['frames']
walks=[r for r in timed if r['frames']==240]
assert len(walks)==14
latest=[r for r in walks if r['revision']==rev]
assert {(r['route'],r['method']) for r in latest}=={
    (14,'stride1'),(14,'stride'),(5,'stride1'),(8,'stride1'),(11,'stride'),(15,'stride1'),(16,'stride1')}
for r in latest:
    assert not r['wrong_mode'] and r['dma_pixels']==23040
    misses=sum(us*15>1000000 for us in r['period_us'])
    assert misses=={(14,'stride1'):195,(5,'stride1'):240}.get((r['route'],r['method']),0)
    if r['route']==14:
        previous=[b for b in walks if b['revision']!=rev and all(b[k]==r[k] for k in
                  ('board','route','method','end','ticks','dma_pixels'))]
        assert len(previous)==2
        assert r['wall_us']<next(b['wall_us'] for b in previous if b['revision']==canopy['reference'])
for r in checks:
    assert len(r['panel_fnv32'])==24 and 'period_us' not in r
    assert any(b['revision']==canopy['reference'] and all(r[k]==b[k] for k in
               ('route','method','panel_fnv32')) for b in checks+fields['checks'])
print('Canopy web, public kits, 14 walks and panel comparisons verified')
