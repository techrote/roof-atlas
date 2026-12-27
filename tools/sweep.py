"""Run 007's built-in benchmark on one or two already-running CYDs.

No flash, reset commands, area changes or NVS updates. Keep both boards in
the same room, at the same seed and in the same orientation for comparisons.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
import time

STYLES=('stone','neon','hybrid')
QUALITIES=('auto','third','half','native')


def schedule(n,styles,qualities,cross=False):
    """A shared baseline, then disjoint cells or all cells on both boards."""
    jobs = [[] for _ in range(n)]
    # Compare the first cell directly before pooling different boards' results.
    cells = [(s,q) for q in qualities for s in styles]
    for i,job in enumerate(jobs):
        job.append(cells[0])
        rest = cells[1:] if cross else cells[1+i::n]
        job.extend(rest if i==0 else reversed(rest))
    return jobs


class Board:
    def __init__(self,port):
        import serial
        self.serial=serial.Serial(None,115200,timeout=1,write_timeout=3)
        self.serial.dtr=self.serial.rts=False
        self.serial.port=port
        self.serial.open()
        self.serial.reset_input_buffer()

    def request(self,cmd,kind='OK'):
        self.serial.write((cmd+'\n').encode('ascii'))
        start=time.monotonic()
        while time.monotonic()-start<(90 if cmd=='bench' else 6):
            line=self.serial.readline().decode('ascii',errors='replace').strip()
            if not line:continue
            if line.startswith(('ERR','BENCH CANCELLED')):
                raise RuntimeError(line)
            if line=='OK' and kind=='OK':return None
            if line.startswith('{'):
                record=json.loads(line)
                if record.get('type')==kind:return record
        raise TimeoutError(cmd)

    def status(self):
        sample=self.request('status','status')
        if sample.get('build') not in ['roof-atlas/'+s for s in STYLES]:
            raise ValueError('Expected a running Roof Atlas 007 board')
        if not sample.get('touch_ready') or not sample.get('nvs'):
            raise ValueError('Touch or storage unavailable')
        return sample

    def close(self):
        self.serial.close()


def check(sample,expected):
    if tuple(sample[k] for k in ('style','quality','area','width'))!=expected:
        raise ValueError('Style, quality, area or orientation changed')


def run(board,initial,jobs,stream):
    target=(initial['area'],initial['width'])
    try:
        for s,q in jobs:
            board.request('style '+str(s))
            board.request('quality '+str(q))
            before=board.status()
            expected=(s,q,*target)
            check(before,expected)
            bench=board.request('bench','benchmark')
            check(bench,expected)
            us=bench['render_us']
            if (bench['frames']!=70 or len(us)!=70 or min(us)<=0 or sum(us)!=bench['total_us']
                or max(us)!=bench['worst_us'] or bench['input_drops']):
                raise ValueError('Invalid or interrupted benchmark')
            after=board.status()
            check(after,expected)
            if after['frames']<=before['frames'] or after['tick']<=before['tick']:
                raise ValueError('Live counters did not advance')
            row={'before':before,'bench':bench,'after':after}
            stream.write(json.dumps(row)+'\n')
            stream.flush()
            print(stream.name,STYLES[s],QUALITIES[q],f"{70e6/sum(us):.3f} FPS",flush=True)
    finally:
        # The resident firmware accepts style/quality only while idle. A lost
        # connection can prevent restoration. Surface that failure to the user.
        board.request('style '+str(initial['style']))
        board.request('quality '+str(initial['quality']))
        check(board.status(),(initial['style'],initial['quality'],*target))


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--ports',nargs='+',required=True)
    p.add_argument('--styles',nargs='+',choices=STYLES,default=STYLES)
    p.add_argument('--qualities',nargs='+',choices=QUALITIES,default=QUALITIES)
    p.add_argument('--cross',action='store_true',help='run all cells on each board')
    p.add_argument('--out',type=Path,required=True,help='new private result directory')
    args=p.parse_args()
    if len(args.ports)>2 or len({port.casefold() for port in args.ports})!=len(args.ports):
        p.error('Choose one or two distinct serial ports')
    if args.out.exists():p.error('Choose a fresh output directory')
    jobs=schedule(len(args.ports),[STYLES.index(s) for s in args.styles],
                  [QUALITIES.index(q) for q in args.qualities],args.cross)
    boards=[];files=[]
    try:
        for port in args.ports:boards.append(Board(port))
        states=[b.status() for b in boards]
        if len({(s['area'],s['width']) for s in states})!=1:
            p.error('Use the same area and orientation on each board')
        args.out.mkdir(parents=True)
        for n in range(len(boards)):
            files.append((args.out/f'board-{n+1}.jsonl').open('x',encoding='utf8'))
        with ThreadPoolExecutor(max_workers=len(boards)) as pool:
            futures=[pool.submit(run,*job) for job in zip(boards,states,jobs,files)]
            for f in futures:f.result()
    finally:
        for stream in files:stream.close()
        for b in boards:b.close()


if __name__=='__main__':main()
