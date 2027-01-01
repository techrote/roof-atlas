# Salt Choir · 010 development chapter

[**Last Watch**](salt-choir/last-watch.md) · Hold **Journal** in the menu or choose **Board Last Watch**. Restart an abandoned ship, then take the eastern bridge lock outside to the antennas. [Browser and CYD builds](../evaluation/README.md) · [Native and Half Weave on COM14 and COM15](salt-choir/last-watch-performance.md)

[**CYD 4e88c36** · Compare Native and Half Weave in Grow Ladder and Blackwater Deep](salt-choir/lighting-strips.md)

[**Blackwater Deep**](salt-choir/blackwater.md) is a separate continuous cave walk. Choose **Enter Blackwater Deep** in the browser or hold **Map** in the CYD menu. [Browser and CYD downloads](../evaluation/README.md).

Board the ship from Tideworks. Walk north along Flood Street and use the middle gold hatch at the ticket counter. The gold frame on the right goes round the circuit in reverse. The left hatch opens after pressure equalisation. In the browser **Board Salt Choir** takes the same gangway directly. Drag to walk and steer, start in the left fifth to look vertically. Tap nearby machinery to operate it. Use the journal for watch notes and the menu to return to the expedition. Keyboard controls are W/S, A/D, Q/E, up/down and Space.

| Wing | Look for | What changes |
| --- | --- | --- |
| Grow Ladder | West lift to the hollow below the cascade, orchard above, orchid house to starboard | The wheel in the roots feeds the upper falls and opens the orchard bypass. |
| Greenglass Annex | Follow the stranded pressure sphere to the right side of the octagonal window | Equalise pressure on the lower deck to open the central bulkhead and quay shortcut. |
| Instrument Wells | Look between the divided bridge ends and descend to the copper presses | Ignition spins the suspended prototype and connects the inspection bridge. |

### The flowering canopy

[Ride the lift and prime the valve](salt-choir/bloom/flowering.mp4) · [Matched views and board results](salt-choir/flowering.md)

A vine twists along the cable over the west crossing. Follow the hanging scarlet flowers to the work lamp. From there, head left towards the cyan lift. At the torn pipe, look up for the forked ferns. Prime the valve to extend the cascade up the terraces. In the Grow Ladder menu, hold **FX** for just over half a second to hide or show the extra growth, moving water and worklight.

### The broken landing

At the hatch, look for the single amber work lamp on the loose cable. The eastern fig has caught the upper cable. Below it the return pipe sits crooked on two solid footings. A torn screen hangs inside the mouth. Water runs across the plate seams and beneath a mangled grille. The marked service crossing goes west to the cyan lift.

The [breach](../include/breach.h) ties the bends in the spillway, split screen, runoff and spray to the same banks. Turn on irrigation to widen the pipe discharge and wet the upper reaches. The darker entrance uses the Oxide finish, with warm light under roof openings and a cool pool of light around the lift. At the same pose, toggle service fixtures to isolate the shadows and lamp, or toggle mist to isolate spray and haze.

#### Same camera, different landing

