# Roof Atlas

[**Play in your browser**](https://techrote.github.io/roof-atlas/) · [Original Resonance Hall presentation](https://techrote.github.io/roof-atlas/concept.html) · [Render gallery](docs/gallery/README.md) · [Builds and CI](https://github.com/techrote/roof-atlas/actions/workflows/build.yml)

A small first-person exploration engine for the classic 4 MiB ESP32 CYD. Walk through eight connected worlds, climb above the rooms you entered, activate machines and find 16 archives. Stone, Neon and Hybrid share a single collision map and camera. Change styles in the middle of a walk.

| Stone · Lower nave | Neon · Return aisle | Hybrid · High bridge |
|---|---|---|
| ![Stone](docs/gallery/lower-nave-stone.png) | ![Neon](docs/gallery/return-aisle-neon.png) | ![Hybrid](docs/gallery/high-bridge-hybrid.png) |

**007 · Development build.** The browser runs the C++ engine compiled to WebAssembly. The images above are native host renders. See the [physical benchmark and endurance report](docs/COM14-007.md) for the Hybrid firmware on classic CYD hardware. [Roof Atlas 006](https://github.com/techrote/CYD-WANDERER/releases/tag/roof-atlas-orientation-006) remains available separately.

### On the classic CYD

In Resonance Hall, **Neon** led the 70-frame landscape Auto route at **9.40 FPS**, followed by **Stone at 7.86** and **Hybrid at 7.08**. These are render rates including LCD transfer. The 30-minute live test on COM14 recorded zero dropped simulation steps and stable free heap across all six style and orientation combinations. The owner confirmed the appearance and motion in portrait and landscape. A second board on COM19 matched all three landscape Auto rates within 0.02% in a separate paired check. Physical touch response and saved-game recovery remain open checks.

## First walk

Start in **Resonance Hall**. Go around the plinth and find the suspended pink archive on the far side. Follow the path to the gold ladder on your left. Climb, cross the bridge and power the Harmonic Organ. Follow the illuminated cable to see what changed below.

| Action | Browser | Touchscreen |
|---|---|---|
| Walk and turn | W/S and A/D or left/right arrows | Drag vertically and horizontally, then release to brake |
| Strafe | Q/E | Turn and walk |
| Look up or down | Up/down arrows | Start a vertical drag in the left fifth of the screen |
| Climb, activate or travel | Space | Tap when the action appears |
| Map and menu | M and Esc | Tap away from an object, or hold and release, then choose Map |
| Rotate or level the view | R or C | Choose Rotate or Level |
| Resume from a checkpoint | Recover | Menu → Recover |

Use **Next area** in the menu or pick a destination in the browser atlas for a direct jump. The portals near each entrance also connect all eight areas on foot. In the browser each seed keeps separate progress in local storage. On the CYD, checkpoints use two verified records in a dedicated namespace.

## Two ways to see the project

- [Interactive concept](docs/concept.md) preserves the original fixed-camera presentation with four sculptures and all 36 combinations of viewpoint, subject and finish. The [standalone study](web/concept.html) works offline without a build.
- [Playable explorer](docs/building.md) adds free movement, real occlusion, survey maps, two floors, procedural passages, shortcuts and saved progress. The browser and device share the same art, simulation and renderer. The browser defaults to native sampling. The CYD starts in Auto.

| Topology Gardens | The Loom | The Convergence |
|---|---|---|
| ![Moebius ribbon](docs/gallery/topology-gardens-neon.png) | ![Fourier weave](docs/gallery/the-loom-hybrid.png) | ![Lissajous bloom](docs/gallery/the-convergence-neon.png) |

## Documentation

- [Field guide, maps and area coordinates](docs/worlds.md)
- [Art families, interaction markers and detail limits](docs/art.md)
- [Architecture, source lineage and verification](docs/engine.md)
- [Native builds, host replay, gallery and offline browser build](docs/building.md)
- [ESP32 hardware, firmware packaging, rollback instructions and benchmark](docs/hardware.md)
- [Measured frame times, memory and endurance](docs/COM14-007.md) · [Parallel sweeps](docs/hardware.md#parallel-sweeps)
- [All 57 native views and a recorded walk](docs/gallery/README.md)

## Build the host edition

~~~sh
cmake -S . -B build/native -DCMAKE_BUILD_TYPE=Release
cmake --build build/native --config Release --parallel
ctest --test-dir build/native -C Release --output-on-failure
~~~

The native executable produces frames and replays. Use the [browser edition](https://techrote.github.io/roof-atlas/) for real-time play. The [CI workflow](.github/workflows/build.yml) also packages portable browser files and development firmware. Read the [hardware guide](docs/hardware.md) before using any image. A full image replaces everything on the device.
