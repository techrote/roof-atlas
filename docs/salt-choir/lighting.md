# Grow Ladder on COM19 · 28 December 2026

[Hybrid firmware](../../evaluation/32d9f9b/roof-atlas-cyd-010-dev-hybrid.zip) · [All three profiles](../../evaluation/README.md) · [SHA-256](../../evaluation/32d9f9b/SHA256SUMS.txt) · [Install and rollback](../CYD-010.md) · [Frame data](lighting.json)

**Entry rose from 8.76 to 12.47 FPS (+42%) with Auto lighting.** The sky and lighting pass fell from 22.55 to 11.59 ms per frame. Deeper in the garden the final build delivered 12.43 FPS walking and 14.62 FPS turning. It cleared the four slow frames in the intermediate build. The garden still falls short of 15 FPS.

[![Freight landing](arrival.png)](grow-ladder.mp4)

*Grow Ladder at the freight hatch. This native view links to the existing walk. The board results below include the display transfer.*

## Same board, same cameras

| Hybrid, 320 × 240 | [Breach](https://github.com/techrote/roof-atlas/commit/f23aec01e3659882d5eec53d8145b32d34ee4efb) | [Parallel lighting](https://github.com/techrote/roof-atlas/commit/7e565d09de1709df1d4818f9c9f2e9cebb1e1164) | [Lookahead](https://github.com/techrote/roof-atlas/commit/fc018d9287a545ba626bcc2ff4276fc14860194f) | [Memory fix](https://github.com/techrote/roof-atlas/commit/32d9f9b64a9778b8be44d9cb601ae4c4d9409e5d) |
|---|---:|---:|---:|---:|
| Garden entry, Auto FPS | 8.76 | 11.21 | 12.46 | 12.47 |
| First frame after crossing, ms | 153.85 | 129.73 | 122.24 | 121.64 |
| Entry sky and lighting, Auto / Off, ms | 22.55 / 1.20 | 11.56 / 0.24 | 11.66 / 0.36 | 11.59 / 0.31 |
| Entry with FX off, FPS | 10.80 | 12.79 | 14.15 | 14.17 |
| Entry setup / faces, ms | 21.15 / 51.40 | 12.77 / 47.34 | 14.21 / 34.69 | 16.14 / 33.93 |
| Visibility / shading / fittings within faces, ms | 21.53 / 16.95 / 12.92 | 24.15 / 11.42 / 11.76 | 17.78 / 10.85 / 6.06 | 17.00 / 10.80 / 6.12 |
| Entry lines / bloom / submission, ms | 3.12 / 4.12 / 11.47 | 3.32 / 2.70 / 11.19 | 3.45 / 4.17 / 11.76 | 3.76 / 4.20 / 10.24 |
| Longest entry touch sampling gap, ms | 9.23 | 10.05 | 9.47 | 9.51 |
| Forced small DMA entry, FPS | 7.49 | 9.26 | 11.06 | 10.86 |
| Inside the garden, walk / turn FPS | — | 10.95 / 13.85 | 9.28 / 14.57 | 12.43 / 14.62 |
| Inside the garden, slowest walk / turn frame, ms | — | 95.62 / 77.08 | 165.61 / 72.79 | 83.35 / 73.14 |
| Tideworks arch, walk / turn FPS | 15.66 / 20.15 | 15.36 / 19.84 | 14.90 / 19.53 | 15.91 / 20.35 |

The same COM19 ran each Hybrid application. Seed 1, landscape, district materials, normal Auto quality, all effect masks enabled, Auto lighting unless indicated. Each scripted route draws 24 frames with six simulation ticks per frame and no status polls during motion. FPS is frame count divided by total render time, including display transfer. Each half contains 12 frames. These short samples are useful comparisons, not a sustained frame rate guarantee.

- `motion 9` crosses the ticket hatch. The table uses the second half, including the new mesh on the first garden frame. The lighting control repeats that route with `fx 0`, then restores `fx 1`. The [earlier Breach receipt](breach.json) supplies the small-buffer and Tideworks controls. The normal arrival and FX-off runs on Breach were measured again for this comparison.
- `motion 11` starts beyond the hatch, walks beneath the foliage at Half, then turns toward the west lift at Third. This route was added after Breach. In the final binary, `motion 11 4` gave 8.46 / 11.48 FPS on one core. `motion 11 5` gave 11.33 / 14.07 FPS with the first parallel path. Both controls share the current compiler output and renderer changes. The table uses the actual named builds.
- `motion 1` checks Tideworks at the freight arch. `dma small` forces 2,560 pixels for the separate hatch run. `dma auto` restores 23,040 pixels. See the [route definitions](../../include/city_motion.h) and [per-frame timings](lighting.json). Phase totals are elapsed time exposed to the player. Work hidden behind another core or the display transfer cannot be added a second time.

## The four slow frames

On fc018d9, normal band DMA left room for lookahead on only eight of the 12 walking frames. Frames 9–12 took 164–166 ms. A short crossover reproduced the problem with the band buffer and cleared it with the smaller DMA buffer. See `buffer_check` in the frame data. This implicated memory pressure. The older build did not count regeneration directly.

On 32d9f9b, the same four frames took **82.88, 82.07, 83.04 and 83.35 ms**. Both buffer sizes kept lookahead for all 24 garden frames, with up to 888 cached facets and zero regeneration. The smaller buffer gave 10.73 FPS walking and 12.59 turning. Its entry rate slipped by 0.20 FPS from the intermediate build and remained above Breach.

A 15 FPS frame has 66.67 ms available. Walking took 80.42 ms, including 16.32 ms of visible hull work and 14.60 ms of setup. The next change to test is rejecting entire hidden groups of keeper bays before preparing their fittings, while keeping gaps through the leaves and steel open. Turning took 68.40 ms, including 16.05 ms for display submission.

## What the renderer keeps

The light still falls through both broken roof slots. The wet mist, shadowed landing, work lamp, orchard and grating use the same geometry and lighting equations. Auto keeps the same two-by-two anchors and takes a fresh light sample across a depth break. Full still shades each ray. No quality thresholds changed.

Mode 5 prepares foliage while the other core projects the hull. It divides depth-tested fittings, shading and light between disjoint row ranges. Mode 6 also indexes the fittings that intersect each strip and balances work by projected extent. While the main core draws lines, adds bloom and submits a strip, the second core can prepare depth and face IDs for the next one. Only the main core handles touch and display I/O.

On fc018d9, staging depth and IDs used 20,480 extra bytes at Half and Third. On 32d9f9b, face IDs occupy the unused end of the line array. Only depth needs an extra 10,240 bytes, and a request for another page of foliage can reclaim it. Rows above the prompt area expand straight into the existing DMA buffer. The prompt still uses the normal overlay path. If allocation fails, the renderer builds the next strip in order. If the worker is unavailable, rendering stays on one core. Overflow uses an ordered scan of the remaining geometry. The small DMA buffer is independent. `worker_frames` and `prefetch_frames` show when the worker and lookahead ran. The final build adds `replay_frames` and `peak_cached` for each half to distinguish regeneration from normal cached drawing.

## Image and hardware checks

All three optimized revisions matched Breach in **792 of 792 frames** on the host handheld renderer. The [probe](../../tools/garden_probe.cpp) covers 30 positions along the walk to the irrigation valve, 12 parked views before and after irrigation and the 12 arrival frames, each at three resolutions and four lighting settings. It checks contacts, stable redraws, pose, systems, geometry counts and the full RGB565 stream. All 25 [gallery](README.md) views retained their hashes.

```sh
python tools/garden_parity.py --candidate 32d9f9b
```

Run from a clone containing both revisions with clang++ available. The final test includes direct expansion and reverses the panel byte order before comparing. An additional host run forced three page allocation failures with lookahead active. Reclaiming that scratch space preserved all 406 frame groups and the motion sequences. The 60,825,600 matched pixels produced SHA-256 `a8f7b9417537f3d6ff8ebb74c09faa9810949edc54e44d52ff78b08491955be2`. This checks software output. It does not photograph the panel.

All 192 final scripted frames completed with zero lost simulation steps, input drops, contacts or geometry overflows. The heap low-water mark was 81,488 bytes. The primary and worker stack margins were 8,988 and 3,692 bytes. At the sluice, native samples measured 170.36 ms with strips and 151.33 ms after restoring band DMA. One campaign return sample was slower than the earlier Breach sample (240.82 vs 212.54 ms). That is a single idle observation outside the matched motion tests. No campaign speedup is claimed.

COM19 returned to the campaign and reboarded Grow Ladder with Auto lighting, all masks enabled, normal DMA and no save writes. Sampling gaps measure time between touch reads. No new physical input was collected in this comparison.

The board identity, boot files, partition table, selector and previous application were checked before each write. Only app0 at 0x10000 changed. The application digest and remaining flash ranges were verified after writing. Startup reported the expected source and checkpoint. [Breach](../../evaluation/f23aec0/) and the [first parallel build](../../evaluation/7e565d0/) remain available for application rollback on this layout. All three profiles passed packaging and 18 rejection tests each. Clean full installation, physical rollback, Stone and Neon boots and new manual touch latency remain unverified. COM9 and COM14 were untouched.
