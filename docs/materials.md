# Roof Atlas · Material studies

The [Salt Choir chapter](salt-choir.md) adds three finishes to the six from 009. In **Grow Ladder**, Oxide exposes rust under chipped blue steel. Select **Rootbound** to revisit the warm stone and moss finish from the [earlier build](https://github.com/techrote/roof-atlas/tree/0686194). In **Greenglass Annex** and **Instrument Wells**, Keelworks keeps the pale ceramic panels, steel grilles and dark window glass.

[Compare 40 rendered views](finishes/README.md) · [Field guide](materials-art.md) · [Pattern library](patterns.md) · [Editable packs](../materials/packs.json)

Choose **Hybrid** in the browser and walk toward the ring in Resonance Hall. **Freeze art**, then press **B** to switch between the original surface treatment and Sunken Brass. Watch the joints pass beneath your feet as you move. Switch to **Silk Engine** to see the same stonework turn into rose-coloured weave.

| Classic | Sunken Brass | Silk Engine |
|---|---|---|
| ![Classic bridge](finishes/bridge-0.png) | ![Brass bridge](finishes/bridge-1.png) | ![Woven bridge](finishes/bridge-4.png) |

## Try the finishes

[Build the current browser edition](building.md#browser-edition) and open **dist/web/index.html** to try all nine finishes. The standalone browser ZIP from [the 009 release](https://github.com/techrote/roof-atlas/releases/tag/roof-atlas-009) includes the first six.

- **By district** follows the current location. In the Hall, ride the lift to switch from Sunken Brass to Midnight Dial. The roof preview works too. **Return to walk** restores the original player and pack.
- Pick a named finish to keep it as you travel. Press **B** or use the comparison button to toggle Classic and return to your selection. Neon keeps its own wireframe colours.
- Open **Inspect the tiles**. Pick any of the nine editable surfaces and switch resolution to see the actual packed samples repeated under even light. Distant or oblique surfaces in the game use coarser detail.
- In the game menu, tap the **Pack** strip. Its 13-pixel visible band has a 30-pixel tap target. Selection lasts for the session. On a 009 CYD, `pack 0` through `pack 7` also select finishes over serial. Check the numeric `pack` in `status` or `bench`.

![All 81 materials, grouped by finish and surface](finishes/tiles.png)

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
| Keelworks | `--pack 8` | Greenglass Annex and Instrument Wells in 010 |
| Rootbound | `--pack 9` | Original Grow Ladder finish, manual selection |
| Oxide | `--pack 10` | Grow Ladder in 010 |

## Make a pack for a new world

1. Adapt a complete entry in [packs.json](../materials/packs.json). The current library fills all nine pack slots. For a custom build, replace a finish in place to preserve the other numeric selections. Give it a unique lower-case `id` using letters and hyphens, and a unique `name` of up to 16 letters and spaces.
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

The compiler deduplicates patterns by key. Each 32 × 32 tile stores two four-bit light samples per byte. It derives 16 × 16, 8 × 8 and 4 × 4 levels from the full image using integer box averages. The levels occupy 512 + 128 + 32 + 8 = **680 bytes** per motif. The 56 motifs use **38,080 bytes** of read-only samples out of a 38 KiB tile budget. Colours, names, lookup tables and code are separate.

The [renderer](../src/render.cpp) derives world coordinates from each projected face. Neighbouring cells keep the same grid when faces merge. The [sampler](../include/textures.h) estimates the footprint from forward depth, sampling tier, repeat distance and viewing angle. It blends adjacent resolutions and fades distant detail to the base shade. Textures affect colour only. Occlusion, outlines, gameplay and save bytes retain their existing meaning. Air, Dormant and Power stay under engine control.

The [native tests](../tests/texture_test.cpp) check the sampler against a scalar calculation, wraparound, movement of the art clock, menu taps, cue colours, occlusion, camera rotation, geometry counts, pack overrides and unchanged checkpoint bytes. The Classic renderer also runs the two [pixel comparison suites](renderer-008.md). The current strip workspace measures 97,592 bytes on the Windows host.

### Earlier performance measurements

The following host timings cover [the original five-pack prototype](https://github.com/techrote/roof-atlas/tree/3c8496c4bacaaa472a554224997a0cdf15194d5b). See the [chapter guide](salt-choir.md) for the status of 010 hardware tests.

Run `build/native/texture_test --profile` on a Release build. Each style renders 192 warm frames per selection covering eight districts, both orientations, three fixed tiers, two headings and two repeats. Each view runs Classic, automatic, automatic, Classic. A Windows Clang 21.1.8 run with `-O2 -ffp-contract=off` gave median changes in **render time** across five passes of +10.4% Stone, +6.4% Hybrid and −0.6% Neon. Treat the small Neon difference as timing noise.

Before enabling these defaults on a physical board, compare Classic and automatic in the same 009 image. Check moving stair edges, fine joints and slanted paths, profile both orientations and verify the temporary roof visit releases memory. The [paired tools](hardware.md#parallel-sweeps) record the selected pack and reject a change during a pass. Keep the 008 baseline and its hardware results separate.
