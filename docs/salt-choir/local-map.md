# Local sector walks

Use your own classic-format WAD and a matching GLDEFS material pack. Keep the source assets outside the repository. The generated page and optional firmware contain parts of those files. Keep them in the ignored build folder and check permissions before sharing them. Public Roof Atlas builds exclude the imported scene.

## Browser

Use Python 3.10 or later from the repository root. Replace both input paths with your own files.

```sh
python -m pip install "shapely>=2.1" pillow numpy
python tools/import_sector.py --wad "path/to/your.wad" --pk3 "path/to/your.pk3" --level MAP01 --out build/map41
python tools/pack_sector.py build/map41 build/map41/walk.html
```

Open **build/map41/walk.html** in a WebGL 2 browser. All images are embedded. For the **Field visits** link, put a copy of the [portable evaluator](../../evaluation/5c37f40/Salt-Choir-010-web.zip) next to the walk, with the extracted index.html named **Roof-Atlas-Field-Visits.html** and concept.html alongside.

Walk with W/S, strafe with A/D, look with the arrows or a mouse drag. Use E or Space to operate a door or switch. On a touchscreen, drag the left half to move and the right half to look. Tap to use. Compare PBR in place using the top button. Reset returns to the start and clears local changes.

The converter reconstructs wall patches and flats from the base archive. It triangulates floors and ceilings with holes and checks their area. The material pack supplies normals, ambient occlusion, roughness and metalness by surface name. The import summary reports any unmatched surfaces. Only referenced materials and their alternates are included.

This is a first-person exploration tool for a subset of classic sectors. The walk supports height changes, use and walk triggers, moving doors and floors, secrets and an exit. It omits combat, actors, sound, music and campaign progression. Other maps may use unsupported specials. There is no save file for an imported walk.

## Optional experimental CYD application

Use the same imported folder. Use a clean Git checkout with PlatformIO Core on your PATH for a stamped package.

```sh
python tools/sector_header.py --dir build/map41
pio run -e sector
python tools/pack_local.py
```

The result is **build/map41/roof-atlas-local-hybrid.zip** with a SHA-256 sidecar. The application uses a baked lighting approximation and indexed textures. It draws eight columns at a time and reuses the strip scratch space. The display buffer can be as small as 2,560 pixels. The mapper rejects oversized inputs. Changing the assets requires rebuilding the header and the firmware.

Follow the [installation and recovery guide](../CYD-010.md). Verify the target, layout and active slot before any application write. A full image erases saves. Keep your previous application available for recovery.

Hold to open the menu, hold **Level**, then tap **Local map**. Drag vertically to move, horizontally to steer, or start the drag in the rightmost fifth to look up and down. Tap to use. Hold still for more than 0.6 seconds and release to leave. The suspended expedition resumes. Serial commands are `local-map`, `local-status` and `local-exit`. Regular builds omit this option.
