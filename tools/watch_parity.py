"""Compare the live handheld renderer and Last Watch b905458 on identical poses."""
import argparse
import hashlib
from io import BytesIO
import os
from pathlib import Path
import subprocess
import tempfile
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
BASE = "b90545857437b60db201cbae6ee4d166daefc658"
FRAME = 320 * 240 * 2
COUNT = 2 * 2 * 3 * (3 * 25 + 13 * 4) + 2 * 240


def capture(cxx, src, out):
    flags = ["-std=c++17", "-O2", "-ffp-contract=off", "-DATLAS_HANDHELD=1"]
    if os.name != "nt":
        flags.append("-pthread")
    sources = [src / "src" / (name + ".cpp") for name in ("app", "world", "art", "render")]
    exe = out / "watch.exe"
    subprocess.run([cxx, *flags, "-I", src / "include", ROOT / "tools/watch_probe.cpp",
                    *sources, "-o", exe], cwd=out, check=True)
    subprocess.run([exe], cwd=out, check=True)
    assert (out / "rgb565.bin").stat().st_size == FRAME * COUNT
    return (out / "poses.csv").read_text().splitlines()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", default=os.environ.get("CXX", "c++"))
    compiler = parser.parse_args().compiler
    with tempfile.TemporaryDirectory() as folder:
        base = Path(folder) / "base"
        live = Path(folder) / "live"
        live.mkdir()
        archive = subprocess.check_output(
            ["git", "archive", "--format=zip", BASE, "include", "src"], cwd=ROOT)
        with ZipFile(BytesIO(archive)) as z:
            z.extractall(base)
        poses = capture(compiler, base, base)
        assert len(poses) == COUNT + 1 and poses == capture(compiler, ROOT, live), "camera changed"
        digest = hashlib.sha256()
        with (base / "rgb565.bin").open("rb") as old, (live / "rgb565.bin").open("rb") as new:
            for pose in poses[1:]:
                a, b = old.read(FRAME), new.read(FRAME)
                if a != b:
                    width = int(pose.split(",")[1])
                    j = next(i for i in range(FRAME) if a[i] != b[i]) // 2
                    raise AssertionError(f"Pixel {j % width},{j // width}\n{poses[0]}\n{pose}")
                digest.update(a)
        print(f"Last Watch {COUNT} matching RGB565 frames, SHA-256 {digest.hexdigest()}")


if __name__ == "__main__":
    main()
