# Last Watch · A ship overdue by 61 years

[**Portable game**](../../evaluation/b905458/Salt-Choir-010-web.zip) · [**Watch the 39-second tour**](last-watch/tour.mp4) · [Board measurements](last-watch-performance.md) · [CYD builds and checksums](../../evaluation/README.md) · [Source](https://github.com/techrote/roof-atlas/tree/b90545857437b60db201cbae6ee4d166daefc658)

The sleeper is still sending roll calls. The last voice on the bridge counted twelve sealed pods and thirteen people on the manifest. Read **Journal** again after you restart the drive.

[![The approach through the umbilical](last-watch/intake.png)](last-watch/tour.mp4) [![Broken port on the cryogenic bank](last-watch/pods.png)](last-watch/tour.mp4)

## Board the sleeper

Extract the browser ZIP, open **index.html** and choose **Board Last Watch**. The direct fragment is `#derelict`. Walk with W/S, turn with A/D, sidestep with Q/E, look with the up/down arrows and use Space near equipment.

On a CYD open the menu and **hold Journal**. A tap still reads the log. Drag to walk and steer, start a drag in the left fifth to look vertically and release before tapping a prompt. Use **Half / Weave**, **Hybrid**, **Auto** finish and **FX Auto** for the handheld walk. Use the serial command `derelict` from the expedition to enter the same dock.

## Emergency route

1. Walk past the damaged pods. The direct pressure door is dead. At **BYPASS**, enter either low side duct and turn north. Both emerge above the sump.
2. Take a cyan lift down. Pass the hanging deck supports and approach the amber wheel under the drive ring. Use **Wake Drive**. The ring changes colour and the machinery opens the central return and both side seals.
3. Ride back up and follow an outside edge of the drive gallery through a side seal to the bridge lift. On the upper level the broken glass faces north. Approach **Return** to disembark or follow the **EVA** sign east.

| Service bypass | Dormant iris | Sump control |
|---|---|---|
| ![Low duct](last-watch/duct.png) | ![Iris](last-watch/ring.png) | ![Ignition](last-watch/ignition.png) |
| ![Drive online](last-watch/online.png) | ![Silent consoles](last-watch/bridge.png) | ![Cracked observation glass](last-watch/eclipse.png) |

## Walk outside

Enter the starboard dogleg, turn toward the **AIRLOCK** sign and use **Spacewalk**. Cross the bow on magnetic boots. The long central spar leads to a cyan lift up to the broken antenna array. Look back from the forward rail to see the bridge between the solar vanes. Descend and take either side of the lower loop back to the cyan frame on the southeast corner. Use **Repressurise**.

| Pressure lock | Outside the hatch |
|---|---|
| ![Pressure lock](last-watch/lock.png) | ![The eclipse from outside](last-watch/outside.png) |
| ![Looking aft at the armoured bridge](last-watch/hull.png) | ![Receiver under the eclipse](last-watch/array.png) |

**Leaving and reopening.** Use **Leave City** on either side of the lock. The expedition pose and checkpoint return. Drive power follows you through the lock but resets on boarding again. The map surveys each side separately and clears at the pressure boundary. No extra bit is written to the three Salt Choir systems.

## What the renderer draws

The [interior](../../include/derelict.h) and [exterior](../../include/eva.h) reuse one packed world allocation. Bulkheads, cargo, bridge floors, side ducts, hull, catwalks, mast and both tiers of the array have real support and collision. Boots stop at unsupported edges. The [interior trim](../../include/derelict_trim.h) and [external fittings](../../include/eva_trim.h) add depth-tested glass, suit, signs, cables, drive leaves, splintered panels, dish ribs and an empty harness. The stars and eclipse are a distant backdrop. The glass has its own cracked view of the eclipse.

Grow Ladder's Oxide finish supplies corroded steel. The [light pass](../../src/derelict_light.inc) uses the first visible surface for the suit lamp, emergency red, cold berth reflections and drive light. Black fog eats the unlit interior distance. FX Off removes that treatment. Auto shares light between adjacent samples at similar depth. Full evaluates each ray. The motion switch suspends the failing practical lamps and drifting tether.

The stills and film are game renders. The film cuts between 13 moving cameras on supported floors at 20 frames per second. For continuous traversal, [the two-route test](../../tests/derelict_test.cpp) uses simulation inputs through both ducts, the locked and powered gallery, the bridge and the exterior. [The browser test](../../tests/derelict_browser.py) uses ordinary keys through the airlock and back, verifies the expedition save and checks fresh boarding.
