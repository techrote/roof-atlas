# Resonance Hall · Original concept study

[Open the interactive study](https://techrote.github.io/roof-atlas/concept.html) · [Play Roof Atlas](https://techrote.github.io/roof-atlas/index.html) · [Browse the study source](../web/concept.html)

This is the first browser presentation of Resonance Hall. It explored a design question before the playable engine existed. Would a traveler recognize the same room from the floor, from the bridge and on the way back?

Start with **Hybrid**, **Lower nave** and **Torus Nexus**. Switch to the **High bridge** to see the ring from above. The **Return aisle** looks back across the room, with the bridge visible behind the sculpture.

| Control | Choices |
|---|---|
| Rendering style | Stone, Neon, Hybrid |
| Viewpoint | Lower nave, High bridge, Return aisle |
| Landmark | Torus Nexus, Fourier Loom, Lissajous Bloom, Harmonic Organ |

These 36 combinations share one perspective drawing of the hall. Look at how the plinth, pillars and roof ribs frame each landmark. The study uses a fixed 840 × 480 canvas with browser-rendered geometry, depth and glow. It has three fixed cameras. For free movement, touch controls and linked areas, use the [playable explorer](https://techrote.github.io/roof-atlas/index.html).

## Preserving the study

The [standalone page](../web/concept.html) contains the original drawing routine and controls. You can download it and open it directly in a modern browser. It needs no build step, web server, external libraries or network connection to draw the scene. When browser storage is available, it remembers the three selections independently of the explorer’s save data. The footer links lead to the hosted project when viewed on GitHub Pages.

The study records the original visual direction. The playable engine has its own [world-space artwork](art.md), layouts and camera. Use the engine’s captures and device measurements for rendering and performance comparisons.