Both columns use Hybrid, native sampling, automatic effects and tick 100. The upper pair looks up the spillway with irrigation running. The lower pair faces the west lift before the wheel turns. [Original camera settings](https://github.com/techrote/roof-atlas/blob/ccdf253e88113cac60fdedaf507bd8e4cda5b213/docs/salt-choir/manifest.json) · [Current settings](salt-choir/manifest.json)

| Oxide · ab0f344 | Breach · f23aec0 |
|---|---|
| ![Former lily pond](salt-choir/before/cascade.png) | ![Ruptured return line and broken grille](salt-choir/cascade.png) |
| ![West lift under the former canopy](salt-choir/before/figs.png) | ![West lift below the broken fig](salt-choir/figs.png) |

### Finding the water wheel

From the first hatch, follow the floor chevrons forward, then left just before the torn floor grille. Tap **DOWN TO ROOTS** at the cyan lift. At the bottom, turn left and stay on the grated run. The arrows turn right under the roots and then left toward the orange wheel. When **PRIME IRRIGATION** appears, tap once. The wheel and lights change colour and the arrows disappear. Return to the falls and ride up to the orchard to see what opened. The deck map also marks the dry pipe.

Look up between the two broken trusses. Once the wheel is open the fractured west pipe leaks, four more steps run with water and a missing vane goes round in the salt extractor. The [pipework and wreckage](../include/salvage.h) use clipped polygon sections. The two ends of the truss are scenery over the broken sluice. The continuous walkways, stepped spillway, supporting piers and the two solid heaps below the orchid house belong to the collision volume.

The large fig crowns, hanging roots, orchids, heliconia and bracket fungi are assembled from [canopy](../include/canopy.h) and [root](../include/roots.h) parts. The stepped water and the brass artery share the same structure as the original ship. For a short touch check, send `board` at the expedition and `wheel` once aboard. This parks the player within reach of the valve. The command does not operate it or write a save. Send `pool` instead to inspect the water at the foot of the terraces at the original timing pose.

The three systems persist separately per seed. The expedition record remains 128 bytes. Position on the ship, map fog, power and logs in Tideworks last only for this visit or session. Reopening restores the expedition checkpoint. In the browser, 010 reads prior saves and writes only its own keys. On the CYD the watch record is separate from the existing two-slot expedition journal.

Build the standalone evaluator using an activated Emscripten SDK and `python tools/build_web.py`. Open `dist/web/index.html#salt-choir`. See the [board guide](CYD-010.md) for installation and recovery. Firmware is experimental.

## Watch the district

[Grow Ladder](salt-choir/grow-ladder.mp4) · [Greenglass Annex](salt-choir/greenglass.mp4) · [Instrument Wells](salt-choir/instrument-wells.mp4) · [25 stills and camera settings](salt-choir/README.md)

The three short films cut between real walking views and the action that changes each wing. The [continuous walk](salt-choir/walk.mp4) follows a single player for 27,732 simulation ticks with 14 lift rides and eight crossings. It starts on Flood Street and ends at the original expedition. Travel plays at 8× and turns and lifts at 4×, with short holds at interactions. These are native renders. None is a camera recording of a CYD.

## Evaluate this build

**Handheld** · [Hybrid 52c9e65](../evaluation/52c9e65/roof-atlas-cyd-010-dev-hybrid.zip) · [Dual-core timings](salt-choir/cores.md) · [Previous Native tests](salt-choir/native.md) · [Previous walks](salt-choir/cadence.md) · [Previous COM14 timings](salt-choir/dispatch.md) · [Frame viewer](../evaluation/52c9e65/Cores-52c9e65.zip) · [COM14 optimizations](salt-choir/thicket-com14.md) · [Thicket on COM15](salt-choir/thicket.md) · [Previous Sprig results](salt-choir/foliage.md) · [Fixed Half, doubled plant range and COM19 results](salt-choir/scaling.md) · [Sampling Room](../evaluation/43b12c0/Sampling-Room-43b12c0.zip) · [Six methods on COM9 and COM19](salt-choir/sampling.md) · [All profiles](../evaluation/README.md) · [Checksums](../evaluation/52c9e65/SHA256SUMS.txt) · [Install and recover](CYD-010.md) · [Adaptive steering, three boards and Native measurements](salt-choir/adaptive.md). The CYD starts at fixed Half. In Grow Ladder, Weave and Thicket are selected by default. Hold Motion to change foliage. Hold the resolution tile to change how Half draws the scene. Auto holds Half through gentle turns, uses Third when turning rapidly and returns to Native at rest.

**Browser** · Extract [Flowering](../evaluation/dade72e/Salt-Choir-010-web.zip) and open **index.html**. In Grow Ladder, open **Compare effects** to toggle the two new layers separately.

The Breach [portable ZIP and experimental device packages](../evaluation/f23aec0/) use [f23aec0](https://github.com/techrote/roof-atlas/commit/f23aec01e3659882d5eec53d8145b32d34ee4efb). Check [SHA-256 digests](../evaluation/f23aec0/SHA256SUMS.txt) after downloading.

[Earlier Oxide landing and firmware](../evaluation/ab0f344/) · [Board report](salt-choir/hardware.md) · [Save and reopen](salt-choir/reopen.mp4)

The save film holds five actual browser frames for three seconds each. Start with a 009 expedition, use the wheel, check the new watch state, reload the ship and return to the original saved expedition. Set `CHOIR_WITNESS` to an output directory before running `python tests/choir_browser.py` to capture the five screens.

### Scene construction

Each section reuses one packed 32 × 20 × 56 volume. The freight hatches join corresponding stations through pressure locks. Wells, bridges, shafts, decks, the frame of the pressure wall, plant beds and machinery bases are solid. Fine fittings, cables, leaves, the suspended spindle, glazing and water use depth-tested facets and lines. The skyline seen from Tideworks is still distant scenery. The reference images are not shipped or sampled.

Edit [Grow Ladder](../include/grow.h), [Greenglass](../include/annex.h) or [the Well](../include/well.h) with the [shared builder](../include/ship.h). Grow Ladder uses **Oxide** by default. It combines blue-black enamel, water stains, moss, orange corrosion and exposed steel across nine packed surfaces. Set **By district** or send `pack 1` to use it here and Keelworks in the other wings. Use `pack 10` to fix Oxide or `pack 9` for Rootbound. The [Rootbound snapshot](https://github.com/techrote/roof-atlas/tree/snapshot/rootbound-010) retains the earlier geometry, appearance, films and [exact downloads](../evaluation/0686194/). Classic and Neon remain untextured. See the [material library](../materials/packs.json). Run `python tools/texture_pack.py` after changing the motifs, then `python tools/material_chart.py` with Pillow installed.

The browser's Ship lighting selector and the handheld FX menu cycle Off, Auto and Full. Off leaves the geometry, essential status colours and guidance intact. Auto shares a lighting sample over a two-by-two patch where depths agree on the handheld. Full evaluates every ray. The browser also uses individual rays at native resolution. The first four switches control service fixtures, grow mist and spray, containment lights and instrument highlights in that order. Grow Ladder also offers flowers and spillway detail, then worklight and pollen. Send `mask 1111` for the Breach layers or `mask 111111` for all six. `fx 0`, `fx 1` and `fx 2` select the three levels. Freeze art and compare at a fixed pose. Fixture light uses a local colour ramp on visible depth. It does not simulate global illumination.

### Reproduce

Build the CMake Release targets and run CTest. The `choir_test` executable accepts `--route tour.csv`. It plans on walkable cells, executes ordinary simulation input and checks the return save. With Pillow, FFmpeg and a C++17 compiler available, use `tools/choir_gallery.py HOST`, `tools/choir_clips.py HOST` and `tools/choir_walk.py` with Python. HOST is the path to the native atlas_host executable. The Playwright test `tests/choir_browser.py` uses keyboard input in the portable browser build and reopens the saved campaign.
