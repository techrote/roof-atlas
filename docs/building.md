# Build and maintain Roof Atlas

[Play](https://techrote.github.io/roof-atlas/) · [Concept](https://techrote.github.io/roof-atlas/concept.html) · [ESP32 guide](hardware.md) · [Engine](engine.md)

Use a C++17 compiler and CMake 3.16 or newer. Native tests do not require a board, SDL, a display server or downloads beyond the compiler and CMake.

## Native host

For the [009 materials release](materials.md), the generated header ships with the source. Choose `--pack 1` for automatic district finishes. The default `--pack 0` preserves the Classic reference views. Changes to [packs.json](../materials/packs.json) require `python tools/texture_pack.py` before rebuilding.

~~~sh
cmake -S . -B build/native -DCMAKE_BUILD_TYPE=Release
cmake --build build/native --config Release --parallel
ctest --test-dir build/native -C Release --output-on-failure
build/native/atlas_host hall.ppm 0 2 --ticks 100
build/native/atlas_host view.ppm 0 1 --portrait --pose 14.3 5 10.2 0.26 -0.19
build/native/atlas_host plan.txt 0 0 --plan
build/native/atlas_host orrery.ppm 0 2 --orrery 8 --ticks 170
build/native/atlas_host roof-chart.ppm 0 2 --orrery 9 --chart
~~~

In Windows PowerShell with Visual Studio 2022, use the same CMake commands and replace the executable path with `build/native/Release/atlas_host.exe`. Example:

~~~powershell
build/native/Release/atlas_host.exe hall.ppm 0 2 --ticks 100
~~~

The executable takes an output path, [area index](worlds.md) from 0 through 7 in the district guide's order, and style 0 Stone, 1 Neon or 2 Hybrid. Use `--seed N` to vary side passages and `--ticks N` to advance the art. The five pose values are x, feet, z, yaw and pitch in world units and radians. Poses outside the walking volume are rejected. Sampling options for `--quality` are 0 Auto, 1 Third, 2 Half and 3 Native. Capture defaults are landscape and Native.

Use `--orrery 1` through `--orrery 8` in area 0 to start at the rooftop lectern with that many districts complete. Stage 9 activates the finale. The host can draw `--atlas`, `--journal`, `--map` or a fully revealed `--chart`. Staging is a review tool, separate from expedition saves.

A plan has 32 north-to-south rows per level. The Hall has a third level when the Orrery is active. A dot is a supported position, a hash is occupied at foot height and a space is another impassable location.

### Replay or rebuild the gallery

~~~sh
build/native/atlas_host build/frame- 0 2 --replay tests/bridge-walk.txt > build/trace.csv
python -m pip install pillow
python tools/gallery.py build/native/atlas_host
python tools/check_docs.py
~~~

On Windows pass `build/native/Release/atlas_host.exe` to the gallery tool. Replay uses three 60 Hz ticks per frame. Each line in [the walk](../tests/bridge-walk.txt) holds a frame count, drive, turn, strafe, pitch and an action flag. Analog values range from −1 to 1. An action fires on the first frame of a row. The trace records pose, geometry counts, sampling and contact counts. The tool appends a zero-padded frame number and .ppm to the output prefix.

For renderer comparisons with the pinned 007 commit, see the [reproducible host benchmark](renderer-008.md). The hosted checks run both suites with `--verify-only`, which skips timing.

The gallery tool replaces generated files under [docs/gallery](gallery/README.md). Review the images and manifest together. Small changes can come from host floating-point math or image encoders. The test suite checks replay on a common build. The references from 006 are separately documented in the [world guide](worlds.md).

## Browser edition

The source page in [web/index.html](../web/index.html) is a template. Activate the Emscripten 4.0.21 SDK and use Python 3.10 or later. From the repository root:

~~~sh
python tools/build_web.py
python -m http.server 8000 --directory dist/web
~~~

Open [localhost](http://localhost:8000/). You can also open the generated index.html directly. It contains the compiled WebAssembly module, CSS and controller. Keep concept.html next to it so the two pages can link to each other. The concept source is copied byte for byte. Neither page needs remote assets for rendering. Storage restrictions in private browsing or file URLs can prevent persistent saves. 009 uses `roof-atlas.009.<seed>` and checks 008 followed by 007 for a compatible checkpoint if its own record is missing or invalid. Older records remain untouched. The new last-seed pointer is separate. The disposable [Orrery visit](https://techrote.github.io/roof-atlas/#orrery) holds the original session in memory, blocks preview saves and restores the player, camera, settings and art phase on return.

For a fresh SDK on Linux or macOS:

~~~sh
git clone --depth 1 --branch 4.0.21 https://github.com/emscripten-core/emsdk.git ../emsdk
../emsdk/emsdk install 4.0.21
../emsdk/emsdk activate 4.0.21
source ../emsdk/emsdk_env.sh
~~~

Windows PowerShell can use `../emsdk/emsdk.bat` for install and activate, followed by `. ../emsdk/emsdk_env.ps1` in the same shell. The build script locates em++ on PATH.

### Browser verification

~~~sh
python -m pip install playwright==1.56.0
python -m playwright install chromium
python tests/browser.py
python tests/tideworks_browser.py
python tests/tideworks_browser.py https://techrote.github.io/roof-atlas/tideworks/
~~~

To use an existing Chrome install set the environment variable `CHROME_CHANNEL=chrome`. Each test starts in a new browser context. It visits all eight areas, checks preview isolation, the eight-moon action, journal navigation, 007 and 008 save migration, tile inspection and comparison, rotation, persistence, renderer switching and widths down to 320 pixels. It also walks every control combination of the original study and returns to the playable page.

### Publishing

The public source is [techrote/roof-atlas](https://github.com/techrote/roof-atlas). The live pages are a reviewed static copy under [techrote.github.io/roof-atlas](https://github.com/techrote/techrote.github.io/tree/main/roof-atlas). Use the URL form of the test against the matching 009 deployment. The public site currently serves 008. Run the local test first. For 009 copy dist/web/index.html and dist/web/concept.html into the tideworks/ subdirectory. Preserve the original index.html, concept.html and 007.html at the parent level. Update the hosting README source revision and SHA-256 list, review the diff and deploy via the normal Pages workflow. Run the URL form of the browser test and compare the downloaded bytes to the build. The source CI has read-only repository permissions and cannot change the live site.
