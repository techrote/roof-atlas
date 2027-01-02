# Local sector walks

Use your own classic-format WAD and a matching GLDEFS material pack. Keep both inputs outside the repository. The generated pages and optional firmware embed material from those files. Keep them in the ignored build directory and check permissions before sharing. Public Roof Atlas downloads exclude local imports.

This exploration mode supports doors, switches, keyed barriers, lifts, a gap you can cross at speed, secrets, a teleporter and exits on the tested routes. It omits enemies, combat, sound, music and campaign progression. Only MAP01 and MAP02 have been tried. Other maps may require unsupported specials.

## Browser

Use Python 3.10 or later at the repository root. Replace the paths with your files. For a separate first map, substitute MAP01 and a new output directory in both commands.

```sh
python -m pip install "shapely>=2.1" pillow numpy
python tools/import_sector.py --wad "path/to/your.wad" --pk3 "path/to/your.pk3" --level MAP02 --out build/map02test
python tools/pack_sector.py build/map02test build/map02test/walk.html --wad "path/to/your.wad" --dress
```

Open **build/map02test/walk.html** in a WebGL 2 browser. It runs offline. To enable the Field Visits link, extract the [portable evaluator](../../evaluation/14c49f0/Salt-Choir-010-web.zip) alongside the walk and rename its index.html to **Roof-Atlas-Field-Visits.html**. Keep concept.html beside it.

Move with W/S, strafe with A/D, look with arrows or a mouse drag and use E or Space to operate a switch or door. Hold Shift to run across the gap. On touchscreens drag the left side to walk, drag the right to look, tap to use and toggle **Run** for the crossing. **Save** and **Load** use a browser slot per map. Reset leaves that slot intact. Keep the same browser profile and file location for a local save.

The importer reconstructs walls and flats, triangulates floors and ceilings with holes and checks their area. It matches normal, ambient occlusion, roughness and metalness by surface name. The tested MAP02 uses 50 material sets. **PBR** and **Gloom** can be compared independently.

## Light and objects

* **Gloom** uses the source sector light values. Distance fades to black most strongly in sectors at 96 and 112, less at 128 and never in brighter rooms. Switches change from red to green on activation.
* Keycards, pickups and barrels use transparent sprites from the input archive. The tested second map has two cards, 39 other collectibles and 18 decorative barrels. Occlusion follows the walls, grilles and moving openings. Pickups vanish when collected.
* The optional `--dress` adds 12 lamps and flames on MAP02. Omit that flag for the original placement alone.

## Experimental CYD Hybrid

Use a clean checkout with PlatformIO Core on your PATH. The [tested handheld source](https://github.com/techrote/roof-atlas/tree/c622460788dc36eb7a9d11564a247037ac274db6) uses a shared import directory for materials. The application embeds **one map at a time**. Generate both headers for the same map each time you switch levels or change art.

```sh
python tools/import_sector.py --wad "path/to/your.wad" --pk3 "path/to/your.pk3" --campaign --out build/campaign
python tools/sector_header.py --level MAP02 --campaign build/campaign --dir build/map41
python tools/sector_props.py --level MAP02 --wad "path/to/your.wad" --campaign build/campaign --dir build/map41 --dress
pio run -e sector
python tools/pack_local.py
```

The MAP02 kit is **build/map41/roof-atlas-local-map02-sprites-hybrid.zip** with a SHA-256 sidecar. Check the package and its internal SHA256SUMS.txt. Keep your previous app available. Follow the [installation and recovery guide](../CYD-010.md). The tested board was a classic 4 MiB CYD with a compatible layout and active ota_0 at 0x10000. Verify board identity, layout and active slot again before any write. **A full image erases saves.** Use `local-status` to compare the running source and map and art hashes with LOCAL.txt.

Hold to open the menu, hold **Level**, then tap **Local map**. Drag up to walk, sideways to steer or from the right edge to look vertically. Start low and drag up more than 82 pixels until **RUN** appears for the gap. Release, then tap to use. Cards appear at the upper left. Tap **GLOOM** at the upper right to switch to the previous **LIGHT** setting. Hold still for a second and release to resume the suspended expedition. The local visit lives in RAM and resets on departure or reboot.

## MAP02 checks

The browser test in Chrome covered both key refusals and pickups, the gap, secret teleport, both blue doors, save and reload, exit and reset. The host simulation completed the route at multiple input intervals. The [renderer comparison](../../tools/sector_probe.cpp) matched 4,064 frames across the lighting and object settings.

COM15 ran the Hybrid app. Each scripted sample combined 24 approach frames and 24 turn frames without polling. Caching the exact lighting by row, elevation and sector value reused strip memory.

| Revision and settings | FPS |
|---|---:|
| 5774fd6 · sprites and Gloom | 15.82 |
| c622460 · sprites and Gloom, two runs | 17.91 / 17.92 |
| c622460 · sprites and previous lighting | 18.80 |
| c622460 · Gloom only | 18.70 |
| c622460 · previous lighting, sprites off | 19.62 |
| c622460 · sprites and Gloom, small buffer in portrait | 18.85 |

Each new landscape run with both features on had a 66 ms p95 and two frames at 67 ms, just over the 15 FPS deadline. App readback, imported data hashes and the unchanged surrounding flash ranges verified. A manual run on this revision, a clean full-image install and a rollback trial remain unverified.
