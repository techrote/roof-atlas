"""Build matched C++ renderers, compare raw frames and time both in ABBA order."""
import argparse
import hashlib
import os
from pathlib import Path
import statistics
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
BASE = "56380abcbd6a2d26a2432117ef284e4ec6e4b9fc"
SIZE = 320 * 240 * 2


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base", default=BASE, help="local Git object containing src/render.cpp")
    parser.add_argument("--original", action="store_true", help="also pin the world, app and art to --base")
    parser.add_argument("--verify-only", action="store_true", help="compare every pixel without timing")
    parser.add_argument("--compiler", default=os.getenv("CXX", "clang++"))
    parser.add_argument("--rounds", type=int, default=2, help="ABBA blocks")
    parser.add_argument("--repeat", type=int, default=2, help="warm renders per view")
    args = parser.parse_args()
    if min(args.rounds, args.repeat) < 1:
        parser.error("rounds and repeat must be positive")
    work = ROOT / "build/render008"
    work.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=work) as folder:
        temp = Path(folder)
        old = temp / "reference.cpp"
        old.write_bytes(subprocess.check_output(
            ["git", "show", args.base + ":src/render.cpp"], cwd=ROOT))
        # Freeze all shared sources before the first build so both variants
        # see identical app logic, animation and map generation.
        support = ["include/atlas.h", "src/app.cpp", "src/art.cpp", "src/world.cpp"]
        extra = []
        if not args.original:
            support.append("include/preview.h")
            extra.append("-DPROBE_ORRERY")
        # Snapshot the transitive renderer headers too. The archived
        # world and API below still come from --base for --original.
        for source in (ROOT / "include").rglob("*.h"):
            rel = source.relative_to(ROOT / "include")
            if rel.as_posix() in ("atlas.h", "preview.h"):
                continue
            dest = temp / rel
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(source.read_bytes())
        for rel in support:
            content = (subprocess.check_output(["git", "show", args.base + ":" + rel], cwd=ROOT)
                       if args.original else (ROOT / rel).read_bytes())
            if rel.endswith("atlas.h") and b"journal=" not in content:
                # 007 has no journal. Leave this additional flag false for the probe.
                content = content.replace(b"map=false,", b"map=false,journal=false,")
            if rel.endswith("atlas.h") and b"uint8_t pack" not in content:
                # Add only the inactive field for the Classic comparison.
                content = content.replace(b"struct App {", b"struct App { uint8_t pack=0;")
            if rel.endswith("atlas.h") and b"int divisor()" not in content:
                # Older renderers chose the sampling rate inline. Expose their
                # exact policy to the current renderer in this temporary App.
                content = content.replace(b"struct App {", b"struct App { int divisor()const{"
                    b"return quality==Third?3:quality==Half?2:quality==Native?1:"
                    b"(turnIdle<90?3:idle<220||held?2:1);}")
            if rel.endswith("atlas.h") and b"bool city=" not in content:
                content = content.replace(b"struct World {",b"struct World { bool city=false,cityPower=false;"
                                          b"int extent(int a)const{return a==1?12:32;}")
            if rel.endswith("atlas.h") and b"shipActive()" not in content:
                # Keep all new machinery inaccessible in the archived app.
                content = content.replace(b"Archive, Blocked };", b"Archive, Blocked, Lift, Conduct, Hatch };")
                content = content.replace(b"struct App {", b"struct App { uint8_t fx=0,fxMask=0;")
                content = content.replace(b"struct World {", b"struct World { uint8_t wing=0,systems=0;"
                                          b"bool shipActive()const{return false;}")
            (temp / Path(rel).name).write_bytes(content)
        exe = [temp / (name + ".exe") for name in ("baseline", "candidate")]
        raw = [temp / (name + ".rgb565") for name in ("baseline", "candidate")]
        sizes = []
        for i, renderer in enumerate([old, ROOT / "src/render.cpp"]):
            subprocess.run([args.compiler, "-std=c++17", "-O2", "-ffp-contract=off",
                            "-D_CRT_SECURE_NO_WARNINGS", *extra, "-I.", "app.cpp", "art.cpp", "world.cpp",
                            renderer, ROOT / "tools/renderer_probe.cpp", "-o", exe[i]], check=True, cwd=temp)
            data = subprocess.check_output([exe[i], "0", raw[i]], text=True).split()
            sizes.append(int(data[1]))
        with raw[0].open("rb") as left, raw[1].open("rb") as right:
            frames = 0
            sha = hashlib.sha256()
            while True:
                a, b = left.read(SIZE), right.read(SIZE)
                if a != b:
                    raise ValueError(f"frame {frames} differs")
                if not a:
                    break
                sha.update(a)
                frames += 1
        if frames != (768 if args.original else 1056) or sizes[1] > sizes[0]:
            raise ValueError(f"unexpected frame count {frames} or memory growth {sizes}")
        print(f"{frames} frames identical, SHA-256 {sha.hexdigest()}, workspace {sizes} bytes")
        if args.verify_only:
            return
        results = [[], []]
        for i in [0, 1, 1, 0] * args.rounds:
            run = subprocess.check_output([exe[i], str(args.repeat), "-"], text=True)
            results[i].append(list(map(int, run.split()[2:])))
        print("Median total milliseconds per matched group, reference -> candidate")
        for label, begin, factor in [("warm", 0, args.repeat), ("remesh", 9, 1)]:
            for j, group in enumerate(("stone", "neon", "hybrid", "all")):
                start, stop = (3*j, 3*j+3) if j<3 else (0, 9)
                before, after = [
                    statistics.median(sum(row[begin+start:begin+stop]) for row in runs)
                    / factor / 1e6 for runs in results]
                print(f"{label:6} {group:6} {before:8.2f} -> {after:8.2f} ms"
                      f"  {100*(after/before-1):+.1f}%")


if __name__ == "__main__":
    main()
