"""Exercise paired live sampling, input detection and setting restoration offline."""
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from endurance import measure


class MockBoard:
    def __init__(self,edition):
        self.state=dict(area=0,style=2,width=320,quality=3,tick=20,frames=1,divisor=1,
                        free_heap=200000,steps_dropped=0,input_drops=0,overflows=0,
                        batches=0,writes=0,mac='must not be recorded')
        if edition==8:self.state.update(edition=8,seed=1,preview=0,overlay=0)
        self.touch=False

    def status(self):
        self.state['tick']+=10
        self.state['frames']+=1
        if self.touch:self.state['batches']+=1
        return self.state.copy()

    def request(self,cmd):
        if cmd=='rotate':self.state['width']=560-self.state['width']
        else:
            name,value=cmd.split()
            self.state[name]=int(value)


class Endurance(unittest.TestCase):
    @patch('endurance.time.sleep')
    def test_pair(self,sleep):
        for touched in (False,True):
            with TemporaryDirectory() as tmp:
                target=Path(tmp)/'live.jsonl'
                boards=[MockBoard(7),MockBoard(8)]
                initial=[b.status() for b in boards]
                boards[1].touch=touched
                if touched:
                    with self.assertRaisesRegex(ValueError,'contact'):
                        measure(boards,initial,target)
                else:
                    measure(boards,initial,target)
                    rows=[json.loads(line) for line in target.read_text().splitlines()]
                    self.assertEqual(len(rows),72)
                    for row in rows:
                        a,b=[x['data'] for x in row['boards']]
                        self.assertNotIn('mac',a)
                        self.assertNotIn('mac',b)
                        self.assertEqual(a['width'],b['width'])
                        self.assertEqual(a['style'],b['style'])
                        self.assertEqual(a['quality'],0)
                        self.assertEqual(b['quality'],0)
                for old,board in zip(initial,boards):
                    for k in ('style','quality','width'):
                        self.assertEqual(old[k],board.state[k])


if __name__=='__main__':unittest.main()
