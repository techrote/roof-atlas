"""Capture the Salt Choir decks using the native atlas_host renderer."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
STYLE, TICK = 2, 100

# A wide view, followed by four stops in each wing. Every camera uses the
# normal player height and field of view, including views along the lower decks.
# Each tuple specifies a filename stem, caption, (x, feet, z, yaw, pitch), power.
WINGS = (
    (1, 'Grow Ladder · Terraces',
     'The root valve feeds the upper four steps of the cascade. '
     'It also lifts the shutter behind the hanging fruit, opening a passage to the Instrument Wells.', (
         ('cascade', 'Runoff below the fractured footbridge', (15.5, 5, 4.3, 0, .19), True),
         ('roots', 'Valve among the mushroom beds', (13.75, 1, 19.5, .27, .03), False),
         ('collapse', 'Dry arcade beneath the greenhouse', (23.7, 5, 16, .23, -.01), False),
         ('orchids', 'The vaulted orchid aisle', (25, 9, 15, 0, .19), True),
         ('orchard', 'Looking back through the orchard', (15.5, 13, 40, 3.14, .05), True),
         ('figs', 'Under the strangler figs', (15.5, 5, 6.5, -.7, .16), False),
         ('gills', 'Taking the freight lift below the spillway', (6.5, 1, 10.5, 1.57, .04), False),
         ('arrival', 'At the freight hatch before priming', (15.5, 5, 2.5, 0, .12), False),
         ('outfall', 'Looking into the broken return line', (16.86, 5, 11.23, .64, .04), True),
         ('steps', 'New growth on the terraces', (15.5, 5, 9.5, 0, .22), True),
         ('sluice', 'Pressure returns to the root beds', (15.5, 1, 21, 0, 0), True),
         ('underpass', 'The fractured west feed', (14, 5, 8, .24, .31), False),
         ('rupture', 'Curled plating under the dry arcade', (25.4, 5, 17, .16, .14), False),
         ('riser', 'A leak in the pressurised main', (17, 5, 10, -.41, .25), True),
         ('rotor', 'Looking up from the cress beds', (10.5, 9, 23, .60, .5), True),
     )),
    (2, 'Greenglass Annex · Containment Decks',
     'The dry dock runs beneath the containment window. '
     'Equalise the pressure on the work floor to start the impeller and open the central service door.', (
         ('containment', 'Across the dock from the high crossing', (15.5, 13, 16, 0, -.33), True),
         ('sphere', 'Pressure sphere in its cradle', (15.5, 1, 23, .04, .12), False),
         ('bench', 'Sample bench in the rear laboratory', (7.7, 5, 48, -1.2, -.05), False),
         ('receivers', 'Three receivers under pressure', (8, 5, 23, .65, .21), True),
         ('catwalk', 'Back along the inspection walk', (7.5, 9, 29, 2.64, -.24), True),
     )),
    (3, 'R&D · Instrument Wells',
     'The spindle hangs between two banks of instruments. '
     'Start the test from the floor to turn the vanes and extend a bridge between the sampling piers.', (
         ('spindle', 'Looking south from the upper gantry', (16, 13, 40.5, 3.14, -.37), True),
         ('vanes', 'The prototype at rest', (14, 5, 13.5, .16, .18), False),
         ('clamps', 'Ignition wheel at the bronze clamps', (12.5, 1, 19, .51, .15), False),
         ('slit', 'Through the interferometer slit', (5.5, 9, 27, 1.51, -.04), True),
         ('bridge', 'Crossing the extended bridge', (11.5, 9, 19.76, .84, -.29), True),
     )),
)


FLOWERING = (
    ('worklight', 'Worklight above the west crossing', (15.34, 5, 5.75, -.4, .19), False),
    ('pollen', 'Looking back towards the hatch', (13.75, 5, 13.95, -2.74, .091), False),
    ('scupper', 'The scupper and spillway after priming', (13.31, 5, 9.87, .51, .205), True),
    ('bracts', 'Scarlet bracts on the torn feed', (15.22, 5, 14.12, -.245, .72), True),
)


def capture(host, out, tmp, wing, view, tick=TICK, mask=15):
    key, title, pose, powered = view
    path = out / (key + '.png')
    flags = ['--wing', wing, '--pack', 1, '--fx', 1, '--mask', mask, '--ticks', tick, '--pose', *pose]
    if powered:
        flags.append('--powered')
    # A relative name keeps the host's CSV output independent of local paths.
    ppm = tmp / 'deck.ppm'
    result = subprocess.run([str(host), ppm.name, '0', str(STYLE), *map(str, flags)],
                            cwd=tmp, capture_output=True, text=True)
    if result.returncode:
        raise RuntimeError(f'{path.name} failed to render. {result.stderr.strip()}')
    row, = csv.DictReader(result.stdout.splitlines())
    actual = tuple(float(row[k]) for k in ('x', 'feet', 'z', 'yaw', 'pitch'))
    if (row['divisor'] != '1' or row['contacts'] != '0' or int(row['tick']) != tick
            or any(abs(a - b) > .0001 for a, b in zip(actual, pose))):
        raise ValueError(f'Unexpected camera or sampling for {key}. {row}')
    with Image.open(ppm) as image:
        if image.size != (320, 240):
            raise ValueError(f'Unexpected image size for {key}. {image.size}')
        image.save(path, optimize=True)
    row.update(file=path.name, title=title, wing=wing, powered=powered, style=STYLE,
               args=flags, sha256=hashlib.sha256(path.read_bytes()).hexdigest())
    return row


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('host', type=Path, help='path to atlas_host')
    parser.add_argument('--output', type=Path, default=ROOT / 'docs/salt-choir')
    parser.add_argument('--flowering', action='store_true',
                        help='render the west crossing study and controls into OUTPUT/bloom')
    args = parser.parse_args()
    host = args.host.resolve(strict=True)
    out = args.output
    if args.flowering:
        out = out / 'bloom'
        out.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory() as tmp:
            shots = [capture(host, out, Path(tmp), 1, v, 37, 63) for v in FLOWERING]
            for v in (FLOWERING[0], FLOWERING[2]):
                control = ('before-' + v[0], v[1] + ' without the new layers', *v[2:])
                shots.append(capture(host, out, Path(tmp), 1, control, 37, 15))
        if len({v['sha256'] for v in shots}) != len(shots):
            raise ValueError('Duplicate crossing views')
        (out / 'stills.json').write_bytes((json.dumps(shots, indent=2) + '\n').encode())
        print(f'{len(shots)} west crossing views')
        return
    out.mkdir(parents=True, exist_ok=True)
    md = [
        '# Salt Choir · Three wings aboard the ship', '',
        '[Chapter guide](../salt-choir.md) · [Capture manifest](manifest.json) · '
        '[New flowering canopy and spillway](flowering.md) · [Watch the lift and valve](bloom/flowering.mp4)', '',
        'The 25 views below retain the Breach lighting and vegetation (mask 15). '
        'The new study pairs identical cameras with both additional layers on and off.', '',
        'These 320 × 240 stills come from the native C++ renderer. Each camera stands on a walkable '
        'deck at normal eye height. The left column shows the machinery at rest and the right column '
        'shows it running. The opening view of each wing uses the powered state.', '',
    ]
    records = []
    with tempfile.TemporaryDirectory() as tmp:
        for wing, heading, description, views in WINGS:
            group = [capture(host, out, Path(tmp), wing, view) for view in views]
            records.extend(group)
            images = [f"![{r['title']}]({r['file']})" for r in group]
            md.extend([
                f'## {heading}', '',
                f"| {group[0]['title']} | In this wing |", '|---|---|',
                f'| {images[0]} | {description} |', '',
                '| At rest | Running |', '|---|---|',
            ])
            # Pair by the captured machinery state even for a single extra pair.
            def cells(powered):
                return (f"{image}<br>{row['title']}"
                        for image, row in zip(images[1:], group[1:]) if row['powered'] == powered)

            for off, on in zip(cells(False), cells(True), strict=True):
                md.append(f"| {off} | {on} |")
            md.append('')
    if len({r['sha256'] for r in records}) != len(records):
        raise ValueError('Duplicate gallery images')
    md.extend([
        '## Reproduce these views', '',
        'Build [the native host](../building.md), install Pillow and run '
        '`python tools/choir_gallery.py build/atlas_host` from the repository root. '
        'Adjust the executable path for your build. All views use Hybrid, native sampling, '
        f'Auto materials and Auto effects at tick {TICK}. The manifest lists the camera coordinates, '
        'host arguments and PNG checksum for each frame.', '',
    ])
    (out / 'manifest.json').write_bytes((json.dumps(records, indent=2) + '\n').encode())
    (out / 'README.md').write_bytes('\n'.join(md).encode())
    print(f"{len(records)} Salt Choir views, max {max(int(r['faces']) for r in records)} faces")


if __name__ == '__main__':
    main()
