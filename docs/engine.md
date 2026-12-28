# Roof Atlas 009 · Engine notes

The [Tideworks branch](tideworks.md) reserves a 17,920-byte volume for a 32 × 20 × 56 side trip. Original districts keep their original strides and bounds. The renderer now stores 3,328 seven-byte face records by reusing strip storage when building the mesh. Native Windows workspace is 97,592 bytes. The face count covers merged voxel faces. Arched plates are submitted separately. The archive measurements below describe earlier builds.

The [materials preview](materials.md) adds a per-player finish selection and world-space surface sampling for Stone and Hybrid. The shared core defaults to Classic. The 009 browser and CYD adapters select automatic finishes at startup. The sections below describe the underlying 008 engine.

The test for a convincing room is simple. Approach a landmark, let a pier hide it, climb to another level and find it again. Animation should never drag a building along with the camera.

## What runs where

The [public API](../include/atlas.h) exposes a world, a controller, a line callback and a synchronous RGB565 strip sink. A host frame, a WebAssembly frame and a CYD frame use the same C++17 code. The original [browser study](concept.md) is preserved independently. It has a higher-resolution illustration and fixed views.

1. [World](../src/world.cpp) compiles one room at a time into a nibble-packed 32 × 12 × 32 material volume. Fixed 60 Hz ticks update pose, collision, ladders, the Hall lift, trigger state, archives, the local survey and progress. A portal loads the next district at its matching return portal. This uses discrete room transitions. Seeds determine side passages and some archive placements. The main architecture is authored.
2. [App](../src/app.cpp) handles single-contact movement, the look zone, actions, menus and portrait/landscape layout. A gesture begins outside the left fifth for drive and turn. The left fifth maps vertical displacement to pitch instead. Once a contact moves past its dead zone, it cannot trigger a tap. The board timestamps sampled edges so that a short drag ending within one frame still contributes simulation time. Labeled menu bands have three pixels of vertical padding and a larger hit area.
3. [Art](../src/art.cpp) emits colored segments in world space. Fixed anchors and local phase are independent of travel. Freeze art in the browser to inspect parallax. The simulation continues moving while the sculpture holds its phase. [Art notes](art.md) list the curves, color semantics and per-tier limits.
4. [Renderer](../src/render.cpp) merges coplanar visible cell faces into rectangles when geometry changes. It rotates by yaw and pitch, clips to the near plane and interpolates reciprocal depth for both convex faces and line endpoints. Invisible sides of opaque cells are rejected. Each strip keeps depth even in Neon. A wall therefore hides luminous segments on the other side. The renderer uses an ordinary depth bias for surface lines and a two-sample fringe with overlapping bands. Sculpture wires add light without writing opaque depth, so the back side of an open ring remains visible through it.
5. [Device adapter](../src/cyd.cpp) presents eight-row strips, samples touch on the independent bus and handles a two-record checkpoint journal. [Web bridge](../web/bridge.cpp) instead assembles a CPU framebuffer for the browser. [Host CLI](../tools/host.cpp) writes native pixel captures and replay traces.

### Styles and cost

Stone uses material colors, distance, world-space grain and mortar. Neon skips the solid texture calculation and draws colored edges over opaque dark faces. Hybrid adds lit architectural trim and glow to solid surfaces. All three use the same occlusion pass. The three firmware binaries select different initial styles. They share one renderer workspace and allow switching at runtime.

Auto selects third resolution for turns, half for travel and settling, and native at rest. The controller uses a 90 ms turn hold and 220 ms motion hold. Samples are replicated into a full portrait or landscape frame. Menu, atlas, journal and survey views bypass scene work. The board comparison command uses a fixed schedule for repeatability.

[Renderer 008](renderer-008.md) packs strip bounds into the existing face records, scans packed cells in axis order and reuses distance on constant-depth spans. The development build has a 6,144-byte volume, 2,304 cached face slots and 1,450 projected segment slots. The shared renderer workspace is 97,848 bytes in the native Windows build, including output staging. The ESP32 reports its actual size via `status`. The workspace is allocated once before display startup. A full 320 × 240 16-bit depth buffer alone would take 153,600 bytes. The [COM14 measurements](COM14-007.md) include the device workspace, internal heap, largest DMA allocation and task stack margin. The [008 hardware comparison](COM19-008.md) includes both boards, the settled live rates and three rooftop visits. The global renderer supports one synchronous render at a time.

### Extending a district

- Start from a known area in [the builder](../src/world.cpp). Keep walkable space and headroom around the entry, ladder shafts and switches. Trigger positions refer to feet. The camera sits 1.43 cells above them.
- Give each landmark a world anchor, scale and variant. Define shape and phase in the art emitter and add a conservative segment cost at each detail tier. Keep enough space in the feature and trigger arrays. Decorative wires have no collision. Geometry that changes traversal must update the packed map and its revision.
- Add movement checks from spawn, both portal approaches and each checkpoint. Exercise generated passages, both orientations and low detail. Regenerate the gallery only after the replay checks pass.
- Expanding beyond eight areas requires a new save schema, a larger visited mask, updated style accents, host and browser selectors and migration tests. Existing 006 save data is left alone.

## Verification boundaries

The [world tests](../tests/world_test.cpp) replay 70 historical simulation states and 32 original material configurations. They traverse eight districts with 16 seeds, including portal returns, ladders, switches and archive collection. The [render tests](../tests/render_test.cpp) exercise three styles, both rotations and four quality options. They check strip coverage, viewpoint reversal, short gestures across timer wrap, menu rendering, tier changes and a deliberately hidden sculpture. The [art tests](../tests/art_test.cpp) cover all 17 object types and 256 district patterns. The [browser tests](../tests/browser.py) exercise the actual compiled browser edition and original study. Each [firmware package](hardware.md) has 18 damage rejection tests.

The 006 comparison is at the simulation and map level. The 007 face renderer replaced the earlier ray marcher, so old ray counts, frame hashes and timings are not parity criteria for 007. The [007 hardware report](COM14-007.md) covers the 70-frame route, the rendering tiers and stationary-camera endurance. Neon reached 16.00 FPS at fixed third sampling in landscape. Sustained 15 FPS while interacting and 20–30 FPS for vector exploration remain goals. The [paired runner](hardware.md#parallel-sweeps) separates first-frame cost from warm frames. The browser, host and [CYD serial controls](hardware.md#serial-bench) can stage the rooftop with [preview.h](../include/preview.h). On the CYD this takes one temporary player allocation. The firmware suspends its save journal for the duration of a visit. Physical input response, saved-game recovery and long interactive traversals still need checks.

## Source lineage

- [CYD-WANDERER b46048e](https://github.com/techrote/CYD-WANDERER/tree/b46048e8c3b8885acfb4f4f5aa286b9c0021b315/experiments/voxel-frontiers-003) supplied the original Crown Return material layout, movement conventions, route and CYD wiring. The [field guide](worlds.md) documents reference verification.
- [CYD-VISI0NS afdc20e](https://github.com/techrote/CYD-VISI0NS/tree/afdc20eba2ef742ce39508fdb7b8ca43ad206b1d/src/population) supplied the visual references. The world-space artwork and camera here are implemented for free exploration.
- [Third-party notices](notices/) cover the firmware dependencies and board lineage. The two upstream repositories and their published releases remain independent.
