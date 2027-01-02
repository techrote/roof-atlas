# Salt Choir · Three wings aboard the ship

[**Field Visits**](field-visits.md) · [Monsoon Crown](field-visits/monsoon.png) · [Night Mangrove](field-visits/mangrove.png) · [Heliograph](field-visits/heliograph.png) · [Watch the tour](field-visits/tour.mp4)

[![Eclipse at Heliograph](field-visits/heliograph.png)](field-visits.md)

[**Last Watch**](last-watch.md) · [Sleeper, airlock and hull walk](last-watch/tour.mp4) · [CYD comparisons](last-watch-performance.md)

[![Cryo bank](last-watch/pods.png)](last-watch.md) [![Observation deck](last-watch/bridge.png)](last-watch.md)

[**Blackwater Deep** · Eight reaches and board timings](blackwater.md) · [Watch the cave walk](blackwater/tour.mp4)

[![Flowering bank at Siphon Bend](blackwater/siphon-bend.png)](blackwater.md)

[Chapter guide](../salt-choir.md) · [Capture manifest](manifest.json) · [New flowering canopy and spillway](flowering.md) · [Watch the lift and valve](bloom/flowering.mp4)

The 25 views below retain the Breach lighting and vegetation (mask 15). The new study pairs identical cameras with both additional layers on and off.

These 320 × 240 stills come from the native C++ renderer. Each camera stands on a walkable deck at normal eye height. The left column shows the machinery at rest and the right column shows it running. The opening view of each wing uses the powered state.

## Grow Ladder · Terraces

| Runoff below the fractured footbridge | In this wing |
|---|---|
| ![Runoff below the fractured footbridge](cascade.png) | The root valve feeds the upper four steps of the cascade. It also lifts the shutter behind the hanging fruit, opening a passage to the Instrument Wells. |

| At rest | Running |
|---|---|
| ![Valve among the mushroom beds](roots.png)<br>Valve among the mushroom beds | ![The vaulted orchid aisle](orchids.png)<br>The vaulted orchid aisle |
| ![Dry arcade beneath the greenhouse](collapse.png)<br>Dry arcade beneath the greenhouse | ![Looking back through the orchard](orchard.png)<br>Looking back through the orchard |
| ![Under the strangler figs](figs.png)<br>Under the strangler figs | ![Looking into the broken return line](outfall.png)<br>Looking into the broken return line |
| ![Taking the freight lift below the spillway](gills.png)<br>Taking the freight lift below the spillway | ![New growth on the terraces](steps.png)<br>New growth on the terraces |
| ![At the freight hatch before priming](arrival.png)<br>At the freight hatch before priming | ![Pressure returns to the root beds](sluice.png)<br>Pressure returns to the root beds |
| ![The fractured west feed](underpass.png)<br>The fractured west feed | ![A leak in the pressurised main](riser.png)<br>A leak in the pressurised main |
| ![Curled plating under the dry arcade](rupture.png)<br>Curled plating under the dry arcade | ![Looking up from the cress beds](rotor.png)<br>Looking up from the cress beds |

## Greenglass Annex · Containment Decks

| Across the dock from the high crossing | In this wing |
|---|---|
| ![Across the dock from the high crossing](containment.png) | The dry dock runs beneath the containment window. Equalise the pressure on the work floor to start the impeller and open the central service door. |

| At rest | Running |
|---|---|
| ![Pressure sphere in its cradle](sphere.png)<br>Pressure sphere in its cradle | ![Three receivers under pressure](receivers.png)<br>Three receivers under pressure |
| ![Sample bench in the rear laboratory](bench.png)<br>Sample bench in the rear laboratory | ![Back along the inspection walk](catwalk.png)<br>Back along the inspection walk |

## R&D · Instrument Wells

| Looking south from the upper gantry | In this wing |
|---|---|
| ![Looking south from the upper gantry](spindle.png) | The spindle hangs between two banks of instruments. Start the test from the floor to turn the vanes and extend a bridge between the sampling piers. |

| At rest | Running |
|---|---|
| ![The prototype at rest](vanes.png)<br>The prototype at rest | ![Through the interferometer slit](slit.png)<br>Through the interferometer slit |
| ![Ignition wheel at the bronze clamps](clamps.png)<br>Ignition wheel at the bronze clamps | ![Crossing the extended bridge](bridge.png)<br>Crossing the extended bridge |

## Reproduce these views

Build [the native host](../building.md), install Pillow and run `python tools/choir_gallery.py build/atlas_host` from the repository root. Adjust the executable path for your build. All views use Hybrid, native sampling, Auto materials and Auto effects at tick 100. The manifest lists the camera coordinates, host arguments and PNG checksum for each frame.
