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

# Concatenate the raw 32×32 tiles in alphabetical order, one byte per light
# sample, low y first. Color, repeat and material assignments do not enter here.
REFERENCE = {
    0: '242b69f45b6ba3f16b181b23dd934310686c80b5d497a7d6b3c8fab17ee20718',
    1: 'ff86bf46aa1aed720f9d3ca241bc42769596681eea5a2628146c00b4d6b1b738',
    8293: '90884063d0ff0b41a307dc853237256606415ea3094f4b40cb983b77058a1870',
    0xffffffff: '34af25077a8830b5bbb13cf3e5773a3368a3ef24e2e3296d4b7f1bd3fa58ec8f',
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
        self.assertEqual(set(PATTERNS), NAMES)
        for seed, tiles in self.tiles.items():
            with self.subTest(seed=seed):
                blocks = [bytes(t) for t in tiles.values()]
                self.assertEqual(len(set(blocks)), len(NAMES))
                self.assertEqual(hashlib.sha256(b''.join(blocks)).hexdigest(), REFERENCE[seed])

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
        for name in NAMES:
            with self.subTest(pattern=name):
                variants = {bytes(t[name]) for t in self.tiles.values()}
                self.assertEqual(len(variants), len(REFERENCE))


if __name__ == '__main__':
    unittest.main()
