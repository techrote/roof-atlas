# Eight walks through Roof Atlas

You start in Resonance Hall, looking north along the nave. The ring hangs above
a low plinth you can walk around. The bridge is just behind you. Walk around
the ring to the far side, where a pink archive floats over a trail leading west
to a ladder. Follow the gold rungs to the upper floor. You can turn while
climbing, and a second action reverses the climb.

Go south along the high gallery and cross the bridge. The Harmonic Organ on
the far side controls the shutter downstairs. Activate it when **POWER**
appears. Follow the pulse to see where the shutter moved. The new opening
takes you directly to the room with two exits. It stays open when you return.

Every area has two archives. Walk close to collect them. Gold switch markers
turn green when powered. Approach a portal and use **TRAVEL**. Aqua goes
forward in the table, violet goes back. You can always reach the neighboring
areas. The switches open shortcuts and reveal how the floors fit together.

## Expedition 008 · Awaken the eight moons

Each district wakes one moon when you have found **both archives** and
powered **every switch** in that district. There are 16 archives and 10
switches. Three switches belong to the Undercroft. The other districts
each have one. Visit them in any order. The Atlas tracks which moons are
awake.

Start with Resonance Hall. Walk north around the torus to (16,24) for the
lower archive. Climb the west ladder and cross the bridge at (16,10) for
the upper archive. Activate the organ at (22,12). Once all three conditions
are met, the roof opens and a lift appears three cells south of the organ,
on the upper gallery at (22,9). Use **ASCEND**. A second action during
travel reverses the lift. **DESCEND** takes you back to the gallery.

### Journal and Atlas

Press **J** in the browser or choose **Journal** in the touch menu. The field note follows your progress. Each archive reveals a short passage on the corresponding floor. **Atlas** shows district progress. Tap a district to read its page, then choose **Travel** to move your checkpoint to its entrance or **Close** to resume without moving. The map and both journal screens pause the simulation.

On a survey map, white marks your position and heading, mint marks vertical routes, pink marks uncollected archives and gold marks mechanisms and portals. Only nearby terrain appears during a walk.

