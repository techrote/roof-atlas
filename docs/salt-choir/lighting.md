# Grow Ladder on COM19 · 28 December 2026

[Recommended Hybrid](../../evaluation/7e565d0/roof-atlas-cyd-010-dev-hybrid.zip) · [All three profiles](../../evaluation/README.md) · [SHA-256](../../evaluation/7e565d0/SHA256SUMS.txt) · [Install and rollback](../CYD-010.md) · [Frame data](lighting.json)

**The second build improved arrival but regressed in the dense walk.** Sky and lighting fell from 22.55 to 11.66 ms and entry rose from 8.76 to 12.46 FPS. Farther in, the last four walking frames took 164–166 ms. Stay on [7e565d0](../../evaluation/7e565d0/) while the memory fix is tested.

[![Freight landing](arrival.png)](grow-ladder.mp4)

*Grow Ladder at the freight hatch. This native view links to the existing walk. The board results below include the display transfer.*

## Same board, same cameras

| Hybrid, 320 × 240 | [Breach](https://github.com/techrote/roof-atlas/commit/f23aec01e3659882d5eec53d8145b32d34ee4efb) | [Parallel lighting](https://github.com/techrote/roof-atlas/commit/7e565d09de1709df1d4818f9c9f2e9cebb1e1164) | [Strip lookahead](https://github.com/techrote/roof-atlas/commit/fc018d9287a545ba626bcc2ff4276fc14860194f) |
|---|---:|---:|---:|
| Garden entry, Auto FPS | 8.76 | 11.21 | 12.46 |
| First frame after crossing, ms | 153.85 | 129.73 | 122.24 |
| Entry sky and lighting, Auto / Off, ms | 22.55 / 1.20 | 11.56 / 0.24 | 11.66 / 0.36 |
| Entry with FX off, FPS | 10.80 | 12.79 | 14.15 |
| Entry setup / faces, ms | 21.15 / 51.40 | 12.77 / 47.34 | 14.21 / 34.69 |
| Visibility / shading / fittings within faces, ms | 21.53 / 16.95 / 12.92 | 24.15 / 11.42 / 11.76 | 17.78 / 10.85 / 6.06 |
| Entry lines / bloom / submission, ms | 3.12 / 4.12 / 11.47 | 3.32 / 2.70 / 11.19 | 3.45 / 4.17 / 11.76 |
| Longest entry touch sampling gap, ms | 9.23 | 10.05 | 9.47 |
| Forced small DMA entry, FPS | 7.49 | 9.26 | 11.06 |
| Inside the garden, walk / turn FPS | — | 10.95 / 13.85 | 9.28 / 14.57 |
| Tideworks arch, walk / turn FPS | 15.66 / 20.15 | 15.36 / 19.84 | 14.90 / 19.53 |

The same COM19 ran each Hybrid application. Seed 1, landscape, district materials, normal Auto quality, all effect masks enabled, Auto lighting unless indicated. Each scripted route draws 24 frames with six simulation ticks per frame and no status polls during motion. FPS is frame count divided by total render time, including display transfer. Each half contains 12 frames. These short samples are useful comparisons, not a sustained frame rate guarantee.

- `motion 9` crosses the ticket hatch. The table uses the second half, including the new mesh on the first garden frame. The lighting control repeats that route with `fx 0`, then restores `fx 1`. The [earlier Breach receipt](breach.json) supplies the small-buffer and Tideworks controls. The normal arrival and FX-off runs on Breach were measured again for this comparison.
- `motion 11` starts beyond the hatch, walks beneath the foliage at Half, then turns toward the west lift at Third. This route was added after Breach. Mode 4 on fc018d9 gave 8.33 / 11.59 FPS and mode 5 gave 11.64 / 14.37. These controls share the newer code. Neither substitutes for the original Breach firmware.
- `motion 1` checks Tideworks at the freight arch. `dma small` forces 2,560 pixels for the separate hatch run. `dma auto` restores 23,040 pixels. See the [route definitions](../../include/city_motion.h) and [per-frame timings](lighting.json). Phase totals are elapsed time exposed to the player. Work hidden behind another core or the display transfer cannot be added a second time.

## What the renderer keeps

The light still falls through both broken roof slots. The wet mist, shadowed landing, work lamp, orchard and grating use the same geometry and lighting equations. Auto keeps the same two-by-two anchors and takes a fresh light sample across a depth break. Full still shades each ray. No quality thresholds changed.

Mode 5 prepares foliage while the other core projects the hull. It divides depth-tested fittings, shading and light between disjoint row ranges. Mode 6 also indexes the fittings that intersect each strip and balances work by projected extent. While the main core draws lines, adds bloom and submits a strip, the second core can prepare depth and face IDs for the next one. Only the main core handles touch and display I/O.

The optional strip takes 20,480 bytes at most and runs only at Half and Third. If allocation fails, the renderer builds the next strip in order. If the worker is unavailable, rendering stays on one core. Overflow uses an ordered scan of the remaining geometry. The small DMA buffer is independent. `worker_frames` and `prefetch_frames` in each motion half show the paths actually taken.

## Image and hardware checks

Both optimized revisions matched Breach in **792 of 792 frames** on the host handheld renderer. The [probe](../../tools/garden_probe.cpp) covers 30 positions along the walk to the irrigation valve, 12 parked views before and after irrigation and the 12 arrival frames, each at three resolutions and four lighting settings. It checks contacts, stable redraws, pose, systems, geometry counts and the full RGB565 stream. All 25 [gallery](README.md) views retained their hashes.

```sh
python tools/garden_parity.py --candidate fc018d9
```

Run from a clone containing both revisions with clang++ available. The 60,825,600 matched pixels produced SHA-256 `a8f7b9417537f3d6ff8ebb74c09faa9810949edc54e44d52ff78b08491955be2`. This checks software output. It does not photograph the panel.

The 168 scripted frames on fc018d9 completed with zero lost steps, input drops, contacts or overflows. Heap low-water mark was 74,128 bytes. The primary and worker stack margins were 9,004 and 3,692 bytes. The slow frames came back on the same four poses with band DMA (8/12 walking frames with strip lookahead). All 12 used lookahead with the smaller DMA buffer. The two additional diagnostic runs are under `buffer_check` in the frame data. The board returned to the campaign and reboarded with Auto lighting and no save writes. Sampling gaps measure time between touch reads.

The board identity, boot files, partition table, selector and previous application were checked before each write. Only app0 at 0x10000 changed. The application digest and remaining flash ranges were verified after writing. Startup reported the expected source and checkpoint. [Breach](../../evaluation/f23aec0/) and the [first parallel build](../../evaluation/7e565d0/) remain available for application rollback on this layout. All three profiles passed packaging and 18 rejection tests each. Clean full installation, physical rollback, Stone and Neon boots and new manual touch latency remain unverified. COM9 and COM14 were untouched.
