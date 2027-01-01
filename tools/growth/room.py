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
cores = "--cores" in sys.argv
native = "--native" in sys.argv or cores
cadence = "--cadence" in sys.argv or native
dispatch = "--dispatch" in sys.argv or cadence
thicket = "--thicket" in sys.argv or dispatch
if thicket and plants:
    raise SystemExit("Choose either --plants or --thicket")
board = "COM14" if dispatch else "COM15" if thicket else "COM19"
filename = "thicket-timings.json" if thicket else "foliage-timings.json" if plants else "scaling-timings.json"
if dispatch:
    filename = "cores.json" if cores else "native.json" if native else "cadence.json" if cadence else "dispatch-com14.json"
variant = "pipeline" if cadence else "tuning"
time_key = "period_us" if cadence else "render_us"
data = json.loads((ROOT / "docs/salt-choir" / filename).read_text())
baseline = data.get("baseline", 0)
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
# The Thicket capture emits the historical Sprig control too. Keep
# checking all four cameras, but show only timed methods in this viewer.
captured = set(methods)
if dispatch:
    methods = {key: pair for key, pair in methods.items() if pair[1] == 3}
budgets = {name: [] for name in methods}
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
    assert len(poses) == 24 * len(captured)
    if thicket:
        assert all(int(r["replay"]) == 0 for r in poses)
    for i in range(1, 25):
        group = [r for r in poses if int(r["frame"]) == i]
        assert {r["method"] for r in group} == captured
        assert len({(r["x"], r["feet"], r["z"], r["yaw"], r["pitch"], r["tick"]) for r in group}) == 1
        if thicket and not dispatch:
            for row in group:
                coverage = 100 * int(row["hits"]) / int(row["samples"])
                geometry[row["method"]].append(
                    f"{row['polygons']} detail polygons · {row['cards']} cutouts · {coverage:.1f}% cutout coverage")
    for name, (method, preset) in methods.items():
        if route:
            port = ("COM15" if method == "native" else "COM14") if cadence else board
            if native:
                port = "COM14" if method == "native" and route != 6 else "COM15"
            run, = [r for r in data["runs"][port] if r["route"] == route and
                    r["method"] == method and r["dma_pixels"] == 23040
                    and (preset is None or r["flora"] == preset)
                    and (not dispatch or r[variant] == data["default"])]
            if dispatch:
                control, = [r for r in data["runs"][port] if r["route"] == route and
                            r["method"] == method and r["dma_pixels"] == run["dma_pixels"]
                            and r["flora"] == preset and r[variant] == baseline]
                assert control["end"] == run["end"] and control["tiers"] == run["tiers"]
                budgets[name].extend(zip(control[time_key], run[time_key]))
                before, after = sum(control[time_key]), sum(run[time_key])
                if cadence:
                    before, after = control["wall_us"], run["wall_us"]
                label = (f"Sequence  {24e6/before:.2f} \u2192 {24e6/after:.2f} FPS   \u00b7   "
                         f"{(before/after-1)*100:+.1f}%   \u00b7   slowest frame {max(run[time_key])/1000:.1f} ms")
                if cadence:
                    label = port + "   " + label
                geometry[name].extend([label] * 24)
            times = run[time_key]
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
if dispatch:
    payload["budgets"] = budgets
    payload["baseline"] = baseline
    payload["default"] = data["default"]
if cadence:
    payload["cadence"] = True
    if native:
        payload["native"] = True
    payload["board"] = "COM14 / COM15"
html = template.replace("__FRAMES__", json.dumps(payload, separators=(",", ":")))
viewer = "Thicket-COM14.html" if dispatch else "Thicket.html" if thicket else "Grow-Ladder.html" if plants else "Sampling-Room.html"
if cadence:
    viewer = "Cores.html" if cores else "Native.html" if native else "Cadence.html"
(out / viewer).write_text(html, encoding="utf-8", newline="\n")
