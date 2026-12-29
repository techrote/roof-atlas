"""Assemble the nine synchronized CYD panel dumps in the build directory."""
import csv
import sys
from PIL import Image, ImageDraw, ImageFont


def font(size, *names):
    for name in names:
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            pass
    return ImageFont.load_default(size=size)


def heading(size):
    return font(size, "segoeuib.ttf", "DejaVuSans-Bold.ttf", "Arial Bold.ttf")


bold, title = heading(18), heading(27)
body = font(15, "segoeui.ttf", "DejaVuSans.ttf", "Arial.ttf")
mono = font(15, "consola.ttf", "DejaVuSansMono.ttf", "Menlo.ttc")
ink, muted, green, gold = "#e4ede7", "#96ada9", "#a8dba3", "#f9b35b"
methods = ("native", "half", "edge", "weave", "stagger", "temporal", "contour", "current", "ripple")
label = sys.argv[1] if len(sys.argv) > 1 else "working tree"

with open("poses.csv", newline="") as f:
    rows = list(csv.DictReader(f))
assert len(rows) == 24*len(methods)
for i in range(1, 25):
    poses = [r for r in rows if int(r["frame"]) == i]
    assert {r["method"] for r in poses} == set(methods)
    assert len({tuple(r[k] for k in ("x", "feet", "z", "yaw", "pitch")) for r in poses}) == 1
    for r in poses:
        assert int(r["tick"]) == 6*i and r["replay"] == "0"
        assert int(r["phase"]) == (i % 2 if r["method"] == "temporal" else i if r["method"] in ("current", "ripple") else 0)


def sheet(i, crop=False):
    height = 1384 if crop else 962
    canvas = Image.new("RGB", (1036, height), "#0e191a")
    d = ImageDraw.Draw(canvas)
    d.text((20, 11), "Grow Ladder   /   Canopy pan", fill=ink, font=title)
    d.text((1016, 21), f"CYD HOST PROOF   ·   {label}", anchor="ra", fill=green, font=mono)
    note = "Fourfold detail below each frame" if crop else "10 samples per second"
    d.text((21, 51), f"Hybrid   ·   Auto FX   ·   320 × 240 display   ·   {note}", font=body, fill=muted)
    d.text((1016, 53), f"FRAME {i+1:02d} / 24    TICK {(i+1)*6:03d}", anchor="ra", font=mono, fill=gold)
    for j, method in enumerate(methods):
        x, y = 20 + (j % 3)*338, 119 + (j // 3)*(420 if crop else 278)
        with open(method + ".rgb565", "rb") as f:
            f.seek(i * 320*240*2)
            img = Image.frombytes("RGB", (320, 240), f.read(320*240*2), "raw", "BGR;16")
        name = "Staggered" if method == "stagger" else method.title()
        d.text((x, y-30), name, fill=ink, font=bold)
        d.text((x+320, y-26), "320 × 240" if j == 0 else "160 × 120",
               fill=green if j == 0 else muted, font=mono, anchor="ra")
        canvas.paste(img, (x, y))
        if crop:
            part = img.crop((42, 124, 122, 158))
            canvas.paste(part.resize((320, 136), Image.Resampling.NEAREST), (x, y+244))
    d.text((20, height-29), "Same camera and tick across all panels. Temporal uses the prior frame, "
           "primed by a stationary render.", font=body, fill=muted)
    return canvas


sheet(4, True).save("canopy.png")
frames = [sheet(i) for i in range(24)]
# A shared palette limits flicker in the motion preview.
contact = Image.new("RGB", (6*259, 4*241))
for i, im in enumerate(frames):
    contact.paste(im.resize((259, 241), Image.Resampling.NEAREST), ((i % 6)*259, (i // 6)*241))
palette = contact.quantize(256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
motion = [im.quantize(palette=palette, dither=Image.Dither.NONE) for im in frames]
motion[0].save("canopy.gif", save_all=True, append_images=motion[1:], duration=100, loop=0, optimize=False)
