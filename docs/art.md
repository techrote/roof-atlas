# Reading the light

Walk around the ring in Resonance Hall. From the floor you can look through the opening. From the bridge you can see how the ribs wrap around the back. The bright section moves along the rim while the ring's center, tilt and silhouette stay fixed.

The [VISI0NS Prism atlas](https://github.com/techrote/CYD-VISI0NS/blob/main/docs/fx-atlas/release-2026-12/prism.md) supplied the motifs. Roof Atlas builds fresh curves at fixed positions in the playable world. A camera can approach from any direction, stop and reverse. The names below refer to the art families in that atlas.

| Area | What to look for | Inspiration |
|---|---|---|
| Resonance Hall | Torus Nexus above the plinth, Harmonic Organ in the gallery and a celestial Orrery on the roof | Prism Topologies, Harmonic Sculptures, Harmonic Weaves and an original astronomical instrument |
| Undercroft | A small Phyllotaxis Crown rising through the rainwell, with leaves arranged at the golden angle | Resonant Sculptures |
| Neon Metropolis | Illuminated setbacks around a central tower and an orbiting band around the spire | Neon Architecture, Light Megastructures |
| The Crossing | Stacked octagonal terraces and paired suspension cables hanging above real decks | Neon Arcades |
| Topology Gardens | A single half-twist in the Möbius ribbon, plus a spherical rosette in the distance | Prism Topologies, Harmonic Weaves |
| The Loom | Two Fourier ribbons woven in three dimensions and a second sheet of standing waves | Harmonic Weaves |
| Resonant Garden | A rippling Chladni lattice, a harp with vibrating strings and the radiating petals of the lotus vault | Resonant Sculptures, Neon Architecture |
| The Convergence | Lissajous Bloom, a second crown and opposing tilted rings. The bloom expands when the mechanism is restored | Harmonic Sculptures, Resonant Sculptures, Prism Topologies |

## The roof of Resonance Hall

Restore the Hall mechanism and find both archives. On the gallery, look for a bright ring and two rising chevrons near the Harmonic Organ. Ride the lift to the roof. The chevrons point down at the upper landing.

The roof is both an observation deck and a record of the expedition. Six constellations hang beyond the balcony. The central spindle carries a small sun, two turning hoops and a tilted brass dial. Look down into the open well to see the ring from the Hall below.

Each district you attune makes three changes.

- A notch on the dial becomes a revolving moon with a trail.
- A crystal lights above its station on the balcony. Read the stations clockwise from north in the order of the table above.
- A short mark on the lectern grows into a full bar. Read these left to right as you approach from the south.

When all eight bars are tall, inward-pointing gold chevrons appear. Use **Conduct** to join the moons to the sun with eight pulsating petals. The lit stations trace an octagon, the well gains a walkable floor and you can approach the spindle.

To compare the stages from the same position, use the native host's staged preview. Values 1–8 light the corresponding number of districts in sequence. Stage 9 issues the final action. These commands render stills from disposable preview states.

```sh
atlas_host first-moon.ppm 0 2 --orrery 1 --ticks 170
atlas_host ready.ppm 0 2 --orrery 8 --ticks 170
atlas_host aligned.ppm 0 2 --orrery 9 --ticks 170
```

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

The aligned instrument itself emits 221, 461 or 793 segments at those tiers. The balcony, sky, markers and distant objects share the remaining allowance. The instrument and the Torus Nexus each have a simpler form for glimpses through the light well. All strokes feed the existing projection and depth pass.

## Regression checks

After configuring the native build, run the [landmark test](../tests/art_test.cpp).

```sh
cmake -S . -B build/native
cmake --build build/native --config Release --target art_test
ctest --test-dir build/native -C Release -R art_test --output-on-failure
```

It exercises all seventeen object types, all eight areas, six seeds, three detail levels and all styles. Checks include finite coordinates, color and energy ranges, bounded output, animation versus stationary geometry, camera independence at a fixed detail level, changing restoration state, replay and tick wrap boundaries. The Orrery tests isolate all 256 combinations of district flags, then visit the 128 combinations that include Resonance Hall and check when Conduct succeeds. Compare rendered views separately for clipping, line brightness and visibility around corners.
