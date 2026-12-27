# Tideworks · The last freight line

A branch of Roof Atlas 009. A storm gate sealed the old road below ground. Maintenance crews laid a new one across the pump hall, suspended a transit line above it and built homes into the supports. The east hoist still feeds the rooftop gantry, as long as the pumps are running.

## Find the district

Choose **Visit Tideworks** in the browser or open the explorer with `#tideworks`. On the CYD, open **Menu → Atlas → Visit Tideworks**. Choose **By district** for the new Floodline pack. Classic, Stone, Neon and Hybrid are all available.

The trip borrows the current expedition without adding a ninth moon. **Leave Tideworks** or use the violet gate behind the street entrance to return to your previous position. The pump and freight logs stay in memory during the session. They do not replace your checkpoint. **Recover** moves you back to a safe landing.

## Walk

1. Start facing north. At the first striped crossing turn left. Find the cyan arrows on the west hoist and tap or press **Space** to go down.
2. Follow the pipes north and east. The switch sits north of the rusted manifold on the lower level. Start the pumps. The east bulkhead opens and the roof lift comes on.
3. Find the northwest service log, then follow the open bulkhead to the northeast hoist. Return to the street and head south into the covered concourse beneath the viaduct.
4. Take the west lift up and cross the viaduct past the second log. At the east end ride the freight lift to the roof. Walk north and turn west across the gantry to the final log. Look south along the canyon you just traversed.

Press **M** for the local survey or **J** to read your freight logs. Pink diamonds mark finds. Cyan arrows mark lifts. An amber lift needs power.

## Build

Follow the [build guide](building.md). The native host accepts `--tideworks` and an optional `--powered` fixture. Without these switches the original eight districts and the Orrery retain their previous behaviour.

~~~sh
build/native/atlas_host street.ppm 0 2 --tideworks --pack 1 --ticks 100
build/native/atlas_host pumps.ppm 0 2 --tideworks --powered --pack 1 --pose 16 1 29.5 0 0 --ticks 100
build/native/atlas_host city-plan.txt 0 2 --tideworks --powered --plan
~~~

On a board running this build, send `tideworks` at 115200 baud to visit and `return` to leave. Check `city`, `pumps`, `logs` and `level` in `status`. The ordinary `bench` command is for district entries in the main expedition. It refuses to run inside this side trip.

[District geometry](../include/tideworks.h) · [Machinery](../include/cityart.h) · [Skyline](../include/skyline.h) · [Materials](../materials/packs.json) · [Pattern guide](patterns.md)
