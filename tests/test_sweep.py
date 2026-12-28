"""Offline protocol tests. No serial module or devices required."""
import io
import json
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import unittest
from threading import Barrier, Event
from unittest.mock import Mock,patch

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from sweep import Board,main,preflight,schedule,run,summary,timings


class Fake:
    def __init__(self,edition=7,seed=1):
        self.settings=dict(style=2,quality=0,area=0,width=320)
        self.meta={} if edition==7 else dict(edition=edition,seed=seed)
        self.frames=10
        self.invalid=self.window_overflow=False
        self.cancelled=False
        self.override={}

    def status(self):
        return dict(**self.settings,**self.meta,frames=self.frames,tick=self.frames*6,
                    overlay=0,overflows=5+int(self.window_overflow and self.frames>10),
                    input_drops=0,mac='private',device_id=999)

    def request(self,cmd,kind='OK'):
        if cmd=='bench':
            if self.cancelled:raise RuntimeError('BENCH CANCELLED')
            self.frames+=1
            us=[120000]+[32000 if self.meta else 40000]*69
            result={**self.settings,**self.meta,'frames':70,'render_us':us,
                    'total_us':sum(us),'worst_us':max(us),'input_drops':int(self.invalid)}
            if self.meta:result['overflows']=0
            return {**result,**self.override}
        key,val=cmd.split()
        if key not in ('style','quality'):raise ValueError(cmd)
        self.settings[key]=int(val)

    def close(self):pass