[Preview the roof](https://techrote.github.io/roof-atlas/#orrery) in a disposable session or see the [three renderers side by side](gallery/README.md).

### The Orrery

From the lift, face northwest across the open well. The walk around it has
eight resonators, one per district. Start at the north post and walk
clockwise to read them in the district order below. Each lit post marks
an awakened moon. The southern lectern at (16,14) lets you **CHECK ORRERY**
while any moon is asleep. When all eight are awake, return here and use
**CONDUCT**. This last action aligns the instrument and extends a glass
walk across the open well. You can approach the spindle, return downstairs
or continue exploring.

The plans cover roof cells x = 6 through 26, looking north. L marks the
lift, C the lectern and * a resonator. Each + marks a new walkable cell
after conducting. The central spindle remains solid.

~~~text
    FIRST ASCENT              AFTER CONDUCTING
    000011111111112222222     000011111111112222222
    678901234567890123456     678901234567890123456
29 |   #.#.........#.#   |   |   #.#.........#.#   |
28 |   ...............   |   |   ...............   |
27 |   .......*.......   |   |   .......*.......   |
26 |  .................  |   |  .................  |
25 | ....*.........*.... |   | ....*.........*.... |
24 |.....................|   |.....................|
23 |#.......     .......#|   |#.......+++++.......#|
22 |.......       .......|   |.......+++++++.......|
21 |......         ......|   |......+++++++++......|
20 |......   ###   ......|   |......+++###+++......|
19 |..*...   ###   ...*..|   |..*...+++###+++...*..|
18 |......   ###   ......|   |......+++###+++......|
17 |......         ......|   |......+++++++++......|
16 |.......       .......|   |.......+++++++.......|
15 |#.......     .......#|   |#.......+++++.......#|
14 |..........C..........|   |..........C..........|
13 | ....*.........*.... |   | ....*.........*.... |
12 |  .................  |   |  .................  |
11 |   .......*.......   |   |   .......*.......   |
10 |    ..............   |   |    ..............   |
09 |     ...........L.   |   |     ...........L.   |
08 |        ..........   |   |        ..........   |
~~~

## District guide

**Map coordinates** use (x, z) cell indices. East increases x, north increases
z. The map always points north. The lower floor is at height 1, the upper
gallery at 5 and the Orrery at 9. The ladder links 1 and 5. Only the
Resonance Hall lift links 5 and 9.

| Area | What to look for | Ladders | Switches |
|---|---|---|---|
| Resonance Hall | A vaulted nave, a suspended torus and a pulse running down the loom | (10,24) | (22,12) |
| Undercroft | Roof Atlas 006, including the stacked pump loft, rainwell and Crown Return | (8,7), (25,11), (25,23) | Upper (27,8), lower (21,12) and (27,25) |
| Neon Metropolis | Towers frame the back crossing. Follow the upper street north and circle east. | (10,14) | (22,12) |
| The Crossing | Cross a suspended bridge above the canal on the east side, then traverse the rear deck. | (22,23) | (10,12) |
| Topology Gardens | An upper ring surrounds a moving ribbon. Either side leads to the same platform. | (22,10) | (16,25) |
| The Loom | A high dogleg passes over the weaving chamber. Look for a short landing behind the artwork. | (16,25) | (12,10) |
| Resonant Garden | The canopy connects a pair of ladders. Find the harp off the main path. | (10,24), (21,26) | (22,12) |
| The Convergence | Two shafts and a balcony loop overlook the bloom. The onward portal returns to the Hall. | (10,24), (22,17) | (10,10) |

All switches outside the Undercroft are upstairs. In the Undercroft, the
first relay opens the lower return, the second lights the nave instrument,
and the pump opens the upper shutter across Crown Return. The portals here
are in the camp at (3,8) and pump chamber at (23,27). Elsewhere they are
south at (7,3) and (25,3).

### Resonance Hall · seed 1, shutter closed

The two plans share coordinates. Each dot represents a reachable cell center.
A blank is outside the walking route, including unsupported space and
isolated roofs. The in-game map reveals nearby cells as you walk.

~~~text
   LOWER                              UPPER
   00000000001111111111222222222233   00000000001111111111222222222233
   01234567890123456789012345678901   01234567890123456789012345678901
31 ################################   ################################
30 #..............................#   #                              #
29 #..............................#   #                              #
28 #..............................#   #                              #
27 #.....#.....#.......#.....#....#   #     #     #       #     #    #
26 #####......................#..##   #####                          #
25 ##..#......................##.##   ##  #    ...                   #
24 ##.......#L.....A..........#..##   ##  #    #L.                   #
23 ##..#.#...................##..##   ##  # #  ...              #    #
22 ###.#.......#.......#......#####   #####    ...#       #          #
21 ###.#..........................#   #        ...                   #
20 ###.#.........#####............#   #        ...                   #
19 ###.#.#.......#####.......######   ##### #  ...              #    #
18 ##............#####...........##   #####    ...                   #
17 ##............#####...........##   #####    ...                   #
16 ##..#.........#####........#..##   #####    ...                   #
15 #####.#...................###.##   ##### #  ...              #    #
14 #..........................##.##   #        ...                   #
13 #...........#.......#......##.##   #        ...#       #...       #
12 #####...........@..........##.##   #        ...         .S.       #
11 ##..#.#...................#...##   #     #  ...............  #    #
10 ##..#.........................##   #        .......A.......       #
09 ###.#......................#..##   #        ...............       #
08 ##..#.......#.......#......#####   #           #       #          #
07 #.....#...................#....#   #     #                   #    #
06 #........######===######.......#   #                              #
05 #..............................#   #                              #
04 #..............................#   #                              #
03 #.....#<.................>#....#   #     #                   #    #
02 #....#...#.............#...#...#   #                              #
01 #..............................#   #                              #
00 ################################   ################################
~~~

| Symbol | Meaning |
|---|---|
| @ | Initial position facing north |
| # | Solid cell at foot level |
| = | Shutter opened by the upstairs relay |
| L | Ladder |
| A | Archive |
| S | Switch |
| < and > | Previous and next portals |

## How the map compiler works

[world.cpp](../src/world.cpp) builds a single packed volume with 32 × 32
horizontal cells and 12 vertical layers. It stores two materials per byte
in x-fastest, then z, then y order. A single volume takes 6,144 bytes.
A room consists of solid boxes, carved spaces, a bounded list of visual
features and a separate list of interaction points. A sculpture can move
without moving a nearby wall. Solid floors, pillars and shutters are used
both for collision and for the renderer's mesh.

The main routes are authored. Each side wing in the seven new districts
contains three service chambers. A seeded generator chooses which two share
an interior tunnel and which has a hidden outside entrance. It varies the
tunnel lane, doorways, ceiling heights and lighting. In the six areas after
the Undercroft the low archive is also placed in a seed-selected chamber.
Rebuilding uses only the seed, area and progress flags, so a switch never
rearranges the puzzle. The Undercroft remains the original layout.

The simulation advances at 60 ticks per second. The body has radius 0.22
and height 1.65. Each tick splits travel into two steps, checking the body
and its support separately along each axis. Turning, strafing, looking and
forward drive are independent. Unsupported ledges block walking. Ladders
have a clear shaft and an explicit transition between heights.

### Checkpoints

The 128-byte version 1 record begins with RAT7 and stores the seed, area,
visited mask, per-area archive and switch flags, and the last safe pose. It
ends with a CRC-32. The current targets use little-endian 32-bit floats.
Loading validates flags, the record version, the checksum and whether the
restored pose fits. A bad pose causes the previous area to be reconstructed
without allocating a second map.

008 reads 007 checkpoints. An already attuned Hall will open its roof when
you return. A previously reserved byte at offset 48 stores the finale flag.
The remaining reserved bytes stay zero. A roof landing requires an attuned
Hall, and a finale requires all eight moons. Older 007 readers cannot load
roof landings or a completed finale. The original WANDERER cavern uses a
separate save format.

**Recover** returns to the last arrival, ladder or lift landing, activated
switch or successful conducting position.
Walking and collecting an archive do not move that checkpoint. The map's
nearby-cell visibility starts fresh on entry and load. Archive records,
visited areas and opened paths persist. A portal enters at its counterpart
with a safe facing. **Next Area** starts at that area's showcase viewpoint
and keeps expedition progress.

## Reproducing the checks

Run the native CMake test named **world_test**. The test executable uses
the live movement code, including the ladder action, rather than moving the
player directly between destination coordinates.

- A route planner checks that every trigger is reachable with the shutters
  closed. It turns and walks routes through the running simulation to power
  all relays, visit both archives, use both directions of travel, and reload
  a checkpoint. Coverage includes seeds 0 through 15 in all eight areas.
- A separate seed 32 circuit takes all eight forward exits, collects the 16
  archives, activates all 10 switches, reloads the campaign, conducts at
  the lectern, reloads on the roof and crosses the newly supported glass.
- The seven locked combinations of organ and archive state retain the
  seed 1 packed Hall fingerprints from 007. A completed Hall record from
  007 loads and saves byte for byte before the first lift ride.
- Roof checks include reversing the lift in both directions, recovering
  during descent, all eight resonators, the inactive lectern and rejection
  of unearned roof and finale records with valid CRCs.
- Recovery tests cover climb reversal, unsupported ledges, headroom,
  collisions, single-bit changes in every record byte and an invalid
  checkpoint inside the plinth even with a valid checksum.
- The baseline arrays in [world_test.cpp](../tests/world_test.cpp) were
  captured from [006 Cavern](https://github.com/techrote/CYD-WANDERER/blob/b46048e8c3b8885acfb4f4f5aa286b9c0021b315/experiments/voxel-frontiers-003/cavern/cavern.cpp)
  on the native host with floating-point contraction off. To regenerate the
  pose reference, reset the cavern and feed six ticks per frame using
  [atlasRouteInput](https://github.com/techrote/CYD-WANDERER/blob/b46048e8c3b8885acfb4f4f5aa286b9c0021b315/experiments/voxel-frontiers-003/platform/cavern_esp32/main.cpp).
  Record stateHash after each group of six. For the material reference, use
  the original 64-byte export, set byte 6 to n modulo 8 and byte 7 to
  integer n divided by 8 for n from 0 to 31. Refresh the original CRC,
  import the record and hash the individual material values using the
  traversal and FNV-1a function in the test.

These are checks of the original 70-step simulation trace and 32 material
fields. The renderer, projection, artwork and touch layer have their own
tests. No ESP32 frame rate or physical display result follows from this
host trace.
