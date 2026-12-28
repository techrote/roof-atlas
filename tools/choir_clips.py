"""Three short native player studies. Real actions, normal FOV, hard cuts between views."""
import argparse
import csv
from io import StringIO
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
# Gameplay frames at 20 Hz. Each row carries frame count, drive, turn, side,
# look and the single action edge on the first frame of the row.
def ride(n, drive=0, turn=0, side=0, look=0, action=0):
    return f'{n} {drive} {turn} {side} {look} {action}\n'


def approach(distance):
    return (ride(round(distance * 20 / 2.1), 1) + ride(10) +
            ride(32, action=1) + ride(15, look=.35))


SHOTS = (
    ('grow-ladder', [
        ((15.5, 5, 2.5, 0, .12), False, ride(63, 1, look=-.045) + ride(16, turn=.22)),
        ((16, 5, 9.5, .21, .06), False, ride(26, .62, turn=.2)),
        ((15.5, 1, 20, 0, -.04), False, approach(4.4)),
        ((14.6, 5, 8.5, .13, .15), True, ride(38, turn=-.05, side=.45, look=.09)),
        ((25.4, 5, 17, .16, .14), False, ride(26, .72, turn=-.12)),
        ((17, 5, 10, -.41, .25), True, ride(32, .47, turn=.18, look=.06)),
        ((10.5, 9, 23, .60, .50), True, ride(43, look=-.07, turn=.063)),
        ((15.5, 13, 40, 3.14, .05), True, ride(30, .55, look=.25)),
    ]),
    ('greenglass', [
        ((15.5, 5, 10, .025, .07), False, ride(54, 1, look=.045)),
        ((15.5, 1, 22, .035, .12), False, ride(29, .6, turn=.1)),
        ((22.5, 1, 29, 0, 0), False, approach(3.5)),
        ((15.5, 13, 16, 0, -.33), True, ride(52, turn=.045, side=-.48)),
    ]),
    ('instrument-wells', [
        ((15.5, 5, 8.5, 0, .08), False, ride(46, 1, look=.07)),
        ((15.5, 1, 17.5, 0, 0), False, approach(4.0)),
        ((12.5, 9, 20.35, .30, .02), True, ride(56, turn=-.13, side=.9)),
        ((16, 13, 40.5, 3.14, -.37), True, ride(44, turn=.065, side=-.48)),
    ]),
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('host', type=Path)
    parser.add_argument('--out', type=Path, default=ROOT / 'docs/salt-choir')
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    for wing, (name, shots) in enumerate(SHOTS, 1):
        with tempfile.TemporaryDirectory() as folder:
            tmp = Path(folder)
            frames = 0
            for i, (pose, active, moves) in enumerate(shots):
                (tmp/'moves.txt').write_text(moves, encoding='ascii')
                cmd = [str(args.host.resolve()), 'shot', '0', '2', '--wing', wing, '--pack', '1',
                       '--pose', *pose, '--replay', 'moves.txt']
                if active:
                    cmd.append('--powered')
                proc = subprocess.run(list(map(str, cmd)), cwd=tmp, text=True, capture_output=True)
                if proc.returncode:
                    raise RuntimeError((name, i, proc.stderr))
                rows = list(csv.DictReader(StringIO(proc.stdout)))
                if not rows or int(rows[-1]['contacts']):
                    raise RuntimeError((name, i, rows[-1]))
                if any(line.split()[-1]=='1' for line in moves.splitlines()) and rows[0]['faces']==rows[-1]['faces']:
                    raise RuntimeError(f'Machine did not change the scene in {name}')
                for row in rows:
                    (tmp/row['file']).rename(tmp/f'{frames:05}.ppm')
                    frames += 1
            subprocess.run(['ffmpeg', '-loglevel', 'error', '-y', '-framerate', '20', '-i',
                            str(tmp/'%05d.ppm'), '-vf', 'scale=640:480:flags=neighbor',
                            '-vcodec', 'libx264', '-crf', '20', '-pix_fmt', 'yuv420p', '-an',
                            '-movflags', '+faststart', str(args.out/(name+'.mp4'))], check=True)
            print(name, frames, 'frames')


if __name__ == '__main__':
    main()
