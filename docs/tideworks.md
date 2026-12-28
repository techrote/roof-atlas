# Tideworks · The last freight line

[Play the city](https://techrote.github.io/roof-atlas/tideworks/#tideworks) · [30 views](tideworks/README.md) · [Floodline](finishes/tiles.png) · [COM9 first build](#first-hardware-build)

A storm gate sealed the old road below ground. Maintenance crews laid a new one across the pump hall, suspended a transit line above it and built homes into the supports. The east hoist still feeds the rooftop gantry, as long as the pumps are running.

| At street level | Under the viaduct | Over the rooftops |
|---|---|---|
| ![The flood road and crossing](tideworks/street.png) | ![Steel plates from below](tideworks/concourse.png) | ![Waterfront at dusk](tideworks/crane.png) |

## Find the district

[Download the browser edition](https://github.com/techrote/roof-atlas/releases/tag/roof-atlas-009) and extract the HTML files together, or play online. [Experimental CYD installation and rollback](009-device.md) are separate from the browser release.

Choose **Visit Tideworks** in the browser or open the explorer with `#tideworks`. On the CYD, open **Menu → Atlas → Visit Tideworks**. Choose **By district** for the new Floodline pack. Classic, Stone, Neon and Hybrid are all available.

The trip borrows the current expedition without adding a ninth moon. **Leave Tideworks** or use the violet gate behind the street entrance to return to your previous position. The pump and freight logs stay in memory during the session. They do not replace your checkpoint. **Recover** moves you back to a safe landing.

## Walk

1. Start facing north. At the first striped crossing turn left. Find the cyan arrows on the west hoist and tap or press **Space** to go down.
2. Follow the pipes north and east. The switch sits north of the rusted manifold on the lower level. Start the pumps. The east bulkhead opens and the roof lift comes on.
3. Find the northwest service log, then follow the open bulkhead to the northeast hoist. Return to the street and head south into the covered concourse beneath the viaduct.
4. Take the west lift up and cross the viaduct past the second log. At the east end ride the freight lift to the roof. Walk north and turn west across the gantry to the final log. Look south along the canyon you just traversed.

Press **M** for the local survey or **J** to read your freight logs. Pink diamonds mark finds. Cyan arrows mark lifts. An amber lift needs power.

## What occupies space

The street, covered arcades, ferry queue, buried passageways, pump chamber, hoists, viaduct and roof gantry all occupy one **32 × 20 × 56** cell volume. The player can walk under the line, ride up and cross it without loading another room. Window recesses, sills, heavy door frames, the overhanging flats and the piers are solid. Restoring power removes the flood barrier at the east bypass. It also starts the pump rotors and the extractor high on the ferry gate.

| Walking level | Feet height | Connected cells before power | After |
|---|---:|---:|---:|
| Buried works | 1 | 511 | 519 |
| Flood Street and station | 5 | 975 | 975 |
| Viaduct | 9 | 140 | 140 |
| Roofs | 13 | 0 | 275 |

The [walk test](../tests/city_test.cpp) counts connected, supported cell centres from the entrance, excluding isolated awnings. It also drives the character using turn, strafe and action input through four lifts, including a reversal, a locked attempt, the pump action, the new shortcut, three logs and the south exit. The return restores the expedition position, orientation, survey and checkpoint bytes. The reference run took 13,149 ticks without a collision.

The later [renderer](../src/render.cpp) adds two extruded steel arches. Twelve angled sections and two bearing plates span each opening. They clip at the near plane and write real depth, including the underside. Their lowest edge is 6.76 units above datum, clear of the 6.65-unit head height on the road. These are overhead structures. The walking surfaces stay flat. The [moving rotors, cables, rails and signals](../include/cityart.h) are depth-tested linework without collision.

The [distant harbour](../include/skyline.h) uses three layers of silhouettes, windows and cranes sampled along the view ray. They shift with position and heading behind the solid city. They are scenery, with no street or collision beyond the walkable limits.

## Floodline

Choose **By district** or **Floodline** (pack 7). The [nine new patterns](patterns.md) use the same 32, 16, 8 and 4 pixel levels as the 009 collection. All six finishes share 33 patterns using 22,440 bytes of packed tile samples. Rust follows downpipes, patchwork interrupts asphalt, and the inhabited recesses use warm panels. The cyan freight markers and amber switch survive renderer changes. **B** toggles Classic. The [comparison plates](tideworks/README.md#same-position-different-treatments) use matching cameras.

## First hardware build

**COM9, 27 December 2026 UTC** · [Installed source](https://github.com/techrote/roof-atlas/tree/2c5247f426a9573bce6d7a0c2a370ee8da362c8a) · [Five passing jobs](https://github.com/techrote/roof-atlas/actions/runs/52190610075)

The classic 4 MiB ESP32 received the CI Hybrid full image from artifact 18007892147 at offset zero. The approved installation skipped the original backup. The package and artifact digests, full-device verification and five selected 4 KiB readbacks passed before reset. The 534,592-byte application has SHA-256 `b38132d3542253b5c5d1baf9f54659cdecd9ef6bcd22f576f79a9e18a41cdc2e`. The full-image SHA-256 is `9e65ab3666f9cafd09eba27c0a79134913d69409db868c79ecfe9a3a96bd1334`.

The board entered Flood Street after reset using the serial command. At the entrance, landscape Hybrid Auto settled to native resolution. Two status replies **20.211 seconds** apart showed frames 9 → 76 and ticks 114 → 1,327. That is **3.32 live FPS** at this stationary camera. Both samples reported 2,184 faces, 453 projected segments, 208,620 free heap bytes, a 90,100-byte largest DMA block and a 97,584-byte renderer workspace. Lost steps, lost inputs, overflows, touch batches and saves stayed at zero.

This short observation covers the first cut with stepped supports. The curved steel plates and browser floor indicator came later. See the separate [009 release walk and moving camera measurements](COM9-009.md). The 007 and 008 comparison used a different scene and different boards.

## Build

Follow the [build guide](building.md). The native host accepts `--tideworks` and an optional `--powered` fixture. Without these switches the original eight districts and the Orrery retain their previous behaviour.

~~~sh
build/native/atlas_host street.ppm 0 2 --tideworks --pack 1 --ticks 100
build/native/atlas_host pumps.ppm 0 2 --tideworks --powered --pack 1 --pose 16 1 29.5 0 0 --ticks 100
build/native/atlas_host city-plan.txt 0 2 --tideworks --powered --plan
python tools/tideworks.py build/native/atlas_host
~~~

On a board running this build, send `tideworks` at 115200 baud to visit and `return` to leave. Check `city`, `pumps`, `logs` and `level` in `status`. The ordinary `bench` command is for district entries in the main expedition. It refuses to run inside this side trip.

[District geometry](../include/tideworks.h) · [Machinery](../include/cityart.h) · [Skyline](../include/skyline.h) · [Materials](../materials/packs.json) · [Pattern guide](patterns.md)
