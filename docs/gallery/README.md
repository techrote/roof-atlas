# Field gallery

[Play the explorer](https://techrote.github.io/roof-atlas/) · [Original concept](https://techrote.github.io/roof-atlas/concept.html) · [Capture manifest](manifest.json)

These are software renders from the native C++ engine with seed 1 and native sampling. Each style uses the same world state and camera in its row. All stills preserve the RGB565 output as PNG. The motion sample uses a GIF palette and a fixed playback clock. None of these are photographs or CYD timing results.

## Resonance Hall in motion

![Lateral walk and reversal](walk.gif)

The camera moves left and turns toward the ring, then reverses and looks up. The [input sequence](../../tests/bridge-walk.txt) drives the simulation at three ticks per frame.

## Three viewpoints

| View | Stone | Neon | Hybrid |
|---|---|---|---|
| Lower nave | ![Lower nave, Stone](lower-nave-stone.png) | ![Lower nave, Neon](lower-nave-neon.png) | ![Lower nave, Hybrid](lower-nave-hybrid.png) |
| High bridge | ![High bridge, Stone](high-bridge-stone.png) | ![High bridge, Neon](high-bridge-neon.png) | ![High bridge, Hybrid](high-bridge-hybrid.png) |
| Return aisle | ![Return aisle, Stone](return-aisle-stone.png) | ![Return aisle, Neon](return-aisle-neon.png) | ![Return aisle, Hybrid](return-aisle-hybrid.png) |

## Landscape

| View | Stone | Neon | Hybrid |
|---|---|---|---|
| Resonance Hall | ![Resonance Hall, Stone](resonance-hall-stone.png) | ![Resonance Hall, Neon](resonance-hall-neon.png) | ![Resonance Hall, Hybrid](resonance-hall-hybrid.png) |
| Undercroft | ![Undercroft, Stone](undercroft-stone.png) | ![Undercroft, Neon](undercroft-neon.png) | ![Undercroft, Hybrid](undercroft-hybrid.png) |
| Neon Metropolis | ![Neon Metropolis, Stone](neon-metropolis-stone.png) | ![Neon Metropolis, Neon](neon-metropolis-neon.png) | ![Neon Metropolis, Hybrid](neon-metropolis-hybrid.png) |
| The Crossing | ![The Crossing, Stone](the-crossing-stone.png) | ![The Crossing, Neon](the-crossing-neon.png) | ![The Crossing, Hybrid](the-crossing-hybrid.png) |
| Topology Gardens | ![Topology Gardens, Stone](topology-gardens-stone.png) | ![Topology Gardens, Neon](topology-gardens-neon.png) | ![Topology Gardens, Hybrid](topology-gardens-hybrid.png) |
| The Loom | ![The Loom, Stone](the-loom-stone.png) | ![The Loom, Neon](the-loom-neon.png) | ![The Loom, Hybrid](the-loom-hybrid.png) |
| Resonant Garden | ![Resonant Garden, Stone](resonant-garden-stone.png) | ![Resonant Garden, Neon](resonant-garden-neon.png) | ![Resonant Garden, Hybrid](resonant-garden-hybrid.png) |
| The Convergence | ![The Convergence, Stone](the-convergence-stone.png) | ![The Convergence, Neon](the-convergence-neon.png) | ![The Convergence, Hybrid](the-convergence-hybrid.png) |

## Portrait

| View | Stone | Neon | Hybrid |
|---|---|---|---|
| Resonance Hall | ![Resonance Hall, Stone](resonance-hall-stone-p.png) | ![Resonance Hall, Neon](resonance-hall-neon-p.png) | ![Resonance Hall, Hybrid](resonance-hall-hybrid-p.png) |
| Undercroft | ![Undercroft, Stone](undercroft-stone-p.png) | ![Undercroft, Neon](undercroft-neon-p.png) | ![Undercroft, Hybrid](undercroft-hybrid-p.png) |
| Neon Metropolis | ![Neon Metropolis, Stone](neon-metropolis-stone-p.png) | ![Neon Metropolis, Neon](neon-metropolis-neon-p.png) | ![Neon Metropolis, Hybrid](neon-metropolis-hybrid-p.png) |
| The Crossing | ![The Crossing, Stone](the-crossing-stone-p.png) | ![The Crossing, Neon](the-crossing-neon-p.png) | ![The Crossing, Hybrid](the-crossing-hybrid-p.png) |
| Topology Gardens | ![Topology Gardens, Stone](topology-gardens-stone-p.png) | ![Topology Gardens, Neon](topology-gardens-neon-p.png) | ![Topology Gardens, Hybrid](topology-gardens-hybrid-p.png) |
| The Loom | ![The Loom, Stone](the-loom-stone-p.png) | ![The Loom, Neon](the-loom-neon-p.png) | ![The Loom, Hybrid](the-loom-hybrid-p.png) |
| Resonant Garden | ![Resonant Garden, Stone](resonant-garden-stone-p.png) | ![Resonant Garden, Neon](resonant-garden-neon-p.png) | ![Resonant Garden, Hybrid](resonant-garden-hybrid-p.png) |
| The Convergence | ![The Convergence, Stone](the-convergence-stone-p.png) | ![The Convergence, Neon](the-convergence-neon-p.png) | ![The Convergence, Hybrid](the-convergence-hybrid-p.png) |

## Rebuild

Install Pillow and run the [gallery builder](../../tools/gallery.py) with the path to the native executable. The [build guide](../building.md) includes platform-specific examples.
