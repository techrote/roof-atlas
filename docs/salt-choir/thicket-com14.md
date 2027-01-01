# Thicket · faster Grow Ladder on COM14

[Hybrid firmware](../../evaluation/936d3df/roof-atlas-cyd-010-dev-hybrid.zip) · [All profiles](../../evaluation/README.md) · [Checksums](../../evaluation/936d3df/SHA256SUMS.txt) · [Installation and recovery](../CYD-010.md) · [Source](https://github.com/techrote/roof-atlas/tree/936d3dfcf001fda3d1df0d60ec4bcb3aa0d8f583) · [Board timings](thicket-com14.json)

**Native gained 10.4% on the garden walk.** For moving through the plants, use fixed Half with Weave. It reached 14.30 FPS on the walk and 14.48 FPS under the canopy. The CYD still starts with Thicket, fixed Half and Weave. Tap the resolution tile to try Native. Hold Motion in Grow Ladder to switch foliage.

All 288 host frames matched the [previous Thicket comparison](thicket.md) byte for byte. The [offline viewer](../../evaluation/34d49d5/Thicket-34d49d5.zip) shows these views in motion. Its captions still give the earlier COM15 results. The updated measurements below come from COM14.

## Same board, same scene

| Motion | Control FPS | Optimized FPS | Gain | Slowest frame, ms |
|---|---:|---:|---:|---:|
| Native walk and turn | 6.65 | 7.35 | +10.4% | 156.3 → 142.2 |
| Native canopy pan | 6.62 | 7.33 | +10.6% | 155.6 → 142.5 |
| Native facing the hatch | 10.37 | 11.32 | +9.2% | 105.3 → 98.6 |
| Half Weave walk and turn | 13.62 | 14.30 | +5.0% | 76.9 → 72.7 |
| Half Weave canopy pan | 13.72 | 14.48 | +5.6% | 75.5 → 71.4 |
| Half Weave facing the hatch | 20.76 | 21.54 | +3.7% | 50.6 → 48.9 |

Each pair uses the same Hybrid application on COM14 with all six changes disabled and enabled. The original [COM15 firmware](thicket.md) measured 6.73 and 13.78 FPS on the same walk. The table uses COM14 for both sides to avoid conflating board and compiler differences with renderer gains.

Each run has one untimed priming frame and 24 timed frames. The walk includes 12 forward and 12 turning frames. The irrigated pans use the same position and turn with a 180° difference in heading. All runs used 320 × 240 landscape, seed 1, Thicket, Auto materials, Auto FX, effect mask 63 and fixed 100 ms simulation advances. No serial polling during a run. FPS and gains use unrounded totals. These short tests measure render throughput, including panel submission and drain. They do not measure optical cadence or physical touch latency.

## What paid off

The walk below adds one change per row. Native ran from top to bottom and Half in reverse. Small differences can be run variation.

| Performance mask | Added change | Native FPS | Half Weave FPS |
|---:|---|---:|---:|
| 0 | Control | 6.65 | 13.62 |
| 1 | Trim transparent leaf margins per row | 6.74 | 13.70 |
| 9 | Reuse the preceding hull face mark behind leaves | 6.80 | 13.72 |
| 13 | Separate hull outlines from solid spans | 6.96 | 13.81 |
| 15 | Share the Auto light evaluator for anchors and depth edges | 7.35 | 14.15 |
| 47 | Read the nearest Oxide texel directly | 7.36 | 14.15 |
| 63 | Write Weave pairs directly to DMA and skip Native copies above the prompt | 7.35 | 14.30 |

Lighting gave the largest improvement. The Native lighting stage fell from 38.22 to 30.68 ms on the walk. Fittings fell from 27.67 to 24.53 ms and exposed visibility time from 25.97 to 23.04 ms. The nearest texture shortcut and Native copy change made little difference to overall speed. Half panel staging fell from 13.41 to 11.96 ms between masks 47 and 63. Some of that time previously overlapped the next hull strip.

**The next target is the time spent waiting for hull geometry.** Half with Weave averaged 69.92 ms on the walk, about 3.25 ms above the 15 FPS budget. Four of 24 frames were within budget. Plain Half reached 14.60 FPS and Ripple reached 13.89. A useful next experiment is to prepare the next strip's visible faces earlier while the display buffer is busy. Keep the two-row lighting groups together and check the same reference pixels.

## Reproduce and verify

In a serial session outside the city, use `motion 11 15 +0 native` and `motion 11 15 +63 native`. Use `weave` instead of `native` for fixed Half. Change 11 to 13 for the canopy or 15 for the reverse view. The optional performance mask is independent of the FX mask. Its bits are 1 for margins, 2 for lighting, 4 for span edges, 8 for visibility marks, 16 for panel staging and 32 for nearest textures. A plain motion command uses the compiled default. For normal play, `perf 0` and `perf 63` change only the running session. Restarting restores 63.

- All 624 measured frames across 26 runs completed with zero reported contacts, input drops, dropped steps, overflows, sampler fallbacks or geometry replays. The lowest sampled free heap was 69,452 bytes.
- The regular band buffer holds 23,040 pixels. With the forced 2,560-pixel strip buffer the walk reached 7.08 FPS Native and 11.82 FPS Half Weave. Automatic band DMA resumed after the test.
- Both 792-frame parity checks and all seven host and sanitizer tests passed. [Source CI](https://github.com/techrote/roof-atlas/actions/runs/53143667133) passed for host, browser and all three CYD profiles.
- COM14 arrived in download mode with a different graphics application in the selected slot. The bootloader, partition table and both selector records were checked before replacing only app0 at `0x10000`. The programmed application, sector padding and both surrounding flash ranges were verified by digest. No backup was taken. No previous Roof Atlas checkpoint was assumed. The new firmware reported the expected revision and no save writes during testing.
- Only Hybrid ran on hardware. Stone, Neon and full images passed package checks. The session did not test a full installation, rollback, physical controls or long endurance. Full-image writes erase saved data.
