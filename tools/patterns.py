"""Roof Atlas material studies. Each sample is a 4-bit light level.

Coordinates increase right and up on walls. The tile has 32 unique samples
per axis. A repeated edge starts at sample 32, not sample 31.
"""
from functools import lru_cache, wraps
from math import isqrt


def _tile(sample):
    @wraps(sample)
    def repeat(x, y, seed):
        level = sample(x & 31, y & 31, seed & 0xffffffff)
        return min(15, max(0, level))
    return repeat


def _hash(x, y, seed):
    """Stable unsigned arithmetic, independent of the Python hash salt."""
    a = (seed + x * 0x9e3779b1 + y * 0x85ebca77) & 0xffffffff
    a = ((a ^ (a >> 16)) * 0x7feb352d) & 0xffffffff
    a = ((a ^ (a >> 15)) * 0x846ca68b) & 0xffffffff
    return a ^ (a >> 16)


def _grain(x, y, seed):
    return (-1, 0, 0, 1)[_hash(x, y, seed) & 3]


@lru_cache(maxsize=4096)
def _node(x, y, seed):
    return _hash(x, y, seed) & 63


def _cloud(x, y, seed, step):
    """Bilinear 0..63 field. Wrap the sample lattice before interpolation."""
    i, u = divmod(x & 31, step)
    j, v = divmod(y & 31, step)
    a, b = (i + 1) % (32 // step), (j + 1) % (32 // step)
    lo = _node(i, j, seed) * (step - u) + _node(a, j, seed) * u
    hi = _node(i, b, seed) * (step - u) + _node(a, b, seed) * u
    return (lo * (step - v) + hi * v) // (step * step)


def _delta(a, b):
    return ((a - b + 16) & 31) - 16


_SIN = (0, 3, 6, 9, 11, 13, 15, 16, 16, 16, 15, 13, 11, 9, 6, 3,
        0, -3, -6, -9, -11, -13, -15, -16, -16, -16, -15, -13, -11, -9, -6, -3)


def _wave(t):
    return _SIN[t & 31]


def _paths(*paths):
    """Rasterize hand-drawn centerlines, including spans that cross the seam."""
    points = set()
    for path in paths:
        for (x, y), (u, v) in zip(path, path[1:]):
            n = max(abs(u - x), abs(v - y))
            for i in range(n + 1):
                a = x + ((u - x) * i + n // 2) // n
                b = y + ((v - y) * i + n // 2) // n
                points.add((a & 31, b & 31))
    return frozenset(points)


def _relief(path, x, y):
    if (x, y) in path:
        return 14
    if (x, (y + 1) & 31) in path or ((x - 1) & 31, y) in path:
        return 3
    if (x, (y - 1) & 31) in path or ((x + 1) & 31, y) in path:
        return 10
    return 0


@_tile
def ashlar(x, y, seed):
    # Three staggered courses of paired long and short blocks.
    row = (y >= 11) + (y >= 21)
    offset = (x + (0, 10, 5)[row]) & 31
    split = 12 + _hash(row, 1, seed) % 7
    left, right = (0, split) if offset < split else (split, 32)
    l, r = offset - left, right - offset - 1
    b, t = y - (0, 11, 21)[row], (10, 20, 31)[row] - y
    grit = _grain(x, y, seed)
    if not l or not b or (min(l, r + 1) == min(b, t + 1) == 1 and grit < 0):
        return 1 + grit
    if l == 1 or not t:
        return 13 + grit
    if not r or b == 1:
        return 5 + grit
    return 7 + (_hash(left, row, seed) & 3) + grit


@_tile
def flagstone(x, y, seed):
    # Paving slabs with a cut corner around each small diamond keystone.
    u, v = x & 15, y & 15
    corner = min(u, 16 - u) + min(v, 16 - v)
    grain = _grain(x, y, seed)
    if corner <= 3:
        return (12 if corner == 3 else 6) + grain
    if corner == 4 or not u or not v:
        return 1
    if corner == 5 or u == 1 or v == 15:
        return 14
    if corner == 6 or u == 15 or v == 1:
        return 5
    return 8 + ((x ^ y) >> 4) + grain + (_cloud(x, y, seed, 4) >> 5)


@_tile
def fluted(x, y, seed):
    # Carved pilaster with three concave reeds and a capital.
    if y >= 26:
        return (3, 9, 15, 6, 12, 14)[y - 26]
    if y < 3:
        return (1, 6, 13)[y]
    u = (x * 3) & 31
    inset = max(0, abs(y - 14) - 8)
    if min(u, 31 - u) < inset * 2:
        return 11 + _grain(x, y, seed)
    return (4, 5, 6, 8, 10, 12, 14, 8)[u >> 2] + _grain(x, y >> 2, seed)


@_tile
def brass(x, y, seed):
    u, v = min(x, 31 - x), min(y, 31 - y)
    edge = min(u, v, u + v - 4)
    if edge <= 0:
        return 2
    if edge <= 2:
        return 14 if u == x or v == 31 - y else 5
    bolt = (u - 5) ** 2 + (v - 5) ** 2
    if bolt <= 5:
        return 2 if bolt >= 4 else 15 if v <= 5 else 8
    border = min(u, v, u + v - 9)
    if border in (7, 8):
        return 4 if border == 7 else 12
    brush = _hash(x >> 3, y, seed) % 3 - 1
    return 9 + brush + _wave(x + y // 2) // 5


@_tile
def patina(x, y, seed):
    # Pitted copper, with a bright reaction front around the darker islands.
    field = (2 * _cloud(x, y, seed, 8) + _cloud(x, y, seed + 17, 4)
             + _cloud(x * 2, y, seed + 2, 8) + 2 * _grain(x, y, seed))
    if field < 112:
        return 4 + (field >> 6) + _grain(x, y, seed)
    if field < 130:
        return 14 if field < 121 else 7
    return 10 + _grain(x, y, seed) + _wave(x + 2 * y) // 12


@_tile
def pane(x, y, seed):
    # Twin lancets with folded highlights in the glass.
    u = x & 15
    distance = min(u, 16 - u)
    arch = 30 - abs(u - 8) - y
    d = min(distance - 1, arch, y - 1)
    if d < 0:
        return 3 + _grain(x, y, seed)
    if d == 0 or y in (9, 20):
        return 1
    if d == 1 or y in (10, 21):
        return 14
    highlight = (2 * x - y + (seed & 7)) & 31
    return (14 if highlight < 6 or 9 <= highlight < 11 else 7) + y // 12


@_tile
def inlay(x, y, seed):
    u, v = abs(x - 16), abs(y - 16)
    d = u + v
    if d in (4, 10, 15, 17, 22, 28):
        return 15
    if d in (5, 9, 14, 16, 18, 23, 27):
        return 2
    if min(u, v) <= 1 and 5 < d < 14:
        return 12
    tone = 12 if d < 4 or d > 28 else 9 if d < 10 or d > 22 else 5
    return tone + _grain(x, y, seed)


@_tile
def basalt(x, y, seed):
    # Staggered volcanic columns. The nearest and second-nearest seeds set
    # the facet color and distance to a crack, including across a tile edge.
    first, second, tone, dx, dy = 9999, 9999, 0, 0, 0
    for row in range(4):
        for col in range(3):
            h = _hash(col, row, seed)
            sx = col * 32 // 3 + 3 + 5 * (row & 1) + h % 5 - 2
            sy = row * 8 + 4 + (h >> 5) % 3 - 1
            u, v = _delta(x, sx), _delta(y, sy)
            d = u * u + v * v
            if d < first:
                first, second, tone, dx, dy = d, first, (h >> 13) % 5, u, v
            elif d < second:
                second = d
    if second - first < 8:
        return 1
    if second - first < 22:
        return 14 if dy > dx else 4
    return 7 + tone + (dy - dx) // 5


@_tile
def lichen(x, y, seed):
    # A thin pale fringe follows the lobes of each colony.
    best = 9999
    for i, (a, b) in enumerate(((3, 23), (8, 6), (22, 13), (25, 29))):
        h = _hash(i, 9, seed)
        u, v = _delta(x, a + h % 5), _delta(y, b + (h >> 8) % 5)
        d = isqrt((u * u + v * v) * 16)
        best = min(best, d - 21 - i + _wave(3 * u + 5 * v) // 4)
    if best > 3:
        return 4 + (_cloud(x, y, seed, 4) >> 4)
    if best >= 0:
        return 15
    return (11 if best > -10 else 8) + 2 * _grain(x, y, seed)


_TRACES = _paths(
    ((-1, 4), (6, 4), (12, 10), (22, 10), (28, 4), (32, 4)),
    ((0, 20), (10, 20), (16, 26), (24, 26), (30, 20), (32, 20)),
    ((7, -2), (7, 0), (10, 3), (19, 3), (22, 0), (22, -2)),
    ((7, 30), (7, 27), (3, 23)), ((22, 30), (26, 30)),
    ((9, 16), (16, 16), (20, 20), (24, 20)), ((1, 12), (5, 12), (9, 16)),
)


@_tile
def circuit(x, y, seed):
    for a, b in ((4, 4), (21, 10), (9, 16), (24, 20), (17, 26), (1, 12), (26, 30)):
        r = _delta(x, a) ** 2 + _delta(y, b) ** 2
        if r <= 5:
            return 15 if r else 2
    return _relief(_TRACES, x, y) or 6 + _grain(x >> 2, y >> 2, seed)


@_tile
def lattice(x, y, seed):
    u, v = (x + y) & 31, (x - y) & 31
    bright = (u ^ v) & 16
    u, v = u & 15, v & 15
    if abs(u - 8) + abs(v - 8) < 4:
        return 13 if (u, v) != (8, 8) else 5
    edge = u if u < 5 else v
    if edge < 5:
        return (2, 6, 12, 15, 7)[edge]
    return (9 if bright else 3) + _grain(x, y, seed)


_KEY = _paths(
    ((0, 12), (12, 12), (12, 4), (5, 4), (5, 8), (8, 8)),
    ((0, 12), (0, 0), (16, 0), (16, 12)),
)


@_tile
def etched(x, y, seed):
    u, v = x & 15, y & 15
    if y < 16:
        u, v = (-x) & 15, (-y) & 15
    if (u, v) in _KEY:
        return 2
    if ((u + 1) & 15, v) in _KEY or (u, (v + 1) & 15) in _KEY:
        return 14
    return 8 + _grain(x, y, seed) + _wave(x + y) // 8


@_tile
def weave(x, y, seed):
    u, v = x & 7, y & 7
    if u == v == 7:
        return 1
    vertical = v == 7 or (u < 7 and not ((x ^ y) & 8))
    stripe, cross = (u, y) if vertical else (6 - v, x)
    shade = (5, 12, 14, 11, 9, 9, 4)[stripe]
    return shade + (1 if vertical else -2) - (3 if (cross & 7) == 7 else 0) + _grain(x, y, seed)


@_tile
def scaled(x, y, seed):
    row = y // 8
    u = ((x + 8 * (row & 1)) & 15) - 8
    v = y & 7
    tier = v - u * u // 10
    if tier < 0:
        row -= 1
        u = 8 - abs(u)
        tier = v + 8 - u * u // 10
    if tier == 0:
        return 1
    if tier == 1:
        return 14
    col = (x + 8 * (row & 1)) >> 4
    bias = 2 if (row ^ col) & 1 else -3
    return 12 - tier // 2 - abs(u) // 3 + bias + _grain(x, y, seed)


@_tile
def marble(x, y, seed):
    displacement = (_cloud(x, y, seed, 8) // 3 +
                    _cloud(x, y, seed + 31, 4) // 6 + _grain(x, y, seed))
    vein = (x + y + displacement) & 31
    if vein < 2 or vein in (6, 18):
        return 15
    if vein < 5 or vein == 17:
        return 4
    return 8 + _wave(vein * 2) // 6


@_tile
def ripple(x, y, seed):
    # Two offset wavefronts form narrow, bright caustics.
    u = _wave(x + 2 * y + _wave(y) // 3)
    v = _wave(2 * x - y + _wave(x + seed) // 2)
    w = abs(u + v)
    return 15 if w < 4 else 11 if w < 9 else 5 + (u - v) // 9 + _grain(x, y, seed)


@_tile
def crystal(x, y, seed):
    # Diamond facets. Upper left planes catch the light.
    a, b = (x + y) & 31, (x - y) & 31
    u, v = a - 16, b - 16
    if min(u, v) <= -15:
        return 2
    if abs(u) == abs(v):
        return 14
    face = (13 if u < 0 else 4) if abs(u) > abs(v) else (10 if v < 0 else 7)
    return face + _grain(a >> 3, b >> 3, seed)


_ROOT = _paths(((15, 32), (17, 28), (16, 24), (13, 20), (13, 16),
                (18, 10), (18, 6), (15, 0)))
_BRANCH = _paths(
    ((16, 25), (10, 22), (7, 17), (2, 16), (-2, 12)),
    ((8, 19), (7, 14), (3, 9), (4, 5)),
    ((17, 28), (21, 24), (26, 24), (29, 20), (34, 19)),
    ((17, 11), (22, 14), (25, 18), (24, 21)),
    ((22, 14), (27, 13), (30, 8), (30, 5)),
    ((18, 7), (13, 9), (10, 9), (8, 5), (8, 1), (5, -3)),
    ((16, 2), (21, 3), (24, 0), (24, -3)),
)


@_tile
def roots(x, y, seed):
    bark = _relief(_ROOT, x, y)
    if bark:
        return bark
    if ((x + 2) & 31, y) in _ROOT:
        return 12
    return _relief(_BRANCH, x, y) or 5 + _cloud(x, y, seed, 4) // 14


@_tile
def canopy(x, y, seed):
    # Overlapping pairs of pointed leaves with contrasting halves and veins.
    row = (y + 4) // 8
    for j in (row, row - 1, row - 2):
        v = y - j * 8 + 4
        u = ((x + 8 * (j & 1)) & 15) - 8
        reach = isqrt(max(0, v * (16 - v) * 3 // 4))
        if abs(u) > reach:
            continue
        if abs(u) == reach:
            return 2
        if u == 0 or (v - abs(u)) % 6 == 0:
            return 14
        return (11 if u < 0 else 5) + (1 if j & 1 else -1) + _grain(x, y, seed)
    return 3


@_tile
def sundial(x, y, seed):
    a, b = abs(x - 16), abs(y - 16)
    r = isqrt(a * a + b * b)
    u, v = max(a, b), min(a, b)
    if r in (3, 11, 14):
        return 14
    if r < 3:
        return 11
    if r < 11:
        if u + 3 * v <= 11 or 3 * u - 2 * v <= 7:
            return 13 if (x > 16) ^ (y > 16) else 10
        return 4
    if r < 14:
        return 12 if v == 0 or a == b or abs(2 * v - u) <= 1 else 3
    return 8 + _grain(x >> 1, y >> 1, seed)


@_tile
def starfield(x, y, seed):
    for i, (a, b) in enumerate(((6, 23), (13, 7), (22, 16), (28, 29))):
        u, v = abs(_delta(x, a)), abs(_delta(y, b))
        if u + v <= 2 or (not min(u, v) and u + v <= 5 - i):
            return 15
        if u * u + v * v <= 16 - i * 3:
            return 10
    if _hash(x, y, seed) % 39 == 0:
        return 13
    return 4 + (_cloud(x, y, seed, 8) >> 4)


@_tile
def ceramic(x, y, seed):
    # Glazed four-petal rosettes and small square corner stones.
    u, v = abs((x & 15) - 8), abs((y & 15) - 8)
    if max(u, v) == 8:
        return 2
    if min(u, v) >= 6 or max(u, v) < 2:
        return 14
    u, v = max(u, v), min(u, v)
    petal = (u - 4) ** 2 + 2 * v * v
    if petal <= 6:
        return 13 + _grain(x, y, seed)
    if petal <= 10:
        return 3
    return 7 + _grain(x >> 4, y >> 4, seed)


@_tile
def conduit(x, y, seed):
    pipe = x & 15
    if pipe >= 13:
        return 3 + _grain(x, y, seed)
    collar = (y + (x >> 4) * 16) & 31
    level = (3, 7, 9, 12, 15, 13, 10, 9, 8, 6, 5, 4, 8)[pipe]
    if collar < 6:
        return (1, 6, 10, 11, 15, 5)[collar] + (level - 8) // 3
    return level + _grain(x, y >> 2, seed)


@_tile
def slate(x, y, seed):
    strata = (2 * y + _wave(x) // 3 + _cloud(x, y, seed, 8) // 8) & 31
    if strata in (0, 1, 11, 24):
        return 2
    if strata in (10, 22, 23, 31):
        return 13
    grain = _grain(x >> 2, y, seed)
    return (7 if strata < 11 else 10 if strata < 24 else 6) + grain


# Floodline. Concentrate damage where water gathers or a repair meets its host.
@_tile
def concrete(x, y, seed):
    # Cast slabs, four form ties, spalling on the exposed lower edge.
    u, v = min(x, 32-x), min(y, 32-y)
    pit = (u-5)**2 + (v-5)**2
    if pit <= 3:
        return 2 if v >= 5 else 13
    stain = _cloud(x, y//4, seed, 4)
    edge = min(u, v, (u+v)//2)
    if not edge:
        return 2
    if y == 31 or x == 1:
        return 13
    if y < 8 and y*7 < stain + 5*_grain(x, y, seed):
        return 4 + (_hash(x, y, seed) & 3)
    return 10 - stain//13 + _cloud(x, y, seed+2, 8)//18 + _grain(x, y, seed)


@_tile
def oilglaze(x, y, seed):
    u, v = x & 15, y & 15
    oil = _cloud(x, y, seed, 8) + _wave(x + 2*y)//2
    if not u or not v:
        return 2
    if u == 1 or v == 15:
        return 14 if oil < 45 else 6
    if oil > 39:
        return 4 + _grain(x, y, seed)
    if oil >= 34:
        return 14
    return (12 if u-v in (0, 1, 4) else 9) + ((x ^ y) >> 4)


@_tile
def rivets(x, y, seed):
    # Plated joint with a dark rust bloom beneath each fastener.
    u, v = min(x, 32-x), y & 15
    p = (u-4)**2 + (v-10)**2
    if p <= 8:
        return 1 if p >= 5 else (15 if v >= 10 else 7)
    if u == 0 or u == 8:
        return 1
    if u == 1 or u == 9:
        return 14
    stain = _cloud(x, y, seed, 4)
    if (v < 10 and abs(u-4)*14 + 10-v < stain) or abs(u-8)*22 < stain:
        return 4 + _grain(x, y, seed)
    return (11 if u < 8 else 9) + _grain(x, y, seed)


@_tile
def cladding(x, y, seed):
    # Folded ribs sit in a boot flashing that collects water and scale.
    u = x & 7
    if y < 4:
        return (1, 4, 11, 14)[y]
    rib = (2, 5, 13, 14, 11, 10, 7, 5)[u]
    corrosion = _cloud(x, y, seed, 4)
    return rib - (4 if corrosion > (y-3)*6 else 0) + _grain(x, y>>2, seed)


@_tile
def runoff(x, y, seed):
    if y >= 28:
        return (1, 5, 14, 11)[y-28]
    dirt = _cloud(x, y, seed, 4)
    # A wash under the lintel separates into long irregular streaks below.
    width = (y + dirt//4)//8
    drip = min(abs(x-6), abs(x-22)+1, abs(x-13)+2) - width
    if drip < 0:
        return 3 + dirt//20 + _grain(x, y, seed)
    if not drip and width:
        return 13
    return 8 + dirt//16 + _grain(x, y, seed)


_SCRATCH = _paths(((3, 8), (10, 13), (11, 17), (18, 22)),
                  ((10, 13), (15, 12)), ((19, 6), (26, 10)))


@_tile
def smoked(x, y, seed):
    if x < 2 or y < 2 or y == 23:
        return 1
    if x == 2 or y in (2, 24):
        return 11
    if (x, y) in _SCRATCH:
        return 15
    band = (x - (y*3)//4) & 31
    reflection = 14 if band < 8 or 11 <= band < 13 else 6
    return reflection + _cloud(x, y, seed, 8)//16 - (4 if y <= 5 else 1)


@_tile
def crossing(x, y, seed):
    # Two faded stripes. Wheels and tracked grit eat the paint in bands.
    v = y & 15
    wear = _cloud(x, y, seed, 4) + 2*_grain(x, y, seed)
    if 3 <= v <= 12:
        limit = 28 if v in (3, 12) else (34 if x & 15 in (6, 7, 8) else 52)
        if wear < limit:
            return 15 - wear//15
    return 2 + wear//16


_TAR = _paths(((24, 12), (26, 8), (26, 6), (32, 3), (38, 6), (37, 11)),
              ((26, 6), (22, 3), (22, -1), (17, -6)))


@_tile
def asphalt(x, y, seed):
    # A rectangular saw-cut and a smaller patch overlap the old tar lines.
    if (x, y) in _TAR:
        return 1
    patch = min(max(abs(x-12)-9, abs(y-18)-7), max(abs(x-23)-4, abs(y-16)-5))
    grit = _grain(x, y, seed)
    if patch == 0:
        return 2 + grit
    if patch == 1:
        return 13 + grit
    if patch < 0:
        return (7 if x < 19 else 5) + grit
    return 9 + _cloud(x, y, seed, 4)//20 + grit


@_tile
def occupied(x, y, seed):
    # A backlit room with a half-drawn blind and a dirty windowsill.
    if x < 2 or y < 3 or y >= 30 or x in (19, 20) or y == 23:
        return 1
    if x > 20:
        return 5 if y & 3 == 0 else 9
    dirt = _cloud(x, y, seed, 4)
    if (y-3)*8 < dirt or x < 4:
        return 3 + dirt//16
    if y > 23:
        return 8 + _grain(x, y, seed)
    return 15 - dirt//17


@_tile
def grate(x, y, seed):
    if 14<=x<18 and 14<=y<18:return 2+_grain(x,y,seed)
    if x < 2 or y < 2:
        return 14 if x*y else 3
    return 2 if x % 4 > 1 and y % 8 > 1 else (13 if x % 4 == 1 else 8)

@_tile
def channel(x, y, seed):
    if y in (2, 29):
        return 14 if x in (2, 14, 18, 30) else 7
    return (2, 14, 10, 8, 8, 8, 8, 8, 8, 8, 8, 8, 6, 5, 1, 2)[x % 16] + _grain(x,y,seed)

@_tile
def labdoor(x, y, seed):
    if min(x, y) == 0 or (x in (4, 27) and 6 < y < 26):
        return 1
    if x in (5, 28) or y == 1:
        return 12
    if 7 <= x <= 15 and 6 <= y <= 10:
        return 2 if y % 2 else 4
    if 20<=x<26 and 20<=y<26:return 14+_grain(x,y,seed)
    return 7 if y < 4 else 9

@_tile
def laminate(x, y, seed):
    if min(x, y) <= 1:
        return 2+_grain(x,y,seed)
    return 6 + (5 if (x-y//2) % 32 < 5 else 0) + int(x % 16 == 2)

@_tile
def frond(x, y, seed):
    # A broken bed edge with overlapping, lobed epiphytes anchored
    # to wet bark. Tips catch light, the underside stays in shadow.
    wet = _cloud(x, y, seed, 8)
    base = 3 + wet // 8 + _grain(x, y, seed)
    for cx, cy, h, side in ((3, 31, 13, -1), (24, 17, 16, 1), (6, 10, 12, 1),
                            (14, 26, 17, 1), (29, 25, 11, -1), (14, 3, 12, -1)):
        v = (cy - y) & 31
        if v >= h:
            continue
        u = _delta(x, cx + side * v // 3 + _wave(2*v)//9)
        if abs(u) > min(v + 1, h - v, 6) - ((v+abs(u)) % 4 == 0):
            continue
        if not u:
            base = 15
        elif v == h - 1 or (v - abs(u)//2) % 5 == 0:
            base = 3
        else:
            base = (13 if u < 0 else 9) - (v*4//h) + _grain(x,y,seed)
    return base


# Rootbound. The dark recesses of the castings stay wet and catch
# spores. Bars and raised fasteners keep a thin edge of exposed metal.
def _bloom(x, y, seed):
    # Distort the broad rust front with smaller chips and pits.
    return (_cloud(x, y, seed, 8) + _cloud(x, y, seed+19, 4)
            + 6*_grain(x, y, seed+5))


def _fastener(x, y, seed):
    # Local origin is the centre of the boss. The streak runs down
    # from the washer and fragments as the metal dries.
    d = x*x + y*y
    if d <= 4:
        return 15 if y >= 0 else 8
    if d <= 9:
        return 2
    if -13 < y < -2 and abs(x)*4-y < 12+_grain(x, y, seed)*3:
        return 4 + _grain(x, y, seed+1)
    return None


_VINES = _paths(((0, 24), (4, 25), (6, 23), (7, 18), (12, 13), (13, 8),
                 (17, 4), (17, 0), (17, -4), (14, -8)),
                ((9, 16), (6, 14), (3, 10)), ((7, 19), (12, 22), (13, 24)),
                ((13, 10), (16, 11), (20, 9)), ((30, 18), (27, 12), (31, 6)))


@_tile
def ironwood(x, y, seed):
    # Drowned hull plates. Saplings have pulled up the lap at the base.
    stain = _bloom(x, y, seed)
    u = min(x, 32-x)
    if y < 3:
        return (0, 2, 14)[y]
    if y >= 28:
        return 2 if y == 28 else 12 - (stain > 60)*6
    if u <= 1:
        return 2 if not u else 12
    bolt = _fastener(u-5, y-23, seed)
    if bolt is not None:
        return bolt
    vine = _relief(_VINES, x, y)
    if vine:
        return vine
    edge = min(y-3, 27-y, u)
    if stain > 49+edge*4:
        return 3+_grain(x, y, seed)
    if stain > 41+edge*4:
        return 14
    return 8+stain//27+_grain(x, y, seed)


_CRACKS = _paths(((0, 23), (6, 21), (7, 18), (11, 16), (14, 9), (17, 7)),
                 ((6, 21), (12, 24), (15, 28)), ((24, 0), (26, 7), (24, 9), (29, 16)))


@_tile
def spall(x, y, seed):
    # Staggered walk stones with flaked shoulders and mossy joints.
    u, v = (x + 11*(y//16)) & 31, y & 15
    edge = min(u, 32-u, v, 16-v)
    stain = _bloom(x, y, seed)
    if not edge or (x, y) in _CRACKS:
        return 1
    if stain > 50+edge*9:
        return 4 + _grain(x, y, seed)
    if edge == 1 or stain > 43+edge*9:
        return 14 if v > 6 or u == 1 else 5
    return 11-stain//24 + _grain(x, y, seed)


@_tile
def collar(x, y, seed):
    # Two courses of cast tank straps, chipped back at the joints.
    # Only the upper plate still has its fastener.
    u, v = (x + (13 if y >= 16 else 3)) & 31, y & 15
    stain = _bloom(x+4, y, seed)
    edge = min(u, 31-u, v, 15-v)
    if y >= 16:
        bolt = _fastener(u-5, v-11, seed)
        if bolt is not None:
            return bolt
    if stain > 48+edge*8:
        return 3 + _grain(x, y, seed)
    if not u or not v:
        return 2
    if v == 15 or u == 1 or stain > 40+edge*8:
        return 14
    return 10-stain//26 + _grain(x, y, seed)


@_tile
def splines(x, y, seed):
    # Flutes on rolled iron piers. Two folds disappear beneath rust.
    u = x & 15
    stain = _bloom(x, y, seed)
    if y < 4:
        return (1, 13, 10, 3)[y] if stain < 80 else 5
    if (x-11)**2 + (y-27)**2 <= 11:
        return _fastener(x-11, y-27, seed) or 12
    if stain > 58+min(u, 16-u)*4:
        return 3 + _grain(x, y, seed)
    if u <= 5:
        return (1, 2, 14, 13, 8, 4)[u]
    return 11 - stain//22 + (3 if u == 6 else 0)


@_tile
def blister(x, y, seed):
    # Annealed pipe, once painted. Raised lips curl back around the pits.
    u = x & 15
    if y < 5:
        return (2, 4, 11, 14, 1)[y]
    if u == 0:
        return 2
    bolt = _fastener(x-4, y-26, seed)
    if bolt is not None:
        return bolt
    stain = _bloom(x, y, seed) + 4*max(0, 10-y)
    if stain > 82:
        return 4+_grain(x, y, seed)
    if stain >= 72:
        return 14
    return 7 + _wave(u*2-5)//5 + stain//20


@_tile
def bottle(x, y, seed):
    # Split reflections ripple over the algae at the glass edge.
    stain = _bloom(x, y, seed)
    if y < 3 or x < 2:
        return (2, 4, 14)[min(x, y)]
    if stain > 43+min(x, 32-x, y, 32-y)*5:
        return 4+_grain(x, y, seed)
    flare = (x - y//2 + _wave(2*y)//10) & 31
    return (15 if flare in (10, 11, 15) else 12 if flare < 10 else 7) - stain//35


@_tile
def tread(x, y, seed):
    # Wide slots keep the freight route legible when seen end-on.
    stain = _bloom(x, y, seed)
    u, v = x & 15, y & 15
    if min(u, v) < 2:
        return 14 if min(u, v) else 3
    if u in (2, 14) or v in (2, 14):
        return 4 if stain > 68 else 12
    if _grain(x, y, seed) < 0 and stain > 71:
        return 3
    if (u-3) % 4 < 2 and 4 < v < 13:
        return 1
    return 14 - stain//24


@_tile
def taproot(x, y, seed):
    # Fibres spread along the grain of the timber lining.
    fibre = (x + _wave(y)//4 + _wave(2*y+3*x)//8) & 15
    if fibre < 3:
        return (1, 3, 14)[fibre]
    if (x, y) in _VINES:
        return 15
    return 5 + _bloom(x, y, seed)//14 + _grain(x, y, seed+4)


@_tile
def spores(x, y, seed):
    # Interlocking lobes of lichen with dark, scalloped borders.
    stain = _bloom(x, y, seed)
    for cx, cy, radius in ((1, 19, 9), (19, 3, 9), (12, 24, 7), (24, 14, 6),
                           (16, 13, 5), (6, 5, 7), (31, 10, 4), (26, 24, 4)):
        a, b = _delta(x, cx), _delta(y, cy)
        depth = radius*radius - a*a - b*b + _wave(5*a+3*b)//2 + (stain-64)//3
        if depth < 0:
            continue
        if depth < radius:
            return 1
        if depth < 2*radius:
            return 15
        return 10 + b//2 + _grain(x, y, seed)
    return 4+stain//25


# Oxide. A shared pitch for welding and fasteners ties the machinery
# together, while missing paint spreads past the joints into the steel.
def _corrode(x, y, seed, wet):
    # Elongated islands, then torn edges and thinner streaks.
    rim = (_cloud(x*2, y, seed, 8) + _cloud(x, y, seed+3, 4)
           + _cloud(x*2, y, seed+7, 4)//2 + wet)
    grit = _grain(x, y, seed+11)
    if rim > 128:
        return 1+grit
    if rim > 106+grit*6:
        return 3+grit
    if rim > 100+grit*4:
        return 13 if grit > 0 else 6
    if rim > 95:
        return 10+grit
    return None


def _stud(x, y, seed):
    # Small round-headed rivets sink into their sockets. The drips
    # below them join the corroded patches along the edge of a weld.
    d = x*x + y*y
    if d <= 1:
        return 15 if y >= 0 else 7
    if d <= 5:
        return 0
    if -17 < y < -1 and abs(x)*7 - y < 14+_grain(x, y, seed)*3:
        return 3+_grain(x, y, seed+5)
    return None


@_tile
def bulkhead(x, y, seed):
    # Rolled hull with one off-centre vertical lap. Steel passes
    # uninterrupted through the transverse edges of the repeat.
    if x <= 2:
        return (0, 1, 14)[x]
    for height in (8, 25):
        head = _stud(x-5, _delta(y, height), seed)
        if head is not None:
            return head
    rust = _corrode(x, y, seed+8, 34-5*min(x, 32-x))
    if rust is not None:
        return rust
    return (11 if x == 8 else 7 if x < 8 else 9) + _grain(x, y//4, seed)


@_tile
def dockplate(x, y, seed):
    # Long spliced landing plates. Tire wear and trapped water lift
    # the enamel from under the welded edge of the deck.
    if y in (0, 1, 2):
        return (0, 1, 13)[y]
    head = _stud(_delta(x, 26), y-5, seed)
    if head is not None:
        return head
    rust = _corrode(x, y, seed+25, 39-4*min(y, 32-y))
    if rust is not None:
        return rust
    scratch = (x*3+y) & 31
    if scratch in (1, 4) and 11 < y < 18:
        return 12
    return 8+_cloud(x, y, seed, 8)//28 + _grain(x//4, y, seed)


@_tile
def flange(x, y, seed):
    # Exposed steel along a flange with a jagged, crumbling underside.
    if y in (26, 27, 28):
        return (0, 12, 14)[y-26]
    for loc in (3, 15, 24):
        head = _stud(_delta(x, loc), y-22, seed)
        if head is not None:
            return head
    rust = _corrode(x, y, seed+46, 34-2*abs(_delta(y, 18)))
    if rust is not None:
        return rust
    if y > 28:
        return 10
    return 8+_grain(x, y, seed)+int(y > 18)


@_tile
def girder(x, y, seed):
    # Twin lengths of structural steel with deep folded returns.
    if x < 4:
        return (0, 1, 8, 14)[x]
    if x in (19, 20, 21, 25):
        return {19: 12, 20: 5, 21: 0, 25: 13}[x]
    rust = _corrode(x, y, seed+29, 30-4*abs(x-18))
    if rust is not None:
        return rust
    if x < 9:
        return 11 - (x-4)//2
    return (10 if 21 < x < 25 else 8) + _grain(x, y//4, seed)


@_tile
def condenser(x, y, seed):
    # Metal pipes paired with a small return tube. The light catches
    # the tubes differently as the old red paint begins to blister.
    if y in (7, 8, 9):
        return (0, 14, 10)[y-7]
    if x in (0, 1, 22):
        return 0
    rust = _corrode(x, y, seed+2, 39-3*abs(_delta(y, 4)))
    if rust is not None:
        return rust
    if x < 22:
        return 11-abs(x-9)//2 + _grain(x, y//4, seed)
    return 12-abs(x-25)


@_tile
def sluice(x, y, seed):
    # Vertical ribbons of rainwater. The specular line breaks apart
    # into narrow, bright runs where two rivulets meet.
    bend = _wave(y+3*x)//10 + _wave(2*y)//12
    u = (x+bend) & 31
    wet = _cloud(x, y, seed, 8)
    if u in (7, 8, 29) and wet > 19:
        return 15
    if 18 <= u <= 21 or u in (5, 6):
        return 3+_grain(x, y, seed)
    return 6 + wet//12 + _wave(u)//7


@_tile
def catwalk(x, y, seed):
    # Runners and open transverse treads. One runner has lost its
    # plating, exposing dots of oxidised metal between the slots.
    u = x & 15
    if u < 4:
        if u == 1 and _cloud(x, y, seed, 4) > 42:
            return 3
        return (6, 12, 11, 6)[u]
    if y % 5 < 2 and y < 30:
        return 1
    return (13 if y % 5 == 2 else 9) + _grain(x, y, seed)


@_tile
def bitumen(x, y, seed):
    # Old waterproofing with a curled edge and pale mineral deposits.
    grit = _grain(x, y, seed)
    patch = _bloom(x, y, seed+10) + _wave(x)
    if patch > 95:
        return 3+grit
    if patch > 83:
        return 14
    if patch > 77:
        return 2
    return 10-patch//25 + grit


@_tile
def algae(x, y, seed):
    # Strands of pondweed follow the flow down the steel. The tips
    # catch the light where neighbouring strands pull apart.
    u = x + _wave(y)//3 + _wave(y*2+x)//6
    mat = _cloud(u, y, seed+62, 4) + _cloud(u*2, y, seed+1, 8)
    if mat > 93:
        return 15
    if mat > 83:
        return 3
    return 2+mat//10 + _grain(x, y, seed)


PATTERNS = {fn.__name__: fn for fn in (
    ashlar, flagstone, fluted, brass, patina, pane, inlay, basalt,
    lichen, circuit, lattice, etched, weave, scaled, marble, ripple,
    crystal, roots, canopy, sundial, starfield, ceramic, conduit, slate,
    concrete, oilglaze, rivets, cladding, runoff, smoked, crossing, asphalt, occupied,
    grate, channel, labdoor, laminate, frond,
    ironwood, spall, collar, splines, blister, bottle, tread, taproot, spores,
    bulkhead, dockplate, flange, girder, condenser, sluice, catwalk, bitumen, algae,
)}
