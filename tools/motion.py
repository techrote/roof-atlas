"""Compare the reference and accelerated Tideworks paths on a single CYD.

Capture with --port PORT --out private.json, or replay with --read private.json.
Keep the display untouched. Only status and motion commands are sent. No
changes to player settings. Publish only the list of validated measurements.
"""
import argparse
from contextlib import closing
import json
from pathlib import Path

from sweep import Board, STYLES


ORDER = (0, 1, 3, 2, 4, 5)
ROUTES = ('arch', 'viaduct', 'gantry')
# The three reference poses in tests/handheld_test.cpp at serial precision.
ENDS = ((1623, 500, 2109, 59), (1549, 900, 2099, 295), (2236, 1300, 3566, -156))
PHASES = ('setup', 'faces', 'sky', 'lines', 'glow', 'submit')
STABLE = ('edition seed pack area style quality width handheld city pumps logs level '
          'x100 feet100 z100 yaw100 climbing preview overlay roof moons aligned '
          'can_conduct touch_ready nvs restored pending writes save_errors '
          'overflows input_drops steps_dropped batches').split()


def require(ok, message):
    if not ok:
        raise ValueError(message)


def status(raw, last=None):
    require(isinstance(raw, dict) and raw.get('type') == 'status', 'Missing player status')
    require(raw.get('build') in ['roof-atlas/' + s for s in STYLES], 'Unknown firmware')
    for key in STABLE + ['tick', 'frames']:
        require(type(raw.get(key)) is int, 'Missing or invalid status field ' + key)
    require(raw['edition'] == 9 and raw['touch_ready'] == raw['nvs'] == 1,
            'Expected 009 with touch and storage ready')
    require(not any(raw[k] for k in ('overlay', 'preview', 'climbing', 'pending')),
            'Close overlays, leave the preview and let movement and saves finish')
    if last is not None:
        for key in ['build'] + STABLE:
            require(raw[key] == last[key], 'Live player changed during capture: ' + key)
        for key in ('tick', 'frames'):
            require((raw[key] - last[key]) % 2**32 < 2**31, 'Live counter reset: ' + key)
    # Exclude the serial port, hardware identifiers and any unrecognized fields.
    return {k: raw[k] for k in ['type', 'build', 'tick', 'frames'] + STABLE}


def numbers(values, n, low=0):
    return (isinstance(values, list) and len(values) == n
            and all(type(x) is int and x >= low for x in values))


def motion(raw, n):
    route, fast = divmod(n, 2)
    require(isinstance(raw, dict) and raw.get('type') == 'motion' and not raw.get('cancelled'),
            'Missing or interrupted motion sample')
    expected = dict(route=route, fast=fast, frames=24, ticks=144, contacts=0,
                    dropped=0, input_drops=0, overflows=0)
    for key, value in expected.items():
        require(type(raw.get(key)) is int and raw[key] == value,
                f'Motion {n} expected {key}={value}, got {raw.get(key)}')
    require(type(raw.get('min_heap')) is int and raw['min_heap'] > 0, 'Invalid minimum heap')
    end, times, parts = (raw.get(key) for key in ('end', 'render_us', 'parts'))
    require(numbers(end, 4, -315) and end[1] == ENDS[route][1]
            and all(abs(x-y) <= 1 for x, y in zip(end, ENDS[route])), 'Unexpected route endpoint')
    require(numbers(times, 24, 1), 'Expected 24 positive render times')
    require(isinstance(parts, list) and len(parts) == 2, 'Expected walking and turning')
    result = dict(expected, type='motion', min_heap=raw['min_heap'], end=end, render_us=times, parts=[])
    for i, part in enumerate(parts):
        require(isinstance(part, dict) and type(part.get('div')) is int and part['div'] == i+2,
                'Expected Auto half resolution walking, then third resolution turning')
        gap, phases = part.get('gap_us'), part.get('timing_us')
        require(type(gap) is int and gap >= 0, 'Invalid touch gap')
        require(numbers(phases, len(PHASES)) and sum(phases) <= sum(times[12*i:12*i+12]),
                'Invalid accumulated phase timings')
        result['parts'].append(dict(div=i+2, timing_us=phases, gap_us=gap))
    return result


def capture(board):
    last = status(board.status())
    record = {'before': last, 'runs': []}
    for n in ORDER:
        print(f'Running {ROUTES[n//2]} / fast={n%2}', flush=True)
        raw = board.request('motion ' + str(n), 'motion')
        last = status(board.status(), last)  # Also the next run's preflight.
        record['runs'].append({'motion': motion(raw, n), 'after': last})
    return record


def validated(record):
    # A public receipt omits all live player status, retaining only the
    # fixed test scene endpoints and the associated measurement fields.
    if isinstance(record, dict) and record.get('format') == 'atlas-motion-v1':
        values = record.get('measurements')
        require(isinstance(values, list) and len(values)==len(ORDER), 'Expected six measurements')
        return {n:motion(row,n) for n,row in zip(ORDER,values)}
    require(isinstance(record, dict) and isinstance(record.get('runs'), list)
            and len(record['runs']) == len(ORDER), 'Expected six motion records')
    last = status(record.get('before'))
    runs = {}
    for n, row in zip(ORDER, record['runs']):
        require(isinstance(row, dict), 'Invalid motion record')
        last = status(row.get('after'), last)
        runs[n] = motion(row.get('motion'), n)
    return runs


def report(record):
    runs = validated(record)
    for n in range(0, 6, 2):
        require(runs[n]['end'] == runs[n+1]['end'], 'Paired endpoints differ on ' + ROUTES[n//2])

    print('12 frames per row. Render FPS, peak frame and polling gap in ms, phase means in ms/frame.')
    print('route    part  fast    FPS   gain%  max_ms  gap_ms', *(f'{s:>7}' for s in PHASES))
    for route, name in enumerate(ROUTES):
        for i, part in enumerate(('walk', 'turn')):
            window = slice(i*12, (i+1)*12)
            base = sum(runs[2*route]['render_us'][window])
            for fast in (0, 1):
                row = runs[2*route+fast]
                times, detail = row['render_us'][window], row['parts'][i]
                total = sum(times)
                gain = f'{100*(base/total-1):+7.2f}' if fast else '      -'
                print(f'{name:8} {part:5} {fast:4} {12e6/total:6.2f} {gain} '
                      f'{max(times)/1000:7.2f} {detail["gap_us"]/1000:7.2f}',
                      *(f'{t/12000:7.2f}' for t in detail['timing_us']))
    print('Minimum free heap across routes (bytes)', min(v['min_heap'] for v in runs.values()))
    return list(runs.values())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument('--read', type=Path)
    source.add_argument('--port')
    parser.add_argument('--out', type=Path, help='new private result file')
    parser.add_argument('--receipt', type=Path, help='new measurements-only file, excludes player status')
    args = parser.parse_args()
    if (args.port is None) != (args.out is None):
        parser.error('Use --port with --out, or --read alone')
    try:
        if args.read:
            record = json.loads(args.read.read_text(encoding='utf8'))
        else:
            with args.out.open('x', encoding='utf8') as stream, closing(Board(args.port)) as board:
                record = capture(board)
                json.dump(record, stream, indent=2)
                stream.write('\n')
        values = report(record)
        if args.receipt:
            with args.receipt.open('x', encoding='utf8') as stream:
                stream.write('{"format":"atlas-motion-v1","measurements":[\n')
                stream.write(',\n'.join(json.dumps(row) for row in values))
                stream.write('\n]}\n')
    except (ValueError, OSError, RuntimeError) as exc:
        parser.error(str(exc))


if __name__ == '__main__':
    main()
