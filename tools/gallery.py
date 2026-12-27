"""Render review views, a motion sample and a manifest directly from atlas_host."""
import csv
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
exe = Path(sys.argv[1]).resolve()
gallery = ROOT/'docs/gallery'
gallery.mkdir(exist_ok=True)
areas = ['Resonance Hall','Undercroft','Neon Metropolis','The Crossing','Topology Gardens',
         'The Loom','Resonant Garden','The Convergence']
styles = ['Stone','Neon','Hybrid']
spots = {'Lower nave':(16.5,1,11.6,0,.19),'High bridge':(14.3,5,10.2,.26,-.19),
         'Return aisle':(19.95,1,25.05,-2.66,.22)}
manifest = []
doc = ['# Field gallery', '', '[Play the explorer](https://techrote.github.io/roof-atlas/) · '
       '[Visit the Orrery](https://techrote.github.io/roof-atlas/#orrery) · '
       '[Original concept](https://techrote.github.io/roof-atlas/concept.html) · [Capture manifest](manifest.json)', '',
       'These are software renders from the native C++ engine with seed 1 and native sampling. '
       'Each style uses the same world state and camera in its row. All stills preserve the RGB565 output as PNG. '
       'The motion sample uses a GIF palette and a fixed playback clock. None of these are photographs or CYD timing results.', '',
       'The roof views use staged checkpoints. The last stage performs the same Conduct action as a player. '
       'Compare the well before and after to see the new glass floor over the Hall.','']

def run(out,area,style,*args):
    r=subprocess.run([str(exe),str(out),str(area),str(style),*map(str,args)],capture_output=True,text=True)
    if r.returncode:
        raise RuntimeError(r.stderr)
    return list(csv.DictReader(r.stdout.splitlines()))

with tempfile.TemporaryDirectory() as tmp:
    tmp=Path(tmp)
    def group(label,rows):
        doc.extend(['## '+label,'','| View | Stone | Neon | Hybrid |','|---|---|---|---|'])
        for name,area,args in rows:
            cells=[]
            for mode,style in enumerate(styles):
                filename=name.lower().replace(' ','-')+'-'+style.lower()+('-p' if '--portrait' in args else '')+'.png'
                target=gallery/filename
                data=run(tmp/'image.ppm',area,mode,*args)[0]
                with Image.open(tmp/'image.ppm') as pic:
                    assert pic.size==((240,320) if '--portrait' in args else (320,240))
                    pic.save(target,optimize=True)
                data.update(file=filename,area=area,style=style,arguments=args,
                            sha256=hashlib.sha256(target.read_bytes()).hexdigest())
                manifest.append(data)
                cells.append(f'![{name}, {style}]({filename})')
            doc.append('| '+name+' | '+' | '.join(cells)+' |')
        doc.append('')
    roof=['--ticks',170,'--orrery']
    well=['--pose',11.5,9,19.5,1.57,-.72]
    group('The Orrery',[
        ('First moon',0,[*roof,1]),
        ('Four moons',0,[*roof,4]),
        ('Eight moons',0,[*roof,8]),
        ('Finale',0,[*roof,9]),
        ('Open well',0,[*roof,8,*well]),
        ('Glass walk',0,[*roof,9,*well]),
        ('Finale',0,[*roof,9,'--portrait'])])
    doc.extend(['## Expedition tools','','| Journal | Atlas | Roof survey |','|---|---|---|'])
    ui=[]
    for option in ('journal','atlas','map'):
        args=[*roof,4,'--chart' if option=='map' else '--'+option]
        data=run(tmp/'image.ppm',0,2,*args)[0]
        target=gallery/(option+'.png')
        with Image.open(tmp/'image.ppm') as pic:
            pic.save(target,optimize=True)
        data.update(file=target.name,area=0,style='Hybrid',arguments=args,
                    sha256=hashlib.sha256(target.read_bytes()).hexdigest())
        manifest.append(data)
        ui.append(f'![{option}]({target.name})')
    doc.extend(['| '+' | '.join(ui)+' |','',
                'The chart uses the native host’s full reveal option. During a walk, each floor appears as you survey it.','',
                '## Resonance Hall in motion','','![Lateral walk and reversal](walk.gif)','',
                'The camera moves left and turns toward the ring, then reverses and looks up. '
                'The [input sequence](../../tests/bridge-walk.txt) drives the simulation at three ticks per frame.',''])
    group('Three viewpoints',[(name,0,['--pose',*pose,'--ticks',100]) for name,pose in spots.items()])
    group('Landscape',[(name,i,['--ticks',100]) for i,name in enumerate(areas)])
    group('Portrait',[(name,i,['--ticks',100,'--portrait']) for i,name in enumerate(areas)])
    walk=run(tmp/'walk',0,2,'--replay',ROOT/'tests/bridge-walk.txt')
    assert len(walk)==118 and all(row['contacts']=='0' for row in walk)
    frames=[]
    for r in walk:
        with Image.open(r['file']) as pic:
            frames.append(pic.convert('P',palette=Image.Palette.ADAPTIVE,colors=256))
    frames[0].save(gallery/'walk.gif',save_all=True,append_images=frames[1:],duration=50,loop=0,disposal=2)
doc.extend(['## Rebuild','','Install Pillow and run the [gallery builder](../../tools/gallery.py) with the path to the native executable. '
            'The [build guide](../building.md) includes platform-specific examples.',''])
(gallery/'README.md').write_bytes(chr(10).join(doc).encode())
(gallery/'manifest.json').write_bytes((json.dumps(manifest,indent=2)+chr(10)).encode())
print(len(manifest),'captures and',len(walk),'walk frames')
