"""Recreate the silent integration film. Run python tools/choir_walk.py
with a C++17 compiler, FFmpeg (libx264) and ffprobe available on PATH.
Pass --cxx clang++ or run in a Visual Studio command prompt with --cxx cl.
Straight sections play at 8x, turns and lift rides at 4x. Short still
frames leave time to see the action prompts and results.
"""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
WORK = ROOT / 'build/salt-face'


def compile_tool(cxx, work, name, sources):
    target = work / (name + ('.exe' if os.name == 'nt' else ''))
    if Path(cxx).stem.lower() == 'cl':
        args = ['/nologo', '/std:c++17', '/EHsc', '/O2', '/fp:strict', '/UNDEBUG',
                f'/I{ROOT / "include"}', f'/Fe{target}']
    else:
        args = ['-std=c++17', '-O2', '-ffp-contract=off', '-UNDEBUG', '-I', ROOT / 'include',
                '-o', target]
    subprocess.run([cxx, *args, *(ROOT / s for s in sources)], cwd=work, check=True)
    return target


def encode(work, replay, route):
    movie = work / 'walk.mp4'
    raw = 'rgb565le' if sys.byteorder == 'little' else 'rgb565be'
    common = ['ffmpeg', '-loglevel', 'error', '-nostdin', '-y', '-f', 'rawvideo',
              '-pixel_format', raw, '-video_size', '320x240', '-framerate', '30', '-i', '-',
              '-an', '-vf', 'format=rgb24,scale=640:480:flags=neighbor,format=yuv420p',
              '-c:v', 'libx264', '-preset', 'medium', '-b:v', '525k', '-threads', '4']
    for phase in (1, 2):
        output = ['-f', 'null', os.devnull] if phase == 1 else ['-movflags', '+faststart', movie]
        with subprocess.Popen([replay, route], cwd=work, stdout=subprocess.PIPE) as frames:
            try:
                subprocess.run([*common, '-pass', str(phase), *output], cwd=work,
                               stdin=frames.stdout, check=True)
            finally:
                frames.stdout.close()
            if frames.wait():
                raise RuntimeError('Replay failed')
    results = subprocess.check_output(['ffprobe', '-v', 'error', '-show_streams',
                                       '-of', 'json', movie])
    stream, = json.loads(results)['streams']
    if (stream['codec_name'] != 'h264' or stream['pix_fmt'] != 'yuv420p'
            or not 60 <= float(stream['duration']) <= 85 or movie.stat().st_size >= 6_000_000):
        raise ValueError('Unexpected format, duration or file size')
    print(f"{stream['nb_frames']} frames, {stream['duration']} seconds, {movie.stat().st_size} bytes")
    return movie


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cxx', default=os.environ.get('CXX', 'c++'))
    parser.add_argument('--output', type=Path, default=ROOT / 'docs/salt-choir/walk.mp4')
    args = parser.parse_args()
    WORK.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=WORK) as tmp:
        work = Path(tmp)
        tour = compile_tool(args.cxx, work, 'tour', ['tests/choir_test.cpp', 'src/world.cpp'])
        route = work / 'route.csv'
        subprocess.run([tour, '--route', route], cwd=work, check=True)
        replay = compile_tool(args.cxx, work, 'replay', ['tools/choir_walk.cpp', 'src/world.cpp',
                                                       'src/render.cpp', 'src/art.cpp', 'src/app.cpp'])
        movie = encode(work, replay, route)
        args.output.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(movie, args.output)


if __name__ == '__main__':
    main()
