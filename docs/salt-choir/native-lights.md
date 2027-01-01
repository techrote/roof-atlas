# Native lighting · Grow Ladder and Last Watch

[Experimental downloads](../../evaluation/README.md) · [Source 527eef1](https://github.com/techrote/roof-atlas/tree/527eef186ca33eed8a8518e73e071c82a009784b) · [Source CI](https://github.com/techrote/roof-atlas/actions/runs/53215118735) · [Frame times and panel signatures](native-lights.json) · [Previous measurements](last-watch-performance.md)

**Keep Half Weave for walking through the garden and the ship.** All 480 frames in those two Half Weave walks finished within 66.67 ms. Native crossed 15 FPS on a short turn across the hull. Both long Native walks still missed every deadline. Blackwater Deep stayed within budget for all 1,200 frames.

## Continuous walks

Each row is a 240-frame sample on one physical board. Each comparison uses the same port, scene, camera movement, seed 1, landscape Hybrid, Auto materials and FX, Thicket and the 23,040-pixel DMA allocation. Each frame advances six simulation steps. The isolated app primes once, times the transfers without serial polling and returns to the player. FPS includes the final display drain. The tail columns use the individual periods. The counts describe rendered frames submitted to the display, without an optical cadence test.

| Board | Walk | Setting | b905458 FPS | 527eef1 FPS | p95 / slowest ms | Over budget |
|---|---|---|---:|---:|---:|---:|
| COM14 | Grow Ladder | Native | 11.445 | **11.551** | 90.03 / 90.99 | 240 |
| COM15 | Grow Ladder | Half Weave | 18.303 | **18.337** | 56.84 / 58.00 | 0 |
| COM15 | Last Watch, cryo | Native | — | **10.836** | 94.98 / 95.10 | 240 |
| COM14 | Last Watch, cryo | Half Weave | — | **18.153** | 56.91 / 56.98 | 0 |
| COM14 | Root Mouth | Native | 21.555 | 21.825 | 50.00 / 55.02 | 0 |
| COM15 | Drowned Rail | Native | 20.564 | 20.796 | 53.02 / 55.02 | 0 |
| COM15 | Blue Organ | Native | 20.420 | 20.687 | 56.00 / 60.99 | 0 |
| COM14 | Root Mouth | Half Weave | 25.383 | 25.548 | 40.04 / 42.71 | 0 |
| COM15 | Drowned Rail | Half Weave | 24.790 | 24.955 | 41.02 / 41.68 | 0 |

The cryo walk is new. Like the garden it repeats an approach, turn and reverse five times without a camera reset. The first build with this walk measured 10.462 FPS Native and 18.049 FPS Half Weave. The old build supports only the short ship comparisons below. The separate 24-frame garden Weave sample moved from 18.384 to 18.309 FPS. Treat sub-percent differences as small run-to-run variations. The cave renderer is unchanged.

## Last Watch · 24 frames per view

The old ship samples were recaptured before updating, on COM15 Native and COM14 Half Weave. The intermediate [7b3ac73](https://github.com/techrote/roof-atlas/commit/7b3ac73ddb9ff047aee493fba14cb90b11e6c89b) exposed a slowdown in preparing the exterior. It is included here so that a high Native average cannot hide a loss at Half.

| View | Native FPS, old → intermediate → final | Half Weave FPS, old → intermediate → final | Worst final Native frame |
|---|---:|---:|---:|
| Cryo approach | 7.310 → 10.477 → **10.830** | 18.129 → 18.153 → **18.206** | 94.98 ms |
| Turn at the array | 10.389 → 13.247 → **16.463** | 20.260 → 18.494 → **21.075** | 64.05 ms |
| Drive approach | 7.456 → 10.195 → **10.738** | 19.974 → 19.841 → **20.079** | 96.96 ms |

The ship now uses the same 16-row Native visibility masks, next-strip work on the second core and overlapping transfers as the garden. This cut exposed cryo visibility from 38.44 to 5.69 ms on the first pass. The garden machinery remains exclusive to Grow Ladder. The exterior keeps the 1,085 fixed star offsets and ordinals in flash, reuses the dish directions and lights the sky separately from the cabin. Preparing the array fittings on COM14 fell from 11.00 ms in the intermediate build to 4.03 ms. The cabin still uses black fog and tests depth before combining a pair.

## Where time remains

Grow Ladder computes spray falloff only in the reachable part of the east bay and queues the two rows of depth edges separately. All original rays at discontinuities remain. The exposed Native lighting pass fell from 28.62 to 27.99 ms. The walk still needs **19.91 ms** off its mean and **24.32 ms** off its slowest frame to sustain 15 FPS.

The cryo walk averages 92.29 ms, including 47.31 ms of lighting. Stage counters overlap across cores. The next useful test is sharing the light calculation for adjacent rays on the same cabin panel, preserving each pixel's torch falloff and breaking the run at depth edges. The black cutoff, canopy, exterior silhouettes and quality settings are unchanged.

## Checks and reproduction

- Run `python tools/watch_parity.py` from a checkout containing b905458 with a C++17 compiler. The test compares the current tree with that archive, including poses and every RGB565 pixel. All 2,004 frames matched across Native and Half Weave, both orientations, FX Off/Auto/Full, 13 posed ship views, three short routes and the continuous cryo walk. The seven garden and cave captures also matched all 1,680 frames. Both 792-frame garden checks and the 768- and 1,056-frame historical renderer checks passed.
- On the CYD use `motion 23 15 m32767 stride1` for Native cryo or replace `stride1` with `stride` for Half Weave. The other walks use 11, 17, 19 and 21. Short ship captures use 23, 25 or 27 with `native` or `weave`. Use `k32767` for a separate short panel signature run. No contact, overflow, input drop, dropped step, fitting replay or sampling fallback occurred in the final timings.
- All 28 final signature runs matched the previous output. At 2,560 DMA pixels the Native cryo signature still matched and COM15 ran at 9.13 FPS over 24 frames. Small-buffer Root Mouth was 17.31–17.32 FPS Native. Minimum free heap on the long Native garden walk was 23,380 bytes.
- Both boards received the Hybrid application at 0x10000. Chip, layout, selector and previous image were checked before writing. Application digest, padding, untouched flash ranges, revision and saved checkpoints were verified afterward. Both orientations and Contour, Current and Weave were exercised by command. Only the applications ran on hardware. The full images, Neon and Stone received package checks. No manual touch, clean-install or rollback claim is made.
