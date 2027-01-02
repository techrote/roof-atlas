# Canopy visibility and lighting · 010

[Experimental downloads](../../evaluation/README.md) · [Source 14c49f0](https://github.com/techrote/roof-atlas/tree/14c49f08105d8cac49ba534db38a53fd0616d448) · [CI](https://github.com/techrote/roof-atlas/actions/runs/53222805425) · [Field guide](field-visits.md) · [Frame times and checks](canopy.json)

**Use Half Weave for Monsoon Crown.** Native improved by 25%, but 195 frames in 240 took longer than 1/15 second. Night Mangrove and Heliograph had no late frames in the same length of Native sample.

## Monsoon Crown on COM14

The tests use the same board, seed 1, landscape Hybrid, Auto FX and materials and a 23,040-pixel DMA allocation. Each moving view has 240 frames, six simulation steps per frame and no serial polling. Time includes the last display transfer. Raw results separate the frame signature tests from the timings.

| Revision | Native FPS | Native p95 / max ms | Half Weave FPS | Half p95 / max ms |
|---|---:|---:|---:|---:|
| 5c37f40 · initial | 11.66 | 90.04 / 91.05 | 17.25 | 60.98 / 61.16 |
| 0f91d68 · visibility | 13.39 | 77.89 / 79.02 | 18.93 | 54.12 / 54.30 |
| 14c49f0 · lighting and canopy | 14.55 | 72.01 / 73.01 | 18.84 | 54.15 / 54.39 |

The first change rejects a projected fitting only when every covered four-column group is already hidden by opaque geometry. Any gap keeps the original path. The second shares the last trees and fern shelves between cores, skips unity lighting and multiplies neighbouring RGB565 colours together when their depth bands match. Mixed bands still use independent shades. No tree, panel or draw distance was removed.

The Native face pass fell from 50.68 to 39.07 ms, then rose to 40.97 ms on the combined build. Lighting fell from 13.28 to 5.87 ms. Parallel work overlaps, so individual stages cannot simply be added. The dense face pass remains the largest target. Half Weave had zero late frames across all three walks. Minimum reported heap in the last Half Weave walk was 13,856 bytes, down from 18,184 in the first. With a forced 2,560-pixel buffer the short Half Weave view averaged 15.07 FPS but only 8 of 24 periods met the deadline.

## Other routes

| 14c49f0 · 240 frames | FPS | Slowest ms | Late |
|---|---:|---:|---:|
| Night Mangrove · Native | 18.07 | 57.68 | 0 |
| Heliograph · Native | 19.48 | 54.06 | 0 |
| Grow Ladder · Native | 11.58 | 91.03 | 240 |
| Blackwater Deep, Root Mouth · Native | 22.06 | 55.01 | 0 |
| Last Watch, cryo · Half Weave | 18.39 | 56.63 | 0 |

The [host comparison](../../tools/crown_probe.cpp) matched 3,200 RGB565 frames. Both 792-frame garden sets matched. The regular and sanitizer builds passed all ten tests. Board checks included Native and Weave panel signatures, forced small-buffer operation, return to the larger allocation and preservation of the expedition. These are scripted display submissions. No manual input, optical measurement or clean installation is inferred.

Only the Hybrid application was installed. The public profiles exclude local map assets. The browser page is byte-identical to the earlier Field Visits build. The [optional sector renderer](local-map.md) has separate measurements.
