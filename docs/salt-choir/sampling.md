# Grow Ladder in motion · CYD 010

[Hybrid ZIP](../../evaluation/f687652/roof-atlas-cyd-010-dev-hybrid.zip) · [All profiles](../../evaluation/README.md) · [Checksums](../../evaluation/f687652/SHA256SUMS.txt) · [Install and recover](../CYD-010.md) · [Source](https://github.com/techrote/roof-atlas/tree/f687652a7db85ca3c0d7de56b8d26c9bfc34032c) · [COM9 and COM19 frame data](sampling-timings.json)

[Follow-up with extended foliage, the Native stall fix and COM19 times](growth.md)

**Try Weave with Auto resolution and Auto FX.** It softens the horizontal edges of the Half image without blending successive frames. It cost about 2.3 ms per walking frame here. Nearest remains the startup default.

## Keep the vines when walking

The reported change was easiest to see with both controls on Auto. Moving changed Native to Half. The plant generator used resolution to select sparser groups of fronds, hanging blossoms and vines. A fixed Half frame showed the same omissions. Raising FX increased lighting work without bringing those groups back.

The handheld now uses the same plant detail and distance thresholds in all three resolutions. Water, lights and architectural detail retain their quality settings. Thin edges can still fall between samples. These host views use the two reported positions and headings. Pitch was unavailable, so both use +0.12 radians.

![Native and moving Half before and after the foliage fix at both reported positions](sampling/growth-comparison.png)

In Grow Ladder, hold still on the view and release to open the menu. On the right of row two, **tap** the resolution tile to cycle Auto, Third, Half and Native. **Hold** the same tile for over 550 ms and release to cycle Nearest, Edge, Weave, Stagger and Temporal. The second line shows the selected Half method. The bottom-right FX tile still changes lighting on a tap and toggles Flowering on a hold. The sampling selection lasts until restart.

In Auto, walk or steer gently to see the selected Half method. A fast turn uses Third and stopping returns to Native. Choose fixed Half for a continuous comparison. Outside Grow Ladder, the standard path is unchanged.

## Six ways to see the same canopy

![Host frame 5 with enlarged crops of hanging vines under all six methods](sampling/canopy.png)

[Watch 24 synchronized frames](sampling/canopy.gif) · [Rebuild the captures](../../tools/sampling/canopy/README.md) · [Earlier offline Sampling Room](../../tools/sampling/README.md)

These are handheld renderer captures made on the host. The GIF plays at ten simulation samples per second with a reduced palette. Use the PNG to compare pixel detail. Temporal starts with a stationary frame, as on the boards.

## Matched hardware results · 29 December 2026

Both classic CYDs ran Hybrid **f687652**, seed 1, 320 × 240, automatic materials, face mode 15, Auto FX with mask 63 and a 23,040-pixel DMA allocation. Each board ran every method, in opposite order. The second fixture reversed those orders. FPS below is total frames divided by total draw time across the two boards, including panel transfer drain. Worst is the slowest single frame across both fixtures and boards.

| Method | Walk FPS | Turn FPS | Canopy pan FPS | Worst ms |
| --- | ---: | ---: | ---: | ---: |
| Nearest Half | 13.74 | 13.77 | 13.77 | 76.65 |
| Edge | 13.05 | 13.06 | 13.17 | 80.35 |
| **Weave** | **13.32** | **13.31** | **13.41** | **78.84** |
| Staggered | 11.28 | 11.18 | 11.41 | 91.43 |
| Temporal | 4.47 | 4.32 | 4.29 | 241.26 |
| Native | 6.81 | 6.45 | 6.19 | 411.15 |

The first five rows hold 160 × 120 shading for all frames. Native shades 320 × 240. Edge reshapes selected corner pixels. Weave mixes adjacent samples with alternating rounding. Staggered moves the rays by a quarter of a source pixel in opposite directions on adjacent rows. Temporal alternates that pattern and reuses clamped colour history after approximating camera rotation. It has no per-object motion vectors.

### Adaptive controls and memory checks

| Setting | COM9 walk / turn FPS | COM19 walk / turn FPS |
| --- | ---: | ---: |
| Auto resolution and Auto FX, Nearest | 13.45 / 17.19 | 13.46 / 17.22 |
| Auto resolution and Full FX, Nearest | 12.32 / 16.71 | 12.32 / 16.72 |
| Staggered, forced 2,560 pixels | 9.19 / 9.06 | 9.19 / 9.05 |
| Temporal, forced 2,560 pixels | 8.31 / 8.23 | 8.31 / 8.23 |

Both Auto runs changed from Half to Third at the rapid turn. The separate rate test returned six Half, six Third, eight Half and four Native frames on both boards. The [preceding COM19 build](adaptive.md) recorded 14.20 / 17.71 with less foliage. The new straight walk remains below 15 FPS.

- **Temporal** allocated its 38,400 bytes of history on both boards. With large DMA only 384 polygons fit in the projected cache and the renderer regenerated missing geometry on all 48 frames per board. Small DMA freed 40,960 bytes and removed every replay in the matched walk and turn. All frames actually ran Temporal. A failed history allocation instead selects Staggered, a separate fallback exercised in the simulated display tests.
- **Native** hit 411.145 ms at canopy frame 16 on both boards. The unconstrained host capture needed 1,091 polygons. Capping the host cache at 17 pages of 64 reproduced exactly that one replay at 1,088. Allowing 18 pages eliminated it with identical RGB565 output. The benchmark holds a second player in memory. Live play can have more room. The next target is to free one 2,816-byte page from the display reservation before reducing scene detail.

Each timed fixture used one untimed warm-up, 24 frames of six simulation ticks, a temporary player and no polling between frames. The entrance fixture has 12 walking and 12 turning frames. The irrigated canopy fixture pans up and down beneath the figs. All **816** timed frames across 34 runs completed at the requested sampling methods with matching endpoints and no reported drops, contacts, overflows or sampling fallbacks. These are scripted render timings. They do not establish optical refresh or the latency of a physical touch.

### Repeat the checks

At 115200 baud with the menu closed, run one command at a time. Substitute **half**, **edge**, **weave**, **stagger**, **temporal** or **native** for the last word of either of the first two commands. The last two commands check the live Auto tier policy and its rate thresholds.

```
motion 11 15 weave
motion 13 15 weave
motion 11 15 auto
motion 11 15 rates
```

Read the returned `tiers` and `samples` strings for actual per-frame selections. The [data file](sampling-timings.json) records UTC start times, elapsed microseconds and two 12-frame subtotals. The six `timing_us` fields are setup, faces, sky, lines, glow and submission. Face, first-strip and DMA subtotals overlap those fields. To compare a live setting use `sampling 0` through `sampling 4` in menu order. Allow a fresh player frame after a probe before reading live status.

### Installation scope

Both board identities, boot layouts, selectors and private 4 MiB recovery copies were checked before writing. COM9 came from 9e9d254 and COM19 from a46d331. Only the Hybrid application was installed at app0, 0x10000. Its digest, sector padding and all ranges outside the write matched. Both boards booted with their original checkpoints and save sequences. Neither recorded a save write during testing. Both returned to Grow Ladder with normal DMA, Auto resolution and Auto FX. Stone, Neon and full images received package checks only. No clean install or rollback was performed.

The host regression checks covered the archived 008 renderer, two 792-frame garden comparisons and all 31 existing chapter gallery images. The Breach comparison explicitly retains historical foliage. The current-art comparison checks worker output against the reference path with the restored growth. The browser and earlier releases are unchanged.
