# Grow Ladder · longer plant draw distance

[**Sampling Room ZIP**](../../evaluation/367fa9b/Sampling-Room-367fa9b.zip) · [**Hybrid ZIP**](../../evaluation/367fa9b/roof-atlas-cyd-010-dev-hybrid.zip) · [All profiles](../../evaluation/README.md) · [SHA-256](../../evaluation/367fa9b/SHA256SUMS.txt) · [Install and recover](../CYD-010.md) · [Source](https://github.com/techrote/roof-atlas/tree/367fa9babe73ba410f080cf555a73631fbdb4c66)

**Try Weave in Auto.** From the Grow Ladder entrance, walk towards the falls, back away, then turn towards the left bank. Hold to open the menu. Hold the resolution tile on the right of row two for just over half a second and release to change the Half method. Tap to change resolution. Keep the lower-right FX control on Auto. The board starts in Nearest after a reset.

For a side-by-side comparison, extract the Sampling Room ZIP and open **Sampling-Room.html**. Try Weave against Staggered, then select Canopy and wipe across the vines. The images are synchronized host renders at 10 simulation frames per second. Each caption gives the measured COM19 FPS for that section and the time taken to draw the selected frame.

## What changes as you approach

The [earlier build](sampling.md) kept the same plant groups through resolution changes. During physical play the remaining pops were obvious even with that change. Some whole clusters still appeared at a fixed distance. At closer range the generator could replace a three-link vine with six differently spaced links, or change the angles of every blade in a fan.

The handheld now draws the main canopy and terrace silhouettes up to five world units farther away. Vines keep their six attachment sites, rosettes keep their radial axes and individual leaves, flower bells and secondary stems join at different distances. Water and machinery retain their separate distance rules.

![Original and extended draw distance at five thresholds including a remaining pop](sampling/distance.png)

### Distance changes alone

The [host test](../../tools/growth/measure.py) drove forward at 100 ms intervals from the entrance and the two reported board positions, using pitch +0.12. Each frame was rendered twice at the same current camera and tick. The second render used the previous eye position only for the distance checks in `Trim::near` and `visible`. The counts cover changed RGB565 pixels in the top 320 × 210. Each total sums 119 transitions. The comparison isolates changes from these cutoffs and excludes the ordinary motion of the camera.

| Resolution | Original total | Extended total | Reduction | Worst single step before → after |
| --- | ---: | ---: | ---: | ---: |
| Half | 103,496 | 65,828 | 36.4% | 5,944 → 2,212 |
| Native | 92,540 | 53,064 | 42.7% | 5,744 → 1,793 |

The large ivy transition at the spillway fell from 5,944 to 572 pixels in Half. Smaller changes became more frequent. In each tier, 61 steps increased, 49 decreased and nine tied. The last picture shows the largest Half increase, from 420 to 1,688 pixels at step 45. The totals and worst step improved on each of the three approaches. [Per-frame counts](sampling/distance.csv)

## COM19 · same board, both versions

The older column uses COM19 from the [two-board comparison](sampling-timings.json). The new column uses [the longer-range application](growth-timings.json). Each used seed 1, Hybrid, automatic materials, landscape, Auto FX with mask 63, face mode 15, the 23,040-pixel allocation and identical command order for the six methods. One stationary frame warmed each route. The entrance test measures 12 walking and 12 turning frames. The irrigated canopy pan uses 24. FPS includes the display transfer wait. Neither run polled status during motion.

| Method | Walk FPS, f687652 | Walk FPS, 367fa9b | Change | Turn FPS, 367fa9b | Pan FPS, 367fa9b |
| --- | ---: | ---: | ---: | ---: | ---: |
| Nearest Half | 13.75 | 13.02 | −5.3% | 13.46 | 13.25 |
| **Weave** | **13.31** | **12.59** | **−5.4%** | **12.99** | **12.96** |
| Edge | 13.05 | 12.44 | −4.7% | 12.71 | 12.68 |
| Staggered | 11.30 | 10.84 | −4.0% | 10.92 | 11.02 |
| Temporal | 4.47 | 7.03 | +57.2% | 7.10 | 7.35 |
| Native | 6.81 | 6.57 | −3.5% | 6.35 | 6.52 |

These are fixed tiers. **Auto with Nearest** measured **13.02 FPS walking and 16.61 in a rapid turn**. The rate sweep kept Half for gentle steering and reached Native at rest. The 15 FPS walking goal remains open. The next useful gain would be reducing the cost of projecting the far foliage while keeping its silhouettes.

### Two memory limits

- Native canopy frame 16 fell from **411.15 to 156.27 ms**. A projected polygon now occupies 38 bytes instead of 44. Clipped vertices share their exact near-plane depth, and row bounds fit in nine bits. The new run cached up to 1,186 polygons on the pan without replaying geometry.
- The earlier scripted Temporal tests used the requested method throughout, though a later live session reported 83 fallback events on COM19. The new Temporal path reserves the final 19,200 RGB565 words of the large display allocation for history. The first 3,840 remain available for transfer. Depth staging cannot use the same region simultaneously. The separate forced 2,560-pixel path keeps paged history and measured **8.07 / 8.09 FPS** on the walk and turn. It is still faster for Temporal than the normal buffer. The new live Half probe also reported Temporal active with zero fallbacks.

All 384 timed frames finished with matching route endpoints and no geometry replays, sampling fallbacks, reported dropped steps, input drops, collisions or overflows. The lowest sampled free heap was 57,520 bytes. The timings cover scripted motion. They are separate from physical touch impressions and optical panel cadence.

### Scope and reproduction

COM19 received the verified **Hybrid application only** at app0, 0x10000, with a private 4 MiB recovery image. The app, sector padding and untouched flash ranges matched. The board reopened the same checkpoint and save sequence. The measurements made no save writes. COM9 retained f687652. Stone, Neon and full images passed package checks only. There was no clean install or physical rollback trial. Earlier releases and the playable browser build remain unchanged.

[Repeat the board fixtures](sampling.md#repeat-the-checks). For the host proof use C++17, CMake, Python 3.10+ and Pillow 10.1+ in a checkout containing the recorded revision. Run from the repository root.

```
python tools/growth/measure.py --compiler clang++
python tools/growth/sheet.py
cmake -S tools/sampling/canopy -B build/room -DCMAKE_BUILD_TYPE=Release
cmake --build build/room --config Release --target room
```

The sheet and counts are in `build/growth-check`. The viewer is next to the canopy executable. The generator checks the renderer against the timing revision before labelling the comparison.
