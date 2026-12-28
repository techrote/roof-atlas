"""Compare resident Roof Atlas 007, 008 and 009 benchmarks on one or two CYDs.

No flash, reset commands, area changes or NVS updates. Keep both boards in
the same room, at the same seed and in the same orientation for comparisons.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor, as_completed
import json
from pathlib import Path
from threading import Barrier, BrokenBarrierError, Event
import time

STYLES=('stone','neon','hybrid')
QUALITIES=('auto','third','half','native')
COUNTERS=('style quality width area edition seed pack frames tick overflows input_drops '
          'steps_dropped save_errors writes batches touch_ready nvs restored pending '
          'overlay preview roof moons aligned can_conduct divisor '
          'segments faces min_heap free_heap largest_dma largest_8bit stack_margin workspace '
          'touch_gap_us input_p95_ms worst_us total_us render_us').split()


def schedule(n,styles,qualities,cross=False,lockstep=False):
    """A shared baseline, then disjoint cells or all cells on both boards."""
    if lockstep and not cross:raise ValueError('--lockstep requires --cross')
    jobs = [[] for _ in range(n)]
    # Compare the first cell directly before pooling different boards' results.
    cells = [(s,q) for q in qualities for s in styles]
    for i,job in enumerate(jobs):
        job.append(cells[0])
        rest = cells[1:] if cross else cells[1+i::n]
        job.extend(rest if i==0 or lockstep else reversed(rest))
    return jobs


class Board:
    def __init__(self,port,stop=None):
        import serial
        self.stop=stop or Event()
        self.serial=serial.Serial(None,115200,timeout=1,write_timeout=3)
        self.serial.dtr=self.serial.rts=False
        self.serial.port=port
        self.serial.open()
        self.serial.reset_input_buffer()

    def request(self,cmd,kind='OK'):
        self.serial.write((cmd+'\n').encode('ascii'))
        timed=cmd=='bench' or cmd.startswith('motion ')
        deadline=time.monotonic()+(90 if timed else 6)
        cancelling=False
        while time.monotonic()<deadline:
            if timed and self.stop.is_set() and not cancelling:
                self.serial.write(b'cancel\n')
                cancelling=True
                deadline=min(deadline,time.monotonic()+6)
            line=self.serial.readline().decode('ascii',errors='replace').strip()
            if not line:continue
            if line.startswith('ERR'):raise RuntimeError('Board rejected '+cmd)
            if timed and line.startswith('BENCH CANCELLED'):
                raise RuntimeError('BENCH CANCELLED')
            if line=='OK' and kind=='OK':return None
            if line.startswith('{'):
                record=json.loads(line)
                if record.get('type')==kind:return record
        if timed and not cancelling:self.serial.write(b'cancel\n')
        raise TimeoutError(cmd)

    def status(self):
        sample=self.request('status','status')
        if sample.get('build') not in ['roof-atlas/'+s for s in STYLES]:
            raise ValueError('Expected a running Roof Atlas board')
        if not sample.get('touch_ready') or not sample.get('nvs'):
            raise ValueError('Touch or storage unavailable')
        return sample

    def close(self):
        self.serial.close()


def profile(sample):
    edition=sample.get('edition',7)
    seed=sample.get('seed')
    if type(edition) is not int or edition not in (7,8,9,10):
        raise ValueError('Unsupported edition')
    if sample.get('city',0):
        raise ValueError('Leave Tideworks before running the campaign sweep')
    if edition>=8 and sample.get('preview',0)!=0:
        raise ValueError('Exit preview before running a sweep')
    if edition>=9 and (type(sample.get('pack')) is not int or not 0<=sample['pack']<=(10 if edition==10 else 9)):
        raise ValueError('Invalid or absent pack setting')
    if ('seed' in sample or edition>=8) and not (type(seed) is int and 0<=seed<2**32):
        raise ValueError('Invalid or missing seed')
    return edition,seed


def preflight(states):
    if len({(s['area'],s['width']) for s in states})!=1:
        raise ValueError('Use the same area and orientation on each board')
    seeds=[profile(s)[1] for s in states]
    if len(set(seeds)-{None})>1:raise ValueError('Seed mismatch')
    for s in states:
        if s.get('overlay',profile(s)[0]>=8):raise ValueError('Close all overlays')
    return 'single' if len(states)==1 else 'unknown' if None in seeds else 'matched'


def check(sample,expected,initial):
    if profile(sample)!=profile(initial):raise ValueError('Edition or seed changed')
    if sample.get('pack')!=initial.get('pack'):raise ValueError('Texture pack changed')
    if sample.get('overlay'):raise ValueError('Overlay opened')
    if tuple(sample[k] for k in ('style','quality','area','width'))!=expected:
        raise ValueError('Style, quality, area or orientation changed')


def timings(bench):
    us=bench['render_us']
    if (bench.get('cancelled') or bench['frames']!=70 or not isinstance(us,list) or len(us)!=70
        or not all(type(t) is int and t>0 for t in us) or sum(us)!=bench['total_us']
        or max(us)!=bench['worst_us'] or bench['input_drops']
        or bench.get('overflows',profile(bench)[0]>=8)):
        raise ValueError('Invalid, overflowing or interrupted benchmark')
    warm=us[1:]
    return dict(first_us=us[0],fps=70e6/sum(us),warm_fps=69e6/sum(warm),
                warm_p95_us=sorted(warm)[65],warm_max_us=max(warm))


def record(sample):
    # Never persist unknown status fields, device identities or port names.
    return {k:sample[k] for k in COUNTERS if k in sample and
            (type(sample[k]) in (int,bool) or (k=='render_us' and
             isinstance(sample[k],list) and all(type(t) is int for t in sample[k])))}


def run(board,initial,jobs,stream,stop=None,slot=1,gate=None):
    target=(initial['area'],initial['width'])
    results={}
    try:
        for s,q in jobs:
            if stop and stop.is_set():return
            board.request('style '+str(s))
            board.request('quality '+str(q))
            before=board.status()
            expected=(s,q,*target)
            check(before,expected,initial)
            if gate:
                # The slower worker may still be finishing the prior cell.
                # Release the bench commands only after both prechecks pass.
                try:gate.wait()
                except BrokenBarrierError:
                    if stop and stop.is_set():return
                    raise TimeoutError('Lockstep rendezvous timed out') from None
                if stop and stop.is_set():return
            bench=board.request('bench','benchmark')
            check(bench,expected,initial)
            metrics=timings(bench)
            after=board.status()
            check(after,expected,initial)
            if after['frames']<=before['frames'] or after['tick']<=before['tick']:
                raise ValueError('Live counters did not advance')
            for key in ('overflows','input_drops'):
                if after[key]!=before[key]:raise ValueError('Changed counter: '+key)
            if stop and stop.is_set():return
            row={'before':record(before),'bench':record(bench),'after':record(after)}
            stream.write(json.dumps(row)+'\n')
            stream.flush()
            attempt=1
            while (s,q,attempt) in results:attempt+=1
            results[s,q,attempt]=metrics
            print(f'Board {slot} / {profile(before)[0]:03}',STYLES[s],QUALITIES[q],
                  f"first {metrics['first_us']} us, warm {metrics['warm_fps']:.3f} FPS",flush=True)
        return results
    except BaseException:
        if stop:stop.set()
        if gate:gate.abort()
        raise
    finally:
        # The resident firmware accepts style/quality only while idle. A lost
        # connection can prevent restoration. Surface that failure to the user.
        board.request('style '+str(initial['style']))
        board.request('quality '+str(initial['quality']))
        check(board.status(),(initial['style'],initial['quality'],*target),initial)


def summary(states,runs):
    boards=[]
    for i,state in enumerate(states):
        edition,seed=profile(state)
        boards.append(dict(slot=i+1,edition=edition,inferred='edition' not in state,seed=seed,pack=state.get('pack',0),
                           cells=[dict(style=STYLES[s],quality=QUALITIES[q],pass_number=n,**metrics)
                                  for (s,q,n),metrics in runs[i].items()]))
    result=dict(area=states[0]['area'],width=states[0]['width'],boards=boards,
                seed_check=preflight(states))
    if len(boards)==2:
        a,b=sorted(range(2),key=lambda i:boards[i]['edition'])
        paired=[]
        for s,q,n in sorted(runs[a].keys() & runs[b].keys()):
            ref,other=runs[a][s,q,n],runs[b][s,q,n]
            paired.append(dict(style=STYLES[s],quality=QUALITIES[q],pass_number=n,
                               first_delta_us=other['first_us']-ref['first_us'],
                               warm_fps_pct=100*(other['warm_fps']/ref['warm_fps']-1),
                               warm_p95_delta_us=other['warm_p95_us']-ref['warm_p95_us']))
        result.update(reference_slot=a+1,candidate_slot=b+1,paired=paired)
    return result


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--ports',nargs='+',required=True)
    p.add_argument('--styles',nargs='+',choices=STYLES,default=STYLES)
    p.add_argument('--qualities',nargs='+',choices=QUALITIES,default=QUALITIES)
    p.add_argument('--cross',action='store_true',help='run all cells on each board')
    p.add_argument('--lockstep',action='store_true',
                   help='with --cross, use identical ordering and wait for both boards before each bench')
    p.add_argument('--out',type=Path,required=True,help='new private result directory')
    args=p.parse_args()
    if len(args.ports)>2 or len({port.casefold() for port in args.ports})!=len(args.ports):
        p.error('Choose one or two distinct serial ports')
    if args.lockstep and not args.cross:p.error('--lockstep requires --cross')
    if args.out.exists():p.error('Choose a fresh output directory')
    jobs=schedule(len(args.ports),[STYLES.index(s) for s in args.styles],
                  [QUALITIES.index(q) for q in args.qualities],args.cross,args.lockstep)
    boards=[];files=[];stop=Event()
    try:
        for port in args.ports:boards.append(Board(port,stop))
        states=[b.status() for b in boards]
        print('Seed check:',preflight(states))
        args.out.mkdir(parents=True)
        for n in range(len(boards)):
            files.append((args.out/f'board-{n+1}.jsonl').open('x',encoding='utf8'))
        gate=Barrier(len(boards),timeout=120) if args.lockstep and len(boards)>1 else None
        with ThreadPoolExecutor(max_workers=len(boards)) as pool:
            try:
                futures=[pool.submit(run,*job,stop,n,gate)
                         for n,job in enumerate(zip(boards,states,jobs,files),1)]
                for f in as_completed(futures):f.result()
            finally:
                stop.set()
                if gate:gate.abort()
        report=summary(states,[f.result() for f in futures])
        if args.lockstep:report['lockstep']=True
        (args.out/'summary.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf8')
        if report.get('paired'):
            print(f"Board {report['candidate_slot']} vs {report['reference_slot']}")
            for row in report['paired']:
                print(row['style'],row['quality'],f"first {row['first_delta_us']:+} us, "
                      f"warm FPS {row['warm_fps_pct']:+.2f}%")
    finally:
        for stream in files:stream.close()
        for b in boards:b.close()


if __name__=='__main__':main()
