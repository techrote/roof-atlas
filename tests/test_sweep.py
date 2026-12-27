"""Offline protocol tests. No serial module or devices required."""
import io
import json
from pathlib import Path
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from sweep import schedule,run


class Fake:
    def __init__(self):
        self.settings=dict(style=2,quality=0,area=0,width=320)
        self.frames=10
        self.invalid=False
        self.cancelled=False

    def status(self):
        return {**self.settings,'frames':self.frames,'tick':self.frames*6}

    def request(self,cmd,kind='OK'):
        if cmd=='bench':
            if self.cancelled:raise RuntimeError('BENCH CANCELLED')
            self.frames+=1
            return {**self.settings,'frames':70,'render_us':[40000]*70,
                    'total_us':2800000,'worst_us':40000,'input_drops':int(self.invalid)}
        key,val=cmd.split()
        if key not in ('style','quality'):raise ValueError(cmd)
        self.settings[key]=int(val)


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

    def test_restore(self):
        for failure in ('invalid','cancelled',None):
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


if __name__=='__main__':unittest.main()
