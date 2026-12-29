# Salt Choir · Sampling Room

[**Download the offline viewer**](../../evaluation/sampling-room/Salt-Choir-Sampling-Room.zip) · [SHA-256](../../evaluation/sampling-room/SHA256SUMS.txt) · [CYD reference build and timings](../../docs/salt-choir/adaptive.md)

Extract **Sampling-Room.html** and open it in a browser. Start with **Half** beside **Staggered**, then try **Wipe** over the grating and water. On **Canopy**, follow the leaf edges and the fine truss as the viewpoint turns. Select 1∶1 for actual pixel size. Press Space to play or pause and use the arrow keys to step.

These are two synchronized sets of 24 first-person renders. Playback runs at ten frames per second. It shows the image change at equal times, independent of how quickly a CYD can draw. Both sequences use Hybrid, automatic district materials, Auto lighting and both Flowering layers. The first follows the existing Grow Ladder walk and turn. The second pans from beneath the figs with irrigation running.

| Half | Staggered | Temporal |
| --- | --- | --- |
| ![Half](../../evaluation/sampling-room/half.png) | ![Staggered](../../evaluation/sampling-room/stagger.png) | ![Temporal](../../evaluation/sampling-room/temporal.png) |
| **Edge** | **Weave** | **Native** |
| ![Edge](../../evaluation/sampling-room/edge.png) | ![Weave](../../evaluation/sampling-room/weave.png) | ![Native](../../evaluation/sampling-room/native.png) |

[**On the CYDs**](../../docs/salt-choir/sampling.md) · The handheld port adds stable foliage, a menu selector and measurements for all six methods. See the [updated canopy pan](../../docs/salt-choir/sampling/canopy.gif) or [rebuild those frames](canopy/README.md). The original offline viewer below uses the earlier renderer.

[**Longer draw distance**](../../docs/salt-choir/growth.md) · [Offline viewer with frame times](../../evaluation/367fa9b/Sampling-Room-367fa9b.zip). The original viewer and measurements below remain available.

## What each option draws

- **Half** shades 160 × 120 samples, repeating each across four panel pixels. **Native** shades all 320 × 240. The HUD always draws at panel resolution after reconstruction.
- **Edge** changes one corner when adjacent samples support a diagonal. Thin strokes, isolated highlights and flat bands retain the original pixel clusters.
- **Weave** uses complementary quarter steps across the seam between adjacent samples. Its RGB565 rounding alternates with the panel row and preserves the two-pixel channel totals.
- **Staggered** samples even panel columns on one source row and odd columns on the next. It moves the rays by ±¼ source pixel before visibility, depth, material lookup, lines and lighting. Each measured column is kept. A missing column takes the horizontal midpoint and favours the aligned sample in the next row when upper and lower colours agree. This uses 19,200 samples and a fixed pattern. A conventional half-rate full-panel checkerboard would shade 38,400.
- **Temporal** also flips that pattern on successive frames. It estimates the previous ray from yaw and pitch, rejects large colour changes, clamps each accepted channel to the current pair and gives history up to one third of the fill. History stores only the previous measured colours. It resets for each sequence. Translation, new occlusions and independently moving leaves can still break the correspondence.

## What changed

The table compares the top 208 rows of each of the 48 captures. The unchanged fraction counts exact RGB matches to Half. The last two columns are RMS errors in eight-bit RGB against Native and against Native's frame-to-frame changes, excluding the jump between sequences. They provide a numerical comparison of edges and motion. They cannot decide whether a more pixelated waterfall looks better.

| Method | Pixels unchanged from Half | Image error | Change error |
| --- | ---: | ---: | ---: |
| Half | 100% | 23.57 | 32.06 |
| Edge | 95.5% | 22.93 | 31.17 |
| Weave | 57.0% | 21.73 | 29.41 |
| Staggered | 54.7% | 21.59 | 29.23 |
| Temporal | 54.3% | 21.51 | 29.31 |

Staggered is the leading low-memory experiment. Temporal gains little on these views and requires 38,400 extra bytes for RGB565 history. Edge is the most conservative option for keeping the existing look. The comparison is host-only. Its capture arrays and history are separate from the firmware. The gallery packages and browser play build are unchanged.

## Reproduce

Use a Git checkout containing [a46d331](https://github.com/techrote/roof-atlas/commit/a46d331be4f101d6c175239f2b968ba764c21b15), Python 3.10 or later with Pillow and a C++17 compiler. The builder exports that revision to a temporary directory and applies [the experimental sampler](stagger.patch) only there. The [capture driver](capture.cpp) invokes the handheld renderer and records each frame before advancing the simulation. The images are embedded as lossless PNGs. The viewer needs no server.

```
python tools/sampling/build.py --compiler clang++
python tools/sampling/measure.py
```

The viewer opens from `build/sampling/Sampling-Room.html`. The optional measurement script also needs NumPy.
