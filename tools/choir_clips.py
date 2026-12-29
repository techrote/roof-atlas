"""Native player studies. Real actions, normal FOV, hard cuts between views."""
import argparse
import csv
from io import StringIO
import json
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


# Each cut starts a fresh replay. Only the shots after the wheel are
# pre-primed. The lift descent and the change at the valve are player actions.
FLOWERING = (
    ('Beneath the bracts and west to the lift', (15.5, 5, 2.5, 0, .17), False,
     ride(33, 1, look=.047) + ride(24, .85, turn=-.27, look=.052) +
     ride(22, .86, turn=-.44, look=-.4) + ride(16, .92, look=-.14)),
    ('Down into the root beds', (6.5, 5, 10.5, 1.57, .04), False,
     ride(7) + ride(53, action=1) + ride(9, .49)),
    ('Prime irrigation', (15.5, 1, 20.9, 0, -.045), False,
     ride(31, 1, look=.043) + ride(10) + ride(28, action=1) + ride(8, look=.26)),
    ('The upper chutes', (12.65, 9, 22.35, .59, .04), True,
     ride(36, turn=.044, look=.15)),
    ('Water over the spillway', (15.42, 5, 13.95, -.16, -.18), True,
     ride(52, -.85, turn=.038, look=.247) + ride(10)),
)
FLOWERING_FLAGS = ['--quality', '3', '--fx', '1', '--mask', '63']


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('host', type=Path)
    parser.add_argument('--out', type=Path, default=ROOT / 'docs/salt-choir')
    parser.add_argument('--flowering', action='store_true',
                        help='only render flowering.mp4 and its replay shot list flowering.json')
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    studies = SHOTS
    if args.flowering:
        studies = (('flowering', [shot[1:] for shot in FLOWERING]),)
    for wing, (name, shots) in enumerate(studies, 1):
        with tempfile.TemporaryDirectory() as folder:
            tmp = Path(folder)
            frames = 0
            cuts = []
            for i, (pose, active, moves) in enumerate(shots):
                (tmp/'moves.txt').write_text(moves, encoding='ascii')
                cmd = [str(args.host.resolve()), 'shot', '0', '2', '--wing', wing, '--pack', '1',
                       '--pose', *pose, '--replay', 'moves.txt']
                if args.flowering:
                    cmd += FLOWERING_FLAGS
                else:
                    cmd += ['--mask', '15']  # Preserve the three original films.
                if active:
                    cmd.append('--powered')
                proc = subprocess.run(list(map(str, cmd)), cwd=tmp, text=True, capture_output=True)
                if proc.returncode:
                    raise RuntimeError((name, i, proc.stderr))
                rows = list(csv.DictReader(StringIO(proc.stdout)))
                if not rows or int(rows[-1]['contacts']):
                    raise RuntimeError((name, i, rows[-1:]))
                if args.flowering:
                    title = FLOWERING[i][0]
                    expected = sum(int(line.split()[0]) for line in moves.splitlines())
                    if len(rows) != expected or any(int(r['divisor']) != 1 or int(r['tick']) != 3*j
                                                    for j, r in enumerate(rows, 1)):
                        raise RuntimeError(f'Unexpected sampling or replay cadence in {title}')
                    cuts.append(dict(title=title, start_frame=frames, frames=len(rows), pose=pose,
                                     powered=active, replay=moves.splitlines()))
                action = any(line.split()[-1] == '1' for line in moves.splitlines())
                if args.flowering and action and pose[1] == 5:
                    if float(rows[0]['feet']) != 5 or float(rows[-1]['feet']) != 1:
                        raise RuntimeError('West lift did not reach the root beds')
                elif action and rows[0]['faces'] == rows[-1]['faces']:
                    raise RuntimeError(f'Machine did not change the scene in {name}')
                for row in rows:
                    (tmp/row['file']).rename(tmp/f'{frames:05}.ppm')
                    frames += 1
            subprocess.run(['ffmpeg', '-loglevel', 'error', '-y', '-framerate', '20', '-i',
                            str(tmp/'%05d.ppm'), '-vf', 'scale=640:480:flags=neighbor',
                            '-vcodec', 'libx264', '-crf', '20', '-pix_fmt', 'yuv420p', '-an',
                            '-movflags', '+faststart', str(args.out/(name+'.mp4'))], check=True)
            if args.flowering:
                record = dict(video='flowering.mp4', fps=20, frames=frames, native_pixels=[320, 240],
                              scale='2x nearest', host_args='0 2 --wing 1 --pack 1 ' + ' '.join(FLOWERING_FLAGS),
                              pose_order='x feet z yaw pitch', replay_order='frames drive turn strafe look action',
                              shots=cuts)
                (args.out/'flowering.json').write_bytes((json.dumps(record, indent=2)+'\n').encode())
            print(name, frames, 'frames')


if __name__ == '__main__':
    main()