class Tests(unittest.TestCase):
    def test_matrix(self):
        matrix={(s,q) for s in range(3) for q in range(4)}
        single,=schedule(1,range(3),range(4))
        self.assertEqual(set(single),matrix)
        a,b=schedule(2,range(3),range(4))
        self.assertEqual(set(a)|set(b),matrix)
        self.assertEqual(set(a)&set(b),{(0,0)})
        for jobs in schedule(2,range(3),range(4),True):
            self.assertEqual(set(jobs),matrix)
            self.assertEqual(len(jobs),12)
        a,b=schedule(2,range(3),range(4),True,True)
        self.assertEqual(a,b)
        self.assertEqual(schedule(1,range(3),range(4),True,True),[a])
        with self.assertRaises(ValueError):schedule(2,[0],[1],False,True)

    def test_restore(self):
        for failure in ('invalid','window_overflow','cancelled',None):
            b=Fake()
            initial=b.status()
            output=io.StringIO()
            output.name='offline'
            if failure:
                setattr(b,failure,True)
                with self.assertRaises((ValueError,RuntimeError)):
                    run(b,initial,[(0,3)],output)
                self.assertEqual(output.getvalue(),'')
            else:
                run(b,initial,[(0,3)],output)
                self.assertEqual(json.loads(output.getvalue())['bench']['quality'],3)
            self.assertEqual(b.settings,dict(style=2,quality=0,area=0,width=320))

    def test_mixed_cross_reversed_order(self):
        boards=[Fake(8),Fake()]
        states=[b.status() for b in boards]
        jobs=schedule(2,[0,1,2],[0],True)
        runs=[]
        for i,b in enumerate(boards):
            out=io.StringIO()
            runs.append(run(b,states[i],jobs[i],out,slot=i+1))
            self.assertNotIn('private',out.getvalue())
            self.assertNotIn('device_id',out.getvalue())
        report=summary(states,runs)
        self.assertEqual(report['seed_check'],'unknown')
        self.assertEqual(report['reference_slot'],2)
        self.assertTrue(report['boards'][1]['inferred'])
        self.assertEqual(report['boards'][0]['edition'],8)
        self.assertEqual(len(report['paired']),3)
        for row in report['paired']:
            self.assertAlmostEqual(row['warm_fps_pct'],25)
            self.assertEqual(row['warm_p95_delta_us'],-8000)
        self.assertNotIn('private',json.dumps(report))

    def test_status(self):
        a=Fake(8).status()
        self.assertEqual(preflight([a,a]),'matched')
        self.assertEqual(preflight([Fake().status()]),'single')
        for change in [dict(area=1),dict(width=240),dict(seed=2),dict(seed=None),
                       dict(edition=9),dict(overlay=1),dict(preview=1)]:
            with self.assertRaises(ValueError):preflight([a,{**a,**change}])

    def test_materials(self):
        b=Fake(9)
        b.meta.update(pack=1)
        initial=b.status()
        self.assertEqual(preflight([initial,Fake(8).status()]),'matched')
        out=io.StringIO()
        runs=run(b,initial,[(0,0)],out)
        self.assertEqual(summary([initial],[runs])['boards'][0]['pack'],1)
        self.assertEqual(json.loads(out.getvalue())['bench']['pack'],1)
        for setting in [True,-1,10,None]:
            with self.assertRaises(ValueError):preflight([dict(initial,pack=setting)])
        self.assertEqual(preflight([dict(initial,edition=10,pack=10)]),'single')
        with self.assertRaises(ValueError):preflight([dict(initial,edition=10,pack=11)])
        b.override={'pack':2}
        with self.assertRaises(ValueError):run(b,initial,[(0,0)],io.StringIO())

    def test_cross_cli(self):
        with TemporaryDirectory() as temp:
            out=Path(temp)/'results'
            args=['sweep','--ports','a-private','b-private','--cross','--out',str(out),
                  '--styles','hybrid','--qualities','auto','half']
            with patch.object(sys,'argv',args),patch('sweep.Board',side_effect=[Fake(),Fake(8)]):
                main()
            report=json.loads((out/'summary.json').read_text())
            self.assertEqual(report['candidate_slot'],2)
            self.assertEqual(len(report['paired']),2)
            self.assertEqual(len(list(out.glob('*.jsonl'))),2)
            for path in out.iterdir():self.assertNotIn('private',path.read_text())

    def test_interrupt(self):
        for change in [dict(edition=7),dict(seed=2),dict(cancelled=True),dict(preview=1),
                       dict(overflows=1),dict(frames=69),dict(worst_us=1)]:
            b=Fake(8);stop=Event();output=io.StringIO()
            b.override=change
            with self.assertRaises(ValueError):run(b,b.status(),[(0,1)],output,stop)
            self.assertTrue(stop.is_set())
            self.assertEqual(output.getvalue(),'')
            self.assertEqual((b.settings['style'],b.settings['quality']),(2,0))
        b=Board.__new__(Board)
        b.stop=Event();b.stop.set()
        b.serial=Mock()
        b.serial.readline.return_value=b'BENCH CANCELLED\n'
        with self.assertRaisesRegex(RuntimeError,'CANCELLED'):b.request('bench','benchmark')
        b.serial.write.assert_called_with(b'cancel\n')

    def test_lockstep(self):
        boards=[Fake(),Fake(8)]
        ready=[0,0]
        def hook(i):
            board=boards[i]
            status,request=board.status,board.request
            def sample():
                ready[i]+=1
                return status()
            def command(cmd,kind='OK'):
                if cmd=='bench':
                    # Initial status and one before each pass, plus an after
                    # for each completed pass. Both must have reached here.
                    self.assertGreaterEqual(min(ready),2*(board.frames-9))
                return request(cmd,kind)
            board.status,board.request=sample,command
        hook(0);hook(1)
        with TemporaryDirectory() as temp:
            out=Path(temp)/'dual'
            args=['sweep','--ports','a','b','--cross','--lockstep','--out',str(out),
                  '--styles','neon','hybrid','stone','--qualities','third']
            with patch.object(sys,'argv',args),patch('sweep.Board',side_effect=boards):
                main()
            r=json.loads((out/'summary.json').read_text())
            self.assertTrue(r['lockstep'])
            for board in r['boards']:
                self.assertEqual([c['style'] for c in board['cells']],['neon','hybrid','stone'])

    def test_lockstep_abort(self):
        for failure in ('cancelled','preview','interrupt'):
            boards=[Fake(),Fake(8)]
            states=[b.status() for b in boards]
            gate=Barrier(2,timeout=2)
            stop=Event()
            if failure=='cancelled':boards[1].cancelled=True
            else:
                original=boards[1].status
                def fail_once():
                    boards[1].status=original
                    if failure=='interrupt':raise KeyboardInterrupt
                    return dict(original(),preview=1)
                boards[1].status=fail_once
            with ThreadPoolExecutor(max_workers=2) as pool:
                futures=[pool.submit(run,b,states[i],[(0,1),(1,3)],io.StringIO(),stop,i+1,gate)
                         for i,b in enumerate(boards)]
                error={'cancelled':RuntimeError,'preview':ValueError,'interrupt':KeyboardInterrupt}
                with self.assertRaises(error[failure]):futures[1].result(timeout=3)
                futures[0].result(timeout=3)
            self.assertTrue(stop.is_set() and gate.broken)
            for board in boards:
                self.assertEqual((board.settings['style'],board.settings['quality']),(2,0))

    def test_motion_receipts(self):
        from motion import report, validated
        from contextlib import redirect_stdout
        files=sorted((Path(__file__).resolve().parents[1]/'docs/evidence').glob('motion-*.json'))
        self.assertTrue(files)
        for path in files:
            record=json.loads(path.read_bytes())
            self.assertEqual(set(record),{'format','measurements'})
            with redirect_stdout(io.StringIO()):
                self.assertEqual(report(record),record['measurements'])
            row=record['measurements'][0]
            row['contacts']=1
            with self.assertRaises(ValueError):
                validated(record)
            row['contacts']=0
            row['parts'][1]['timing_us'][0]=10**8
            with self.assertRaises(ValueError):
                validated(record)

    def test_warm(self):
        b=Fake(8).request('bench')
        us=[1000,*range(1,70)]
        t=timings(dict(b,render_us=us,total_us=sum(us),worst_us=max(us)))
        self.assertEqual(t['first_us'],1000)
        self.assertEqual(t['warm_max_us'],69)
        self.assertEqual(t['warm_p95_us'],66)
        self.assertEqual(t['warm_fps'],69e6/sum(us[1:]))
        del b['overflows']
        with self.assertRaises(ValueError):timings(b)


if __name__=='__main__':unittest.main()
