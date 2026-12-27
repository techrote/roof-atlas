# Build and maintain Roof Atlas

[Play](https://techrote.github.io/roof-atlas/) · [Concept](https://techrote.github.io/roof-atlas/concept.html) · [ESP32 guide](hardware.md) · [Engine](engine.md)

Use a C++17 compiler and CMake 3.16 or newer. Native tests do not require a board, SDL, a display server or downloads beyond the compiler and CMake.

## Native host

~~~sh
cmake -S . -B build/native -DCMAKE_BUILD_TYPE=Release
cmake --build build/native --config Release --parallel
ctest --test-dir build/native -C Release --output-on-failure
build/native/atlas_host hall.ppm 0 2 --ticks 100
build/native/atlas_host view.ppm 0 1 --portrait --pose 14.3 5 10.2 0.26 -0.19
build/native/atlas_host plan.txt 0 0 --plan
~~~

In Windows PowerShell with Visual Studio 2022, use the same CMake commands and replace the executable path with `build/native/Release/atlas_host.exe`. Example:

~~~powershell
build/native/Release/atlas_host.exe hall.ppm 0 2 --ticks 100
~~~

The executable takes an output path, [area index](worlds.md) from 0 through 7 in the district guide's order, and style 0 Stone, 1 Neon or 2 Hybrid. Use `--seed N` to vary side passages and `--ticks N` to advance the art. The five pose values are x, feet, z, yaw and pitch in world units and radians. Poses outside the walking volume are rejected. Sampling options for `--quality` are 0 Auto, 1 Third, 2 Half and 3 Native. Capture defaults are landscape and Native.

A plan has 32 north-to-south rows on each of two levels. A dot is a supported position, a hash is occupied at foot height and a space is another impassable location.

### Replay or rebuild the gallery

~~~sh
build/native/atlas_host build/frame- 0 2 --replay tests/bridge-walk.txt > build/trace.csv
python -m pip install pillow
python tools/gallery.py build/native/atlas_host
python tools/check_docs.py
~~~

On Windows pass `build/native/Release/atlas_host.exe` to the gallery tool. Replay uses three 60 Hz ticks per frame. Each line in [the walk](../tests/bridge-walk.txt) holds a frame count, drive, turn, strafe, pitch and an action flag. Analog values range from −1 to 1. An action fires on the first frame of a row. The trace records pose, geometry counts, sampling and contact counts. The tool appends a zero-padded frame number and .ppm to the output prefix.

The gallery tool replaces generated files under [docs/gallery](gallery/README.md). Review the images and manifest together. Small changes can come from host floating-point math or image encoders. The test suite checks replay on a common build. The references from 006 are separately documented in the [world guide](worlds.md).

## Browser edition

The source page in [web/index.html](../web/index.html) is a template. Activate the Emscripten 4.0.21 SDK and use Python 3.10 or later. From the repository root:

~~~sh
python tools/build_web.py
python -m http.server 8000 --directory dist/web
~~~

Open [localhost](http://localhost:8000/). You can also open the generated index.html directly. It contains the compiled WebAssembly module, CSS and controller. Keep concept.html next to it so the two pages can link to each other. The concept source is copied byte for byte. Neither page needs remote assets for rendering. Storage restrictions in private browsing or file URLs can prevent persistent saves. Keys for the two editions are isolated.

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
python tests/browser.py https://techrote.github.io/roof-atlas/
~~~

To use an existing Chrome install set the environment variable `CHROME_CHANNEL=chrome`. Each test starts in a new browser context. It visits all eight areas, tests controls, rotation, persistence, renderer switching and widths down to 320 pixels. It also walks every control combination of the original study and returns to the playable page.

### Publishing

The public source is [techrote/roof-atlas](https://github.com/techrote/roof-atlas). The live pages are a reviewed static copy under [techrote.github.io/roof-atlas](https://github.com/techrote/techrote.github.io/tree/main/roof-atlas). Run the local test first. Copy only dist/web/index.html and dist/web/concept.html into that directory in a clean checkout of the hosting repository. Update its source revision and SHA-256 list, review the diff and deploy via the normal Pages workflow. Run the URL form of the browser test and compare the downloaded bytes to the build. The source CI has read-only repository permissions and cannot change the live site.
