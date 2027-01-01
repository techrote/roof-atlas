# Grow Ladder · broad leaves and cutout flowers

[**Offline comparison ZIP**](../../evaluation/f055729/Grow-Ladder-f055729.zip) · [**Hybrid firmware**](../../evaluation/f055729/roof-atlas-cyd-010-dev-hybrid.zip) · [All profiles](../../evaluation/README.md) · [Checksums](../../evaluation/f055729/SHA256SUMS.txt) · [Installation and recovery](../CYD-010.md) · [Source](https://github.com/techrote/roof-atlas/tree/f055729852bb7b170446d2de32dc55a51e242d38)

**Sprig** is the default in f055729. See [Thicket on COM15](thicket.md) for the next version. The bigger leaves do most of the performance work. Cutouts bring back the shapes of the hanging flowers and ivy for 0.19 FPS on the measured walk compared with Broad. Choose **Broad** for speed or **Full** to see the previous mesh.

In Grow Ladder, open the menu and **hold Motion** for just over half a second to cycle foliage. A short tap still pauses or resumes artwork animation. **Hold the resolution tile** to cycle the [Half filters](scaling.md). The board starts at fixed Half with Weave. These choices reset on restart. Movement, collision and saves stay the same.

Extract the comparison ZIP and open **Grow-Ladder.html**. Switch the right panel to Broad, then Sprig. Look at the scarlet flowers beside the cyan lift as the camera turns. The walk and pan are synchronized host renders at 10 samples per second. Each caption shows COM19 performance for the section and render time for the individual frame.

![Three Grow Ladder views from the same poses. The columns show Full, Broad and Sprig.](sampling/foliage.png)

## COM19 results

Hybrid application `f055729`, 320 × 240 landscape, fixed Half, Weave, Auto materials, Auto FX and all six effect switches enabled. Same seed, poses, simulation ticks and 23,040-pixel DMA buffer. One untimed priming frame per run. No polling inside a sample. The walk uses 12 forward frames followed by 12 turning frames. The irrigated canopy pan uses 24 frames, with the order of variants reversed. FPS is total frames divided by total render time.

| Foliage | Walk FPS | Turn FPS | Pan FPS | Slowest frame, ms | Mean projected shapes, walk + turn |
|---|---:|---:|---:|---:|---:|
| [Previous Full, 43b12c0](scaling-timings.json) | 11.55 | 12.07 | 11.90 | 87.9 | 1,097 |
| Full | 11.64 | 12.27 | 12.10 | 87.2 | 1,097 |
| Broad | **12.83** | **13.39** | **13.16** | **80.5** | 812 |
| Sprig | 12.64 | 13.29 | 12.97 | 81.1 | 793 |

The [COM19 receipts](foliage-timings.json) contain 480 timed frames across 20 runs. There were no recorded queue drops, lost steps, overflows, contacts, sampler fallbacks or geometry replays. The minimum sampled free heap was 61,260 bytes. The forced 2,560-pixel buffer walked at 10.61 FPS with Sprig and Weave. Normal band transfer resumed afterward.

Other Sprig walking results were 13.05 FPS for nearest-neighbour Half, 12.48 for Contour, 12.43 for Ripple, 11.64 for Current, 7.60 for Temporal and 6.57 for Native. Adaptive resolution reached 16.90 on the fast turn at Third. **Fixed Half still falls short of 15 FPS.** These short tests measure rendering. They give no physical touch latency or optical cadence measurement.

## What changed

- **Broad** keeps anchored branches, trunks and the main leaf silhouettes in 3D. Fewer, larger triangles replace small overlapping lobes, hanging tips and flower petals. The eight large triangles under the orchard sails were already absent from the entrance view. The doubled plant group range remains.
- **Sprig** adds four [16 × 24 cutout designs](../../include/plant_tiles.h) for climbing leaves, pendant flowers, violet tassels and heliconias. Each [screen-facing strip](../../src/sprigs.inc) follows two projected stem points. Its width and reciprocal depth vary down the stem. Transparent texels leave the background intact. Opaque texels compete with nearby geometry at that depth. Broad leaves and solid architecture still have their own geometry. A strip can look flatter when viewed along its stem.
- The foreground core now prepares spillway and deck fittings while the other core prepares the garden. A single integer projection supplies both visibility bounds and subpixel coordinates. During the Weave walk, mean time waiting for the other core fell from 10.84 ms in the previous build to 3.55 in Full and 0.02 in Sprig. Foreground work grew, so this waiting time is only part of the frame. Mean total setup fell from 17.33 to 11.89 ms. The next target is the 32.57 ms face pass and its visible strip work.

The [distance test](sampling/sprig.csv) held pose, frustum and animation fixed and changed the eye used by trim distance rules by one 100 ms step. At Half, strong pixel changes fell from [26,364](sampling/reach.csv) to 5,028 across 119 steps. The entrance peak fell from 576 to 304, cascade from 496 to 356 and west bank from 276 to 52. This isolates distance transitions. It cannot test whether a camera-facing flower looks convincing in motion.

## Verification and reproduction

The prior COM19 recovery image was verified privately. Only the Hybrid application was written. Readback matched the application, padding and all untouched ranges. The expedition checkpoint and chapter state survived. Full installations, actual rollback and the Neon and Stone profiles were not exercised on hardware.

Full reproduced all 648 previous host frames across nine filters, including the frozen phase test. Both 792-frame parity checks and all seven native and sanitizer tests passed. All 31 chapter gallery images matched. These changes are confined to the development branch. Released browser builds and CYD packages are unchanged.

For a live board, send `flora 0`, `flora 1` or `flora 2` for Full, Broad or Sprig. Send `motion 11 15 weave` and `motion 13 15 weave` for the two views. Each run uses a separate temporary player. For the offline viewer, use CMake with Python and Pillow from the repository root.

```sh
cmake -S tools/sampling/canopy -B build/foliage
cmake --build build/foliage --config Release --target plants
python tools/growth/measure.py --compiler clang++ --out build/reach
```

Open **Grow-Ladder.html** beside the capture executable. For the [earlier nine-filter timing comparison](scaling.md) use its own source revision, `43b12c0`. Viewer generation checks that the source and timings match.
