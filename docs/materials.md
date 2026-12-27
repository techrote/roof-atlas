# Roof Atlas 009 · Material studies

This branch extends the original five finishes with [Tideworks and Floodline](tideworks.md). The [updated gallery](finishes/README.md) adds a sixth bridge comparison. The original five-pack sizes and host figures below are for [the material prototype](https://github.com/techrote/roof-atlas/tree/3c8496c4bacaaa472a554224997a0cdf15194d5b).

[Compare 36 rendered views](finishes/README.md) · [Field guide](materials-art.md) · [Pattern library](patterns.md) · [Editable packs](../materials/packs.json)

Choose **Hybrid** in the 009 browser preview and walk toward the ring in Resonance Hall. **Freeze art**, then press **B** to switch between the original surface treatment and Sunken Brass. Watch the joints pass beneath your feet as you move. Switch to **Silk Engine** to see the same stonework turn into rose-coloured weave.

| Classic | Sunken Brass | Silk Engine |
|---|---|---|
| ![Classic bridge](finishes/bridge-0.png) | ![Brass bridge](finishes/bridge-1.png) | ![Woven bridge](finishes/bridge-4.png) |

**Development preview.** The five packs run on the native host and in the browser. All three ESP32 starting styles build and pass the offline image checks. Physical testing of 009 is still open. The [public expedition](https://techrote.github.io/roof-atlas/) and the paired board measurements cover 008.

## Try the finishes

Download the **roof-atlas-browser** artifact from a successful [branch build](https://github.com/techrote/roof-atlas/actions/workflows/build.yml?query=branch%3Afeature%2F009-materials) or [build it locally](building.md#browser-edition). Extract the two HTML files together and open **index.html**. The original presentation is still available through **Original concept**.

- **By district** follows the current location. In the Hall, ride the lift to switch from Sunken Brass to Midnight Dial. The roof preview works too. **Return to walk** restores the original player and pack.
- Pick a named finish to keep it as you travel. Press **B** or use the comparison button to toggle Classic and return to your selection. Neon keeps its own wireframe colours.
- Open **Inspect the tiles**. Pick any of the nine editable surfaces and switch resolution to see the actual packed samples repeated under even light. Distant or oblique surfaces in the game use coarser detail.
- In the game menu, tap the **Pack** strip. Its 13-pixel visible band has a 30-pixel tap target. Selection lasts for the session. On a 009 CYD, `pack 0` through `pack 6` also select finishes over serial. Check the numeric `pack` in `status` or `bench`.

![All 45 materials, grouped by finish and surface](finishes/tiles.png)

| Selection | Host flag | Districts in automatic mode |
|---|---|---|
| Classic | `--pack 0` | Original treatment, default for existing host scripts |
| By district | `--pack 1` | Automatic selection, default in the browser and CYD builds |
| Sunken Brass | `--pack 2` | Resonance Hall and Undercroft |
| Arc Light | `--pack 3` | Neon Metropolis and The Crossing |
| Verdigris | `--pack 4` | Topology Gardens and Resonant Garden |
| Silk Engine | `--pack 5` | The Loom and The Convergence |
| Midnight Dial | `--pack 6` | The Orrery |
| Floodline | `--pack 7` | Tideworks side trip |

## Make a pack for a new world

1. Copy a complete entry in [packs.json](../materials/packs.json). Give it a unique lower-case `id` using letters and hyphens, and a unique `name` of up to 16 letters and spaces. Up to eight packs can share one build. Append new packs to keep existing numeric selections stable.
2. Keep all nine material keys. For each one choose a [pattern](patterns.md), a six-digit base colour, a world-space repeat of one or two cells, and a contrast from 0 to 8. For a new pattern, add an integer sampler to [patterns.py](../tools/patterns.py) and register it in `PATTERNS`. The library seed controls surface variation independently of the expedition seed.
3. Use the new pack by number to audition it. To make it automatic, put the pack ID into the appropriate slot in `districts`. The current map format has eight districts and one rooftop override. Adding a district itself still requires world and save-format work.
4. Rebuild the header, chart and views. Review the same path in both orientations and at each sampling tier before changing the default. The [field guide](materials-art.md) includes reproducible camera positions.

A single material definition looks like this.

~~~json
{"color":"#508675","pattern":"weave","repeat":2,"contrast":5}
~~~

~~~sh
python tools/texture_pack.py
python tools/texture_pack.py --check
python tests/test_patterns.py
python tests/test_texture_pack.py
cmake -S . -B build/native -DCMAKE_BUILD_TYPE=Release
cmake --build build/native --config Release --parallel
ctest --test-dir build/native -C Release --output-on-failure
python -m pip install pillow==11.3.0
python tools/material_chart.py
python tools/material_gallery.py build/native/atlas_host
python tools/check_docs.py
~~~

Use `build/native/Release/atlas_host.exe` with Visual Studio. The [compiler](../tools/texture_pack.py) also accepts `--source` and `--output` for experiments. Normal builds include the [checked-in header](../include/generated/tiles.h) directly. CI rejects stale tile bytes and chart pixels. Rebuild the browser or firmware to ship an edited library. There is no on-device file loader.

## How it fits

The compiler deduplicates patterns by key. Each 32 × 32 tile stores two four-bit light samples per byte. It derives 16 × 16, 8 × 8 and 4 × 4 levels from the full image using integer box averages. The levels occupy 512 + 128 + 32 + 8 = **680 bytes** per motif. The 24 motifs use **16,320 bytes** of read-only samples out of a 32 KiB tile budget. Colours, names, lookup tables and code are separate. The local Hybrid application image measured 497,568 bytes, including the rest of the engine.

The [renderer](../src/render.cpp) derives world coordinates from each projected face. Neighbouring cells keep the same grid when faces merge. The [sampler](../include/textures.h) estimates the footprint from forward depth, sampling tier, repeat distance and viewing angle. It blends adjacent resolutions and fades distant detail to the base shade. Textures affect colour only. Occlusion, outlines, gameplay and save bytes retain their existing meaning. Air, Dormant and Power stay under engine control.

The [native tests](../tests/texture_test.cpp) check the sampler against a scalar calculation, wraparound, movement of the art clock, menu taps, cue colours, occlusion, camera rotation, geometry counts, pack overrides and unchanged checkpoint bytes. The Classic renderer also runs the two [pixel comparison suites](renderer-008.md). The existing strip workspace still measures 97,848 bytes on the Windows host.

### Cost and open checks

Run `build/native/texture_test --profile` on a Release build. Each style renders 192 warm frames per selection covering eight districts, both orientations, three fixed tiers, two headings and two repeats. Each view runs Classic, automatic, automatic, Classic. A Windows Clang 21.1.8 run with `-O2 -ffp-contract=off` gave median changes in **render time** across five passes of +10.4% Stone, +6.4% Hybrid and −0.6% Neon. Treat the small Neon difference as timing noise.

Before enabling these defaults on a physical board, compare Classic and automatic in the same 009 image. Check moving stair edges, fine joints and slanted paths, profile both orientations and verify the temporary roof visit releases memory. The [paired tools](hardware.md#parallel-sweeps) record the selected pack and reject a change during a pass. Keep the 008 baseline and its hardware results separate.
