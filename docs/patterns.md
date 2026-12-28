# Surface patterns

Start with a silhouette large enough to read across a courtyard. The arches in `pane`, for example, carry the shape of a window. Dark bars separate the panes, then a pair of bright streaks catches the eye at close range. Grain only breaks up the flat areas. This order keeps the shapes distinct as the camera moves away.

## Sampling a tile

Select a motif with `sample = PATTERNS[name]` from the [pattern library](../tools/patterns.py). Each call to `sample(x, y, seed)` returns one integer light sample. A value of 8 leaves the surface shade unchanged, 0 cuts a deep seam and 15 picks out a bright edge. The [pack manifest](../materials/packs.json) supplies the color, contrast, seed and scale. The same carving can appear in several materials.

Each axis has 32 distinct sample positions. Sample 32 wraps to 0, including on paths and interpolated fields. On a wall, x runs horizontally and y increases **upward**. Put row 31 at the top of a swatch. On horizontal faces the axes follow world X and Z. A repeat of 1 spans one world cell, while 2 spans two cells on each axis. Use 2 for broad elements such as windows or tree roots.

## Motif guide

| Key | What to look for | Suggested placement |
| --- | --- | --- |
| `ashlar` | Three staggered courses of dressed stone | Long walls, joints horizontal |
| `flagstone` | Cut corners meeting at diamond keystones | Paving and landings |
| `fluted` | Three concave reeds under a stepped capital | Upright pilasters |
| `brass` | Four fasteners around a brushed inset panel | Doors or machinery |
| `patina` | Bright rims around islands of oxidized metal | Aged cladding, any direction |
| `pane` | Twin pointed windows with folded reflections | Upright façades |
| `inlay` | Concentric diamonds and short crossbars | Thresholds and trim |
| `basalt` | Irregular volcanic columns split by dark cracks | Broken stone, any direction |
| `lichen` | Pale scalloped margins on spreading colonies | Damp rock, any direction |
| `circuit` | Stepped traces joining drilled pads | Equipment walls or paths |
| `lattice` | Crossed diagonal bars over alternating diamonds | Grilles and screens |
| `etched` | Paired Greek key bands | Horizontal friezes |
| `weave` | Alternating strips passing over and under | Woven panels or mats |
| `scaled` | Offset rows of overlapping curved plates | Cladding, rounded tips down |
| `marble` | Broken diagonal veins through broad swirls | Polished floors or walls |
| `ripple` | Two wavefronts crossing in bright arcs | Reflective surfaces |
| `crystal` | Diamond facets with alternating light planes | Glass or jewel settings |
| `roots` | A heavy winding stem with fine branching tendrils | Vertical walls |
| `canopy` | Overlapping pointed leaves with split veins | Upright foliage |
| `sundial` | Compass rose with a ring of division marks | Plinths and landings |
| `starfield` | Four bright flares among scattered points | Dark ceilings or recesses |
| `ceramic` | Four-petal rosettes with small square corner stones | Glazed paving and borders |
| `conduit` | Paired pipes with staggered collars | Vertical service shafts |
| `slate` | Undulating layers broken by fine clefts | Rock faces, strata horizontal |

## Floodline

The [colour chart](finishes/tiles.png) shows the nine surfaces together in pack 7. Look for wear where a building traps water. Rust starts under the fasteners and follows the edge of the joint. Dirt creeps up from the sill, leaving a bright pane above it. Across the street the contrast separates the occupied rooms from the blue glass.

| Key | What to look for | Placement in Floodline |
| --- | --- | --- |
| `concrete` | Form ties and crumbling lower edges | Rock walls, two cells per slab |
| `oilglaze` | Thin bright rims around oil crossing the grout | Tile, square ceramic courses |
| `rivets` | Paired fasteners with rust blooms below | Brass, vertical plate joints |
| `cladding` | Folded ribs with corrosion at the base | Rib, vertical folds over a horizontal flashing |
| `runoff` | A wash under a lintel trailing down in streaks | Copper, upright two-cell panels |
| `smoked` | Branching scratches under angled reflections | Glass, one framed window per cell |
| `crossing` | Worn ochre stripes with gaps in the paint | Path, stripes parallel to world X |
| `asphalt` | Saw-cut repairs over sealed cracks | Dark, two-cell patches on roads |
| `occupied` | Warm asymmetric panes, a blind and dirty sill | Moss, one lit window per cell |

