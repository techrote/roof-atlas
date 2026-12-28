"""Offline checks for the 32×32 pattern library, independent of any pack."""
import hashlib
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from patterns import PATTERNS


NAMES = set("""
ashlar flagstone fluted brass patina pane inlay basalt lichen circuit lattice etched
weave scaled marble ripple crystal roots canopy sundial starfield ceramic conduit slate
""".split())
FLOODLINE = set("""
concrete oilglaze rivets cladding runoff smoked crossing asphalt occupied
""".split())
ROOTBOUND = set("""
ironwood spall collar splines blister bottle tread taproot spores
""".split())
OXIDE = set("""
bulkhead dockplate flange girder condenser sluice catwalk bitumen algae
""".split())

# Concatenate the raw 32×32 tiles in alphabetical order, one byte per light
# sample, low y first. Color, repeat and material assignments do not enter here.
REFERENCE = {
    0: '242b69f45b6ba3f16b181b23dd934310686c80b5d497a7d6b3c8fab17ee20718',
    1: 'ff86bf46aa1aed720f9d3ca241bc42769596681eea5a2628146c00b4d6b1b738',
    8293: '90884063d0ff0b41a307dc853237256606415ea3094f4b40cb983b77058a1870',
    0xffffffff: '34af25077a8830b5bbb13cf3e5773a3368a3ef24e2e3296d4b7f1bd3fa58ec8f',
}
# A separate reference keeps the original 24 motifs independently verifiable.
FLOODLINE_REFERENCE = {
    0: 'a5e275dc6d426e38ef12cad83323ede3abfd8afa2787fc3aac14ec32b4ef40b3',
    1: '2c0dd50f764134d845b53473b5fb7c18851ed6ad74b15c765a0a4bd342f20684',
    8293: '31bb868e3103658bc1f3c7c1ed51af2fca5fac1bd72e53e6b33208c770baabe6',
    0xffffffff: '1b5e63537475bdde49211e0ed64c46fc9676bc33b567587f27e5b20aa3fac42d',
}
ROOTBOUND_REFERENCE = {
    0: '7af2ad5186a53b2743eb465957eed1497647ffb57e2e2763c9f2fd2980f04036',
    1: '6c694a609ede57f8a9f706d18424f3954a7aed0c45864eeccf49a3c25eee6c15',
    8293: 'c621e993b193529868269ad1046aafcaa255839f780d7e2cb4b4c20819f3fa35',
    0xffffffff: '29ee3b60c60e8a7498903fcf57deba0b0cd4dd220404c8e6d7028a02f7a57af4',
}
OXIDE_REFERENCE = {
    0: '0e83368fae1373932d5ebfd95c2edfd79256649ef0c2a2b7ec8e586d445ee8e8',
    1: 'e99cecea672156e265a44ef9976b69a53585307583fcfd9e93bfe109eb6c7b6e',
    8293: 'f240ddfedce08b38de0133e0a75a80a6d92f2cf468fe27610efa2e2ac1c46f94',
    0xffffffff: '7d91351a3f222f9fe2be36b1f81a7dc1e49912df6746bd1277eb0efa1d3f1742',
}


def levels(tile, size):
    step = 32 // size
    area = step * step
    for y in range(0, 32, step):
        for x in range(0, 32, step):
            total = sum(sum(tile[j*32+x:j*32+x+step]) for j in range(y, y+step))
            yield (total + area // 2) // area


class PatternTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tiles = {
            seed: {
                name: [fn(x, y, seed) for y in range(32) for x in range(32)]
                for name, fn in sorted(PATTERNS.items())
            }
            for seed in REFERENCE
        }

    def test_registry_and_reference_samples(self):
        self.assertEqual(set(PATTERNS), NAMES | FLOODLINE | ROOTBOUND | OXIDE |
                         {'labdoor','grate','channel','laminate','frond'})
        self.assertEqual(REFERENCE.keys(), FLOODLINE_REFERENCE.keys())
        self.assertEqual(REFERENCE.keys(), ROOTBOUND_REFERENCE.keys())
        self.assertEqual(REFERENCE.keys(), OXIDE_REFERENCE.keys())
        for seed, tiles in self.tiles.items():
            with self.subTest(seed=seed):
                self.assertEqual(len({bytes(t) for t in tiles.values()}), len(PATTERNS))
                for names, refs in ((NAMES, REFERENCE), (FLOODLINE, FLOODLINE_REFERENCE),
                                    (ROOTBOUND, ROOTBOUND_REFERENCE), (OXIDE, OXIDE_REFERENCE)):
                    data = b''.join(bytes(tiles[name]) for name in sorted(names))
                    self.assertEqual(hashlib.sha256(data).hexdigest(), refs[seed])

    def test_integer_range_and_reduced_detail(self):
        for seed, tiles in self.tiles.items():
            for name, t in tiles.items():
                with self.subTest(seed=seed, pattern=name):
                    self.assertTrue(all(type(v) is int and 0 <= v <= 15 for v in t))
                    self.assertTrue(6 * 1024 <= sum(t) <= 10 * 1024)
                    for size, minimum in ((32, 10), (16, 8), (8, 4), (4, 1)):
                        block = list(levels(t, size))
                        self.assertEqual(len(block), size * size)
                        self.assertGreaterEqual(max(block) - min(block), minimum, size)

    def test_repeat_at_edges_and_interior(self):
        for name, fn in PATTERNS.items():
            with self.subTest(pattern=name):
                # Reverse traversal and signed coordinates catch order dependence
                # and mismatched periods for neighboring tiles.
                tile = self.tiles[8293][name]
                for i in range(1023, -1, -1):
                    x, y = i % 32, i // 32
                    self.assertEqual(fn(x-32, y, 8293), tile[i])
                    self.assertEqual(fn(x, y+32, 8293), tile[i])
                    self.assertEqual(fn(x+96, y-64, 8293), tile[i])

    def test_seed_changes_the_art(self):
        for name in NAMES | FLOODLINE | ROOTBOUND | OXIDE:
            with self.subTest(pattern=name):
                variants = {bytes(t[name]) for t in self.tiles.values()}
                self.assertEqual(len(variants), len(REFERENCE))


if __name__ == '__main__':
    unittest.main()
