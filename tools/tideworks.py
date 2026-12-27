"""Build the Tideworks field plates from the native game at normal FOV."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile

from PIL import Image

ROOT=Path(__file__).resolve().parents[1]
VIEWS=[
    ('street','Flood Street',(15.5,5,4.5,0,.13),False),
    ('market','At the first crossing',(13.5,5,11.4,-1.14,.18),False),
    ('viaduct','Beneath the transit sign',(11.5,5,16.5,.51,.18),False),
    ('concourse','Under the span',(13,5,17,.19,.31),False),
    ('portal','The steel arches',(16,5,14,0,.14),False),
    ('station','The old station',(5.5,5,23.5,1.63,.08),False),
    ('service','Lower street',(6.5,1,13.5,0,.08),False),
    ('quiet','Idle turbines',(16,1,29.5,0,.02),False),
    ('running','Pumps running',(16,1,29.5,0,.02),True),
    ('sluice','East sluice',(18.5,1,29,1.57,.04),True),
    ('terminal','Ferry gate',(18.5,5,42.5,.26,.19),True),
    ('crossing','Freight line',(8.5,9,23.5,1.55,.04),True),
    ('crane','East roof',(24.5,13,25.5,-.85,.02),True),
    ('gantry','Over the road',(23.5,13,35.5,-1.52,.01),True),
    ('harbour','Looking north',(16.5,13,35.5,.16,.15),True),
    ('canyon','The road home',(15.5,13,34.35,3.08,-.29),True),
]


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('host',type=Path)
    parser.add_argument('--output',type=Path,default=ROOT/'docs/tideworks')
    args=parser.parse_args()
    out=args.output
    out.mkdir(parents=True,exist_ok=True)
    records=[]
    md=['# The freight line at dusk','',
        '[Walk Tideworks](../tideworks.md) · [Capture manifest](manifest.json) · '
        '[Floodline swatches](../finishes/tiles.png)','',
        'These are ordinary in-game perspectives rendered by the native C++ host. '
        'Each camera stands on supported ground. The last eight views use the powered fixture. '
        'All captures use the same field of view, tick 100 and native sampling.','']
    with tempfile.TemporaryDirectory() as tmp:
        def capture(i,pack=1,style=2,suffix='',portrait=False):
            key,title,pose,power=VIEWS[i]
            name=key+suffix+'.png'
            flags=['--tideworks','--pack',pack,'--ticks',100,'--pose',*pose]
            if power:flags+=['--powered']
            if portrait:flags+=['--portrait']
            ppm=Path(tmp)/'capture.ppm'
            r=subprocess.run([str(args.host.resolve()),str(ppm),'0',str(style),*map(str,flags)],
                             text=True,capture_output=True)
            if r.returncode:raise RuntimeError(name+' '+r.stderr)
            row,=csv.DictReader(r.stdout.splitlines())
            assert row['divisor']=='1' and row['contacts']=='0'
            with Image.open(ppm) as image:
                assert image.size==((240,320) if portrait else (320,240))
                image.save(out/name,optimize=True)
            row.update(file=name,style=style,args=flags,sha256=hashlib.sha256((out/name).read_bytes()).hexdigest())
            records.append(row)
            return f'![{title} {suffix.strip("-")}]({name})'
        for i in range(0,len(VIEWS),2):
            md.extend([f'| {VIEWS[i][1]} | {VIEWS[i+1][1]} |','|---|---|',f'| {capture(i)} | {capture(i+1)} |',''])
        md+=['## Same position, different treatments','',
             'Classic uses the original material treatment in Hybrid. The other columns select Floodline. '
             'Neon uses depth-tested linework with its own palette.','',
             '| Classic | Stone | Neon | Hybrid |','|---|---|---|---|']
        for i in (0,3,8,15):
            cells=[capture(i,0,2,'-classic'),capture(i,1,0,'-stone'),capture(i,1,1,'-neon'),
                   f'![Hybrid]({VIEWS[i][0]}.png)']
            md+=['| '+' | '.join(cells)+' |']
        md+=['','## Portrait','', '| Transit | Roof |','|---|---|',
             '| '+capture(2,1,2,'-portrait',True)+' | '+capture(12,1,2,'-portrait',True)+' |','']
    assert len({r['file'] for r in records})==len(records)
    (out/'manifest.json').write_bytes((json.dumps(records,indent=2)+'\n').encode())
    (out/'README.md').write_bytes(('\n'.join(md)).encode())
    print(f'{len(records)} city captures, max {max(int(r["faces"]) for r in records)} faces')


if __name__=='__main__':main()
