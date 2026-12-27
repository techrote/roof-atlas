# Reading the light

Walk around the ring in Resonance Hall. From the floor you can look through the opening. From the bridge you can see how the ribs wrap around the back. The bright section moves along the rim while the ring's center, tilt and silhouette stay fixed.

The [VISI0NS Prism atlas](https://github.com/techrote/CYD-VISI0NS/blob/main/docs/fx-atlas/release-2026-12/prism.md) supplied the motifs. Roof Atlas builds fresh curves at fixed positions in the playable world. A camera can approach from any direction, stop and reverse. The names below refer to the art families in that atlas.

| Area | What to look for | Inspiration |
|---|---|---|
| Resonance Hall | Torus Nexus above the central plinth, Harmonic Organ in the upper gallery and a cable that lights toward the shutter | Prism Topologies, Harmonic Sculptures, Harmonic Weaves |
| Undercroft | A small Phyllotaxis Crown rising through the rainwell, with leaves arranged at the golden angle | Resonant Sculptures |
| Neon Metropolis | Illuminated setbacks around a central tower and an orbiting band around the spire | Neon Architecture, Light Megastructures |
| The Crossing | Stacked octagonal terraces and paired suspension cables hanging above real decks | Neon Arcades |
| Topology Gardens | A single half-twist in the Möbius ribbon, plus a spherical rosette in the distance | Prism Topologies, Harmonic Weaves |
| The Loom | Two Fourier ribbons woven in three dimensions and a second sheet of standing waves | Harmonic Weaves |
| Resonant Garden | A rippling Chladni lattice, a harp with vibrating strings and the radiating petals of the lotus vault | Resonant Sculptures, Neon Architecture |
| The Convergence | Lissajous Bloom, a second crown and opposing tilted rings. The bloom expands when the mechanism is restored | Harmonic Sculptures, Resonant Sculptures, Prism Topologies |

## Wayfinding

- Look for rungs along a shaft. Approach the shaft and use the interaction control to climb.
- A diamond above a solid block marks a mechanism. A floating diamond marks an archive. After discovery or restoration the marker shrinks and turns green.
- At a portal the floor chevrons point into a peaked opening. Neon and Hybrid distinguish the onward portal in aqua and the previous area in violet. The map and interaction prompts remain useful in Stone.
- The suspended lights are decoration. Solid plinths, bridge decks and shutters occupy the same cells for every style. The cables and plasma ribbons have no collision.

## Authoring a landmark

1. Place solid geometry and leave enough air for the object. Add a feature in [the world builder](../src/world.cpp) with its center in world coordinates and size in cells. Place the main sculpture first. The renderer favors its detail over secondary ornaments.
2. In [the art pass](../src/art.cpp), define curves in local space using `point` or `radial`. Scale is a multiplier for these dimensions. For a bridge use the deck center at walking height and half the span as scale. Variant 0 spans X, variant 1 spans Z. The two cables are 1.43 cells either side of the centerline. Variant 1 mirrors the ring's tilt.
3. Emit complete strokes in world space. An integer phase of 65,536 units covers a full turn. The renderer supplies the animation tick. Leave camera transforms, line clipping, software depth tests and glow to [the renderer](../src/render.cpp).
4. Set conservative segment counts for each tier in the cost table. Keep nonmoving landmarks recognizable when lowering detail. The art pass rejects objects wholly behind the camera, thins distant meshes and draws optional side-room lanterns last. It selects a coarser complete mesh or skips the ornament if the current budget is insufficient.

The three art ceilings are 450, 800 and 1,250 emitted segments per frame including wayfinding. The first 150 are available to interaction markers, with unused capacity going back to decoration. Projection and screen clipping may reduce the visible count. These are algorithm limits, not estimates of device frame rate.

## Regression checks

After configuring the native build, run the [landmark test](../tests/art_test.cpp).

```sh
cmake -S . -B build/native
cmake --build build/native --config Release --target art_test
ctest --test-dir build/native -C Release -R art_test --output-on-failure
```

It exercises all sixteen object types, all eight areas, six seeds, three detail levels and all styles. Checks include finite coordinates, color and energy ranges, bounded output, animation versus stationary geometry, camera independence at a fixed detail level, changing restoration state, replay and tick wrap boundaries. Compare rendered views separately for clipping, line brightness and visibility around corners.
