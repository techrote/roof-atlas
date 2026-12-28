# A field guide to the nine finishes

[Walk the districts](worlds.md) · [Pattern library](patterns.md) · [Pack definitions](../materials/packs.json)

Choose **Stone** for a close look at the surfaces or **Hybrid** to see
the sculptures light up against them. Tap **Pack** at the top of the menu
to cycle through Classic, Auto and the nine finishes. **Classic** keeps
the original 008 palette. **Neon** keeps its wireframe treatment under
every selection.

**Auto** follows the district. On the lift in Resonance Hall the palette
changes halfway up, as you leave the brass galleries for the open sky.
A fixed pack lets you carry a favourite finish through the whole expedition.

| Host option | Finish | Auto location | Where to look |
|---|---|---|---|
| `--pack 2` | **Sunken Brass** | Resonance Hall, Undercroft | Look down from the bridge at the cool fluted ribs and warm ashlar. In the tunnels, follow the mint inlay through the bolted brass frames. |
| `--pack 3` | **Arc Light** | Neon Metropolis, The Crossing | Cobalt circuits climb the towers between rows of blue windows. Orange lattice marks the canal edges against the cool ceramic pavement. |
| `--pack 4` | **Verdigris** | Topology Gardens, Resonant Garden | Follow the yellow-green lichen through the roots. Look up at the scales on the columns and the leaves along the high walk. |
| `--pack 5` | **Silk Engine** | The Loom, The Convergence | The weave runs broad across plum walls and tightens on the rose ribs. Cyan conduits lead across veined marble. Look for ripples beneath the bloom. |
| `--pack 6` | **Midnight Dial** | The Orrery | Before conducting, look down at the brass sundials around the well. Ivory inlays cross a field of blue stars. After conducting, crystal facets fill the opening. |
| `--pack 7` | **Floodline** | Tideworks | Look for rust on the elevated mains, repaired asphalt and warm panels in the inhabited piers. |
| `--pack 8` | **Keelworks** | Greenglass Annex, Instrument Wells | Look past the hatches for pale ceramic panels, steel channels and the angled highlights on the glass. |
| `--pack 9` | **Rootbound** | Manual selection | Check the leaking fasteners on the tank straps, flaking pipe paint and moss along the cracked paving. |
| `--pack 10` | **Oxide** | Grow Ladder | Follow the silver treads past the scratched landing plates. Look for running rust under the flanges and chipped enamel on the rolled steel walls. |

## Compare one view

Use the [native host](building.md) to hold the camera, tick and style
steady. In these commands `--pack 0` selects Classic and `--pack 1`
selects Auto. The third view shows the sundials from the southern rim.

~~~sh
build/native/atlas_host bridge.ppm 0 2 --pack 0 --pose 14.3 5 10.2 0.26 -0.19 --ticks 100
build/native/atlas_host brass.ppm 0 2 --pack 1 --pose 14.3 5 10.2 0.26 -0.19 --ticks 100
build/native/atlas_host dial.ppm 0 0 --pack 1 --orrery 3 --pose 15.5 9 12.5 0.26 -0.52 --ticks 100 --portrait
build/native/atlas_host cascade.ppm 0 2 --pack 1 --wing 1 --pose 15.5 5 8.5 0.17 0.06 --ticks 70
build/native/atlas_host valve.ppm 0 2 --pack 10 --wing 1 --pose 15.5 1 21.5 0 0 --ticks 70
build/native/atlas_host rootbound.ppm 0 2 --pack 9 --wing 1 --pose 15.5 1 21.5 0 0 --ticks 70
~~~

The cascade shows the automatic Oxide selection. The last two views
compare Oxide with Rootbound at the same valve. Check the dark
gaps in the treads under the arrows and the streaks on each girder.
The [chart](finishes/tiles.png) shows the base pigments under even light.
The rendered scene also shows the coloured shadows, rust and glints
from the [Oxide palette](../include/textures.h).

## Retune a finish

Edit one material in [packs.json](../materials/packs.json). Each of the
nine editable surfaces has a pattern, a base colour, a repeat distance
and a contrast. `Air`, `Dormant` and `Power` stay under engine control so
mechanisms keep their signals. The nine entries in `districts` follow
the eight districts in guide order, then the roof.

* Use `repeat: 2` for a pattern spanning two world cells, such as a course
  of ashlar. Choose `repeat: 1` to fit a whole dial on a single block.
* Keep broad floors quiet. Start at contrast 4 or 5 and reserve 7 or 8
  for details such as circuits on a dark tower. Check the route in Stone
  before adding Hybrid's bright edges.
* Compare the same pose at native resolution and `--quality 1`. Look
  along a path at a shallow angle, then repeat in portrait. The trail
  should remain visible when distant pattern details fade.

Run `python tools/texture_pack.py`, verify with
`python tools/texture_pack.py --check`, then rebuild the host. All nine
finishes share 56 patterns. Changing a colour or reusing a
pattern costs no extra tile storage.
