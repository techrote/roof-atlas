# Grow Ladder · Flowering at the broken landing

[Play offline](https://github.com/techrote/roof-atlas/raw/refs/heads/feature/salt-choir-010/evaluation/dade72e/Salt-Choir-010-web.zip) · [Web SHA-256](../../evaluation/dade72e/SHA256SUMS.txt) · [Watch the walk](bloom/flowering.mp4) · [Experimental firmware](../../evaluation/d096452/) · [CYD checksums](../../evaluation/d096452/SHA256SUMS.txt) · [CYD source](https://github.com/techrote/roof-atlas/tree/d096452202b35febaae2bb8529dfec44fb76cb6d) · [Board timings](flowering-timings.json)

Extract both pages and open **index.html**. Choose **Board Salt Choir**. Walk beneath the hanging vine, turn left at the amber lamp and take the west lift. Below the grating, follow the arrows to the orange valve. Prime irrigation and look back up the spillway. The flow reaches four more chutes and the flower spike under the torn pipe grows longer.

| Breach layers · mask 15 | Flowering · mask 63 |
|---|---|
| ![Broken grille across the landing](bloom/before-worklight.png) | [![Scarlet flowers over the crossing and mist under the work lamp](bloom/worklight.png)](bloom/flowering.mp4) |
| ![The running scupper before the extra foliage](bloom/before-scupper.png) | ![Bracts beside the chutes after priming](bloom/scupper.png) |

| Looking back to the hatch | Looking up at the torn feed |
|---|---|
| ![Light and pollen below the work lamp](bloom/pollen.png) | ![Scarlet flowers against the underside of the deck](bloom/bracts.png) |

The [staghorn ferns and flowers](../../include/feral.h) are folded polygons on the broken cable and pipework. They keep their silhouettes when the player walks around them. The water follows the elbows of the chutes, with moving foam at each lip. A tapered shaft of light fades below the fixture. Surface depth clips the light, spray and pollen against nearer leaves and beams. These fittings leave the walking surface, collision, lift, controls and saves unchanged.

On the ship, hold **FX** in the garden menu for just over half a second to show or hide both new layers. A short tap still cycles Off, Auto and Full. In the browser, open **Compare effects** to adjust the two layers separately. The serial equivalents are `mask 111111` for both, `mask 111110` for flowers and moving water only, `mask 111101` for the worklight and pollen only and `mask 1111` for the Breach comparison. These settings preserve the original four switches. Spray requires mist, and the lamp requires fixtures. FX Off leaves the plants in place.

## COM14 and COM19 · 29 December 2026

The boards had moved since the [previous session](lighting.md). COM14 started with [Rootbound](../../evaluation/0686194/) and saved irrigation. COM19 started with the original [009.1 Hybrid](https://github.com/techrote/roof-atlas/releases/tag/roof-atlas-cyd-009.1) and its existing expedition. Only COM14 received the new application. COM19 cannot run the garden, so the renderer comparison below uses **one COM14 binary with the same art on both paths**.

| COM14 · Grow Ladder | Entry FPS | Walk FPS | Turn FPS | Worst walk / turn ms |
|---|---:|---:|---:|---:|
| Rootbound 0686194 · older artwork | 9.63 | — | — | — |
| Breach layers · mode 6 | — | 13.36 | 16.25 | 77.87 / 65.48 |
| Breach layers · mode 7 | 13.66 | 13.72 | 16.58 | 74.47 / 63.56 |
| Flowering · mode 6 | — | 12.85 | 15.79 | 80.78 / 66.40 |
| **Flowering · mode 7, default** | **13.12** | **13.00** | **16.04** | **78.41 / 65.26** |
| Flowering · mode 7, forced small DMA | — | 11.22 | 13.63 | 90.49 / 74.60 |

The 15 FPS target holds for turning with normal DMA. Walking averages 76.9 ms and needs about **10.3 ms** less work per frame to reach 15. The first draw after crossing the hatch took 116.40 ms with Flowering, 114.39 with the Breach layers and 145.52 on Rootbound. These entrance comparisons include changes to both art and code. The older [32d9f9b](lighting.md) result of 12.43 / 14.62 FPS walking and turning came from another board. Mode 6 here shares the new build's clipping and hot code placement.

| Walking with both layers · ms per frame | Mode 6 | Mode 7 |
|---|---:|---:|
| Setup | 8.81 | 8.76 |
| Faces | 35.12 | 33.97 |
| ↳ Visibility / shading / fittings | 16.52 / 10.40 / 8.20 | 16.07 / 8.90 / 8.99 |
| Sky and lighting | 15.01 | 15.31 |
| Lines / glow / display submission | 4.31 / 4.22 / 10.08 | 4.26 / 4.17 / 10.15 |
| Largest touch sampling gap | 8.76 | 8.32 |

Mode 7 skips top and bottom rows of a projected face when earlier hull samples fully hide them. Both cores then run foliage, shading and light across their own rows, with even splits to preserve two-by-two light samples. Phase bins measure exposed time between the later completions on the two cores. They overlap other work and cannot be used as CPU totals. All 24 default garden motion frames used the worker and next-strip lookahead. The peak was 927 cached facets with no replay. The next opportunity is the **first strip**, where projecting the hull and preparing the plant geometry must both finish before shading. Subsequent strips already overlap projection with lines, glow and display submission.

### Parallel control

| Tideworks · walk / turn FPS | COM19 009.1 before | COM19 009.1 after | COM14 Rootbound | COM14 Flowering |
|---|---:|---:|---:|---:|
| Freight arch | 12.56 / 18.64 | 12.57 / 18.64 | 15.71 / 19.87 | 16.49 / 21.13 |
| Viaduct | 14.27 / 20.13 | 14.27 / 20.13 | 16.65 / 20.23 | 17.73 / 20.89 |
| Rooftop gantry | 13.88 / 19.48 | 13.88 / 19.48 | 15.19 / 19.58 | 16.34 / 20.08 |

The [receipts](flowering-timings.json) include the 24 frame times for each run. Both serial lanes started each common route together. Each test used seed 1, 320 × 240 landscape Hybrid, automatic materials and quality, normal band DMA unless specified, Auto FX on 010 and no status polling during motion. The [fixtures](../../include/city_motion.h) use independent temporary worlds. The saved irrigation state remained on the board. Each rate is 12,000,000 divided by the sum of the 12 render times in microseconds, including the last DMA wait. Each walk uses Half and its turn uses Third. Entry uses the second 12 frames of the hatch route, including the mesh rebuild.

Across 480 scripted frames the counters recorded no lost steps, input drops, contacts or geometry overflows. These tests measure render time and sampling gaps. They do not measure optical refresh or physical finger latency. During the live irrigated sluice check COM14 advanced 19 frames between forced-small samples. Native draws measured 167.73 and 167.59 ms with the 2,560-pixel strips, then 148.36 ms with 23,040-pixel bands restored. The heap low-water mark reached 74,108 bytes. Main and worker stack margins were 10,108 and 3,672 bytes. The test returned to the expedition and reboarded with all layers active. Both rigs retained the same saved checkpoints with zero save writes.

### Installation and recovery

COM14 matched the previously recorded chip, flash layout, selector, Rootbound application digest and checkpoint. A serial interruption stopped the first application write. After rechecking the chip, boot files and private settings against the saved copy, the complete 768,144-byte Hybrid application was written at `0x10000`. Its digest and padding passed, and protected ranges matched across the successful write. Startup reported `d096452202b35febaae2bb8529dfec44fb76cb6d`, app0 and the original saves. COM19 was reset out of download mode and verified by its USB path, revision, checkpoint and matched control. Its older status lacks a chip ID and boot slot. No writes were sent to COM19.

All three experimental profiles passed package verification and 18 invalid-image checks each. Only the Hybrid application was installed. Clean full-image installation, physical rollback and Stone and Neon startup remain untested. Follow the [install and recovery guide](../CYD-010.md) with your own backup. The [previous Rootbound application](../../evaluation/0686194/roof-atlas-cyd-010-dev-hybrid.zip) is retained for compatible boards. A full image overwrites saves.

The firmware ZIPs contain the tested revision. The [browser update](https://github.com/techrote/roof-atlas/commit/dade72ea8a78111315e85ba922d1a36c3b5d29fc) synchronizes the page switches with the in-game FX hold. The compiled browser engine is unchanged. A subsequent [build and telemetry change](https://github.com/techrote/roof-atlas/commit/c2ade95d45724237909f0bf4ea45846f7b88defd) pins the same LovyanGFX 1.2.32 sources from upstream after the registry stopped resolving them. It also reports stamp usage on serial fallback. In these captures only worker-enabled draws have meaningful cache and replay counters.

## Reproduce the artwork

[Camera manifest](bloom/stills.json) · [Film shot list](bloom/flowering.json) · [Original three-wing gallery](README.md)

The five shots total 339 frames at 20 FPS. They show the turn to the lift, the descent, valve operation, upper chutes and the return flow. The native renderer draws at 320 × 240. The silent film doubles the pixels for playback. The footage comes from a scripted walkthrough in the native renderer.

```sh
python tools/choir_gallery.py build/atlas_host --flowering
python tools/choir_clips.py build/atlas_host --flowering --out docs/salt-choir/bloom
python tools/garden_parity.py --candidate d096452
python tools/garden_parity.py --candidate d096452 --flowers
```

Use a checkout containing Breach and the candidate, with clang++ available. Each handheld comparison passed all 792 frames across the walk, entrance, parked views, three sampling tiers and four lighting settings. The first matched Breach with new layers hidden. The second matched the serial mode 4 reference with both layers enabled. The two 60,825,600-pixel RGB565 streams had SHA-256 digests `a8f7b9417537f3d6ff8ebb74c09faa9810949edc54e44d52ff78b08491955be2` and `e5b73f0aef44f870b9136f94b86a66c3a33cc72a0741867cbc63ddc7a4e64e95` respectively.
