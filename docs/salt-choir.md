# Salt Choir · 010 development chapter

Board the ship from Tideworks. Walk north along Flood Street and use the middle gold hatch at the ticket counter. The gold frame on the right goes round the circuit in reverse. The left hatch opens after pressure equalisation. In the browser **Board Salt Choir** takes the same gangway directly. Drag to walk and steer, start in the left fifth to look vertically. Tap nearby machinery to operate it. Use the journal for watch notes and the menu to return to the expedition. Keyboard controls are W/S, A/D, Q/E, up/down and Space.

| Wing | Look for | What changes |
| --- | --- | --- |
| Grow Ladder | West lift to the hollow below the cascade, orchard above, orchid house to starboard | The wheel in the roots feeds the upper falls and opens the orchard bypass. |
| Greenglass Annex | Follow the stranded pressure sphere to the right side of the octagonal window | Equalise pressure on the lower deck to open the central bulkhead and quay shortcut. |
| Instrument Wells | Look between the divided bridge ends and descend to the copper presses | Ignition spins the suspended prototype and connects the inspection bridge. |

### Finding the water wheel

From the first hatch, follow the floor chevrons forward, then left just before the pool. Tap **DOWN TO ROOTS** at the cyan lift. At the bottom, turn left and stay on the grated run. The arrows turn right under the roots and then left toward the orange wheel. When **PRIME IRRIGATION** appears, tap once. The wheel and lights change colour and the arrows disappear. Return to the falls and ride up to the orchard to see what opened. The deck map also marks the dry pipe.

Look up between the two broken trusses. Once the wheel is open the fractured west pipe leaks, four more steps run with water and a missing vane goes round in the salt extractor. The [pipework and wreckage](../include/salvage.h) use clipped polygon sections. The two ends of the truss are scenery over the pool. The continuous walkways, stepped spillway, supporting piers and the two solid heaps below the orchid house belong to the collision volume.

The large fig crowns, hanging roots, orchids, heliconia and bracket fungi are assembled from [canopy](../include/canopy.h) and [root](../include/roots.h) parts. The stepped water and the brass artery share the same structure as the original ship. For a short touch check, send `board` at the expedition and `wheel` once aboard. This parks the player within reach of the valve. The command does not operate it or write a save. Send `pool` instead to inspect the water at the foot of the terraces.

The three systems persist separately per seed. The expedition record remains 128 bytes. Position on the ship, map fog, power and logs in Tideworks last only for this visit or session. Reopening restores the expedition checkpoint. In the browser, 010 reads prior saves and writes only its own keys. On the CYD the watch record is separate from the existing two-slot expedition journal.

Build the standalone evaluator using an activated Emscripten SDK and `python tools/build_web.py`. Open `dist/web/index.html#salt-choir`. See the [board guide](CYD-010.md) for installation and recovery. Firmware is experimental.

## Watch the district

[Grow Ladder](salt-choir/grow-ladder.mp4) · [Greenglass Annex](salt-choir/greenglass.mp4) · [Instrument Wells](salt-choir/instrument-wells.mp4) · [23 stills and camera settings](salt-choir/README.md)

The three short films cut between real walking views and the action that changes each wing. The [continuous walk](salt-choir/walk.mp4) follows a single player for 27,732 simulation ticks with 14 lift rides and eight crossings. It starts on Flood Street and ends at the original expedition. Travel plays at 8× and turns and lifts at 4×, with short holds at interactions. These are native renders. None is a camera recording of a CYD.

## Evaluate this build

The [portable ZIP and experimental device packages](../evaluation/ab0f344/) use [ab0f344](https://github.com/techrote/roof-atlas/commit/ab0f3446c32e03e0632573222a68f55ed9b14add). Check [SHA-256 digests](../evaluation/ab0f344/SHA256SUMS.txt) after downloading.

[Board report](salt-choir/hardware.md) · [Save and reopen](salt-choir/reopen.mp4)

The save film holds five actual browser frames for three seconds each. Start with a 009 expedition, use the wheel, check the new watch state, reload the ship and return to the original saved expedition. Set `CHOIR_WITNESS` to an output directory before running `python tests/choir_browser.py` to capture the five screens.

### Scene construction

Each section reuses one packed 32 × 20 × 56 volume. The freight hatches join corresponding stations through pressure locks. Wells, bridges, shafts, decks, the frame of the pressure wall, plant beds and machinery bases are solid. Fine fittings, cables, leaves, the suspended spindle, glazing and water use depth-tested facets and lines. The skyline seen from Tideworks is still distant scenery. The reference images are not shipped or sampled.

Edit [Grow Ladder](../include/grow.h), [Greenglass](../include/annex.h) or [the Well](../include/well.h) with the [shared builder](../include/ship.h). Grow Ladder uses **Oxide** by default. It combines blue-black enamel, water stains, moss, orange corrosion and exposed steel across nine packed surfaces. Set **By district** or send `pack 1` to use it here and Keelworks in the other wings. Use `pack 10` to fix Oxide or `pack 9` for Rootbound. The [Rootbound snapshot](https://github.com/techrote/roof-atlas/tree/snapshot/rootbound-010) retains the earlier geometry, appearance, films and [exact downloads](../evaluation/0686194/). Classic and Neon remain untextured. See the [material library](../materials/packs.json). Run `python tools/texture_pack.py` after changing the motifs, then `python tools/material_chart.py` with Pillow installed.

The browser's Ship lighting selector and the handheld FX menu cycle Off, Auto and Full. Off leaves the geometry, essential status colours and guidance intact. Auto shares a lighting sample over a two-by-two patch where depths agree on the handheld. Full evaluates every ray. The browser also uses individual rays at native resolution. Use the four browser checkboxes or the serial command `mask 1010` to isolate service fixtures, grow mist and spray, containment lights and instrument highlights in that order. `fx 0`, `fx 1` and `fx 2` select the three levels. Freeze art and compare at a fixed pose. Fixture light uses a local colour ramp on visible depth. It does not simulate global illumination.

### Reproduce

Build the CMake Release targets and run CTest. The `choir_test` executable accepts `--route tour.csv`. It plans on walkable cells, executes ordinary simulation input and checks the return save. With Pillow, FFmpeg and a C++17 compiler available, use `tools/choir_gallery.py HOST`, `tools/choir_clips.py HOST` and `tools/choir_walk.py` with Python. HOST is the path to the native atlas_host executable. The Playwright test `tests/choir_browser.py` uses keyboard input in the portable browser build and reopens the saved campaign.