## Salt Choir

In [Salt Choir](salt-choir.md), Keelworks adds five motifs for the instrument rooms and laboratories. Look for slotted `grate` panels, folded `channel` sections, ceramic `labdoor` inserts, reflected light on `laminate` glass and the bright veins of `frond`.

Rootbound adds nine motifs for Grow Ladder. The ship uses the darker samples in the rough metal and paving to show wet green growth, while the higher samples pick out dry rust and flaking edges. The texture data remains four bits per sample.

| Key | What to look for | Placement in Rootbound |
| --- | --- | --- |
| `ironwood` | Paired fasteners and branching creepers | Retaining plates |
| `spall` | Chipped corners and cracks between courses | Walk stones |
| `collar` | Offset tank straps, one surviving fastener | Brass fittings |
| `splines` | Worn flutes under a broken rust crust | Rolled iron piers |
| `blister` | Curled paint around rust pits | Copper pipes |
| `bottle` | Split reflections and algae near the frame | Glass |
| `tread` | Scuffed bars and deep slots | Freight walk |
| `taproot` | Fibres following the grain | Dark lining |
| `spores` | Pale rims around interlocking lobes of lichen | Moss |

### Oxide

Oxide covers the Grow Ladder machinery with long runs of enamelled steel. The [light ramps](../include/textures.h) map the same four-bit relief to several colours within a material. Deep cuts show the underside of the enamel, pits reveal the orange oxide layer and the highest edges catch pale light. Level 14 uses the pigment in the pack manifest. The renderer builds this palette before drawing the faces, so the pixel loop keeps its original lookup.

| Key | What to look for | Placement in Oxide |
| --- | --- | --- |
| `bulkhead` | Upright laps and rust below sunken rivets | Rolled hull |
| `dockplate` | Chipped enamel and scratches along a weld | Landings |
| `flange` | Crumbling lip above streaks of orange | Brass trim |
| `girder` | Deep folds framing dark petrol enamel | Vertical supports |
| `condenser` | Two diameters of pipe sharing a collar | Copper lines |
| `sluice` | Bright rivulets on wet glass | Tanks and pools |
| `catwalk` | Transverse open treads between runners | Walkways |
| `bitumen` | Pale deposits under curled waterproofing | Service hollows |
| `algae` | Tangled strands of pondweed | Moss |

## Building and checking changes

All drawing runs offline in standard Python. Integer coordinates, a fixed wave table, integer square roots and a seeded coordinate hash keep the results independent of platform math libraries and sampling order. The [compiler](../tools/texture_pack.py) makes 16, 8 and 4 pixel levels directly from the 32 pixel source by averaging square blocks and rounding halves up. It packs the left sample into the low nibble of each byte. The four levels use 680 bytes per unique motif, or 38,080 bytes for all 56 shared across the packs. Air, Dormant and Power keep their own rendering.

From the repository root, run the following after an edit.

```sh
python tests/test_patterns.py
python tools/texture_pack.py
python tools/texture_pack.py --check
```

With Pillow installed, refresh the chart with `python tools/material_chart.py` and verify the pixels with `python tools/material_chart.py --check`.

The [tests](../tests/test_patterns.py) check signed repeat coordinates, seed variation, tone limits, contrast at all four sizes and reference hashes for four seeds. For an intentional art change, inspect a two-by-two repeat and the reduced sizes before updating those hashes. Check that paths meet across boundaries, the large shape survives at 8 pixels, and the texture leaves room for the brighter interaction cues.
