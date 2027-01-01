# Grow Ladder on two CYDs · continuous walking

[Hybrid firmware](../../evaluation/540ad58/roof-atlas-cyd-010-dev-hybrid.zip) · [Other profiles](../../evaluation/README.md) · [SHA-256](../../evaluation/540ad58/SHA256SUMS.txt) · [Install and recover](../CYD-010.md) · [Source](https://github.com/techrote/roof-atlas/tree/540ad588bd7c640c4edd13a6a00e508c39ee42f4) · [Board measurements](cadence.json) · [CI](https://github.com/techrote/roof-atlas/actions/runs/53153845933)

**Keep fixed Half with Weave for walking.** In five continuous trips past the garden entrance every one of 240 frames met the 66.67 ms target. Native is close to 14 FPS facing the freight hatch but still runs below 9 FPS among the plants. Tap the resolution tile to compare. Both modes keep Thicket foliage, draw distance, the Oxide finish and Auto FX.

[Download the offline viewer](../../evaluation/540ad58/Cadence-540ad58.zip) and open **Cadence.html** after extraction. Compare the walk, irrigated canopy and freight hatch side by side or drag the wipe. Each bar selects one frame. The pictures are synchronized host renders at 10 FPS. The bars show measured board completion intervals with the control in grey. Sequence rates include the final drain.

## Five uninterrupted out-and-back trips

| 240 frames per board | Wall time | FPS | Slowest trip FPS | p95 ms | Worst ms | Within budget | Free heap minimum |
|---|---:|---:|---:|---:|---:|---:|---:|
| COM14 · Half Weave | 14.25 s | **16.85** | 16.80 | 61.81 | 62.02 | **240/240** | 61,184 B |
| COM15 · Native | 28.38 s | **8.46** | 8.44 | 122.99 | 124.12 | 0/240 | 55,496 B |

The two applications ran concurrently. Each 48-frame trip drives forward, decelerates, turns left and back, then reverses to the entrance. There is one priming frame for the entire series. There are no camera resets, serial polls or capture pauses. Both lanes completed 1,440 simulation ticks, returning to the same reported pose. All 480 frames used their requested mode and prefetched the next strip. The longest observed gaps between touch polls were 7.14 and 7.26 ms respectively.

These are short, scripted tests. The engine advances a fixed 100 ms per frame so both boards see the same motion. FPS uses elapsed time from return of the prime submission through the final SPI drain, including simulation and loop housekeeping. Budget counts and nearest-rank p95 use the intervals between observed transfer completions. Software can observe completion slightly late. This test does not measure optical cadence, physical touch response or long-term endurance.

## Matched 24-frame views

| View | Control m0 FPS | Default m63 FPS | Slowest ms | Frames within budget |
|---|---:|---:|---:|---:|
| COM14 Half Weave · walk and turn | 15.39 | **17.00** | 62.82 | 24/24 |
| COM14 Half Weave · canopy | 15.45 | **16.88** | 61.99 | 24/24 |
| COM14 Half Weave · freight hatch | 21.59 | **26.46** | 39.95 | 24/24 |
| COM15 Native · walk and turn | 8.20 | **8.50** | 124.05 | 0/24 |
| COM15 Native · canopy | 8.16 | **8.40** | 123.14 | 0/24 |
| COM15 Native · freight hatch | 13.29 | **13.96** | 77.85 | 2/24 |

The crossover on the same walk gave **16.98 FPS** for Half Weave on COM15 and **8.51 FPS** for Native on COM14. Both boards ran the same Hybrid application, landscape 320 × 240, seed 1, Auto materials, Thicket, Auto FX mask 63, face mode 15 and 23,040-pixel band DMA. Forced 2,560-pixel strip DMA retained the same output on the walk at 12.38 FPS Half and 7.78 Native. Both returned to automatic band DMA.

The [earlier COM14 build](dispatch.md) reported 15.01 FPS Half and 7.94 Native on the walk. Those numbers cover rendering and drain only. The new wall clock also charges inter-frame work. Use m0 and m63 for a controlled comparison inside this firmware. Both include the new projection, cache and material code. CPU-only `render_us` can end before the last transfer finishes.

## Which changes helped

- [Transfer trial](cadence-transfer.json) · [8f64e98](https://github.com/techrote/roof-atlas/tree/8f64e9851fa36b5a1834238c1a2511ce55123d4b). Start the next frame while the LCD finishes the preceding one, keeping projection scratch separate from the active DMA range. Splitting the final Weave strip allows earlier staging. COM14 went from 13.87 FPS at m0 to 15.17 at m15, with 11 of 24 intervals under budget.
- [Projection trial](cadence-projection.json) · [f8965ed](https://github.com/techrote/roof-atlas/tree/f8965edbc651b5fa1487a64ad0a89fc3c480c4c2). Smaller scene generators and LX6 register division brought COM14 worker preparation from 16.67 to 9.86 ms on the m15 walk. Half reached 16.56 FPS and Native reached 8.13 FPS on COM15.
- [Final measurements](cadence.json) · 540ad58. Walking contiguous depth and colour spans and reserving cache entries for quads reused across strips brought Native surface shading from 24.99 to 21.62 ms at m15. Reusing equal-depth light terms moved Native from 8.41 to 8.46 FPS. Returning two rows to the display core to finish lighting while the worker starts the next hull brought it to 8.50. This last change shifts time between visibility and lighting. The net effect is small.

**Next Native target.** The continuous walk spends about 33.1 ms on lighting, 21.9 on fittings and 20.3 on surface shading per frame. The visible transfer wait is just 0.11 ms. Test grouping fully covered, equal-depth light anchors into longer spans, with the current individual ray checks at every silhouette and depth break. Keep the same proof frames.

## Verification and reproduction

- All 936 timed frames on 540ad58 completed without reported contacts, overflows, dropped inputs or simulation steps, sampler fallbacks or geometry replays. Separate proofs matched all 192 frame signatures against [54b9870](dispatch-com14.json), hashing ordered RGB565 words before DMA including prompts. The walk covers both methods on both boards, the canopy covers the primary mode per board, and small DMA covers the primary walk. The hatch has host pixel comparisons only.
- The 288 host camera frames matched the original Thicket comparison byte for byte across the three views. Both 792-frame garden suites, all seven normal and seven sanitized tests, the local browser save/import test and all five hosted jobs passed. Both chips passed the 65,536-case arithmetic self-test.
- The chip, partition layout, selector and prior application were checked before writes. Only app0 at `0x10000` was updated. The verified Hybrid application, erased sector padding and unchanged surrounding ranges matched on both rigs. No new backups were made. Both checkpoints and save write counters stayed unchanged. Serial controls switched rotation on both, sampling on COM14 and the pipeline on COM15. Stone, Neon and full images have packaging checks only. Full writes erase saves. Neither clean installation nor rollback was attempted.

Outside the city with defaults, send `motion 11 15 stride` for Half Weave or `motion 11 15 stride1` for Native. For the shorter walk use `motion 11 15 m0 weave` and `motion 11 15 m63 weave`. Substitute `native` or change 11 to 13 for the canopy and 15 for the hatch. Replace m with k for separate signature runs. Use `arith` for the division comparison and `dma small` then `dma auto` for the fallback.

During play, `flow 63` selects all six paths. Bits 1, 2, 4, 8, 16 and 32 enable LCD overlap, tighter light bounds, packed colour pairs, split Weave staging, shared-depth lighting and the Native row handoff respectively. Restart to restore defaults. Rebuild the viewer from this branch with Python, Pillow and CMake.

```sh
cmake -S tools/sampling/canopy -B build/cadence
cmake --build build/cadence --config Release --target cadence
```
