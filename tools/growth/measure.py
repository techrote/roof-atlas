"""Reproduce Grow Ladder distance comparisons from the repository root."""
import argparse
import csv
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path.cwd()
HERE = Path(__file__).resolve().parent
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--compiler", default="clang++")
parser.add_argument("--out", type=Path, default=Path("build/growth-check"))
args = parser.parse_args()
out = args.out.resolve()
out.mkdir(exist_ok=True, parents=True)

with tempfile.TemporaryDirectory(dir=out) as folder:
    tmp = Path(folder)
    shutil.copytree(ROOT / "include", tmp / "include")
    ship = tmp / "include" / "ship.h"
    source = ship.read_text(encoding="utf-8")
    gate = "bool near(Vec p,float radius)const {"
    assert source.count(gate) == 1
    ship.write_text(source.replace(gate, gate + """
    extern Vec previousEye;
    extern bool holdDistance;
    if(holdDistance){
      float a=previousEye.x-p.x,b=previousEye.y-p.y,c=previousEye.z-p.z;
      return a*a+b*b+c*c<radius*radius;
    }"""), encoding="utf-8")
    exe = tmp / "walk.exe"
    subprocess.run([args.compiler, "-std=c++17", "-O2", "-ffp-contract=off",
                    "-DATLAS_HANDHELD=1", "-D_CRT_SECURE_NO_WARNINGS", "-pthread",
                    "-I", tmp / "include", "-Isrc", "src/render.cpp", "src/app.cpp",
                    "src/art.cpp", "src/world.cpp", HERE / "walk.cpp", "-o", exe], check=True)
    with (out / "distance.csv").open("w", encoding="ascii") as f:
        subprocess.run([exe], stdout=f, cwd=out, check=True)
rows = list(csv.DictReader((out / "distance.csv").open(encoding="ascii")))
for route in ("0","1","2"):
    for mode in ("0","1"):
        for q in ("2","3"):
            items = [r for r in rows if r["route"] == route and r["extended"] == mode and r["quality"] == q]
            counts = [int(r["changed"]) for r in items]
            assert items and counts[0] == 0
            print(f"{route=} {mode=} {q=} n={len(items)-1} total={sum(counts)} "
                  f"peak={max(counts)} facets={max(int(r['facets']) for r in items)} "
                  f"replay={sum(int(r['replay']) for r in items)} overflow={sum(int(r['overflow']) for r in items)}")
