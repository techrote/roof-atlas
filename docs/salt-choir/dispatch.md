# Grow Ladder on COM14 · frame times and display verification

[Hybrid application and full image](../../evaluation/54b9870/roof-atlas-cyd-010-dev-hybrid.zip) · [All profiles](../../evaluation/README.md) · [Checksums](../../evaluation/54b9870/SHA256SUMS.txt) · [Install and recover](../CYD-010.md) · [Source 54b9870](https://github.com/techrote/roof-atlas/tree/54b98701d97e6d0d9cb7c93adbb3e46cecffbbb3) · [Timing and panel checks](dispatch-com14.json)

**Use fixed Half with Weave to walk.** It averaged **15.01 FPS** on the walk and **15.10 FPS** on the irrigated canopy pan. The walk's first 12 frames averaged 14.76 FPS, then the turn reached 15.27. Only 10 of the 24 frames finished within 66.67 ms. Keep Native for a closer look at the leaves and steel. Tap the resolution tile to switch. Thicket, Auto FX, the longer plant range and all quality choices remain available.

[Download the offline comparison](../../evaluation/54b9870/Thicket-COM14-54b9870.zip), extract it and open **Thicket-COM14.html**. Press Play, drag the wipe or select a timing bar to inspect a specific frame. The pictures are host renders at 10 FPS. The bars show measured board times for the same poses. Grey marks the control in this application. Green frames fit the 15 FPS budget.

## What changed on the same CYD

Both firmware columns use the default paths of their respective builds. The [previous COM14 results](thicket-com14.md) provide the starting point. The viewer also includes a control that disables the new paths in the current binary. Compiler layout can shift that control relative to the previous build.

| Route | Previous 936d3df | New 54b9870 | FPS gain | Worst frame in ms | Within budget |
|---|---:|---:|---:|---:|---:|
| Half Weave · walk and turn | 14.30 | **15.01** | 4.9% | 72.7 → 70.7 | 4 → 10 |
| Half Weave · canopy pan | 14.48 | **15.10** | 4.3% | 71.4 → 68.4 | 4 → 12 |
| Half Weave · freight hatch | 21.54 | **21.90** | 1.7% | 48.9 → 47.8 | 24 → 24 |
| Native · walk and turn | 7.35 | **7.94** | 8.0% | 142.2 → 130.1 | 0 → 0 |
| Native · canopy pan | 7.33 | **7.91** | 8.0% | 142.5 → 129.5 | 0 → 0 |
| Native · freight hatch | 11.32 | **12.54** | 10.8% | 98.6 → 85.1 | 0 → 1 |

Each row compares 24 timed frames after one priming frame. All rows used Hybrid, seed 1, 320 × 240 landscape, Thicket, Auto materials, Auto FX, effect mask 63, 23,040-pixel band DMA and fixed 100 ms simulation advances. The two pans start at the same position facing opposite directions. No serial polling during timing. Rates include submission and drain. Gains use unrounded totals. These short scripted samples measure render throughput. Physical touch latency, optical cadence and endurance remain untested on this revision.

## Where the time went

| Walk, mean ms per frame | Half Weave before → after | Native before → after |
|---|---:|---:|
| Setup and exposed fitting preparation | 9.57 → 9.77 | 9.60 → 9.90 |
| Hull visibility including exposed wait | 12.50 → 9.84 | 23.04 → 19.14 |
| Surface shading | 9.19 → 8.54 | 28.13 → 24.93 |
| Steel and foliage | 9.61 → 9.27 | 24.53 → 21.83 |
| Local lighting | 11.16 → 10.85 | 30.68 → 30.16 |
| Lines | 2.90 → 2.93 | 6.11 → 5.59 |
| Bloom | 2.58 → 2.81 | 7.18 → 8.34 |
| Display staging, waits and drain | 11.96 → 12.18 | 6.42 → 5.67 |

The worker starts visibility for the next strip as soon as its lower rows are finished. The main core can finish its own rows and submit them to the display. Separate completion signals protect the two scratch regions. The visibility number measures time exposed on the critical path. Some hull work runs concurrently with other stages.

The hot hull loop runs from instruction RAM. The shader restores adjacent cutout pixels together and reuses projected fitting edges. The work lamp and spray have disjoint influence, so the light evaluator can skip one. The worker also projects the spillway in its original draw order. Long strokes skip steps outside the active rows while retaining their original sample phase.

| Walk within 54b9870 | Half Weave FPS | Native FPS |
|---|---:|---:|
| t0 · prior paths | 14.04 | 7.10 |
| t47 · overlap, light, shader, fittings and hull | 14.93 | 7.90 |
| t111 · also shift the spillway | 15.00 | 7.92 |
| t239 · also clip long strokes | 15.01 | 7.94 |

Small individual differences can be run variation. Plain Half averaged 15.38 FPS. Weave keeps its smoother edges for a modest cost. The [earlier trial](dispatch-trial.json) on [751c4a7](https://github.com/techrote/roof-atlas/tree/751c4a7b0b4975819b03f7019b5fdabe24f9f3f1) compared 40 and 44 display rows per Half transfer. The longer band cut the final drain from 5.18 to 2.62 ms but increased intermediate waits. It lost on all three views, so 40 rows remains the default.

**Next target.** The first forward frames still miss the budget. The final transfer takes 5.18 ms at Half. Try staging the first rows of the last strip in unused DMA space during the preceding transfer, with explicit ownership and the same panel checks. Native still spends about 30 ms on local light alone. Keep the full camera path and the same depth-edge lighting samples for comparisons.

## Checks and reproduction

- All 456 timed frames across 19 runs finished without reported contacts, input drops, dropped steps, overflows, sampler fallbacks or generator replays. Minimum sampled free heap was 60,488 bytes. The largest gap between touch polls on the default walk was 11.33 ms Half and 8.44 ms Native.
- Separate proof runs hashed the ordered 16-bit words immediately before DMA, including the prompt. All 96 frame signatures matched between t0 and t239 on the walk and pan in both modes. On the forced 2,560-pixel strip path, all 48 walk signatures matched band DMA too. The fallback averaged 12.17 FPS Weave and 7.52 Native. Automatic band DMA resumed afterward.
- All 2,016 host frame comparisons across seven tuning combinations matched the original Thicket views, camera poses and coverage records. Both 792-frame garden suites and seven tests in each of the normal and sanitized builds passed. [Hosted CI](https://github.com/techrote/roof-atlas/actions/runs/53148711567) passed for host, browser and all three profiles.
- Only COM14 was changed. The chip, previous application, partition layout and active selector were checked before each application write. App0 at `0x10000`, its sector padding and both surrounding flash ranges passed verification. The running revision matched the packaged Hybrid application. The checkpoint and both save write counts stayed unchanged. No new backup was taken. Stone, Neon and full images have package checks only. A full installation erases saves. No rollback was performed.

Outside the city, compare `motion 11 15 t0 weave` and `motion 11 15 t239 weave`. Replace `weave` with `native`, or use 13 for the canopy and 15 for the hatch. Replace `t` with `p` for display signatures. Those runs carry hashing overhead and must be kept out of timings. Use `dma small` and `dma auto` for the forced fallback and return.

During play, `tune 239` restores the default in this application. The tuning bits are 1 for chained work, 2 for light cones, 4 for compact shading, 8 for fittings, 16 for the experimental 44-row schedule, 32 for hull visibility, 64 for spillway scheduling and 128 for stroke clipping. The older `perf` and `+mask` controls select historical paths with tuning disabled. Restart to restore both defaults.

To rebuild the comparison, use this branch with the recorded firmware sources, Python, Pillow and CMake. The viewer checks for source drift before attaching the timings.

```sh
cmake -S tools/sampling/canopy -B build/com14-view
cmake --build build/com14-view --config Release --target dispatch
```

Open `Thicket-COM14.html` beside the built canopy executable.
