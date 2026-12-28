"""Live Roof Atlas endurance test on two running CYDs, without writes or resets.

The serial controls only change the runtime renderer, quality and orientation.
Leave both boards on the same district entrance, with no overlays open.
"""
from concurrent.futures import ThreadPoolExecutor
import argparse
import json
from pathlib import Path
import time

from sweep import Board, STYLES, preflight, check, record

# Match the original COM14 run. Interleave orientations and finish in Hybrid.
ORDER=((240,0),(320,1),(240,2),(320,0),(240,1),(320,2))
POLL=(0,*range(150,301,15))


def configure(board,initial,style,width,quality):
    state=board.status()
    if state['width']!=width:
        board.request('rotate')
    if state['style']!=style:
        board.request(f'style {style}')
    if state['quality']!=quality:
        board.request(f'quality {quality}')
    check(board.status(),(style,quality,initial['area'],width),initial)


def snapshot(board):
    start=time.monotonic()
    s=board.status()
    end=time.monotonic()
    return (start+end)/2,end-start,s


def validate(s,previous,initial,width,style):
    check(s,(style,0,initial['area'],width),initial)
    if s['divisor']!=1:
        raise ValueError('Scene did not settle to native')
    if any(s[k]<=previous[k] for k in ('frames','tick')):
        raise ValueError('Counter stalled or reset')
    if any(s[k]!=initial[k] for k in ('batches','writes')):
        raise ValueError('Unexpected contact or checkpoint write')


def measure(boards,initial,path,order=ORDER,poll=POLL):
    previous=initial[:]
    # One shared host clock. Concurrent serial requests bracket each interval.
    with ThreadPoolExecutor(max_workers=len(boards)) as pool, path.open('x',encoding='utf8') as out:
        try:
            for block,(width,style) in enumerate(order):
                jobs=[pool.submit(configure,b,s,style,width,0) for b,s in zip(boards,initial)]
                for job in jobs:job.result()
                time.sleep(1.5)
                start=time.monotonic()
                for at in poll:
                    time.sleep(max(0,start+at-time.monotonic()))
                    jobs=[pool.submit(snapshot,b) for b in boards]
                    pair=[]
                    for i,job in enumerate(jobs):
                        mid,delay,s=job.result()
                        validate(s,previous[i],initial[i],width,style)
                        pair.append(dict(elapsed_s=round(mid-start,6),reply_s=round(delay,6),data=record(s)))
                        previous[i]=s
                    out.write(json.dumps(dict(block=block,scheduled=at,boards=pair))+'\n')
                    out.flush()
                    if at in (0,150,300):
                        print(block,STYLES[style],width,at,
                              [(s['frames'],s['tick'],s['free_heap'],s['steps_dropped'],
                                s['input_drops'],s['overflows']) for s in previous],flush=True)
        finally:
            jobs=[pool.submit(configure,b,s,s['style'],s['width'],s['quality'])
                  for b,s in zip(boards,initial)]
            for job in jobs:job.result()


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--ports',nargs=2,required=True)
    parser.add_argument('--out',type=Path,required=True,help='new private JSONL file')
    args=parser.parse_args()
    if args.ports[0].casefold()==args.ports[1].casefold():
        parser.error('Use distinct serial ports')
    if args.out.exists():parser.error('Choose a new filename')
    boards=[]
    try:
        for port in args.ports:boards.append(Board(port))
        initial=[b.status() for b in boards]
        print('Seed check:',preflight(initial),flush=True)
        if any(s.get('pending') for s in initial):
            raise ValueError('Wait for the checkpoint to finish')
        measure(boards,initial,args.out)
    finally:
        for b in boards:b.close()


if __name__=='__main__':main()
