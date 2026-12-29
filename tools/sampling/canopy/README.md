# Grow Ladder canopy comparison

The original host proof used the handheld renderer at `f687652`. This tool links the current checkout. It runs the irrigated canopy pan from the CYD `motion 13 15` test for each method, with Hybrid, Auto FX, all six effects and stable foliage. Temporal starts with the same stationary warm-up as the device.

Use CMake 3.16+, a C++17 compiler and Python 3.10+ with Pillow 10.1+. From the repository root run

```
cmake -S tools/sampling/canopy -B build/canopy -DCMAKE_BUILD_TYPE=Release
cmake --build build/canopy --config Release --target compare
```

To label a known revision, append `-DCAPTURE_LABEL=f687652` to the first command when using those renderer sources. The label alone does not change the code.

Open `build/canopy/canopy.png` for frame 5 with 4× detail crops. The palette-reduced `canopy.gif` shows 24 synchronized frames at ten samples per second. This playback rate represents simulation time. The driver also saves six RGB565 streams and `poses.csv` in the build directory for verification.
