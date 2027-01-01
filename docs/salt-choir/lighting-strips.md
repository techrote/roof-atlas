# Native lighting and the slow cave frames

[Offline comparison](../../evaluation/4e88c36/Walks-4e88c36.zip) · [Hybrid](../../evaluation/4e88c36/roof-atlas-cyd-010-dev-hybrid.zip) · [Other profiles](../../evaluation/README.md) · [Checksums](../../evaluation/4e88c36/SHA256SUMS.txt) · [Install and recover](../CYD-010.md) · [Source](https://github.com/techrote/roof-atlas/tree/4e88c3666f373365bf3166a504cdfdd9ab784d64) · [CI](https://github.com/techrote/roof-atlas/actions/runs/53174228115)

**Native cleared 15 FPS on all 720 measured frames in Blackwater Deep.** The slowest was 64.96 ms at Blue Organ. For the dense garden, Half Weave remains the better walking setting. Native gained 4.15% there and still needs to lose 22.43 ms per frame on average.

Extract **Walks.html** and open it offline. Pick a route and point at any interval to compare the same step across builds. The picture is a host render at the slowest original frame. The measurements come from Hybrid on two classic ESP32 CYDs.

## 240 consecutive frames per row

| Board and route | [e3bf075](blackwater.md) FPS | [7204d29](https://github.com/techrote/roof-atlas/commit/7204d29e08aaf61e3ca075a243c91cadaeb1ddbf) FPS | 4e88c36 FPS | New p95 / worst ms | Misses before → after |
|---|---:|---:|---:|---:|---:|
| COM14 · Native · Root Mouth | 18.34 | 20.07 | **20.28** | 54.06 / 59.025 | 8 → 0 |
| COM15 · Native · Drowned Rail | 17.90 | 19.61 | **19.75** | 56.88 / 58.93 | 14 → 0 |
| COM15 · Native · Blue Organ | 17.55 | 18.99 | **19.15** | 59.08 / 64.96 | 8 → 0 |
| COM14 · Native · Grow Ladder | 10.78 | 10.93 | **11.22** | 92.97 / 94.02 | 240 → 240 |
| COM14 · Half Weave · Root Mouth | 20.59 | 23.40 | **23.69** | 43.89 / 44.09 | 0 → 0 |
| COM15 · Half Weave · Drowned Rail | 20.40 | 23.43 | **23.65** | 43.09 / 45.17 | 0 → 0 |
| COM15 · Half Weave · Grow Ladder | 17.85 | 18.05 | **18.08** | 57.98 / 58.73 | 0 → 0 |

Each board repeated its own views. The cave follows the bends from 2.5, 177 or 361 metres. Grow Ladder repeats a 48-frame approach, turn and reverse five times. Blue Organ has Native data only. The previous runs are in [the cave report](blackwater/timings.json). [Additional measurements](lighting-strips.json) include the earlier build's two Half cave walks, Blue Organ and a repeat at Grow Ladder (10.77 FPS Native), followed by the two candidates.

## Why the slow frames changed

**Blackwater Deep.** As the rail walk entered Fern Cathedral, large overlapping plants covered the screen several times. Frame 240 alone had 384,459 potential sprite samples. The renderer now projects each cutout once, skips transparent runs, shares equal-colour runs between repeated rows and looks up the original RGB565 falloff. Every covered sample still tests depth. A single-sample rock span no longer computes an unused endpoint. At that same final rail pose the interval fell from **78.47 to 49.10 ms**.

The cave splits the existing 72-row display buffer into two banks. One can be filled while the other transfers. The final transfer can overlap the next projection. A fence protects bank ownership across mode changes. Native with forced 2,560-pixel DMA retained the single-buffer path and averaged 16.51 and 16.53 FPS in the two short entrance checks. Both met the budget on 24/24 frames and returned to the 23,040-pixel buffer.

**Grow Ladder.** Neighbouring lighting samples at equal depth share height, fog and spray calculations. Only pixels across a depth break need a separate ray. Their indices occupy already-consumed scratch space. The two producers keep separate queues. The gallery now follows the spillway on the worker, and light addition uses a packed sum whenever no RGB565 channel carries.

| Native walk · ms per frame | e3bf075 | 7204d29 | 4e88c36 |
|---|---:|---:|---:|
| Lighting including row synchronisation | 30.06 | 29.02 | 29.03 |
| Exposed wait for the next strip | 2.04 | 2.94 | 1.34 |
| Bloom | 6.34 | 4.69 | 4.62 |
| Complete frame | 92.79 | 91.46 | 89.09 |

The first lighting win exposed a longer wait for geometry. The second pass shares up to four lighting pairs with the display core and checks which core finished late before shifting work. It also visits set visibility bits in order. The worker still spends 29.85 ms on the next strips, mostly in parallel. The stage counters overlap. In the short garden test, disabling adaptive sharing reduced the lighting counter to 26.36 ms but slowed the walk from 11.15 to 10.59 FPS.

The next target is the surface and fitting work before lighting. Those phases took 14.95 and 15.13 ms per frame. Reducing redundant depth and colour reads there could let the two cores reach lighting sooner.

## Detail and verification

- No art, draw distance, quality tier or default filter changed. The full host cave traversal retained signature `b6ff218a` across 1,725 frames. Both 792-frame garden comparisons passed on each candidate. The Native split test covers all five work distributions. A simulated display checked 288 frames for buffer overwrite and identical output.
- Separate pre-transfer board checks covered Native, Half Weave, small buffers and the cave filters. The reference comparisons match e3bf075. Contour and Current match the single-bank control in the same build. A short pan toward the freight hatch eased from 22.73 to 22.48 FPS Native. Half Weave rose from 26.14 to 26.25 there.
- At the cave entrance, short Half Contour and Current walks averaged 24.38 and 22.80 FPS. At Grow Ladder they reached 15.03 and 13.56. Only 7 of 24 garden Contour frames met budget. The mean alone overstates smoothness.
- Final minimum free heap in the 240-frame walks was 31,500 B in Grow Ladder Native, 37,484 B in Half Weave and 70,252 B across the cave walks. No reported overflows, replays, unexpected fallbacks, simulation drops or input drops. Rotation, switching filters and returning to Native worked on both boards.
- Each board's chip, previous image, boot files, selector and active slot were verified before application-only updates at `0x10000`. Readback covered the new Hybrid application, padding and unchanged surrounding flash. Saved checkpoints and write counters held. Stone and Neon had package checks only. No clean full installation, rollback trial, manual touch or optical timing claim.

## Repeat the comparison

Use landscape Hybrid, seed 1, Thicket, Auto materials and FX mask 63, without status polling. From the expedition, send `motion 11 15 stride1` for Native Grow Ladder. Substitute 17, 19 or 21 for the cave walks. Use `stride` for Half Weave. Each sample steps 100 ms of simulation. The measured wall time includes the final transfer after one prime frame. Intervals use observed SPI completions and nearest-rank p95.

For the 24-frame controls use `motion 11 15 m32767 native`. Change the mask to 24575 for the older light path, 16383 for fixed work sharing, or 32758 on the cave routes to disable alternating banks and final transfer overlap. Substitute k for m in a separate signature run. Use `dma small` and `dma auto` for the buffer checks. The JSON route ID is the command number divided by two, rounded down.
