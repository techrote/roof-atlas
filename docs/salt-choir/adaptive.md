# Salt Choir · Adaptive steering on the classic CYD

[Hybrid ZIP](../../evaluation/a46d331/roof-atlas-cyd-010-dev-hybrid.zip) · [All profiles](../../evaluation/README.md) · [Checksums](../../evaluation/a46d331/SHA256SUMS.txt) · [Install and recover](../CYD-010.md) · [Frame data](adaptive-timings.json) · [Source](https://github.com/techrote/roof-atlas/tree/a46d331be4f101d6c175239f2b968ba764c21b15)

**Use Auto for walking.** On 29 December, COM19 reached 14.20 FPS walking through Grow Ladder and 17.71 FPS in a fast turn. Native at every step improved by 23% but still took 144 ms per walking frame. Fixed Half through the fast turn gave 14.32 FPS.

[Sampling Room](../../tools/sampling/README.md) compares four experimental alternatives with Half and Native. The synchronized clips are host renders, separate from the board timings below.

## What changes with steering

| Third · 107 × 80 | Half · 160 × 120 | Native · 320 × 240 |
| --- | --- | --- |
| ![Third turn](sampling/third.png) | ![Half turn](sampling/half.png) | ![Native detail](sampling/native.png) |

One camera, animation tick and exposure. The pictures are host captures of the handheld renderer at frame 14 of the garden fixture, with both Flowering layers on. Third crops its last repeated column. Compare the broken truss, hanging flowers and spillway. The action text stays at panel resolution.

Auto uses Half while walking or steering gently. Actual yaw and pitch from the simulation control the change. At about 37°/s, Auto switches to Third and holds it until the rate stays below about 26°/s for 90 ms. After 220 ms at rest the view returns to Native. A stopped pitch axis does not count as rotation. The pitch limits, camera, touch sensitivity, fixed quality settings and saves are unchanged.

On the Tideworks arch, the gentle 28°/s turn changed from Third at 22.28 FPS to Half at 18.03 FPS. Walking measured 17.58 and 17.57 FPS. In a separate pivot at the Grow entrance the board reported six Half frames, six Third, eight Half and four Native. The last two Half frames are the pause before refinement.

## Matched COM19 comparison

All rows below used **a46d331**, seed 1, Hybrid, landscape, automatic materials, Auto lighting with mask 63 and the 23,040-pixel DMA allocation. The route runs in a temporary App, advances six ticks per frame and measures 12 walking frames followed by 12 turning frames. FPS is the reciprocal of mean draw time including the final panel transfer wait. These are scripted measurements with no intervening polls. They do not measure the panel optically or establish physical touch latency.

| Garden settings | Walk FPS | Turn FPS | Worst frame, ms | Next strips staged, frames |
| --- | ---: | ---: | ---: | ---: |
| Native · mode 12 | 5.63 | 5.43 | 188.87 | 0/24 |
| Native · mode 14 | 6.67 | 5.96 | 172.92 | 8/24 |
| Native · mode 15 | **6.93** | **6.57** | **155.24** | **24/24** |
| Half → Third · 14 | 13.21 | 17.26 | 77.78 | 0/24 |
| Half → Third · 15 | **14.20** | **17.71** | **70.98** | **24/24** |
| Native · 15, forced 2,560 pixels | 6.66 | 6.41 | 161.10 | 24/24 |
| Half → Third · 15, forced 2,560 pixels | 11.96 | 14.67 | 85.10 | 24/24 |

Native now carries the four overlapping rows and stages 16 fresh rows in landscape. Compact masks index the polygons for each strip. The tint table preserves the original RGB565 arithmetic. A heap allocation for the next strip sometimes failed as visible foliage peaked. Mode 15 reserves the last 5,120 words of the large panel allocation for depth. Each landscape garden transfer stays within the first 17,920 words and the current largest band uses 15,360. Portrait and small-buffer paths retain separate scratch with a serial fallback.

| Native walk, ms/frame | Mode 12 | Mode 15 |
| --- | ---: | ---: |
| Setup and exposed synchronization | 9.77 | 10.08 |
| Visible hull | 41.61 | 20.81 |
| Shading | 33.27 | 28.99 |
| Fittings | 29.73 | 23.83 |
| Lighting and FX | 41.98 | 36.29 |
| Lines and bloom | 13.33 | 17.13 |
| Submission and drain | 7.45 | 6.65 |

The peak service gap on the Native walk fell from 8.69 to 6.83 ms. COM19 finished with 51,416 bytes minimum free heap, 9,484 bytes of main stack margin and 3,660 on the worker. The next large costs are surface shading and light evaluation. **15 FPS in landscape Grow Ladder remains open.**

## Independent boards

The USB mapping changed since [the earlier sessions](hardware.md). Each image was identified by chip, boot chain, selector, active slot and application digest. Each update wrote only app0 at 0x10000. Digests covered the app, padding and remaining flash, and the startup revision and checkpoint were checked. Private recovery images stay off GitHub.

| Port | Parallel comparison | Walk / fast turn | Portrait | Hatch arrival |
| --- | --- | ---: | ---: | ---: |
| COM14 | [4293dfd](https://github.com/techrote/roof-atlas/commit/4293dfda5856716b0fef6ad9e99332547910694e), mode 8 | 13.46 / 16.31 | 14.54 / 17.57 | 13.50 |
| COM19 | [cf6426b](https://github.com/techrote/roof-atlas/commit/cf6426b73d91fbf7509395eb0ce403bc760ba889), mode 10 | 13.93 / 16.54 | 15.07 / 17.70 | 13.80 |
| COM9 | [9e9d254](../../evaluation/9e9d254/), mode 12 | 13.99 / 17.54 | 14.99 / 18.24 | 13.79 |

These lanes ran together with the same poses and lighting. The hatch rate covers the second 12 frames, including the first rebuild. The following controls separate changes on a single board.

- COM14 mode 7 → 8 improved from 13.01 to 13.48 FPS walking. The first attempt to split the machinery list across cores displaced depth staging and regressed to 12.86. COM19's revised allocation reused the same polygon pages and recovered 24/24 staged frames. Mode 9 and 10 both walked at 13.93 on COM19. Paired texels and direct output alone gave no measurable garden walk gain.
- On COM9 the same four Breach layers at mask 15 went from 12.44 / 14.61 FPS on [32d9f9b](../../evaluation/32d9f9b/) to 14.47 / 18.20. With all six layers, mode 10 → 11 → 12 gave 13.79 → 13.87 → 13.99 walking and 16.74 → 16.94 → 17.54 turning. The changes reuse one conservative clipping plane across nearby fittings and send more even bands. The arch, viaduct and gantry walks measured 17.48, 18.99 and 17.69 FPS.
- COM19 ran the exact [009.1 Hybrid](https://github.com/techrote/roof-atlas/releases/tag/roof-atlas-cyd-009.1) first. Its arch, viaduct and gantry walks were 12.56, 14.27 and 13.88 FPS. The same board on cf6426b reached 16.93, 18.41 and 17.31. [bbd3033](https://github.com/techrote/roof-atlas/commit/bbd30337d50bc8a492a3473e71a1a7f83e017432) isolated the Native scratch shortage before the final fix.

Across 1,752 recorded scripted frames there were zero contacts, dropped simulation steps, input losses or geometry overflows. The checkpoints, including COM14 irrigation, survived. This is an application update test. No clean install, physical rollback or Stone/Neon hardware run is claimed. Both 792-frame RGB565 comparisons matched the reference, all 31 gallery renders matched, and all profiles passed packaging and 18 rejection checks each.

## Repeat a focused check

At 115200 baud send one line at a time and wait for the final JSON. The original commands keep the historical tier schedule. The optional last word selects a fixed tier or live Auto. The rates probe pivots in place. In the returned `tiers` string, 1 means Native, 2 Half and 3 Third. The three face subtotals are inside the face pass. The first-strip and DMA diagnostics overlap the main timings.

```
motion 11 12 native
motion 11 15 native
motion 11 15
motion 11 15 half
motion 11 15 rates
motion 1 15 auto
```

[Earlier Flowering walk and controls](flowering.md) · [Browser evaluator](../../evaluation/dade72e/Salt-Choir-010-web.zip)
