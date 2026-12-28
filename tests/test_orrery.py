"""Offline checks of the roof trial and its cleanup on interrupted visits."""
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from orrery import trial


class Fake:
    def __init__(self):
        self.width=320
        self.stage=self.frames=0
        self.style=2
        self.error=False

    def request(self,cmd):
        if cmd=='return':
            assert self.stage
            self.stage,self.width,self.style=0,320,2
        elif cmd=='rotate':self.width=560-self.width
        elif cmd.startswith('style '):self.style=int(cmd[-1])
        elif cmd.startswith('orrery '):
            assert not self.stage
            self.stage=int(cmd[-1])
        else:raise ValueError(cmd)

    def status(self):
        self.frames+=5
        return dict(edition=8,seed=1,mac='private',preview=self.stage,style=self.style,
                    width=self.width,quality=0,area=0,roof=int(self.stage>0),moons=min(8,self.stage),
                    aligned=int(self.stage==9),can_conduct=int(self.stage==8),overlay=0,divisor=1,
                    pending=0,segments=100,faces=1000,frames=self.frames,tick=self.frames*5,
                    batches=int(self.error and self.stage==8),free_heap=200000,writes=0,overflows=0,
                    input_drops=0,steps_dropped=0,save_errors=0)


class Orrery(unittest.TestCase):
    @patch('orrery.time.sleep')
    def test_visit(self,sleep):
        for mode in ('park','return','interrupt'):
            with TemporaryDirectory() as d:
                path=Path(d)/'trial'
                b=Fake()
                if mode=='interrupt':
                    b.error=True
                    with self.assertRaisesRegex(ValueError,'input'):trial(b,path,True)
                else:
                    trial(b,path,mode=='park')
                    rows=[json.loads(line) for line in path.read_text().splitlines()]
                    self.assertEqual(len(rows),17)
                    self.assertEqual([r['data']['style'] for r in rows if r['label']=='end'],[0,1,2])
                self.assertEqual((b.stage,b.style,b.width),(9 if mode=='park' else 0,2,320))
                self.assertNotIn('private',path.read_text())
                with self.assertRaises(FileExistsError):trial(b,path,True)


if __name__=='__main__':unittest.main()
