# Salt Choir on the classic CYD · 28 December 2026

**Oxide is experimental.** All three moving Tideworks views cleared 15 FPS on COM19. The new garden is the limiting case at 9.42 FPS on entry. The owner tested Rootbound and the earlier gardens on COM9. Oxide on COM19 has scripted evidence only.

[Oxide source](https://github.com/techrote/roof-atlas/commit/ab0f3446c32e03e0632573222a68f55ed9b14add) · [Downloads and checksums](../../evaluation/ab0f344/) · [Install and recover](../CYD-010.md) · [Oxide measurements](oxide.json) · [Rootbound and touch](rootbound.md) · [Control, parallel lanes and phase timings](boards.md)

## What changed

| Hybrid, 320 × 240 | 009.1 control COM14 | First 010 COM19 | Rootbound COM9 | Oxide COM19 |
|---|---:|---:|---:|---:|
| Arch walk / turn FPS | 12.56 / 18.63 | 14.19 / 19.40 | 15.71 / 19.86 | 15.64 / 20.22 |
| Viaduct walk / turn FPS | 14.27 / 20.13 | 16.10 / 20.44 | 16.65 / 20.23 | 17.08 / 20.10 |
| Gantry walk / turn FPS | 13.88 / 19.48 | 15.03 / 19.64 | 15.19 / 19.58 | 15.31 / 19.41 |
| Arch face pass, ms | 59.18 | 47.05 | 39.82 | 40.65 |
| Grow Ladder entry FPS | — | 8.82 | 9.63 | 9.42 |

The [published 009.1](https://github.com/techrote/roof-atlas/releases/tag/roof-atlas-cyd-009.1) measured 12.57 FPS and 59.17 ms in its original COM9 test. The table uses the new control run. The same 24-frame fixtures use seed 1, automatic materials and sampling, 12 Half walks then 12 Third turns, identical poses and endpoints and no intervening status reads. Garden entry averages the 12 Half draws starting at hatch activation. FPS is the reciprocal of mean render time including the final transfer wait. Panel refresh was not measured.

The first three lanes ran in parallel with independent timestamps. COM9 and COM19 agreed within 0.01 FPS. Each revision was checked separately. On **COM19 with the same Oxide binary**, selecting mode 3 instead of 4 changed the arch walk from 15.64 to 13.84 FPS and the garden arrival from 9.42 to 8.74. These are renderer modes in one candidate, separate from the actual release control. See [earlier same-board pairs and low-quality portrait checks](boards.md).

## Where time goes

| Oxide mean milliseconds per draw | Setup | Visibility | Shading | Steel or foliage | Sky or FX | Lines | Bloom | Submit |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Arch walk | 3.26 | 16.15 | 15.90 | 8.61 | 2.57 | 1.41 | 2.39 | 13.37 |
| Grow Ladder arrival | 18.72 | 20.66 | 16.96 | 12.89 | 15.31 | 3.64 | 5.42 | 12.20 |

Mode 4 rejects hidden deck faces and back faces early, reuses the two crossing edges between projected vertices and resolves foreground metal and foliage before shading. Stationary bins retain the face beneath moving geometry. The renderer allocates projected details in small pages and replays the excess when space is tight. The existing Auto tiers remain available. An arriving touch can interrupt stationary refinement. Submit includes expansion and overlay work as well as DMA waits.

- **Transitions.** The lift peaked at 56.92 ms. The first garden frame took 147.24 ms, with a maximum touch-read gap of 9.65 ms in the arrival half. With the forced 2,560-pixel strip buffer that frame took 165.80 ms and the arrival averaged 8.02 FPS. The normal band buffer holds 23,040 pixels.
- **Fallback.** Four simulation steps were lost during the earlier COM9 small-buffer walk near the pool. The counter was already at four before the change to Full effects. The Oxide check used the recorded approximate pose with irrigation off and Auto lighting. It completed 25 frames between samples in about six seconds with no further loss. Native draw samples were 246.53 and 245.65 ms using strips and 227.50 ms back on band DMA. A stationary check cannot establish the result of repeating that manual walk.
- **Headroom.** All 192 scripted Oxide motion frames completed with zero discarded simulation steps, input losses, contacts or geometry overflows. Free heap low-water mark was 103,340 bytes and reported stack margin was 11,100 bytes by the final garden check. The longer 180 s and 90 s COM19 observations were on earlier candidates.
- **Touch and saves.** The [Rootbound report](rootbound.md) covers the earlier four-step incident, the assisted approach to the wheel, real touch and the separate save. COM9 recorded 91 touch batches in Rootbound with the p95 bin ending at 208 ms. This is slower than the historical 162 ms in a different 009.1 walk. The original expedition had no persisted slot on COM9. The owner operated the valve after serial positioning in the hollow. One chapter write survived reset and the Rootbound update without a campaign write. The [browser sequence](reopen.mp4) checks an existing expedition, including all 128 imported bytes.

The next target is the 20.66 ms visibility pass in the first garden view. Reject closed keeper bays behind the intact parts of the hull before projecting their interior detail. Keep the openings, truss gaps and leaf silhouettes in the parity cases.

## Rig history and limits

Board identity was checked by USB path and chip MAC in private receipts. The two older builds were identified from flash contents and the strip transfer path from matching source. All used 4 MiB flash, compatible boot chain and active app0 at 0x10000. The original COM9 007 and COM19 008 images were read and checked privately. The COM14 bulk read was unreliable. A shorter digest check verified its boot chain, selector and exact 009.1 Hybrid app. COM14 stayed untouched with its existing area 5, sequence 8 checkpoint.

COM9 now has Rootbound with irrigation saved. COM19 now has Oxide. Writes were Hybrid applications only, with identity and prior application checks, post-write digests, unchanged flash ranges outside the written sectors and startup revision checks. No clean full install, physical rollback or Stone/Neon startup was attempted. All three profiles passed package verification and 18 invalid-image rejection checks each.
