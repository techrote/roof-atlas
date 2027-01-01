# Grow Ladder · Thicket on COM15

[Newer COM14 firmware and timings](thicket-com14.md) · [**Offline comparison**](../../evaluation/34d49d5/Thicket-34d49d5.zip) · [Hybrid](../../evaluation/34d49d5/roof-atlas-cyd-010-dev-hybrid.zip) · [Other profiles](../../evaluation/README.md) · [Checksums](../../evaluation/34d49d5/SHA256SUMS.txt) · [Install and recover](../CYD-010.md) · [Source](https://github.com/techrote/roof-atlas/tree/34d49d5c95a774a7769216ee0cc3254e53a3f812)

**Thicket increases visible leaf cutout coverage from 6% to 30% on the Native walk.** It runs slightly faster than Sprig on COM15. For walking, fixed Half with Weave is still the better choice. It reached 13.78 FPS through the garden and 20.78 facing the freight hatch.

Open **Thicket.html** from the ZIP. Play the walk, then select Canopy and try the wipe across the pipe mouth and the broken overhead feed. Select Freight hatch for the reverse view. The viewer runs synchronized host renders at 10 FPS. Captions show the COM15 speed for that section, the individual frame time and counts from the host renderer.

![Sprig and Thicket at the same Grow Ladder entrance on Native, with rendered foliage, geometry counts and COM15 timings](sampling/thicket.png)

On the CYD, **hold Motion** in the Grow Ladder menu to cycle Full, Broad, Sprig and Thicket. A tap still toggles animation. Tap the resolution tile to change resolution or hold it to change the Half filter. The experimental firmware starts on fixed Half, Weave and Thicket. Restarting resets these selections. Collision, the expedition checkpoint and Salt Choir progress are independent of the comparison.

## What changed

Trunks, branches, larger projecting leaves and navigable structures retain depth. Six extra leaf and flower designs form layered crowns, climbing ivy and hanging growth. Each cutout pivots around two projected points on a stem. Depth changes along that stem. Transparent gaps leave the underlying scene alone. Look across the steel ribs to see the layers separate as the camera turns. Close leaves can still look flat from the side.

The ten 16 × 24 designs expand to a shared RGB565 table at compile time. The renderer mirrors the sample coordinates for left and right variants. Thicket also culls hidden pipe faces, coarsens some damaged steelwork and reduces distant turbine detail. This comparison measures the whole preset. The [earlier presets](foliage.md) remain selectable.

| Host view, 24 frames | Detail polygons | Triangle equivalents | Projected cutouts | Cutout coverage |
|---|---:|---:|---:|---:|
| Native walk and turn | 745 → 382 | 1,159 → 662 | 73 → 156 | 6.0% → 30.2% |
| Native canopy | 853 → 454 | 1,342 → 789 | 73 → 157 | 5.1% → 34.1% |
| Half walk and turn | 720 → 374 | 1,120 → 647 | 73 → 156 | 6.0% → 30.0% |
| Half canopy | 823 → 443 | 1,297 → 769 | 73 → 158 | 5.0% → 33.9% |

Each pair shows Sprig → Thicket. Counts are means for projected fittings, including foliage and steelwork. Hull surfaces and wire lines are separate. A polygon with N vertices counts as N−2 triangle equivalents. Cutouts draw directly as textured strips. Coverage counts the share of all sampled pixels where a cutout wins the depth test before lighting, edges and HUD. It excludes mesh leaves. The [per-frame counts](sampling/thicket.csv) include all 288 matching host renders.

## COM15 motion

| Resolution and preset | Walk FPS | Turn FPS | Canopy FPS | Hatch FPS | Slowest garden frame |
|---|---:|---:|---:|---:|---:|
| Native · Sprig | 6.72 | 6.60 | 6.61 | 10.35 | 158.2 ms |
| Native · Thicket | 6.81 | 6.65 | 6.73 | 10.45 | 155.4 ms |
| Half Weave · Sprig | 12.94 | 13.52 | 13.33 | 20.40 | 79.7 ms |
| Half Weave · Thicket | 13.52 | 14.05 | 13.86 | 20.78 | 75.4 ms |

[Timed runs](thicket-timings.json) · Hybrid application `34d49d5`, seed 1, 320 × 240 landscape, Auto pack and FX, mask 63, mode 15. Both presets ran in the same application on the same board with the 23,040-pixel band buffer. Each run used a temporary player, one untimed priming frame and 24 fixed 100 ms simulation advances without polling. The table splits the first sequence into 12 forward and 12 turning frames. Both pans cover 24 frames. The hatch pan changes the initial yaw by 180° at the same position, irrigation state, pitch and turn rate. This changes the surrounding architecture too. It cannot isolate a pure foliage cost.

FPS is frames divided by total render time. The combined walk and turn improved from 6.66 to 6.73 FPS on Native and 13.22 to 13.78 on Half. These are short comparisons. The small Native difference may be within run variation. Neither resolution sustained 15 FPS facing the canopy.

### Where Native spends the time

On the combined Native walk the setup stage fell from 10.45 to 9.28 ms per frame. Within the face pass, shading fell from 30.77 to 28.33 ms, visibility rose from 21.33 to 24.99 ms and fittings rose from 25.57 to 27.91 ms. The entire face pass rose from **77.67 to 81.23 ms**. Lower line, glow and setup costs kept total time slightly down. On Half the face pass stayed close to 31 ms. The next useful test is to skip transparent margins of each leaf row and reject hidden runs before sampling. Check depth, mirroring and motion against the current pixels.

The forced 2,560-pixel strip buffer ran the Thicket walk and turn at 6.58 FPS Native and 11.31 FPS Half. All 336 measured frames completed with zero reported step or input drops, overflows, contacts, sampling fallbacks or geometry replays. The lowest sampled free heap was 65,684 bytes. Automatic DMA resumed on the band buffer in Grow Ladder.

### Scope and reproduction

Only COM15 received the Hybrid application at `0x10000`. The previous application and boot layout matched the expected package. The write, sector tail and unchanged flash ranges were verified by digest. The board reported the exact new revision, unchanged checkpoint, save sequence and Salt Choir save status, and zero save writes. No new backup was taken. The motion tests were scripted. Physical touch quality, sustained play, clean full-image installation and rollback remain untested for this revision. Stone, Neon and all full images received package checks only. Full writes erase saves.

All seven host tests passed with and without AddressSanitizer. Two 792-frame comparisons passed, covering the original Breach view and the current foliage with and without the worker. [Source CI](https://github.com/techrote/roof-atlas/actions/runs/53135310039) passed on host, browser and all three board profiles.

With the player outside the city, select `flora 2` or `flora 3` and run `motion 11 15 native`, `motion 13 15 native` and `motion 15 15 native`. Replace `native` with `weave` for fixed Half. Use Python with Pillow and CMake to regenerate the offline viewer beside the canopy executable from this evaluation commit.

```sh
cmake -S tools/sampling/canopy -B build/thicket
cmake --build build/thicket --config Release --target thicket
```
