# Salt Choir · 010 development chapter

Board the ship from Tideworks. Walk north along Flood Street and use the middle gold hatch at the ticket counter. The gold frame on the right goes round the circuit in reverse. The left hatch opens after pressure equalisation. In the browser **Board Salt Choir** takes the same gangway directly. Drag to walk and steer, start in the left fifth to look vertically. Tap nearby machinery to operate it. Use the journal for watch notes and the menu to return to the expedition. Keyboard controls are W/S, A/D, Q/E, up/down and Space.

| Wing | Look for | What changes |
| --- | --- | --- |
| Grow Ladder | West lift to the hollow below the cascade, orchard above, orchid house to starboard | The wheel in the roots feeds the upper falls and opens the orchard bypass. |
| Greenglass Annex | Follow the stranded pressure sphere to the right side of the octagonal window | Equalise pressure on the lower deck to open the central bulkhead and quay shortcut. |
| Instrument Wells | Look between the divided bridge ends and descend to the copper presses | Ignition spins the suspended prototype and connects the inspection bridge. |

The three systems persist separately per seed. The expedition record remains 128 bytes. Position on the ship, map fog, power and logs in Tideworks last only for this visit or session. Reopening restores the expedition checkpoint. In the browser, 010 reads prior saves and writes only its own keys. On the CYD the watch record is separate from the existing two-slot expedition journal.

Build the standalone evaluator using an activated Emscripten SDK and `python tools/build_web.py`. Open `dist/web/index.html#salt-choir`. See the [board guide](CYD-010.md) for installation and recovery. Firmware is experimental.
