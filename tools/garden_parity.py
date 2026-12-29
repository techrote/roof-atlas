"""Compare handheld Grow Ladder RGB565 output against the exact Breach source."""
import argparse
import csv
import hashlib
from io import BytesIO
import os
from pathlib import Path
import subprocess
import tempfile
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
BREACH = "f23aec01e3659882d5eec53d8145b32d34ee4efb"
FRAME = 320 * 240 * 2
COUNT = (30 + 24 + 12) * 3 * 4


def capture(cxx, folder, revision, route, worker, flowers):
    data = subprocess.check_output(
        ["git", "archive", "--format=zip", revision, "src", "include", "tests/choir_test.cpp"],
        cwd=ROOT)
    with ZipFile(BytesIO(data)) as z:
        z.extractall(folder)
    flags = [cxx, "-std=c++17", "-O2", "-ffp-contract=off", "-UNDEBUG", "-DATLAS_HANDHELD=1",
             "-Iinclude"]
    if os.name != "nt":
        flags.append("-pthread")
    if flowers:
        flags.append("-DPROBE_FLOWERS=1")
    if worker:
        flags.append("-DPROBE_WORKER=1")
        # Retain the original geometry only in the historical Breach control.
        if not flowers and "stableGrowth" in (folder / "include/atlas.h").read_text():
            flags.append("-DPROBE_BREACH_PLANTS=1")
        if (folder / "include/transfer.h").exists():
            flags.append("-DPROBE_WIRE=1")
            if "directWire(" in (folder / "include/transfer.h").read_text():
                flags.append("-DPROBE_PAIRED=1")
            if "bandDepth" in (folder / "include/atlas.h").read_text():
                flags.append("-DPROBE_BAND_DEPTH=1")
    else:
        tour = folder / "tour.exe"
        subprocess.run([*flags, "tests/choir_test.cpp", "src/world.cpp", "-o", tour],
                       check=True, cwd=folder)
        subprocess.run([tour, "--route", route], check=True, cwd=folder)
    program = folder / "garden.exe"
    subprocess.run([*flags, ROOT / "tools/garden_probe.cpp", "src/app.cpp", "src/world.cpp",
                    "src/art.cpp", "src/render.cpp", "-o", program], check=True, cwd=folder)
    pixels = folder / "frames.bin"
    with pixels.open("wb") as out:
        subprocess.run([program, route, "views.csv"], check=True, cwd=folder, stdout=out)
    with (folder / "views.csv").open(newline="") as f:
        views = list(csv.DictReader(f))
    if len(views) != COUNT or pixels.stat().st_size != FRAME * COUNT:
        raise ValueError("Incomplete frame stream")
    for v in views:
        if int(v.pop("assisted")) != int(worker) or int(v.pop("face_mode")) not in ((5,6,7,8,9,10,11,12,13,14,15) if worker else (4,)):
            raise ValueError("Unexpected renderer path")
    return views, pixels


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", default=os.environ.get("CXX", "clang++"))
    parser.add_argument("--candidate", default="HEAD", help="local Git revision with the strip worker")
    parser.add_argument("--flowers", action="store_true",
                        help="compare new art in modes 4 and the current worker on the candidate instead of comparing against Breach")
    args = parser.parse_args()
    build = ROOT / "build"
    build.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=build) as tmp:
        folder = Path(tmp)
        route = folder / "walk.csv"
        reference = args.candidate if args.flowers else BREACH
        old, a = capture(args.compiler, folder / "old", reference, route, False, args.flowers)
        new, b = capture(args.compiler, folder / "new", args.candidate, route, True, args.flowers)
        if old != new:
            raise ValueError("Poses, simulation state or geometry counts changed")
        digest = hashlib.sha256()
        with a.open("rb") as left, b.open("rb") as right:
            for view in new:
                frame = left.read(FRAME)
                if frame != right.read(FRAME):
                    raise ValueError(f"Rendered pixels changed at {view}")
                digest.update(frame)
        print(f"{COUNT} matched frames, {COUNT * FRAME // 2} RGB565 pixels, SHA-256 {digest.hexdigest()}")


if __name__ == "__main__":
    main()
