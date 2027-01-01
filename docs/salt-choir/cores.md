# Grow Ladder · sharing Native work between cores

[Hybrid](../../evaluation/52c9e65/roof-atlas-cyd-010-dev-hybrid.zip) · [All profiles](../../evaluation/README.md) · [Checksums](../../evaluation/52c9e65/SHA256SUMS.txt) · [Install and recover](../CYD-010.md) · [Source](https://github.com/techrote/roof-atlas/tree/52c9e65003904787d0eee523449861f07815a6b3) · [CI](https://github.com/techrote/roof-atlas/actions/runs/53163910460) · [Raw measurements](cores.json)

**Half Weave remains the default.** Over five trips through the entrance Native gained 6.6% and needs another 27.96 ms per frame on average to reach 15 FPS. Facing the freight hatch it meets budget. Both modes draw the same foliage, Oxide surfaces and lighting as [154eefe](native.md).

[Download the frame viewer](../../evaluation/52c9e65/Cores-52c9e65.zip) and open **Cores.html**. The walk, canopy and hatch play in sync at 10 FPS using host renders. Select an individual frame to inspect its measured SPI interval. The grey bars show the in-build m2047 control, which shares the new memory layout. The tables below compare the actual firmware revisions.

## Five uninterrupted trips

| 240 frames per board | [154eefe](native.json) FPS | [46a44d5](cores-trial.json) FPS | 52c9e65 FPS | p95 / worst ms | Within 66.67 ms | Min free heap |
|---|---:|---:|---:|---:|---:|---:|
| COM14 Native | 9.91 | 10.44 | **10.57** | 98.05 / 100.18 | 0/240 | 43,184 B |
| COM15 Half Weave | 17.13 | 16.95 | **17.52** | 59.23 / 60.10 | 240/240 | 49,168 B |

Each pair ran in parallel on COM14 and COM15 with one priming frame per series. The 48-frame trip includes forward motion, turning and reversing. The camera returned to the same position after 1,440 ticks without serial polling or pausing. Elapsed time includes the final SPI drain. Percentiles use nearest rank on consecutive observed transfer completions, starting at the prime. Touch poll gaps peaked at 6.51 and 7.11 ms respectively. These are short scripted measurements. Optical cadence, manual input latency and longer endurance remain unmeasured.

## Short comparisons

| 24 frames | 154eefe FPS | 52c9e65 FPS | Worst ms | Within budget |
|---|---:|---:|---:|---:|
| COM14 Native / walk and turn | 9.99 | **10.62** | 98.97 | 0/24 |
| COM15 Native / irrigated canopy | 9.96 | **10.53** | 97.15 | 0/24 |
| COM14 Native / freight hatch | 20.50 | **22.75** | 52.18 | 24/24 |
| COM15 Half Weave / walk and turn | 17.28 | **17.60** | 60.81 | 24/24 |
| COM15 Half Weave / irrigated canopy | 17.33 | **17.71** | 58.95 | 24/24 |
| COM15 Half Weave / freight hatch | 26.41 | **26.16** | 40.62 | 24/24 |

The opposite boards returned 10.61 FPS Native and 17.65 FPS Half Weave on the walk. Forced 2,560-pixel strip DMA measured 8.77 FPS Native and 12.55 FPS Half Weave. Both returned to 23,040-pixel band DMA. Settings were Hybrid, 320 × 240 landscape, seed 1, Auto materials, Thicket, Auto FX mask 63, face mode 15, tuning 239 and performance mask 63. Each sample advances 100 ms of simulation so the same frames can be compared.

## What changed

- **Strip exchange.** The worker fills the next strip's depth and colour buffers while the display core finishes the current strip. After joining, the renderer swaps the working pointers. Four rows of pre-bloom colours go straight into the next prefix. The HUD writes to the finished rows. This avoids 284,160 bytes of depth and face ID copies on a complete eligible frame, and cuts the extra copies for guard rows and the HUD. Small DMA, memory pressure and a busy line buffer retain the copy path.
- **Visibility.** The ESP32 walks long interior and outlined spans using local pointers, keeping the depth step and face ID in registers. Exact depth ties, draw order and edge tests stay unchanged.
- **Lighting.** Each band remembers which core finished first. The renderer can hand zero to three pairs of shaded rows to the display core for lighting, freeing the worker to start visibility sooner. The split changes by one pair at a time and resets on restart. Both cores share the directions for 320 columns. At depth breaks the renderer selects the specific ray for each displaced sample.
- **Half Weave.** The [first trial](https://github.com/techrote/roof-atlas/tree/46a44d5b11f338523ef0ac274914591fe2afd757) lost 0.19 FPS on the continuous walk. Its compacted light queue also slowed Native on both boards, so the final version keeps edges within their original blocks. Half Weave uses long depth spans and packs its 34-row transfer and six-row prefix into the first 40 panel rows. The next 16 hold the plant atlas and the last 16 hold depth. A layout change drains the old transfer before repopulating scratch. No extra framebuffer is allocated.

## Where the time went

| Native walk in ms per frame | 154eefe | 52c9e65 |
|---|---:|---:|
| Visibility including waiting for the next strip | 17.47 | 9.48 |
| Surface shading | 14.32 | 14.43 |
| Fittings | 14.90 | 15.67 |
| Lighting | 28.68 | 30.43 |
| Total including all other work | **100.88** | **94.63** |

The worker spent 30.47 ms per frame preparing visibility on the next strips. Only 2.61 ms of that was spent waiting after the display core submitted its rows. The display core took 21 lighting pairs per frame on average, up from a fixed 14. Moving work onto that core raises the time charged to lighting. The stage times overlap and cannot be added to the worker totals.

- In the first trial on COM14, turning on just the strip exchange (m2047 to m4095) cut the measured copy time from 0.78 ms to zero and raised Native from 9.85 to 9.99 FPS. Long depth spans (m8191) then brought it to 10.21 FPS. The worker wait fell from 8.80 to 7.34 ms.
- On COM14’s 24-frame Native walk, enabling the adaptive split alone reduced the wait from 8.81 to 2.51 ms and lifted throughput from 10.19 to 10.62 FPS. On COM15’s canopy pan the wait fell from 10.30 to 3.23 ms. Disabling just the new lighting path on COM14 increased lighting from 31.14 to 32.23 ms per frame.
- On COM15’s short Half Weave walk, switching on just the plant cache raised throughput from 17.14 to 17.60 FPS with the other changes enabled. The short hatch pan was 0.25 FPS slower than 154eefe, about 0.37 ms per frame. The small-buffer walk was down 0.01 FPS. Neither short check establishes an improvement there.

**Next target** · Even eliminating the remaining wait would leave a 92 ms frame. Test rejecting inactive lights by row before computing their falloff, then reuse UV and mip calculations on spans with changing depth. Keep the hatch and small-buffer cases in the comparison.

## Checks

- All 1,032 timed frames on 52c9e65 ran with no reported overflows, simulation or input drops, contacts, sampling fallbacks or geometry replays. Separate pre-transfer RGB565 hashes matched for 240 frames. The walk and irrigated pan use [earlier signatures](dispatch-com14.json), including both small-buffer walk checks. The Native hatch uses m2047 as a control. The Half Weave hatch has host pixel coverage.
- 1,248 host frames matched 154eefe byte for byte, including stationary views and pitched turns. The two 792-frame garden suites, normal and sanitizer builds, buffer guard checks, all four lighting splits and package rejection checks passed.
- Verified both chips, boot files, selectors and previous applications before each app0 write at `0x10000`. Both boards matched the Hybrid application, sector padding and unchanged surrounding flash. Both passed the projection self-test, rotation and sampling changes. COM15 also switched between Native, Half Temporal and Half Weave. The original checkpoints and save write counters stayed intact. No new backups, full-image installation or rollback trials. Stone and Neon have package checks only.

## Reproduction

From outside the city at defaults, send `motion 11 15 stride1` for Native and `motion 11 15 stride` for Half Weave. Use `motion 11 15 m2047 native` and `motion 11 15 m32767 native` for the short walk. Substitute `weave`, change 11 to 13 for canopy or 15 for the hatch, and use k instead of m for a separate signature pass. `dma small` and `dma auto` select the display buffer.

The [earlier mask](native.md) now uses bit 1024 for the appropriate table cache at either resolution. The new bits select strip exchange (2048), long spans (4096), edge directions (8192) and adaptive handoff (16384). `flow 32767` restores the default. Each part's `schedule` array reports copy time, worker hull duration, final join wait, late worker rows and early hull completion in microseconds, then the number of lighting pairs handed back. These overlap the phase totals. Rebuild the viewer with Pillow and CMake from the matching branch.

```sh
cmake -S tools/sampling/canopy -B build/cores
cmake --build build/cores --config Release --target cores
```
