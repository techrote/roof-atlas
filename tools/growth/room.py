"""Make a synchronized offline viewer for the Grow Ladder hardware comparisons."""
import base64
import csv
import io
import json
from pathlib import Path
import subprocess
import sys
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
plants = "--plants" in sys.argv
thicket = "--thicket" in sys.argv
if thicket and plants:
    raise SystemExit("Choose either --plants or --thicket")
board = "COM15" if thicket else "COM19"
filename = "thicket-timings.json" if thicket else "foliage-timings.json" if plants else "scaling-timings.json"
data = json.loads((ROOT / "docs/salt-choir" / filename).read_text())
exe = Path(sys.argv[1]).resolve()
out = exe.parent
# Never label a new camera or renderer with old absolute times.
subprocess.run(["git", "diff", "--exit-code", data["source"], "--", "src", "include"],
               cwd=ROOT, check=True)
# Capture name -> (board sampling method, optional foliage preset).
if thicket:
    methods = {plant + mode: (mode, preset) for mode in ("native", "weave")
               for plant, preset in (("sprig", 2), ("thicket", 3))}
    routes = (5, 6, 7)
elif plants:
    methods = {name: ("weave", i) for i, name in enumerate(("full", "broad", "sprig"))}
    routes = (5, 6)
else:
    methods = {name: (name, None) for name in
               ("half", "edge", "weave", "stagger", "temporal", "contour", "current", "ripple", "native")}
    routes = (5, 6, 0)
geometry = {name: [] for name in methods}
frames = {name: [] for name in methods}
timing = {name: [] for name in methods}
size = 320 * 240 * 2
for route in routes:
    folder = out / {0: "fixed", 5: "walk", 6: "pan", 7: "away"}[route]
    folder.mkdir(exist_ok=True)
    command = [exe, "thicket"] if thicket else [exe, "plants"] if plants else [exe]
    if route != 6:
        command.append(folder.name)
    subprocess.run(command, cwd=folder, check=True)
    with (folder / "poses.csv").open() as stream:
        poses = list(csv.DictReader(stream))
    assert len(poses) == 24 * len(methods)
    if thicket:
        assert all(int(r["replay"]) == 0 for r in poses)
    for i in range(1, 25):
        group = [r for r in poses if int(r["frame"]) == i]
        assert {r["method"] for r in group} == set(methods)
        assert len({(r["x"], r["feet"], r["z"], r["yaw"], r["pitch"], r["tick"]) for r in group}) == 1
        if thicket:
            for row in group:
                coverage = 100 * int(row["hits"]) / int(row["samples"])
                geometry[row["method"]].append(
                    f"{row['polygons']} detail polygons · {row['cards']} cutouts · {coverage:.1f}% cutout coverage")
    for name, (method, preset) in methods.items():
        if route:
            run, = [r for r in data["runs"][board] if r["route"] == route and
                    r["method"] == method and r["dma_pixels"] == 23040
                    and (preset is None or r["flora"] == preset)]
            times = run["render_us"]
            assert not run["fallbacks"] and len(times) == 24
        raw = (folder / (name + ".rgb565")).read_bytes()
        assert len(raw) == 24 * size
        for i in range(24):
            image = Image.frombytes("RGB", (320, 240), raw[i*size:(i+1)*size], "raw", "BGR;16")
            buf = io.BytesIO()
            image.save(buf, format="PNG", compress_level=3)
            frames[name].append("data:image/png;base64," + base64.b64encode(buf.getvalue()).decode())
            if not route:
                timing[name].append("phase only · host")
                continue
            if route in (6, 7):
                part, label = times, "pan"
            elif i < 12:
                part, label = times[:12], "walk"
            else:
                part, label = times[12:], "turn"
            fps = len(part) * 1e6 / sum(part)
            timing[name].append(f"{label} {fps:.2f} FPS · {times[i]/1000:.1f} ms")

template = (ROOT / "tools/sampling/viewer.html").read_text(encoding="utf-8")
assert template.count("__FRAMES__") == 1
payload = dict(source=data["source"][:7], frames=frames, timing=timing, board=board)
if thicket:
    payload["geometry"] = geometry
html = template.replace("__FRAMES__", json.dumps(payload, separators=(",", ":")))
viewer = "Thicket.html" if thicket else "Grow-Ladder.html" if plants else "Sampling-Room.html"
(out / viewer).write_text(html, encoding="utf-8", newline="\n")
