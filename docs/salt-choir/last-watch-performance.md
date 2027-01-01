# Last Watch · Comparing the surface and fittings passes

[**Next measurements**](native-lights.md) | [**Play Last Watch**](last-watch.md) · [**Downloads**](../../evaluation/README.md) · [Source b905458](https://github.com/techrote/roof-atlas/tree/b90545857437b60db201cbae6ee4d166daefc658) · [Source CI](https://github.com/techrote/roof-atlas/actions/runs/53179525989) · [Timings and panel signatures](last-watch/timings.json) · [Prior report](lighting-strips.md)

**Use Half Weave for Grow Ladder and Last Watch.** All 240 Half garden frames were within 66.67 ms. The dense Native garden improved by 1.97% but missed on every frame. Blackwater Deep retained its detail and stayed within budget on all 1,200 measured cave frames.

## Seven moving walks

Each row uses one board for both builds, 240 consecutive frames, six simulation ticks per frame, seed 1, landscape Hybrid, Auto materials and FX, Thicket, 23,040-pixel DMA and no status polling during capture. FPS divides frame count by elapsed wall time. Tail statistics use individual period measurements.

| Board | Walk | Sampling | 4e88c36 FPS | b905458 FPS | p95 / slowest ms | Over budget |
|---|---|---|---:|---:|---:|---:|
| COM14 | Grow Ladder | Native | 11.224 | **11.445** | 90.91 / 92.09 | 240 |
| COM15 | Grow Ladder | Half Weave | 18.082 | **18.303** | 56.94 / 57.70 | 0 |
| COM14 | Root Mouth | Native | 20.279 | 21.555 | 50.97 / 55.78 | 0 |
| COM15 | Drowned Rail | Native | 19.754 | 20.564 | 53.95 / 56.67 | 0 |
| COM15 | Blue Organ | Native | 19.150 | 20.420 | 57.00 / 62.09 | 0 |
| COM14 | Root Mouth | Half Weave | 23.691 | 25.383 | 40.96 / 41.68 | 0 |
| COM15 | Drowned Rail | Half Weave | 23.65 | 24.790 | 41.09 / 42.69 | 0 |

The garden repeats the same 48-frame approach, turn and reverse five times. Each cave sample follows a different bend. Cave setup time changed with the linked build. The cave renderer and its visibility limits are unchanged.

## Grow Ladder

On COM14 the visible surface pass fell from **14.95 to 13.52 ms**, fittings from **15.13 to 14.88 ms** and lighting from **29.03 to 28.62 ms**. Visibility rose from 7.62 to 7.80 ms. Stage counters overlap on the two cores. The Native run used at least 27,408 bytes of free heap. The 2 KiB blend table now resides in internal data RAM. There is no new frame buffer.

- [68f0e32](https://github.com/techrote/roof-atlas/commit/68f0e32) combined corrected edge reciprocals with a mixed mip span. It matched pixels but fell to 10.916 FPS in the garden.
- [b487ef7](https://github.com/techrote/roof-atlas/commit/b487ef7) left RGB565 winners in place and marked them in the glow strip. Extra ownership checks at surface boundaries cost too much. Native reached 11.012 FPS and Half Weave reached 17.987.
- **b905458** restores the original marker layout. It handles four covered fittings per iteration, checks all four depths and reuses range, texture and distance bias for near surfaces at constant depth. It keeps the per-pixel UV calculation and reuses close light depths without changing the sampling grid. It also fixes an archived renderer build failure by reading drive power through the common ship state interface.

Native needs to save another **20.71 ms on average** to reach 15 FPS. The next test should isolate work shared across adjacent lighting anchors at equal depth, especially on the close canopy. Keep the individual rays at silhouettes. The slowest garden frame still needs 25.42 ms.

## Last Watch · short samples

The first ship build ran the material and light passes on one core. The new build distributes visible fittings and lit rows between the two producers without launching the garden machinery. These are **24 frames per view**, distinct from the longer walks above.

| Motion | COM14 Native FPS, first → current | COM15 Half Weave FPS, first → current | Slowest Half frame |
|---|---:|---:|---:|
| Approach the cryo pods and turn | 4.81 → 7.30 | 12.90 → 18.13 | 56.58 ms |
| Approach the drive ring | 4.88 → 7.45 | 13.75 → 20.02 | 51.25 ms |
| Turn back across the hull from the array | 6.83 → 10.38 | 16.33 → 20.29 | 50.07 ms |

All 72 Half frames met budget. All 72 Native frames exceeded it. No long endurance or physical touch claim follows from these samples. To reproduce, use `motion 23 15 m32767 weave`, `motion 27 15 m32767 weave` and `motion 25 15 m32767 weave`. Substitute `native` for the full-resolution runs. The isolated motion app returns to the player after each sample.

## Verification

- Both boards ran the same Hybrid application at 0x10000. Identity, prior app, partition layout, slot selector and checkpoints were checked, with application readback and verification of untouched flash ranges. Save sequences and the three saved system bits survived. Only Hybrid received an application update. No clean install, full-image flash or rollback trial was performed.
- Both boards switched to portrait and back, changed sampling and returned to landscape. The forced 2,560-pixel buffer handled the short Native cave check at 17.25 FPS on both, then returned to the full buffer. No dropped steps, input drops, contacts, unexpected fallbacks or render overflows occurred in the timed captures.
- The seven host walks matched all 1,680 RGB565 frames of 4e88c36. Both 792-frame garden comparisons passed, as did 768 archived and 1,056 current-scene frames. The complete Blackwater host survey retained `b6ff218a` for 1,725 frames. Separate untimed 24-frame panel-word signatures cover the older routes. The Last Watch tests check movement, state, support and render capacity.
- Release and AddressSanitizer each passed nine tests. All three firmware profiles passed packaging and corruption rejection. The browser walked from dock to array and back with unchanged save bytes. Tideworks and the original Salt Choir browser tests also passed.
