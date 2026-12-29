"""Build a labelled contact sheet from measure.py output. Requires Pillow."""
from pathlib import Path
import csv
import sys
from array import array
from PIL import Image, ImageDraw, ImageFont

out = Path(sys.argv[1] if len(sys.argv) > 1 else "build/growth-check")
with (out / "distance.csv").open(encoding="ascii") as src:
    results = {(int(r["extended"]), int(r["route"]), int(r["frame"])): r
               for r in csv.DictReader(src) if r["quality"] == "2"}

def face(size, bold=False):
    for path in ("segoeuib.ttf" if bold else "segoeui.ttf",
                 "DejaVuSans-Bold.ttf" if bold else "DejaVuSans.ttf"):
        try:
            return ImageFont.truetype(path, size)
        except OSError:
            pass
    return ImageFont.load_default(size=size)

def frame(mode, route, frame_id, state):
    path = out / f"{mode}-{route}-{frame_id}-{state}.rgb"
    values = array("H", path.read_bytes())
    assert len(values) == 320*210
    image = Image.new("RGB", (320,210))
    image.putdata([((v>>11)*255//31, ((v>>5)&63)*255//63, (v&31)*255//31) for v in values])
    return image

scenes = [(0, 9, "Entrance canopy"), (0, 50, "Spillway ivy"),
          (1, 13, "East bank"), (2, 16, "West ferns"),
          (0, 45, "Largest increase, near the spillway")]
sheet = Image.new("RGB", (1368, 1488), "#091315")
p = ImageDraw.Draw(sheet)
white, muted, gold, mint = "#eef5ef", "#a8c0bf", "#ffc382", "#83e9c4"
def text(x, y, s, size, colour=white, bold=False, right=False):
    font = face(size, bold)
    p.text((x - (p.textlength(s, font=font) if right else 0), y),
           s, fill=colour, font=font)

text(28, 18, "Grow Ladder   /   Foliage at walking speed", 32, bold=True)
text(1340, 32, "HOST RENDER     /     HALF     /     100 ms STEPS", 15, mint, True, True)
text(28, 68, "Each pair holds the camera and animation still. Only the distance checks move from the previous eye position to the current one.", 19, muted)
for mode, left in enumerate((28, 692)):
    ink = mint if mode else gold
    text(left, 108, "Extended range" if mode else "Original range", 24, ink, True)
    p.line((left, 150, left+647, 150), fill=ink, width=2)
    for index, state in enumerate(("Previous position", "Current position")):
        text(left + index*328, 161, state, 16, muted, True)
    for index, (route, frame_id, name) in enumerate(scenes):
        result = results[mode, route, frame_id]
        y = 196 + index*251
        text(left, y, name, 17, white, True)
        text(left + 648, y, f"{int(result['changed']):,} pixels changed", 17, ink, True, True)
        for col, state in enumerate(("held", "current")):
            sheet.paste(frame(mode, route, frame_id, state), (left+328*col, y+29))
text(28, 1456, "Each view shows the top 320 × 210 panel pixels in RGB565. The counts include every visible change from distance checks in that region.", 15, muted)
sheet.save(out / "distance.png", optimize=True)
