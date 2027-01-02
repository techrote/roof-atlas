# Field visits · Roof Atlas 010

[Portable browser](../../evaluation/5c37f40/Salt-Choir-010-web.zip) · [27-second tour](field-visits/tour.mp4) · [Experimental CYD builds](../../evaluation/README.md) · [Source](https://github.com/techrote/roof-atlas/tree/5c37f408e1c93278a0c0bb4d96e564093364b139) · [CI](https://github.com/techrote/roof-atlas/actions/runs/53219303420) · [Measurements](field-visits.json)

The [canopy update](canopy.md) reached 14.55 FPS in Native and 18.84 FPS in Half Weave at Monsoon Crown on COM14. The measurements below describe the first Field Visits build.

Extract the browser ZIP, open **index.html** and select a place by name. On a CYD hold still to open the menu, then hold **Level** for Field Visits. The switches change physical crossings. Each visit resets on departure and leaves your expedition checkpoint intact. The [optional local map tool](local-map.md) uses assets you supply separately.

| Monsoon Crown | Night Mangrove | Heliograph |
|---|---|---|
| ![Walkway under the falls](field-visits/monsoon.png) | ![Boardwalk under roots](field-visits/mangrove.png) | ![Eclipse over the salt flats](field-visits/heliograph.png) |

**Monsoon Crown** has four heights. At the falls, turn left. Take the inner lift down to the hollow under the weir, or ride the outer lift up. Go north, winch the bridge into place and double back a few steps. Cross east and take the lift up to look back over the canopy. The exit is behind the starting point.

**Night Mangrove** follows a lamp line over black water. Walk under the roots, turn west and take the lift up. Light the beacon in the north, cross the raised bridge and descend on the east side. Go north again and turn west to find the last lift. The far shrine has its own exit.

**Heliograph** uses a long clear sightline through two observation rings. Take the west lift and follow the gold stripe north. Align the mirrors, walk back through the lens and descend on the east side. The sun and the sky are distant. The rings, piers and crossing have depth.

The pictures are browser captures. The silent tour uses nine scripted camera moves through walkable positions in the host Hybrid renderer. Its 30 FPS playback is independent of board speed. [Route tests](../../tests/field_test.cpp) use normal movement, check collision on each side of the switch change, travel the lifts and compare the original save byte for byte after leaving. Browser tests also cover deep links, a small viewport and return to the expedition.

## Handheld measurements

Use **Half Weave** for Monsoon Crown. Try **Native** on the other two. Each row measures 240 frames on a physical CYD, with six simulation steps per frame, seed 1, landscape Hybrid, Auto materials and FX, and 23,040 pixels of DMA space. The camera approaches, turns and reverses. These are repeated moving views near the entrance. The complete routes were exercised on the host. FPS includes the final display drain. Each miss is an individual frame longer than 1/15 second.

| Site | Native FPS | Native p95 / worst ms | Half Weave FPS | Half p95 / worst ms | Misses Native / Half |
|---|---:|---:|---:|---:|---:|
| Monsoon Crown | 11.69 | 90.01 / 92.66 | 17.08 | 61.13 / 61.88 | 240 / 0 |
| Night Mangrove | 17.51 | 58.94 / 60.66 | 20.83 | 48.73 / 48.99 | 0 / 0 |
| Heliograph | 18.30 | 56.99 / 58.01 | 21.55 | 47.41 / 48.31 | 0 / 0 |

COM14 ran the public Hybrid app. COM15 ran the same source with the optional local renderer compiled in and inactive during these measurements. COM14 measured Heliograph Native and COM15 measured the other five walks. All three 24-frame Native reference sequences produced identical panel words on the two builds by frame hash. Each site uses four depth bands for light and a separate sky ramp. Monsoon spent 50.36 ms per Native frame on faces and 13.36 ms on lighting. The next place to save time is rejecting obscured surfaces behind the waterfall and upper platforms before projecting them.

## What changed for earlier walks

The Last Watch cabin shader now multiplies two RGB565 pixels together when their gain leaves enough room to keep the colour channels separate. The other cases keep the scalar path. The 240-frame cryo walk spent 44.48 ms per Native frame lighting the room, down from 47.31. The garden and cave paths have no deliberate change. The small differences there include normal timing variation and possible code placement effects.

| Matched walk | Board | [527eef1](native-lights.md) FPS | 5c37f40 FPS | Misses in 240 |
|---|---|---:|---:|---:|
| Last Watch cryo, Native | COM15 | 10.84 | 11.25 | 240 |
| Last Watch cryo, Half Weave | COM14 | 18.15 | 18.51 | 0 |
| Grow Ladder, Native | COM14 | 11.55 | 11.51 | 240 |
| Grow Ladder, Half Weave | COM15 | 18.34 | 18.36 | 0 |
| Root Mouth, Native | COM14 | 21.83 | 21.65 | 0 |
| Drowned Rail, Native | COM15 | 20.80 | 20.80 | 0 |
| Blue Organ, Native | COM15 | 20.69 | 20.84 | 0 |
| Root Mouth, Half Weave | COM14 | 25.55 | 25.17 | 0 |
| Drowned Rail, Half Weave | COM15 | 24.96 | 25.24 | 0 |

Host RGB565 checks passed for 2,004 Last Watch frames and two 792-frame garden sets. The 28 earlier panel checks matched, including the forced 2,560-pixel buffer. The two Hybrid app writes preserved the selector, non-app ranges and checkpoints. Both returned to normal DMA. Tests used serial motion scripts without polling during timing. There was no physical touch or optical cadence test. Stone, Neon and full images have package checks only. [Install and recover](../CYD-010.md).
