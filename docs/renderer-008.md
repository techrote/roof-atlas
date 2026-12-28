# Renderer 008 · Work per visible strip

The host comparison matched every RGB565 pixel in 768 original views and 1,056 expanded views. On the expanded sweep the optimized renderer spent **26.3% less time** drawing warm frames and **29.9% less time** drawing frames with a forced geometry rebuild. These results describe a Windows desktop run. See the [paired physical run](COM19-008.md) for LCD transfer, hardware timing and endurance. Interactive touch latency still needs measurement.

## How the renderer saves work

- The first strip classifies each face for the current camera. A packed byte stores the first and last strips its projected polygon can touch, including the two extra rows used by bloom at each boundary. Later strips skip out-of-range faces before transforming any vertices. The test runs again each frame so camera motion, orientation changes and quality changes cannot reuse stale bounds. A face crossing several strips is still projected in each affected strip.
- The plane number and axis now share a byte. This leaves room for the strip range within the original seven-byte face. The original face order, depth comparisons, capacity limits and line pass are preserved.
- Each mesh scan uses fixed strides through the packed 32 × 12 × 32 material grid. The two outside layers use air as the missing neighbour. If the packed cell layout changes, update the strides alongside the world accessor.
- Constant-depth textured spans compute their distance once per row. Variable-depth spans keep the previous division. The opaque journal, menu and map draw their own strips without preparing 3D geometry.

## Reproduce

Use a Git checkout containing [the 007 reference](https://github.com/techrote/roof-atlas/commit/56380abcbd6a2d26a2432117ef284e4ec6e4b9fc), Python 3, Clang with its C++17 toolchain, and about 350 MiB of temporary disk space. Run from the repository root.

```sh
python tools/renderer_008.py --original
python tools/renderer_008.py
```

The [driver](../tools/renderer_008.py) compiles the reference and current renderers against the same supporting code in each run. The original suite uses 007 world, art and app code with an inactive journal flag added to the shared header. The expanded suite uses the working tree's world, art and app for both binaries. This isolates the renderer even when content differs between versions. Changes to art can change the expanded digest.

The [probe](../tools/renderer_probe.cpp) samples four yaw and pitch pairs, three styles, both orientations, and Auto, Third, Half and Native quality at each of eight district entries. The expanded run adds the [Orrery](../include/preview.h) at stages 1, 8 and 9. The driver compares raw pixels byte for byte, checks strip bounds, rejects renderer overflow and checks for workspace growth. Hashes below cover concatenated little-endian RGB565 frames in probe order.

| Matched content | Frames | SHA-256 |
|---|---:|---|
| 007 | 768 | `684693034d0b72b706cbcde0e9010f129b6ff603b070bca4a19256fefcdd8105` |
| 008 including Orrery | 1,056 | `1631c1b6f1a4ab9054fbd61c32d0b6cb270fc08776cde727487c9e7ffbb6470f` |

## Timing and memory

Measured with Clang 21.1.8 targeting x86_64 Windows, `-O2 -ffp-contract=off`. Two ABBA blocks give four timed runs per renderer. Each pose first forces a mesh rebuild, then repeats twice with a warm mesh. The table reports median total milliseconds for one pass over each group. It includes the strip copy into a host buffer and excludes file I/O, simulation, SPI and panel scanout. Host load varied between sweeps, so compare columns within each row.

| Workload | 007 renderer | 008 renderer | Time saved |
|---|---:|---:|---:|
| Original, warm | 869.74 | 640.79 | 26.3% |
| Original, rebuild | 1,093.47 | 761.45 | 30.4% |
| Expanded, warm Stone | 575.53 | 423.49 | 26.4% |
| Expanded, warm Neon | 514.10 | 371.88 | 27.7% |
| Expanded, warm Hybrid | 750.83 | 561.54 | 25.2% |
| Expanded, warm combined | 1,840.46 | 1,356.91 | 26.3% |
| Expanded, rebuild combined | 2,346.50 | 1,644.44 | 29.9% |

Renderer workspace stayed at 97,848 bytes on this host and 97,840 bytes in the Xtensa objects. An isolated ESP32 GCC 8.4 build of each renderer with `-O2 -mlongcalls -fno-fast-math -ffp-contract=off -fno-exceptions -fstack-usage` reported 8,555 → 10,095 bytes of object text and 528 → 544 bytes for the local stack frame of `App::render`. These are object-level costs. The [measured heap and task stack margins](COM19-008.md#memory-and-counters-in-the-hall) include library calls and DMA buffers.
