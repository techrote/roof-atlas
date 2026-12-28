"""Recompute the 007 / 008 hardware tables offline from numeric evidence."""
import json
import math
import sys
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
EVIDENCE=ROOT/'docs/evidence/paired-008.json'
REPORT=ROOT/'docs/COM19-008.md'
STYLES=('Stone','Neon','Hybrid')
VIEWS={320:'Landscape',240:'Portrait'}


def require(ok,message):
    if not ok:raise ValueError(message)


def fps(times):
    return len(times)*1e6/sum(times)


def percentile(times):
    return sorted(times)[math.ceil(len(times)*.95)-1]/1000


def decode(cols,row):
    require(len(cols)==len(row),'field count')
    return dict(zip(cols,row))


def tables(doc):
    lines=[]
    def table(headers):
        lines.extend(['','| '+headers+' |','|'+'---|'*(1+headers.count('|'))])
    def append(*cells):
        lines.append('| '+' | '.join(map(str,cells))+' |')
    install=doc['install']
    require(install['commit']=='e3a644e5ac4eb9e79b587590799d264dbb5a9bb4' and
            install['sha256']=='393355d8d0b39a3f82bfabf0276ad3d0a404bc1f35274a269b0d8a2fc19c8f6e' and
            install['bytes']==476640 and install['run']==52186685299 and
            install['artifact']==18007395950 and install['sectors']==479232,'firmware identity')
    require(all(install[k] for k in ('backup_verified','readback','both_outside_verified',
                                      'whole_digest_verified')),'device verification')
    boards=doc['boards']
    require([b['edition'] for b in boards]==[7,8],'board order')
    require([b['reported_seed'] for b in boards]==[None,1] and
            not any(b['restored'] for b in boards),'initial seed context')
    for b in boards:
        for row in b['calibration']+b['routes']:
            w,s,q,total,worst,t=row
            require(w in VIEWS and s in range(3) and q in range(4),'route settings')
            require(len(t)==70 and min(t)>0 and sum(t)==total and max(t)==worst,'frame data')
        require(len(b['routes'])==30 and len(b['calibration'])==3,'route count')
    require([r[:3] for r in boards[0]['routes']]==[r[:3] for r in boards[1]['routes']],'paired order')

    def frames(b,w,s,q=0,warm=False,calibration=False):
        rows=b['calibration' if calibration else 'routes']
        times=[r[-1] for r in rows if r[:3]==[w,s,q]]
        require(len(times)==(1 if q or calibration else 2),'matrix coverage')
        return [value for run in times for value in run[int(warm):]]

    lines.append('### Before the upgrade')
    table('Landscape Auto | COM14 warm FPS | COM19 warm FPS | Difference')
    for i,style in enumerate(STYLES):
        a,b=[fps(frames(x,320,i,warm=True,calibration=True)) for x in boards]
        append(style,f'{a:.3f}',f'{b:.3f}',f'{100*(b/a-1):+.3f}%')
    lines+=['','### Matched routes','',
            'Each FPS cell shows **007 → 008**. Auto pools two runs. Each fixed tier has one run. '
            'The change column compares full Auto rates, including mesh setup.']
    table('Orientation | Renderer | Auto FPS | Change | Third FPS | Half FPS | Native FPS')
    for w,view in VIEWS.items():
        for i,style in enumerate(STYLES):
            pairs=[[fps(frames(b,w,i,q)) for b in boards] for q in range(4)]
            text=[f'{a:.2f} → {b:.2f}' for a,b in pairs]
            append(view,style,text[0],f'{100*(pairs[0][1]/pairs[0][0]-1):+.1f}%',*text[1:])
    lines+=['','### Auto frame distribution','',
            'First is the average of both opening frames. Warm excludes both openings. '
            'The nearest-rank p95 and maximum include all 140 frames for that row.']
    table('Orientation | Renderer | First ms | Warm FPS | p95 ms | Maximum ms')
    for w,view in VIEWS.items():
        for i,style in enumerate(STYLES):
            sets=[frames(b,w,i) for b in boards]
            def pair(fn):return ' → '.join(f'{fn(t):.2f}' for t in sets)
            append(view,style,pair(lambda t:(t[0]+t[70])/2000),
                   pair(lambda t:fps(t[1:70]+t[71:])),pair(percentile),pair(lambda t:max(t)/1000))

    lines+=['','### Live endurance','',
            'Each entry shows **007 → 008**. Each window starts after sampling settles to native. '
            'Quiet and polled rates use completed frames divided by measured wall time.']
    table('Orientation | Renderer | Seconds | Frames | Quiet FPS | Polled FPS | Steps lost')
    totals=[[0.,0,0,0] for _ in boards]
    for b in boards:require(len(b['live'])==6,'endurance coverage')
    for j,settings in enumerate(((240,0),(320,1),(240,2),(320,0),(240,1),(320,2))):
        pairs=[]
        for index,b in enumerate(boards):
            block=b['live'][j]
            require((block['width'],block['style'])==settings,'live order')
            rows=[decode(doc['live_columns'],r) for r in block['samples']]
            require(len(rows)==12,'live sample count')
            targets=[0,*range(150,301,15)]
            for t,row in zip(targets,rows):
                require(abs(t-row['elapsed_s'])<2,'sample time')
            for a,z in zip(rows,rows[1:]):
                require(z['frames']>a['frames'] and z['tick']>a['tick'],'counter reset')
                for k in ('steps_dropped','input_drops','overflows','save_errors','writes','batches'):
                    require(b['counters'][k][0]<=a[k]<=z[k]<=b['counters'][k][1],k)
                for k in ('free_heap','min_heap','largest_dma','stack_margin'):
                    require(b['memory'][k][0]<=a[k]<=b['memory'][k][1] and
                            b['memory'][k][0]<=z[k]<=b['memory'][k][1],k)
            def difference(key):return rows[-1][key]-rows[0][key]
            def rate(a,z):return (z['frames']-a['frames'])/(z['elapsed_s']-a['elapsed_s'])
            for k,col in enumerate(('elapsed_s','frames','tick','steps_dropped')):
                totals[index][k]+=difference(col)
            pairs.append((f"{difference('elapsed_s'):.2f}",f"{difference('frames'):,}",
                          f'{rate(rows[0],rows[1]):.2f}',f'{rate(rows[1],rows[-1]):.2f}',
                          str(difference('steps_dropped'))))
        append(VIEWS[settings[0]],STYLES[settings[1]],*(' → '.join(p) for p in zip(*pairs)))
    table('Edition | Timed seconds | Frames | Simulation ticks | Lost steps')
    for i,(seconds,n,ticks,dropped) in enumerate(totals):
        append(('007','008')[i],f'{seconds:,.2f}',f'{n:,}',f'{ticks:,}',dropped)
    lines+=['','### Memory and counters in the Hall','',
            'Ranges cover sampled values across the routes and live trial. '
            'The counter changes below include transitions between timed windows.']
    table('Metric | 007 on COM14 | 008 on COM19')
    def span(bounds):
        if not bounds:return 'Unavailable'
        a,z=bounds
        return f'{a:,}' if a==z else f'{a:,}–{z:,}'
    for k,title in [('free_heap','Free internal heap'),('min_heap','Heap low water'),
                    ('largest_dma','Largest DMA block'),('largest_8bit','Largest internal 8-bit block'),
                    ('stack_margin','Loop stack margin'),('workspace','Renderer workspace')]:
        append(title+' (B)',*(span(b['memory'].get(k)) for b in boards))
    for k,title in [('steps_dropped','Lost steps'),('input_drops','Lost inputs'),('overflows','Render overflows'),
                    ('batches','Touch batches'),('writes','Saves'),('save_errors','Save errors')]:
        append(title+' during trial',*(b['counters'][k][1]-b['counters'][k][0] for b in boards))

    roof=[decode(doc['roof_columns'],r) for r in doc['roof']]
    require([r['label'] for r in roof]==['initial']+['visit','portrait','resumed']*3+
            ['start','end']*3+['parked'],'roof sequence')
    for row in roof:
        stage=row['preview']
        require(row['quality']==row['pending']==0 and row['divisor']==1,'roof sampling')
        for k in ('input_drops','overflows','writes','save_errors','batches'):
            require(row[k]==boards[1]['counters'][k][-1],'changed roof counter '+k)
        require(row['roof']==int(stage>0) and row['moons']==min(stage,8) and row['aligned']==int(stage==9)
                and row['can_conduct']==int(stage==8),'preview state')
    lines+=['','### The aligned Orrery on COM19']
    table('Hybrid visit | Landscape segments | Portrait segments | Free during visit (B) | After return (B)')
    for n,stage in enumerate((1,8,9)):
        a,p,r=roof[1+3*n:4+3*n]
        require([v['preview'] for v in (a,p,r)]==[stage,stage,0] and
                [v['width'] for v in (a,p,r)]==[320,240,320],'stage and return')
        append({1:'One moon',8:'Ready to conduct',9:'Aligned'}[stage],a['segments'],p['segments'],
               f"{a['free_heap']:,}",f"{r['free_heap']:,}")
    table('Aligned, landscape | Seconds | Frames | Live FPS | Lost steps | Free heap (B)')
    for i,style in enumerate(STYLES):
        a,b=roof[10+2*i:12+2*i]
        require(all(r['preview']==9 and r['style']==i and r['width']==320 for r in (a,b)),'roof settings')
        seconds=b['elapsed_s']-a['elapsed_s']
        count=b['frames']-a['frames']
        require(seconds>=59 and count>0 and b['tick']>a['tick'],'roof duration')
        append(style,f'{seconds:.2f}',count,f'{count/seconds:.2f}',b['steps_dropped']-a['steps_dropped'],
               span(sorted([a['free_heap'],b['free_heap']])))
    require(roof[-1]['style']==2 and roof[-1]['preview']==9 and roof[-1]['width']==320,'final scene')
    return '\n'.join(lines)


if __name__=='__main__':
    if hasattr(sys.stdout,'reconfigure'):sys.stdout.reconfigure(encoding='utf-8')
    output=tables(json.loads(EVIDENCE.read_bytes()))
    print(output)
    require(output in REPORT.read_text(encoding='utf8'),'report tables differ from evidence')
