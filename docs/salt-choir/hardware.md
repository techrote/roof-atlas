# Salt Choir on the classic CYD · 29 December 2026

[**Newer board checks**](last-watch-performance.md) · Grow Ladder, Blackwater Deep and Last Watch on COM14 and COM15.

[**Longer foliage draw distance on COM19**](growth.md) · [384 timed frames](growth-timings.json) · [Sampling Room with COM19 timings](../../evaluation/367fa9b/Sampling-Room-367fa9b.zip)

COM19 ran Hybrid 367fa9b and COM9 retained f687652. With the extended range, Weave measured 12.59 FPS walking. Native canopy frame 16 dropped from 411 to 156 ms. Both applications preserve the original checkpoint.

## First sampling comparison

[**Grow Ladder sampling on COM9 and COM19**](sampling.md) · [816 timed frames](sampling-timings.json) · [Kits and checksums](../../evaluation/README.md)

Both boards ran the Hybrid application from f687652. Weave kept the flowers and vines through resolution changes at 13.32 FPS walking, compared with 13.74 for plain Half. The Native pan and Temporal trials exposed a limit on cached vegetation. Full images remain untested on these boards.

## Previous adaptive steering session

[**Adaptive steering and Native on COM19**](adaptive.md) · [Three-board timings](adaptive-timings.json) · [Current CYD kits](../../evaluation/README.md)

That session left COM19 on a46d331, COM9 on 9e9d254 and COM14 on 4293dfd. Grow Ladder on COM19 reached 14.20 FPS walking and 17.71 FPS turning rapidly. Native walking reached 6.93 FPS. All three finished at the garden with the normal panel allocation.

## Earlier Flowering comparison

**Flowering on COM14** · [Gallery and measurements](flowering.md) · [Frame data](flowering-timings.json) · [Profile downloads](../../evaluation/d096452/) · [Install and recover](../CYD-010.md)

The board on COM14 started this session with Rootbound and its irrigation save. It ran Hybrid d096452 in that comparison. Grow Ladder reached 13.12 FPS on entry, 13.00 walking and 16.04 turning. The forced small buffer gave 11.22 / 13.63 FPS in motion. COM19 retained 009.1 for the parallel Tideworks control. The original checkpoints survived. The older port labels below describe the connections on each test date.

## Lighting on 28 December

**Grow Ladder on COM19** · [Parallel lighting and Breach comparison](lighting.md) · [Firmware and installation](../../evaluation/README.md). The [32d9f9b Hybrid build](../../evaluation/32d9f9b/) raised entry from 8.76 to 12.47 FPS with Auto lighting. Walking and turning reached 12.43 and 14.62 FPS. Breach was the reference browser build for that run.

[Breach downloads and checksums](../../evaluation/f23aec0/) · [Install and recover](../CYD-010.md) · [COM19 measurements](breach.json) · [Arrival](arrival.png) · [After irrigation](cascade.png)

## Earlier Breach comparison on COM19

The board ran the 748,784-byte Hybrid application at 0x10000. The previous application matched Oxide. The boot chain, selector and remaining flash ranges were checked, and the full revision, checkpoint and DMA policy were confirmed at startup. The installation preserved the original expedition. The timed run used seed 1, 320 × 240 Hybrid, Auto quality, district materials and Auto lighting, the same 24-frame motion fixtures and no intervening polls. The arrival is the second 12 frames of the hatch route. The arch walk is the first 12 of its route.

| Same board and route | Oxide ab0f344 | Breach f23aec0 |
|---|---:|---:|
| Tideworks arch walk / turn FPS | 15.64 / 20.22 | 15.66 / 20.15 |
| Grow Ladder entry FPS, band / small strip | 9.42 / 8.02 | 8.76 / 7.49 |
| First garden frame, band / strip ms | 147.24 / 165.80 | 153.88 / 173.37 |
| Entry setup / faces ms | 18.72 / 50.51 | 21.14 / 51.40 |
| Entry sky and FX / lines / bloom / submit ms | 15.31 / 3.64 / 5.42 / 12.20 | 22.53 / 3.12 / 4.12 / 11.49 |
| Visibility / shading / fittings within faces ms | 20.66 / 16.96 / 12.89 | 21.53 / 16.95 / 12.93 |
| Longest touch sampling gap on band arrival, ms | 9.65 | 9.27 |

All 72 scripted frames finished without dropped steps, input losses, contacts or overflows. The old slow-frame pose at the foot of the sluice gave 24 frames between samples over about six seconds with the forced 2,560-pixel buffer. Native draws sampled at 262.43 and 262.36 ms compared with 243.99 ms after restoring the 23,040-pixel band buffer. Heap low-water mark was 100,388 bytes. Reported stack margin was 10,924 bytes. The rig returned to the expedition and reboarded with Auto DMA. There were no save writes. This run measures scripted motion and sampling gaps. The earlier COM9 touch result remains the latest measured touch-age distribution.

The host compared 40 poses at Native and Half, including the approach to the wheel and five views with irrigation off and on. Each render matched its cold redraw and reference path. Peak visible fittings increased from 738 to 963 of 1,280 at Native and 692 to 858 at Half. Neither build needed overflow replay in these samples.

Lighting was the largest added cost on the broken landing. See [the follow-up measurements](lighting.md) for the matched Auto and Off results.

## Earlier Oxide comparison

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

Visibility also needs work. Keeper bays behind solid hull panels could be rejected earlier. The openings, truss gaps and leaf silhouettes must remain visible.

## Rig history and limits

Board identity was checked by USB path and chip MAC in private receipts. The two older builds were identified from flash contents and the strip transfer path from matching source. All used 4 MiB flash, compatible boot chain and active app0 at 0x10000. The original COM9 007 and COM19 008 images were read and checked privately. The COM14 bulk read was unreliable. A shorter digest check verified its boot chain, selector and exact 009.1 Hybrid app. COM14 stayed untouched with its existing area 5, sequence 8 checkpoint.

On 28 December COM9 had Rootbound with irrigation saved. COM19 ran Breach, 7e565d0 and fc018d9 before 32d9f9b. Writes were Hybrid applications only, with identity and prior application checks, post-write digests, unchanged flash ranges outside the written sectors and startup revision checks. No clean full install, physical rollback or Stone/Neon startup was attempted. All three profiles passed package verification and 18 invalid-image rejection checks each.
