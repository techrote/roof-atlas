"""Recalculate the COM14 007 tables from reviewed aggregate counters and frame times.

Offline only. No board, firmware downloads or Python dependencies required.
"""
import json
import math
from datetime import datetime
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'docs' / 'evidence' / 'com14-007.json'
REPORT = ROOT / 'docs' / 'COM14-007.md'
STYLE = ('Stone', 'Neon', 'Hybrid')
VIEWS = {240:'Portrait',320:'Landscape'}


def require(valid, why):
    if not valid:
        raise ValueError(why)


def throughput(times):
    return len(times) * 1_000_000 / sum(times)


def tables(data):
    runs = data['routes']
    require(len(runs) == 30, 'route count')
    require(data['install']['source'] == '80fb14dd102287c71e8375c9d2bd99d9c73cbd24', 'source')
    require(data['install']['app_sha256'] ==
            '32e3047a56a549c479abd0513a6cac197f98d3cd274fee85f0d943bb7d209338', 'CI image')
    lines = []
    states = []

    def state(row):
        require(len(row) == len(data['columns']), 'status columns')
        record = dict(zip(data['columns'], row))
        states.append(record)
        return record

    def table(headers):
        lines.extend(['| ' + ' | '.join(headers) + ' |', '|' + '---|'*len(headers)])

    for run in runs:
        us = run['render_us']
        require(len(us) == 70 and min(us)>0, 'invalid render times')
        require(sum(us)==run['total_us'] and max(us)==run['worst_us'], 'firmware summary mismatch')
        require(run['input_drops']==0, 'benchmark input loss')
        for s in (state(run['before']),state(run['after'])):
            require(all(s[k]==run[k] for k in ('width','style','quality')), 'mismatched route')
    lines += ['## Render throughput in Resonance Hall','',
              'Frames per second calculated from total render time. Higher is faster. '
              'The Auto column pools two 70-frame passes. Each fixed tier has one pass. '
              'The final two columns describe Auto frame times in milliseconds.','']
    table(['Orientation','Style','Auto','Third','Half','Native','p95 ms','Max ms'])
    for width, view in VIEWS.items():
        for i, style in enumerate(STYLE):
            rates = []
            for q in range(4):
                matches = [r for r in runs if (r['width'],r['style'],r['quality'])==(width,i,q)]
                require(len(matches)==(1 if q else 2), 'incomplete matrix')
                times = [t for r in matches for t in r['render_us']]
                rates.append(f'{throughput(times):.2f}')
                if not q:
                    p95 = sorted(times)[math.ceil(len(times)*.95)-1]/1000
                    worst = max(times)/1000
            lines.append('| '+ ' | '.join([view,style,*rates,f'{p95:.1f}',f'{worst:.1f}'])+' |')

    lines += ['', '## Live endurance', '',
              'Auto, at rest with animated art and native sampling. The two FPS columns use '
              'the board frame counter divided by the host elapsed time, first with no intermediate '
              'polls and then with a status request every 15 seconds. Both windows last about 150 seconds.','']
    table(['Order','Style','View','Seconds','Frames','Quiet FPS','Polled FPS','Dropped steps'])
    blocks=data['live']
    require(len(blocks)==6, 'live block count')
    total_frames=total_ticks=0
    total_s=0.0
    coverage=set()
    for i,block in enumerate(blocks):
        samples = block['samples']
        t = [row[0] for row in samples]
        points = [state(row[1:]) for row in samples]
        require(len(t)==12 and abs(t[0])<1 and abs(t[1]-150)<1 and abs(t[-1]-300)<1,
                'bad window boundaries')
        require(all(abs(b-a-15)<1 for a,b in zip(t[1:],t[2:])), 'poll schedule')
        a,b,c = points[0],points[1],points[-1]
        coverage.add((a['width'],a['style']))
        require(all(s['quality']==0 and s['divisor']==1 and s['style']==a['style']
                    and s['width']==a['width'] for s in points), 'live settings')
        require(all(l['tick']<r['tick'] and l['frames']<r['frames']
                    for l,r in zip(points,points[1:])), 'counter discontinuity')
        seconds=t[-1]-t[0]
        frames=c['frames']-a['frames']
        quiet=(b['frames']-a['frames'])/(t[1]-t[0])
        polled=(c['frames']-b['frames'])/(t[-1]-t[1])
        total_s+=seconds
        total_frames+=frames
        total_ticks+=c['tick']-a['tick']
        lines.append(f"| {i+1} | {STYLE[a['style']]} | {VIEWS[a['width']]} | {seconds:.2f} | "
                     f"{frames:,} | {quiet:.2f} | {polled:.2f} | {c['steps_dropped']-a['steps_dropped']} |")
    require(coverage=={(width,i) for width in VIEWS for i in range(3)}, 'live coverage')
    lines += ['', f'The six timed windows cover **{total_s:,.2f} seconds**, '
              f'{total_frames:,} completed frames and {total_ticks:,} simulation ticks. '
              'This excludes the intervals for switching style and orientation.','']
    final = state(data['final'])
    require((final['area'],final['style'],final['quality'],final['width'])==(0,2,0,320), 'final view')
    require(all(s['area']==0 and s['touch_ready'] and s['nvs'] for s in states), 'device readiness')
    require(all(r['frames']>l['frames'] and r['tick']>l['tick']
                for l,r in zip(states,states[1:])), 'session discontinuity')
    lines += ['## Memory and counters','',
              'Ranges cover every recorded pre/post route snapshot, all live samples and the final check. '
              'The minimum heap and loop stack margins are firmware low-water readings.','']
    table(['Metric','Minimum','Maximum'])
    for label,key in [('Free internal heap, B','free_heap'),('Internal heap low water, B','min_heap'),
                      ('Largest available DMA allocation, B','largest_dma'),('Loop stack margin, B','stack_margin'),
                      ('Renderer workspace, B','workspace'),('Dropped simulation steps','steps_dropped'),
                      ('Input drops','input_drops'),('Render capacity overflows','overflows'),
                      ('Save errors','save_errors'),('Successful save writes','writes'),
                      ('Touch batches','batches')]:
        values=[s[key] for s in states]
        lines.append(f'| {label} | {min(values):,} | {max(values):,} |')
    lines += ['', '## Independent check on COM19', '',
              'One additional 70-frame landscape Auto pass per style on each board, '
              'run in parallel after the COM14 endurance windows. These six passes are '
              'separate from the 30 above.','']
    table(['Style','COM14 FPS','COM19 FPS','COM19 vs COM14'])
    rates={}
    pair=data['pair']
    require(pair['install19']['app_sha256']==data['install']['app_sha256'], 'different applications')
    require(pair['install19']['full_sha256']==
            'f51f5b738cc14bd7a311765b1998f34ee064185d7210c2ab63a0a692311aeb64', 'COM19 full image')
    for board in ('COM14','COM19'):
        series=pair[board]
        require(len(series['runs'])==3, 'paired run count')
        for run in series['runs']:
            us=run['render_us']
            require((run['width'],run['quality'])==(320,0) and len(us)==70 and min(us)>0,
                    'paired settings')
            require(sum(us)==run['total_us'] and max(us)==run['worst_us'] and not run['input_drops'],
                    'paired summary')
            rates[board,run['style']]=throughput(us)
        first,last=[dict(zip(data['columns'],row)) for row in (series['start'],series['finish'])]
        require(last['frames']>first['frames'] and last['tick']>first['tick'], 'paired counters')
        require((last['area'],last['style'],last['quality'],last['width'])==(0,2,0,320),
                'paired final view')
    for i,name in enumerate(STYLE):
        x,y=rates['COM14',i],rates['COM19',i]
        lines.append(f'| {name} | {x:.3f} | {y:.3f} | {100*(y/x-1):+.3f}% |')
    return '\n'.join(lines)


if __name__ == '__main__':
    report = tables(json.loads(SOURCE.read_bytes()))
    print(report)
    require(report in REPORT.read_text(encoding='utf8'), 'committed tables differ from measurements')
