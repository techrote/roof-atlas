"""Check temporary visits and measure the aligned Orrery on one running CYD."""
import argparse
from datetime import datetime,timezone
import json
from pathlib import Path
import time

from sweep import Board,STYLES,record

GLOBAL=('batches','writes','save_errors','input_drops','overflows')


def require(ok,reason):
    if not ok:raise ValueError(reason)


def trial(board,path,park=False):
    """Start in Hybrid landscape Auto at a fresh Hall. Keep campaign data in RAM."""
    visiting=False
    baseline=None
    def sample(label,stage,style=2,width=320):
        nonlocal baseline
        t=time.monotonic()
        s=board.status()
        end=time.monotonic()
        require(s.get('edition',0)>=8 and 'preview' in s,'Need firmware with serial roof visits')
        if baseline is None:baseline=s
        require(all(s.get(k)==baseline.get(k) for k in ('build','edition','seed','pack')),'Build or scene settings changed')
        require(all(s[k]==baseline[k] for k in GLOBAL),'Unexpected input, write, error or overflow')
        require((s['preview'],s['quality'],s['style'],s['width'])==(stage,0,style,width),'Check stage, style, Auto and orientation')
        require((s['area'],s['roof'],s['moons'],s['aligned'],s['can_conduct'])==
                (0,int(stage>0),min(stage,8),int(stage==9),int(stage==8)),'Unexpected district or moon state')
        require(not s['pending'] and not s['overlay'] and s['divisor']==1,'Wait for saves and sampling to settle')
        require(s['segments']>0 and s['faces']>0,'Missing geometry')
        now=datetime.now(timezone.utc).isoformat(timespec='milliseconds')
        output.write(json.dumps(dict(label=label,utc=now,mid=(t+end)/2,reply=end-t,data=record(s)))+'\n')
        output.flush()
        print(label,stage,STYLES[style],width,s['frames'],s['tick'],s['free_heap'],s['steps_dropped'],flush=True)
        return s

    def moving(a,b):
        require(b['frames']>a['frames'] and b['tick']>a['tick'],'Counter stalled or reset')

    with path.open('x',encoding='utf8') as output:
        current=sample('initial',0)
        try:
            for stage in (1,8,9):
                board.request(f'orrery {stage}')
                visiting=True
                time.sleep(1.2)
                first=sample('visit',stage)
                board.request('rotate')
                time.sleep(2)
                moving(first,sample('portrait',stage,2,240))
                board.request('return')
                visiting=False
                time.sleep(1.5)
                previous,current=current,sample('resumed',0)
                moving(previous,current)

            board.request('orrery 9')
            visiting=True
            time.sleep(2)
            for i in range(3):
                board.request(f'style {i}')
                time.sleep(1.5)
                first=sample('start',9,i)
                time.sleep(60)
                moving(first,sample('end',9,i))
            time.sleep(1)
            if park:
                sample('parked',9)
                visiting=False
            else:
                board.request('return')
                visiting=False
                time.sleep(1.5)
                moving(current,sample('resumed',0))
        finally:
            if visiting:board.request('return')


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--port',required=True)
    parser.add_argument('--out',type=Path,required=True,help='new private JSONL path')
    parser.add_argument('--park',action='store_true',help='leave a temporary aligned Hybrid visit running')
    args=parser.parse_args()
    board=Board(args.port)
    try:trial(board,args.out,args.park)
    finally:board.close()


if __name__=='__main__':main()
