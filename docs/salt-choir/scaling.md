# Grow Ladder · fixed Half and selective shimmer

[**Offline comparison ZIP**](../../evaluation/43b12c0/Sampling-Room-43b12c0.zip) · [**Hybrid firmware**](../../evaluation/43b12c0/roof-atlas-cyd-010-dev-hybrid.zip) · [All profiles](../../evaluation/README.md) · [SHA-256](../../evaluation/43b12c0/SHA256SUMS.txt) · [Install and recover](../CYD-010.md) · [Source](https://github.com/techrote/roof-atlas/tree/43b12c072d56f02d4f5509d2004c5dd72053b23e) · [Previous build](growth.md)

**Try Contour first** if you like the chunky foliage in Half. It preserves 89% of the nearest-neighbour pixels on the walk and smooths supported diagonals for about one tenth of a frame per second below Weave. **Ripple** keeps the steel steady while light shifts across leaves and running water. **Current** is softer and costs more. It followed Native motion most closely in these two clips.

On the CYD, start Grow Ladder. Hold to open the menu. Hold the resolution tile on the right of row two for just over half a second and release to cycle the method. Tap to change resolution. The board starts at **fixed Half** with Weave selected in this wing. Auto, Native and Third are still available. These eight Half methods only affect Grow Ladder, before the HUD. Restarting resets the choice.

Extract both HTML files. Open **Sampling-Room.html** to compare the walk, canopy pan and a frozen scene. Try Temporal against Ripple in Wipe. Open **Falls-Walk.html** to compare the old and new draw distances over 64 forward steps with the same Weave filter. Step either viewer with the arrow keys. These are host renders of the CYD output played at ten samples per second. The first two Sampling Room clips show matching COM19 frame times.

![Nine simultaneous sampling methods on one canopy frame with fourfold crops](sampling/scaling.png)

## What moves with the camera held still

Fix the world tick, artwork, lights and camera. Advance the reconstruction phase alone over 24 frames. The [phase results](sampling/shimmer.csv) measure the average share of the 320 × 208 scene that changes between adjacent frames. The HUD is excluded.

| Method | Changed per step | Largest channel step in RGB565 | Where motion comes from |
|---|---:|---:|---|
| Temporal | 65.00% | 46 | Alternating sample positions with previous-frame reconstruction |
| Ripple | 2.06% | 12 | Tagged leaf and water polygons that win the depth test |
| Current | 0.28% | 1 | Rounding on bright green and cyan clusters with support on both axes |
| Contour and all other methods | 0% | 0 | Static reconstruction |

Contour uses the vertical and horizontal neighbours only when both support a brighter or darker corner. Isolated highlights can soften. Current combines a cross filter with sharper treatment of accents. Its colour test can pick up similar materials. Ripple starts from Weave and transfers light between rows inside a marked sample. The pair sum was exact in every tested RGB channel. A 640-byte ring records the visible tags. Both new animated modes use the simulation clock and freeze their phase with animation or FX off. None of the three new filters needs a previous frame.

The [motion results](sampling/scaling.csv) also compare consecutive RGB changes against Native, independently for walk plus turn and canopy. Current scored 25.94 and 26.09 RMS on 0–255 channels, versus 26.94 and 27.14 for Weave. This measures agreement with Native, not preference for a sharper or softer image.

## Which plants still change

The initial extension in [367fa9b](growth.md) still popped during physical play. The new handheld garden doubles the previous **group visibility radius** for plant calls with a distance extension. Fine blades, flowers and individual strands have separate budgets. The central crossing keeps its major leaves and roots in place farther out. Distant leaves taper down to fewer faces. The loom and spillway ivy use the same plant rules. The torn pipe also keeps its detailed rim through the approach.

Hold the camera, tick and frustum constant and change only the eye used for trim distance checks by one 100 ms walk step. Count scene pixels where the sum of the absolute changes in the three RGB565 channels reaches 12. Values include detail changes on nearby machinery. These are worst single steps on three host walks, with plain Half expansion or Native.

| Approach | Half before → now | Native before → now |
|---|---:|---:|
| Entrance to falls | 1,036 → 576 | 1,077 → 501 |
| Beside cascade | 756 → 496 | 965 → 512 |
| Across west bank | 428 → 276 | 381 → 264 |

Over 119 transitions, Half had 26,364 strong changes compared with 30,184 previously. Across the west bank alone the total rose from 2,748 to 2,808. Counting changes of **any** size gives 107,840 across all paths, up from 65,828. More gradual changes have replaced some large jumps. This test cannot establish that all visible popping is gone. [Earlier samples](sampling/distance.csv) · [Current samples](sampling/reach.csv) · use rows with `extended=1` in each.

## COM19 · Hybrid 43b12c0

One stationary priming frame per run, no polling during samples, same seed, 320 × 240 landscape, Auto pack and Auto FX, mask 63. The first 12 frames walk and the next 12 turn. A second 24-frame run looks across the irrigated canopy. FPS is frame count divided by total render time. The last column is a separate forced 2,560-pixel buffer walk. The other columns use the normal 23,040-pixel buffer. An empty entry means unmeasured.

| Method | Walk FPS | Turn FPS | Pan FPS | Worst normal frame, ms | Small walk FPS |
|---|---:|---:|---:|---:|---:|
| Nearest | 11.86 | 12.44 | 12.14 | 86.9 | |
| Edge | 11.46 | 11.85 | 11.67 | 89.4 | |
| Weave | 11.55 | 12.07 | 11.90 | 87.9 | 9.77 |
| Stagger | 9.93 | 10.17 | 10.19 | 103.3 | |
| Temporal | 6.58 | 6.76 | 6.99 | 154.1 | 7.49 |
| **Contour** | **11.45** | **11.94** | **11.70** | **89.2** | **9.23** |
| **Current** | **10.60** | **10.77** | **10.85** | **96.2** | **8.63** |
| **Ripple** | **11.32** | **11.78** | **11.56** | **90.5** | **9.49** |
| Native | 6.16 | 6.12 | 6.14 | 169.7 | |

[Per-frame timings and counters](scaling-timings.json) cover 25 runs including the two additional Auto probes. No dropped steps, input queue drops, contacts, overflow, sampler fallback or geometry replay in the 600 timed frames. Minimum sampled free heap was 53,320 bytes. The normal buffer returned after the small-buffer tests. Rapid-turn Auto reached 15.27 FPS in Third. Fixed Half remains below 15 FPS.

On the [same board previously](growth-timings.json), Weave walked at 12.59 FPS. Setup rose from 11.78 to 17.33 ms per frame. The peak cached polygon count on that walk rose from 1,067 to 1,352. The next target is earlier rejection of hidden plant groups before generating their blades. A projected plate now uses 30 bytes instead of 38, with extra corners stored separately for clipped polygons. The 1,600-entry limit accommodated the busiest tested pan at 1,465. Ordered replay remains available under pressure.

The player tried Ripple on COM19 and liked the overall look. They suggested spending fewer triangles on small flowers, some vines and bunting. Remaining popping was not separately rated.

Only the Hybrid application ran on hardware. The prior full image was verified privately. Application bytes, sector padding and untouched flash ranges matched after writing. The original checkpoint and chapter state survived reboot and the probes. These are scripted timings. They do not measure physical touch latency, optical cadence, clean installation or a rollback. Stone, Neon and full images received build and package checks only.

## Reproduce

Use the [43b12c0 source](https://github.com/techrote/roof-atlas/tree/43b12c072d56f02d4f5509d2004c5dd72053b23e) for these historical timings. See the [foliage comparison](foliage.md) for the newer build. Run from the repository root with Python, Pillow and NumPy. Substitute your executable directory for `Release` on a single-configuration generator. The room target checks the renderer and headers against the firmware source before labelling the images.

```sh
cmake -S tools/sampling/canopy -B build/scaling -DCAPTURE_LABEL=43b12c0
cmake --build build/scaling --config Release --target compare
cmake --build build/scaling --config Release --target room
python tools/sampling/canopy/metrics.py build/scaling/Release
python tools/sampling/canopy/metrics.py build/scaling/Release --fixed
python tools/growth/measure.py --compiler clang++ --out build/reach
```

Send `motion 11 15 contour` for the walk or `motion 13 15 ripple` for the pan. Replace the last token with `half`, `edge`, `weave`, `stagger`, `temporal`, `contour`, `current`, `ripple` or `native`. Live selection is `sampling 0` through `sampling 7` in that order, with `quality 2` for fixed Half. Native uses `quality 3`. The [earlier timing guide](sampling.md) explains the overlapping subtotals.

Both 792-frame parity suites passed, comparing the historical art against Breach and the new art against its serial renderer. The 31 original chapter gallery files reproduced byte for byte. The released browser and CYD downloads remain separate.
