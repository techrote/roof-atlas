# Rootbound on CYD

[Rootbound 0686194](https://github.com/techrote/roof-atlas/commit/06861941b5bc5632587c7bc4ae096f574cc0b6e7) · [Earlier 78426cb](https://github.com/techrote/roof-atlas/commit/78426cb633df3cd7f9d9b5a5d5344582eb976be6) · [Numeric receipts](rootbound.json) · [Release and board comparisons](boards.md)

COM9 rendered the three Rootbound walks at **15.71, 16.65 and 15.19 FPS**. The first 12 frames inside Grow Ladder averaged **9.63 FPS** with band DMA. The 15 FPS target remains open in the garden.

## Seven COM9 motion runs

Each run timed 24 Hybrid draws through final DMA completion. The first three routes walk at half resolution then turn at third resolution. The lift descends and lands. Grow Ladder opens on frame 13. Both transition routes use half resolution throughout. Only the final run forces the smaller buffer.

| Route | Mode | DMA | First 12 FPS | Last 12 FPS | Peak ms (frame) | Max poll gap ms | Low heap B |
|---|---|---|---|---|---|---|---|
| Arch | 4 | Band | 15.71 | 19.86 | 66.00 (1) | 10.52 | 143976 |
| Viaduct | 4 | Band | 16.65 | 20.23 | 61.00 (1) | 11.28 | 143976 |
| Gantry | 4 | Band | 15.19 | 19.58 | 67.06 (10) | 13.16 | 143976 |
| Lift | 4 | Band | 18.18 | 19.98 | 58.75 (1) | 10.37 | 143976 |
| Grow entry | 4 | Band | 21.76 | 9.63 | 145.52 (13) | 10.22 | 118488 |
| Grow entry | 3 | Band | 20.31 | 9.02 | 151.89 (13) | 9.51 | 118488 |
| Grow entry | 4 | Strip | 16.49 | 8.14 | 164.40 (13) | 7.86 | 159448 |

All 168 draws completed with zero collisions, dropped steps, lost inputs or overflows. The three Grow runs reached the same endpoint. These short, ordered trials measure render throughput. They exclude the simulator and cannot establish optical refresh.

Grow Ladder costs below are means in milliseconds over frames 13–24, including the first mesh rebuild. Visibility, shading and fittings make up the face pass. Submit includes scaling, overlays and DMA waits.

| Mode | DMA | Setup | Visibility | Shade | Fittings | Faces | FX | Lines | Glow | Submit |
|---|---|---|---|---|---|---|---|---|---|---|
| 4 | Band | 14.85 | 20.29 | 16.95 | 12.08 | 49.32 | 14.89 | 3.25 | 9.37 | 11.84 |
| 3 | Band | 14.76 | 23.68 | 21.44 | 11.55 | 56.67 | 14.70 | 3.27 | 9.37 | 11.76 |
| 4 | Strip | 14.84 | 20.29 | 17.02 | 12.01 | 49.32 | 14.78 | 3.25 | 9.37 | 30.97 |

## Live checks

Walk and valve rates mix the sampled quality tiers. The pool stayed at native resolution and the soak at half resolution. FPS uses completed frames divided by elapsed host time between status samples.

| Board | Build | Trial | FX | DMA | Seconds | FPS | New batches | Steps lost | Inputs lost | Overflows |
|---|---|---|---|---|---|---|---|---|---|---|
| COM9 | 0686194 | Rootbound walk | Auto | Band | 107.9 | 5.20 | 91 | 0 | 0 | 0 |
| COM9 | 0686194 | Pool | Auto | Strip | 6.3 | 4.11 | 0 | 0 | 0 | 0 |
| COM9 | 78426cb | Earlier walk | Auto/Full | Strip | 122.0 | 5.20 | 317 | 4 | 0 | 0 |
| COM9 | 78426cb | Valve | Full | Strip | 81.0 | 5.55 | 243 | 0 | 0 | 0 |
| COM19 | 78426cb | Soak | Auto | Band | 90.0 | 10.09 | 0 | 0 | 0 | 0 |

The Rootbound walk started with an empty touch histogram. Its **91 batches** put p95 in the **206–208 ms bin** (upper edge excluded), from oldest queued sample to completed response draw. This excludes time before acquisition and optical response.

The native pool’s two strip-buffer samples were 241.92 and 241.64 ms. After restoring band DMA one draw measured 222.84 ms. These single draws are separate from the walk histogram.

The earlier mixed-effects walk lost four simulation steps. The subsequent valve interval began at four and added none. It ran with Full effects. These sessions differ in build, scene, input and buffer size, so they do not isolate a cause.

On the earlier build the valve caused one irrigation save and no campaign writes. Reopening Grow Ladder reported irrigation active in both memory and storage with zero new writes. The Rootbound boot also reported irrigation active. This check covers that one system.
