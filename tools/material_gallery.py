"""Capture the 009 comparison plates from the native Roof Atlas renderer."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile

from PIL import Image
from texture_pack import SOURCE,ROOT,parse,validate

OUT=ROOT/'docs/finishes'
BRIDGE=['--pose',14.3,5,10.2,.26,-.19]
VIEWS=[
    ('Resonance Hall',0,[]),
    ('Undercroft',1,[]),
    ('Neon Metropolis',2,[]),
    ('The Crossing',3,[]),
    ('Topology Gardens',4,[]),
    ('The Loom',5,[]),
    ('Resonant Garden',6,[]),
    ('The Convergence',7,[]),
    ('The Orrery',0,['--orrery',3,'--pose',15.5,9,12.5,.26,-.52]),
    ('Glass walk',0,['--orrery',9,'--pose',11.5,9,19.5,1.57,-.72,'--portrait']),
]


def generate(host,target):
    doc=parse(SOURCE.read_text(encoding='utf8'))
    _,zones=validate(doc)
    packs=[p['name'] for p in doc['packs']]
    target.mkdir(parents=True,exist_ok=True)
    entries=[]
    with tempfile.TemporaryDirectory() as tmp:
        image=Path(tmp)/'view.ppm'
        def render(area,style,pack,args):
            flags=['--pack',pack,'--ticks',100,*args]
            job=subprocess.run([str(host),str(image),str(area),str(style),*map(str,flags)],
                               check=True,capture_output=True,text=True)
            row,=csv.DictReader(job.stdout.splitlines())
            assert row['contacts']=='0' and row['divisor']=='1'
            with Image.open(image) as pic:
                assert pic.size==((240,320) if '--portrait' in args else (320,240))
                return pic.copy(),row,flags
        def capture(filename,area,style,pack,args,fixed=None):
            pic,row,flags=render(area,style,pack,args)
            if fixed is not None:
                override=render(area,style,fixed,args)[0]
                assert override.tobytes()==pic.tobytes(),filename
            pic.save(target/filename,optimize=True)
            row.update(file=filename,area=area,style=style,args=flags,
                       sha256=hashlib.sha256((target/filename).read_bytes()).hexdigest())
            entries.append(row)
            return filename
        lines=['# Surface studies','',
               '[Materials guide](../materials.md) · [Colour chart](tiles.png) · '
               '[Cameras and checksums](manifest.json) · [Classic gallery](../gallery/README.md)','',
               '## The same bridge in each finish','',
               'These are native C++ renders at seed 1, tick 100. The camera stays on the '
               'high bridge in Hybrid. Look at the paving, the courses of stone and the metal '
               'ribs. The torus and lighting cues stay in place.','']
        names=['Classic',*packs]
        for i in range(0,len(names),3):
            titles=names[i:i+3]
            lines+=['| '+' | '.join(titles)+' |','|'+'---|'*len(titles)]
            cards=[]
            for j,name in enumerate(titles,i):
                file=capture(f'bridge-{j}.png',0,2,j+1 if j else 0,BRIDGE)
                cards.append(f'![{name}]({file})')
            lines+=['| '+' | '.join(cards)+' |','']
        lines+=['## Finishes by district','',
                'Compare the original Hybrid colours with the automatic material choice. '
                'Stone shows the relief without the luminous outlines. The roof uses staged '
                'checkpoints. Each row uses one camera. These are software captures.','',
                '| View | Classic Hybrid | Stone | Hybrid |','|---|---|---|---|']
        for i,(name,area,args) in enumerate(VIEWS):
            fixed=zones[min(i,8)]+2
            cells=[f'**{name}**<br>{packs[fixed-2]}']
            for label,style,selection in [('classic',2,0),('stone',0,1),('hybrid',2,1)]:
                file=capture(f'{i:02d}-{label}.png',area,style,selection,args,fixed if selection else None)
                cells.append(f'![{name}, {label}]({file})')
            lines.append('| '+' | '.join(cells)+' |')
    (target/'manifest.json').write_bytes((json.dumps(entries,indent=2)+'\n').encode())
    (target/'README.md').write_bytes(('\n'.join(lines)+'\n').encode())
    print(f'Captured {len(entries)} stills. Automatic and explicit choices agree for every row.')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('host',type=Path)
    parser.add_argument('--output',type=Path,default=OUT)
    args=parser.parse_args()
    generate(args.host.resolve(),args.output)
