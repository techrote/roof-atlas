"""Package one verified experimental CYD build, or check the resulting ZIP offline."""
import argparse
from io import BytesIO
from pathlib import Path
import re
import subprocess
import sys
from zipfile import BadZipFile, ZIP_DEFLATED, ZipFile, ZipInfo

from pack_firmware import MODES, ROOT, require, sha


VERSION = '010-salt-choir-dev'
TAG = 'roof-atlas-cyd-010-dev'
REPO = 'https://github.com/techrote/roof-atlas'
NOTICES = ('Apache-2.0.txt', 'Diviner-MIT.txt', 'LGPL-2.1.txt',
           'LovyanGFX-1.2.32.txt', 'XPT2046-v1.4.txt')


def check_stamp(app, source):
    marker = f'atlas-fw:{VERSION}:{source}'.encode('ascii') + b'\0'
    require(app.count(b'atlas-fw:') == 1 and marker in app,
            'Expected one clean 010 development marker for the supplied source commit')


def contents(directory, mode, source):
    require(re.fullmatch('[0-9a-f]{40}', source) and source != '0' * 40,
            'Supply the full lowercase Git commit SHA')
    require(directory.is_dir(), 'Missing firmware package directory')
    subprocess.run([sys.executable, str(ROOT / 'tools/pack_firmware.py'), '--verify',
                    '--env', mode, '--out', str(directory)], check=True)
    stem = 'roof-atlas-' + mode
    files = {stem + suffix: (directory / (stem + suffix)).read_bytes()
             for suffix in ('-FULL-4MB.bin', '-APP.bin', '.json', '-SHA256SUMS.txt')}
    check_stamp(files[stem + '-APP.bin'], source)
    files['CYD-010.md'] = (ROOT / 'docs/CYD-010.md').read_bytes()
    for name in NOTICES:
        files['notices/' + name] = (ROOT / 'docs/notices' / name).read_bytes()
    require(all(files.values()), 'Empty package input')
    files['SOURCE.txt'] = (f'Roof Atlas CYD {VERSION}\nStartup {mode}\nPackage {TAG}\n'
                           f'Source {REPO}/tree/{source}\n'
                           f'Development only. No clean install or rollback qualification.\n').encode('ascii')
    files['SHA256SUMS.txt'] = ''.join(
        f'{sha(data)}  {name}\n' for name, data in sorted(files.items())).encode('ascii')
    return files


def archive(files):
    stream = BytesIO()
    with ZipFile(stream, 'w') as z:
        for name in sorted(files):
            # Stable timestamps and Unix permissions across CI and desktop builds.
            entry = ZipInfo(name, (1980, 1, 1, 0, 0, 0))
            entry.create_system = 3
            entry.external_attr = 0o100644 << 16
            z.writestr(entry, files[name], compress_type=ZIP_DEFLATED, compresslevel=9)
    return stream.getvalue()


def checksum(path):
    return f'{sha(path.read_bytes())}  {path.name}\n'.encode('ascii')


def verify(path, sums, files):
    require(sums.read_bytes() == checksum(path), 'Wrong ZIP checksum')
    with ZipFile(path) as z:
        require(sorted(z.namelist()) == sorted(files), 'Unexpected or missing ZIP members')
        for item in z.infolist():
            expected = files[item.filename]
            require(item.file_size == len(expected) and z.read(item) == expected,
                    'ZIP member differs from verified input: ' + item.filename)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source', required=True, help='full source commit SHA')
    p.add_argument('--env', required=True, choices=MODES)
    p.add_argument('--dir', type=Path, required=True, help='existing pack_firmware.py output')
    p.add_argument('--out', type=Path, required=True, help='release directory')
    p.add_argument('--check', action='store_true', help='recheck existing ZIP and sidecar only')
    args = p.parse_args()
    path = args.out / f'{TAG}-{args.env}.zip'
    sums = path.with_suffix('.zip.sha256')
    try:
        files = contents(args.dir, args.env, args.source)
        if not args.check:
            args.out.mkdir(exist_ok=True, parents=True)
            require(not path.exists() and not sums.exists(), 'Output exists, use --check or a fresh directory')
            data = archive(files)
            with path.open('xb') as stream:
                stream.write(data)
            with sums.open('xb') as stream:
                stream.write(checksum(path))
        verify(path, sums, files)
        print(sums.read_text(encoding='ascii').strip())
    except (OSError, ValueError, BadZipFile, subprocess.CalledProcessError) as exc:
        p.error(str(exc))


if __name__ == '__main__':
    main()
