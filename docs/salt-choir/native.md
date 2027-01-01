# Grow Ladder · Native on two CYDs

[Hybrid](../../evaluation/154eefe/roof-atlas-cyd-010-dev-hybrid.zip) · [Stone and Neon](../../evaluation/README.md) · [Checksums](../../evaluation/154eefe/SHA256SUMS.txt) · [Install and recover](../CYD-010.md) · [Source](https://github.com/techrote/roof-atlas/tree/154eefe88e6911bc883075131ce8c6d2888365e0) · [CI](https://github.com/techrote/roof-atlas/actions/runs/53159828281) · [Measurements](native.json)

**Use Half Weave for walking.** Native gained 17.2% on the continuous walk and cleared 15 FPS facing the freight hatch. Among the leaves it still needs to save 34.21 ms per frame on average. Half Weave gained 1.7% and every interval met budget. Both modes retain the previous foliage, range, Oxide finish, lighting and bloom.

[Open the offline comparison](../../evaluation/154eefe/Native-154eefe.zip) by extracting **Native.html**. Select the walk, canopy or hatch, then pick a bar or drag the wipe. Pictures are synchronized host renders at 10 FPS. Grey bars show the control in the same firmware. Green and orange show transfer intervals measured on the boards.

## Five continuous trips per board

| 240 frames | [540ad58](cadence.md) FPS | [First trial](native-trial.json) FPS | 154eefe FPS | Slowest trip FPS | p95 / worst ms | Within 66.67 ms | Min free heap |
|---|---:|---:|---:|---:|---:|---:|---:|
| COM14 Native | 8.46 | 8.91 | **9.91** | 9.91 | 105.05 / 105.95 | 0/240 | 44,380 B |
| COM15 Half Weave | 16.84 | 16.78 | **17.13** | 17.05 | 60.73 / 61.84 | 240/240 | 50,364 B |

The boards exchanged test roles from the [preceding run](cadence.md). Each row starts with a fresh measurement of the actual previous firmware on that same board. Each pair ran concurrently, one warmup followed by five 48-frame trips forward, turning and reversing, with no polling or camera resets. Both returned to the same pose after 1,440 ticks. Free heap minima fell from 55,344 and 61,336 bytes respectively. Maximum touch poll gaps were 7.25 and 7.41 ms on the new build.

All views used Hybrid, seed 1, landscape 320 × 240, Auto materials, Thicket, Auto FX mask 63, face mode 15, tuning 239 and performance mask 63. The simulation advances 100 ms per frame for matched poses. FPS includes simulation and housekeeping from the return of the priming submission through the last SPI drain. Intervals and nearest-rank p95 use observed SPI completions, which software may see slightly late. These short scripted runs measure neither optical cadence nor manual input latency or endurance.

## Same firmware, 24 frames per view

| View | Control m63 FPS | Default m2047 FPS | Worst ms | Within budget |
|---|---:|---:|---:|---:|
| COM14 Native · walk and turn | 8.55 | **9.99** | 105.96 | 0/24 |
| COM15 Native · irrigated canopy | 8.49 | **9.96** | 104.00 | 0/24 |
| COM14 Native · freight hatch | 14.44 | **20.50** | 55.76 | 24/24 |
| COM15 Half Weave · walk and turn | 16.80 | **17.28** | 61.92 | 24/24 |
| COM15 Half Weave · irrigated canopy | 16.82 | **17.33** | 59.72 | 24/24 |
| COM15 Half Weave · freight hatch | 26.34 | **26.41** | 39.96 | 24/24 |

The opposite boards returned 10.00 FPS Native and 17.26 Half Weave on the walk. Forcing 2,560-pixel strip DMA instead of 23,040-pixel band DMA gave 8.60 Native and 12.56 Half Weave with matching signatures. Both returned to automatic band DMA.

## Where the time went

The [first build](https://github.com/techrote/roof-atlas/tree/d8e92629af4c10c49138008c3a2b9b13d9820ffa) isolated four changes. It grouped fully covered light samples while keeping separate rays at depth edges, wrote fittings directly, checked the Oxide mip threshold before taking a faster span path, and indexed bloom pairs and strokes by strip. Its small Half Weave slowdown prompted a second pass.

| Native continuous walk | 540ad58 ms/frame | 154eefe ms/frame |
|---|---:|---:|
| Lighting | 33.08 | 28.68 |
| Fittings | 21.88 | 14.90 |
| Surface shading | 20.28 | 14.32 |
| Visibility and waiting for the next strip | 15.70 | 17.47 |
| Total including all other work | **118.22** | **100.88** |

On the final 24-frame walk, disabling only the light path gave 9.83 FPS, disabling direct fittings gave 9.52 and disabling the surface path gave 9.65. Each core caches the horizontal directions for 160 light anchors. Fittings skip fully hidden rows and reuse each cutout's inverse height. Half Weave shares this path. Native restores adjacent foliage pixels in pairs and checks each depth before using the nearest mip.

The largest individual gain in that comparison came from moving plant and reciprocal depth tables into unused display memory. Without it Native ran at 9.41 FPS on the walk and 9.36 on the canopy. Landscape Native uses 16 output rows, 40 rows for tables and 16 for depth. The cache is invalidated when switching layouts and the previous transfer drains before reuse. Small buffers use the original flash tables.

**Next target** · Lighting still costs 28.68 ms, and the next strip is less often ready as the foreground gets faster. Measure the worker's hull wait separately from rasterization, then test eliminating the strip copies by exchanging completed row buffers. Even free lighting alone would leave 72.20 ms per frame. The exposed DMA wait averages only 0.12 ms.

## Checks and reproduction

- All 1,008 timed frames on 154eefe completed with zero reported contacts, overflows, dropped steps, dropped inputs, sampler fallbacks or geometry replays. Separate checks hashed 240 RGB565 frames before transfer. The walk and canopy matched [earlier signatures](dispatch-com14.json), including both small-buffer walk checks. The Native hatch matched m63 on COM14. The Half Weave hatch has host pixel checks.
- 480 continuous and 288 short host frames matched 540ad58 byte for byte. Both 792-frame garden comparisons passed, along with seven normal and seven sanitized tests. Both boards passed the projection self-test. All three archives passed package and rejection tests.
- Checked chip, flash layout, slot selector and prior application before writing only app0 at `0x10000`. Verified application, padding and untouched ranges. Checkpoints and save write counters stayed unchanged. No fresh backups were requested. Serial checks exercised rotation and sampling changes, including switching from Native through Temporal and back. Only Hybrid ran on hardware. Full images, Stone and Neon have package checks only. Full writes erase saves. No rollback was attempted.
- From outside the city at defaults, send `motion 11 15 stride1` for Native or `motion 11 15 stride` for Half Weave. For short comparisons use `motion 11 15 m63 native` and `motion 11 15 m2047 native`. Substitute `weave`, or change 11 to 13 for canopy and 15 for hatch. Replace m with k for signatures. Use `dma small` and `dma auto` to change buffer policy.
- During play, `flow 2047` enables the [previous six paths](cadence.md) plus light anchors (64), direct fittings (128), surface spans (256), bloom and stroke indexing (512) and the table cache (1024). `flow 63` selects the in-build control. Restart restores defaults.

Rebuild the viewer with Python, Pillow and CMake on the matching source tree.

```sh
cmake -S tools/sampling/canopy -B build/native-view
cmake --build build/native-view --config Release --target native_walk
```
