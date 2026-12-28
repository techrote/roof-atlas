# Initial CYD comparisons · edd0c05 and 78426cb

[Current board report](hardware.md) · [Rootbound](rootbound.md)

2026-12-28 UTC · [Timing receipts](results.json)

The dense arch walk ran at **12.56 FPS** on the release board and **14.99 FPS** on COM19 with mode 4. With Auto effects, COM19 entered Grow Ladder in a 155.41 ms draw and averaged **8.68 FPS** over its first 12 frames there on mode 4.

COM14 ran the verified [009.1 Hybrid release](https://github.com/techrote/roof-atlas/releases/tag/roof-atlas-cyd-009.1) at [e4a77d3](https://github.com/techrote/roof-atlas/commit/e4a77d30441e1f4a3cb9ba52aa317f6a45fea386). COM9 and COM19 began on [edd0c05](https://github.com/techrote/roof-atlas/commit/edd0c055be3513284e9326aeb4f32ffcd3120c65). The first three boards started each route together. Repeated runs are listed separately. Compare modes on the same board to isolate software changes.

Each motion test uses a separate player, Hybrid, district materials and Auto quality. The CYD times 24 draws after warm-up with band DMA. FPS equals 12 divided by the sum of draw times in seconds for each half. This measures rendering through the final DMA wait. It excludes simulation and does not measure optical refresh. Polling gaps are the longest intervals between touch reads. The receipts store the 24 frame durations and two sets of 12-frame phase totals in microseconds.

## Tideworks routes

Each route starts with 12 half-resolution walking frames followed by 12 third-resolution turning frames. Peak draw and polling gap cover the entire route. Heap is the lowest free byte count observed after a frame.

| Board | Build | Mode | Route | Walk FPS | Turn FPS | Peak ms | Gap ms | Heap B |
|---|---|---|---|---|---|---|---|---|
| COM14 | [e4a77d3](https://github.com/techrote/roof-atlas/commit/e4a77d30441e1f4a3cb9ba52aa317f6a45fea386) | 2 | Arch | 12.56 | 18.63 | 80.53 | 15.65 | 144232 |
| COM14 | [e4a77d3](https://github.com/techrote/roof-atlas/commit/e4a77d30441e1f4a3cb9ba52aa317f6a45fea386) | 2 | Viaduct | 14.27 | 20.13 | 71.15 | 11.57 | 144232 |
| COM14 | [e4a77d3](https://github.com/techrote/roof-atlas/commit/e4a77d30441e1f4a3cb9ba52aa317f6a45fea386) | 2 | Gantry | 13.88 | 19.48 | 72.72 | 12.54 | 144232 |
| COM9 | [edd0c05](https://github.com/techrote/roof-atlas/commit/edd0c055be3513284e9326aeb4f32ffcd3120c65) | 3 | Arch | 14.19 | 19.39 | 71.92 | 13.24 | 144032 |
| COM9 | [edd0c05](https://github.com/techrote/roof-atlas/commit/edd0c055be3513284e9326aeb4f32ffcd3120c65) | 3 | Viaduct | 16.09 | 20.44 | 62.68 | 10.43 | 144032 |
| COM9 | [edd0c05](https://github.com/techrote/roof-atlas/commit/edd0c055be3513284e9326aeb4f32ffcd3120c65) | 3 | Gantry | 15.03 | 19.64 | 67.23 | 12.66 | 144032 |
| COM19 | [edd0c05](https://github.com/techrote/roof-atlas/commit/edd0c055be3513284e9326aeb4f32ffcd3120c65) | 3 | Arch | 14.19 | 19.40 | 71.92 | 13.24 | 143832 |
| COM19 | [edd0c05](https://github.com/techrote/roof-atlas/commit/edd0c055be3513284e9326aeb4f32ffcd3120c65) | 3 | Viaduct | 16.10 | 20.44 | 62.67 | 10.43 | 143832 |
| COM19 | [edd0c05](https://github.com/techrote/roof-atlas/commit/edd0c055be3513284e9326aeb4f32ffcd3120c65) | 3 | Gantry | 15.03 | 19.64 | 67.22 | 12.66 | 143832 |
| COM9 | [78426cb](https://github.com/techrote/roof-atlas/commit/78426cb633df3cd7f9d9b5a5d5344582eb976be6) | 4 | Arch | 14.99 | 19.75 | 69.32 | 10.55 | 143976 |
| COM9 | [78426cb](https://github.com/techrote/roof-atlas/commit/78426cb633df3cd7f9d9b5a5d5344582eb976be6) | 4 | Viaduct | 15.83 | 20.15 | 63.65 | 11.42 | 143976 |
| COM9 | [78426cb](https://github.com/techrote/roof-atlas/commit/78426cb633df3cd7f9d9b5a5d5344582eb976be6) | 4 | Gantry | 14.95 | 19.55 | 67.35 | 12.81 | 143976 |
| COM19 | [78426cb](https://github.com/techrote/roof-atlas/commit/78426cb633df3cd7f9d9b5a5d5344582eb976be6) | 4 | Arch | 14.99 | 19.75 | 69.30 | 10.55 | 143976 |
| COM19 | [78426cb](https://github.com/techrote/roof-atlas/commit/78426cb633df3cd7f9d9b5a5d5344582eb976be6) | 4 | Viaduct | 15.83 | 20.15 | 63.64 | 11.41 | 143976 |
| COM19 | [78426cb](https://github.com/techrote/roof-atlas/commit/78426cb633df3cd7f9d9b5a5d5344582eb976be6) | 4 | Gantry | 14.95 | 19.55 | 67.35 | 12.81 | 143976 |

## Arch costs and same-board comparisons

On COM19 at [edd0c05](https://github.com/techrote/roof-atlas/commit/edd0c055be3513284e9326aeb4f32ffcd3120c65), mode 2 to 3 changed walk throughput by +11.2% and turn throughput by +3.1%.

On COM19 at [78426cb](https://github.com/techrote/roof-atlas/commit/78426cb633df3cd7f9d9b5a5d5344582eb976be6), mode 3 to 4 changed walk throughput by +7.5% and turn throughput by +2.9%.

COM14 ran the release binary. COM19 ran short, ordered pairs, including mode 2 compiled into the candidate. The following costs are means per walking frame in milliseconds. Visibility, shading and steel sum to faces. The release only reported the combined pass. Submit includes upscaling, the overlay and DMA waits, which can grow when the CPU finishes work earlier.

| Board | Build | Mode | Walk FPS | Turn FPS | Setup | Visibility | Shade | Steel | Faces | Sky | Lines | Glow | Submit |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| COM14 | [e4a77d3](https://github.com/techrote/roof-atlas/commit/e4a77d30441e1f4a3cb9ba52aa317f6a45fea386) | 2 | 12.56 | 18.63 | 3.04 | — | — | — | 59.18 | 2.55 | 1.16 | 2.88 | 10.51 |
| COM19 | [edd0c05](https://github.com/techrote/roof-atlas/commit/edd0c055be3513284e9326aeb4f32ffcd3120c65) | 2 | 12.76 | 18.80 | 2.96 | 25.55 | 23.12 | 9.19 | 57.86 | 2.40 | 1.22 | 2.94 | 10.72 |
| COM19 | [edd0c05](https://github.com/techrote/roof-atlas/commit/edd0c055be3513284e9326aeb4f32ffcd3120c65) | 3 | 14.19 | 19.39 | 3.16 | 18.93 | 19.18 | 8.95 | 47.06 | 2.39 | 1.38 | 2.93 | 13.26 |
| COM19 | [78426cb](https://github.com/techrote/roof-atlas/commit/78426cb633df3cd7f9d9b5a5d5344582eb976be6) | 3 | 13.95 | 19.20 | 3.13 | 18.93 | 20.77 | 8.59 | 48.28 | 2.53 | 1.45 | 2.79 | 13.18 |
| COM19 | [78426cb](https://github.com/techrote/roof-atlas/commit/78426cb633df3cd7f9d9b5a5d5344582eb976be6) | 4 | 14.99 | 19.75 | 3.12 | 18.95 | 16.85 | 7.69 | 43.49 | 2.53 | 1.38 | 2.76 | 13.10 |

## COM19 transitions

Lift descent starts on frame 1 and reaches the pump floor on frame 24. The hatch walk enters Grow Ladder on frame 13. The arrival half includes the mesh rebuild. FX is the background and lighting pass. Fittings contribute to setup, faces and lines as well.

| Build | Mode | Test | First 12 FPS | Last 12 FPS | Action ms | Peak ms (frame) | Setup ms¹ | Faces ms¹ | FX ms¹ | Submit ms¹ | Gap ms |
|---|---|---|---|---|---|---|---|---|---|---|---|
| [edd0c05](https://github.com/techrote/roof-atlas/commit/edd0c055be3513284e9326aeb4f32ffcd3120c65) | 3 | Lift | 17.72 | 18.88 | 59.90 | 59.90 (1) | 2.98 | 32.83 | 1.92 | 13.91 | 9.96 |
| [edd0c05](https://github.com/techrote/roof-atlas/commit/edd0c055be3513284e9326aeb4f32ffcd3120c65) | 3 | Hatch Off | 20.73 | 10.26 | 137.86 | 137.86 (13) | 7.81 | 70.12 | 1.15 | 8.85 | 59.59 |
| [edd0c05](https://github.com/techrote/roof-atlas/commit/edd0c055be3513284e9326aeb4f32ffcd3120c65) | 3 | Hatch Auto | 20.73 | 8.82 | 153.82 | 153.82 (13) | 8.11 | 71.00 | 16.27 | 8.13 | 59.92 |
| [edd0c05](https://github.com/techrote/roof-atlas/commit/edd0c055be3513284e9326aeb4f32ffcd3120c65) | 3 | Hatch Full | 20.73 | 8.81 | 153.93 | 153.93 (13) | 8.11 | 70.96 | 16.42 | 8.13 | 59.92 |
| [78426cb](https://github.com/techrote/roof-atlas/commit/78426cb633df3cd7f9d9b5a5d5344582eb976be6) | 4 | Lift | 17.59 | 18.94 | 60.53 | 60.53 (1) | 2.79 | 33.03 | 1.99 | 13.64 | 9.71 |
| [78426cb](https://github.com/techrote/roof-atlas/commit/78426cb633df3cd7f9d9b5a5d5344582eb976be6) | 4 | Hatch Off | 20.56 | 9.75 | 142.65 | 142.65 (13) | 13.96 | 63.50 | 1.12 | 12.36 | 11.52 |
| [78426cb](https://github.com/techrote/roof-atlas/commit/78426cb633df3cd7f9d9b5a5d5344582eb976be6) | 4 | Hatch Auto | 20.56 | 8.68 | 155.41 | 155.41 (13) | 14.39 | 63.48 | 13.36 | 11.98 | 11.81 |
| [78426cb](https://github.com/techrote/roof-atlas/commit/78426cb633df3cd7f9d9b5a5d5344582eb976be6) | 4 | Hatch Full | 20.56 | 8.24 | 161.29 | 161.29 (13) | 14.39 | 63.43 | 19.61 | 12.02 | 11.81 |

¹ Means over the last 12 frames. Individual frame times are in the receipts.

Across 648 motion frames including the comparisons, the firmware reported 0 dropped steps, 0 lost input samples, 0 overflows and 0 collisions. The recorded endpoints agree for each route.

## Portrait and live checks

Each initial board ran the same eight-moon Orrery preview at 240 × 320 with forced third-resolution sampling. Live rates use completed frame counters and host elapsed time, including loop overhead.

| Board | Seconds | Frames | Live FPS | Steps dropped | Input losses | Overflows |
|---|---|---|---|---|---|---|
| COM14 | 5.105 | 85 | 16.65 | 0 | 0 | 0 |
| COM9 | 5.134 | 90 | 17.53 | 0 | 0 | 0 |
| COM19 | 5.134 | 90 | 17.53 | 0 | 0 | 0 |

| Session | Samples | Seconds | Frames | Live FPS | Heap start / low / end B | Steps dropped | Input losses | Overflows |
|---|---|---|---|---|---|---|---|---|
| COM19 soak | 37 | 180.086 | 1874 | 10.41 | 164648 / 164648 / 164648 | 0 | 0 | 0 |
| COM9 touch | 166 | 330.073 | 2629 | 7.96 | 133656 / 133656 / 133656 | 0 | 0 | 0 |

Both live sessions used [edd0c05](https://github.com/techrote/roof-atlas/commit/edd0c055be3513284e9326aeb4f32ffcd3120c65). COM19 ran the Grow Ladder soak at half resolution. COM9 traversed all three sampling tiers. The longest draws sampled were 94.59 ms and 282.68 ms respectively. Status polls can miss slower draws and lower heap values between samples.

COM9 recorded 1,544 new touch batches. At the final sample the cumulative p95 over 1,544 batches was in the 168–170 ms bin (upper edge excluded). This spans the oldest queued touch sample through the completed response frame. It excludes waiting before the first sample and the panel’s optical response.
