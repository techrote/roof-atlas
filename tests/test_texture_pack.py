"""Offline tests of the material library format and generated C++ asset."""
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
import texture_pack as tp


def library():
    return tp.parse(tp.SOURCE.read_text(encoding='utf-8'))


class TexturePack(unittest.TestCase):
    def test_nibbles_and_mips(self):
        pixels=[(x+3*y)%16 for y in range(32) for x in range(32)]
        data=tp.encode(pixels)
        self.assertEqual(len(data),680)
        self.assertEqual(data[0],0x10)
        # An independent decode of every texel, including exact half steps.
        offset=0
        for size in (32,16,8,4):
            k=32//size
            for j in range(size**2):
                x,y=(j%size)*k,(j//size)*k
                total=sum(pixels[r*32+c] for r in range(y,y+k) for c in range(x,x+k))
                expect=int(total/(k*k)+.5)
                self.assertEqual(data[offset+j//2]>>(4*(j%2))&15,expect)
            offset+=size*size//2
        for bad in [pixels[:-1],pixels+[1],[16]*1024,[-1]*1024,[True]*1024]:
            with self.assertRaises(ValueError):tp.encode(bad)

    def test_reuse_and_seed(self):
        doc=library()
        tiles,ids=tp.compile_tiles(doc)
        self.assertEqual(len(ids),9)
        self.assertLessEqual(len(tiles)*tp.TILE_BYTES,38*1024)
        self.assertEqual(tp.header(doc),tp.OUTPUT.read_bytes())
        for p in doc['packs']:
            p['materials']['Rock']['color']='#123456'
        self.assertEqual((tiles,ids),tp.compile_tiles(doc))
        self.assertNotEqual(tp.header(doc),tp.OUTPUT.read_bytes())
        doc['seed']^=1
        self.assertNotEqual(tiles,tp.compile_tiles(doc)[0])
        with patch.object(tp,'MAX_TILE_BYTES',len(tiles)*680-1):
            with self.assertRaisesRegex(ValueError,'38 KiB'):tp.validate(doc)

    def test_contract(self):
        with self.assertRaises(ValueError):tp.parse('{"id":"a","id":"b"}')
        for field,value in [('color','fff'),('pattern','missing'),('repeat',True),
                            ('repeat',3),('contrast',9),('contrast',-1),('extra',0)]:
            doc=library()
            doc['packs'][0]['materials']['Rock'][field]=value
            with self.assertRaises(ValueError):tp.validate(doc)
        for key in tp.RESERVED:
            doc=library()
            doc['packs'][0]['materials'][key]={}
            with self.assertRaises(ValueError):tp.validate(doc)
        for field,value in [('version',2),('seed',2**32),('seed',-1),('seed',False),
                            ('districts',[]),('districts',['missing']*9),('packs',[])]:
            with self.assertRaises(ValueError):tp.validate({**library(),field:value})
        for field,value in [('id','bad/id'),('name','Classic'),('name','auto'),
                            ('name','a'*17),('name','"')]:
            doc=library()
            doc['packs'][0][field]=value
            with self.assertRaises(ValueError):tp.validate(doc)
        doc=library()
        doc['packs'].append(doc['packs'][0])
        with self.assertRaises(ValueError):tp.validate(doc)

    def test_check_does_not_rewrite(self):
        with TemporaryDirectory() as tmp:
            path=Path(tmp)/'tiles.h'
            args=[sys.executable,tp.__file__,'--output',str(path)]
            subprocess.run(args,check=True,capture_output=True)
            self.assertEqual(path.read_bytes(),tp.OUTPUT.read_bytes())
            path.write_bytes(b'stale')
            result=subprocess.run(args+['--check'],capture_output=True)
            self.assertNotEqual(result.returncode,0)
            self.assertIn(b'stale tile header',result.stderr)
            self.assertEqual(path.read_bytes(),b'stale')


if __name__=='__main__':unittest.main()
