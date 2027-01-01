# Blackwater Deep

[**Newer CYD build and measurements**](lighting-strips.md) · 4e88c36 cleared the slow frames in three Native walks. The browser build, gallery and original e3bf075 timings follow below.

[Download the browser walk](https://github.com/techrote/roof-atlas/raw/refs/heads/feature/salt-choir-010/evaluation/e3bf075/Salt-Choir-010-web.zip) · [24-second film](blackwater/tour.mp4) · [Experimental CYD builds](../../evaluation/README.md) · [Measurements](blackwater/timings.json) · [Source](https://github.com/techrote/roof-atlas/tree/e3bf07525427bd1869befd472dab97e4f8594775) · [CI](https://github.com/techrote/roof-atlas/actions/runs/53170091405)

Follow the lamps down to the flooded railway. The trail tightens to a timber crossing above the water, climbs through a high stand of ferns and crosses a second rift under red stone. At the far end, the brass ring marks the way back. All eight reaches share one continuous passage with 480 metres along the survey axis. You can turn and retrace every bend.

**Browser** · Extract the ZIP, open **index.html** and choose **Enter Blackwater Deep**. Append `#blackwater` to open directly. Choose **Guided walk** for the full route with a live survey. Drag or use movement keys to take over. At the last lamp, tap or press Space to return. **Leave Blackwater Deep** works anywhere.

**CYD** · Touch and hold to open the menu and hold **Map** to enter. Tap the resolution tile to switch to Native. At Half, hold the tile to cycle Nearest, Edge, Weave, Contour and Current. Choose **Leave City** to go back. Half Weave remains the startup setting.

Recovery during the walk uses the current reach. The cave holds the original expedition in place. Leaving restores it and a fresh visit starts at Root Mouth.

## Along the survey

| Root Mouth · 10 m | Moth Chamber · 67 m |
|---|---|
| ![Cliff and lamp beside the first bend](blackwater/root-mouth.png) | ![Amber pods above water channels](blackwater/moth-chamber.png) |
| **Siphon Bend · 149 m** | **Drowned Rail · 197 m** |
| ![Wet arch beyond the flowering bank](blackwater/siphon-bend.png) | ![The old railway crossing on timber](blackwater/drowned-rail.png) |
| **Fern Cathedral · 247 m** | **Cinder Rift · 328 m** |
| ![Trunks and vines in the high chamber](blackwater/fern-cathedral.png) | ![Iron hoops over the red gorge](blackwater/cinder-rift.png) |
| **Blue Organ · 395 m** | **Last Light · 476 m** |
| ![Blue spires and water along the wall](blackwater/blue-organ.png) | ![A brass ring around the final lamp](blackwater/last-light.png) |

These are Native 320 × 240 Hybrid host renders. The film cuts between eight three-second sections at 10 simulation samples per second. Panel timing comes from the board runs below.

## What fits on a CYD

The [survey](../../include/blackwater.h) uses 160 three-metre sections for the floor, elevation, banks and collision. The [renderer](../../src/blackwater.inc) builds angular vaults, ribs, bridges, rails and mineral spires in 3D. The water drops up to nine metres below the track. Eight [cutout designs](../../include/cave_garden.h) give the plants their layered crowns, roots and hanging silhouettes. Depth tests keep them behind stone and railings.

The bends limit how far the renderer can see through successive openings. It indexes triangles by strip and rejects spans already hidden by nearer rock. Both cores share a small band of rows, reusing the city workspace. Perspective correction runs every 16 samples with depth and texture lookup at every Native pixel. The bridge benefits most from skipping hidden work. Its raster pass fell from 99.7 to 37.3 ms per frame.

## Moving tests on Hybrid

Each row compares two runs on the **same board**. The cave starts with [46985ed](https://github.com/techrote/roof-atlas/commit/46985ed9c5122af8162c5b413c2759d0ec1e0fa0), the first playable prototype. The new build also fixes clipped triangles above the view, so the two cave builds differ visually. Grow Ladder starts with the [previous published kits](cores.md).

| 240 continuous frames | Before FPS | e3bf075 FPS | p95 / worst ms | Within 66.67 ms | Min free heap |
|---|---:|---:|---:|---:|---:|
| COM14 Native · Root Mouth to Moth Chamber | 10.95 | **18.34** | 63.97 / 71.30 | 232/240 | 72,680 B |
| COM15 Native · Drowned Rail crossing | 8.34 | **17.90** | 67.35 / 78.47 | 226/240 | 72,824 B |
| COM14 Native · Grow Ladder | 10.57 | **10.78** | 96.96 / 98.03 | 0/240 | 33,928 B |
| COM15 Half Weave · Grow Ladder | 17.52 | **17.85** | 58.65 / 58.87 | 240/240 | 39,912 B |

The two cave walks covered survey metres 2.5–69.5 and 177–244.6 respectively. All ten consecutive 48-frame groups averaged above 15 FPS. **22 of 480 individual frames missed budget**. A separate 24-frame Blue Organ sample reached 16.65 FPS with 19 frames inside budget. The remaining reaches have host coverage.

Grow Ladder uses tighter bounds for light spray, shared calculations for lower edges and cheaper Oxide texture coordinates on equal-depth spans. The short freight hatch check changed from 22.75 to 22.73 FPS Native and 26.16 to 26.14 FPS Half Weave. Dense Native still spends about 38 ms on faces and 30 ms on lighting per frame. This remains the slower walk.

### Sampling at fixed quality

| Moving start · 24 frames per mode | Native | Half Weave | Half Contour | Half Current |
|---|---:|---:|---:|---:|
| Root Mouth · COM14 | 19.47 | 21.38 | 20.21 | 17.70 |
| Grow Ladder · COM15 | — | 17.86 | 14.77 | 13.27 |

The filters are unchanged. All four modes met budget on every Root Mouth frame. With forced 2,560-pixel DMA, Native at Root Mouth averaged 16.14 FPS on COM14 and 16.16 on COM15. The separate 24-frame RGB565 signatures matched across both boards and both buffer sizes. Both returned to 23,040-pixel DMA.

### Reproduction and limits

- Both boards ran in parallel with independent capture, one prime frame, Hybrid landscape 320 × 240, seed 1, Auto materials, Auto FX mask 63, Thicket, face mode 15 and pipeline 32767. Each sample advances six simulation ticks. No status polling during runs. FPS uses wall time including the final SPI drain. Percentiles use nearest rank on observed transfer intervals.
- From the expedition send `motion 17 15 stride1` or `motion 19 15 stride1` for the cave walks. For the short tests send `motion 17 15 m32767 native` and substitute `weave`, `contour` or `current`. Use 21 for Blue Organ, 11 for Grow Ladder, 13 for canopy and 15 for freight. Replace m with k for separate hashes. `dma small` and `dma auto` select buffers. In the [data](blackwater/timings.json), route numbers are the command number divided by two and rounded down. `stride1` means Native, `stride` means Half Weave.
- The [host test](../../tests/blackwater_test.cpp) with `--full` drew all 1,725 steps with no overflow, peaking at 522 triangles and 69 cutouts. Its RGB565 signature `b6ff218a` matches the prototype with just the clipping correction. It checked the expedition save byte for byte and restored the original position. Both 792-frame garden comparisons passed. The Grow Ladder board signatures matched [52c9e65](cores.json).
- The two Hybrid application writes per board used the verified active app0 slot at `0x10000`. Identity, layout, selector, readback and surrounding flash were checked. Checkpoints and save counters stayed intact. The probes reported no drops, overflows, unexpected fallbacks or replays. These were scripted walks. No manual touch qualification, optical timing, clean full installation or rollback trial. Stone and Neon received package checks only. [Installation and recovery](../CYD-010.md) · [SHA-256](../../evaluation/e3bf075/SHA256SUMS.txt).
