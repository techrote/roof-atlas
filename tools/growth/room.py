"""Make a synchronized offline viewer for the fixed Half hardware comparison."""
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
filename = "foliage-timings.json" if plants else "scaling-timings.json"
data = json.loads((ROOT / "docs/salt-choir" / filename).read_text())
exe = Path(sys.argv[1]).resolve()
out = exe.parent
# Never label a new camera or renderer with old absolute times.
subprocess.run(["git", "diff", "--exit-code", data["source"], "--", "src", "include"],
               cwd=ROOT, check=True)
methods = ("half", "edge", "weave", "stagger", "temporal", "contour", "current", "ripple", "native")
if plants:
    methods = ("full", "broad", "sprig")
frames = {name: [] for name in methods}
timing = {name: [] for name in methods}
size = 320 * 240 * 2
for route in ((5, 6) if plants else (5, 6, 0)):
    folder = out / ("walk" if route == 5 else "pan" if route == 6 else "fixed")
    folder.mkdir(exist_ok=True)
    command = [exe, "plants"] if plants else [exe]
    if route != 6:
        command.append("walk" if route else "fixed")
    subprocess.run(command, cwd=folder, check=True)
    with (folder / "poses.csv").open() as stream:
        poses = list(csv.DictReader(stream))
    for i in range(1, 25):
        group = [r for r in poses if int(r["frame"]) == i]
        assert {r["method"] for r in group} == set(methods)
        assert len({(r["x"], r["z"], r["yaw"], r["pitch"], r["tick"]) for r in group}) == 1
    for name in methods:
        if route:
            run, = [r for r in data["runs"]["COM19"] if r["route"] == route and
                    r["method"] == ("weave" if plants else name) and r["dma_pixels"] == 23040
                    and (not plants or r["flora"] == methods.index(name))]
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
            if route == 6:
                part, label = times, "pan"
            elif i < 12:
                part, label = times[:12], "walk"
            else:
                part, label = times[12:], "turn"
            fps = len(part) * 1e6 / sum(part)
            timing[name].append(f"{label} {fps:.2f} FPS · {times[i]/1000:.1f} ms")

template = (ROOT / "tools/sampling/viewer.html").read_text(encoding="utf-8")
assert template.count("__FRAMES__") == 1
payload = dict(source=data["source"][:7], frames=frames, timing=timing)
html = template.replace("__FRAMES__", json.dumps(payload, separators=(",", ":")))
(out / ("Grow-Ladder.html" if plants else "Sampling-Room.html")).write_text(html, encoding="utf-8", newline="\n")
