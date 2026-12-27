# Classic CYD firmware

**Status** · Development firmware for the ESP32-2432S028R with a 320 × 240 ILI9341 and XPT2046 resistive touch. [Physical measurements for 007](COM14-007.md) cover Hybrid startup, all three styles in both orientations and a live 30-minute COM14 run. The two alternative startup binaries have offline package checks. The earlier WANDERER and VISI0NS measurements belong to different firmware.

## Choose a build

All three use the same engine, maps and checkpoint format. The name picks the initial renderer. The on-device menu can change it while playing.

| PlatformIO environment | Startup style | Full image for a fresh device |
|---|---|---|
| hybrid | Solid world with luminous accents | roof-atlas-hybrid-FULL-4MB.bin |
| stone | Solid architecture | roof-atlas-stone-FULL-4MB.bin |
| neon | Glowing edge geometry | roof-atlas-neon-FULL-4MB.bin |

## From source

Start in the repository root. Install Git and Python 3.12. In a fresh virtual environment run

~~~sh
python -m pip install platformio==6.1.18
pio run -e hybrid
python tools/pack_firmware.py --env hybrid
python tools/pack_firmware.py --verify --env hybrid
python tools/test_firmware.py --env hybrid
~~~

For all three environments use

~~~sh
pio run -e stone -e neon -e hybrid
python tools/pack_firmware.py
python tools/pack_firmware.py --verify
python tools/test_firmware.py
~~~

The first build downloads the pinned toolchain and dependencies. PlatformIO writes build products under `.pio/build/`. Packaging writes startup-specific files under `dist/`. A nonstandard PlatformIO package location can be set with `PLATFORMIO_PACKAGES_DIR` or `--boot-app0 PATH`. If the bootloader, partition or selector hashes change, compare the actual SDK artifacts and layout with the release profile before changing any pin.

The packer checks the ESP32 image header, segment bounds, checksum, embedded SHA-256, startup renderer marker and app size. It pins the boot chain, fills unspecified ranges with erased bytes and reconstructs each full image for a byte comparison. It writes a JSON manifest and SHA-256 list for each build. The verify and negative test commands need only Python and the package set. The negative tests deliberately alter copies in memory, including matching damaged app and full images. Checksums establish consistency. Obtain firmware from a trusted source.

## Installing on a fresh CYD

**A full flash replaces the entire previous installation, including saved games and settings.** Use this only with the classic 4 MiB ESP32 and matching panel. Keep any rollback image private since it may contain device credentials. Use a USB data cable and close other programs holding the port.

1. Choose one `FULL-4MB.bin` and its matching SHA-256 list. Check the hash with PowerShell `Get-FileHash .\roof-atlas-hybrid-FULL-4MB.bin` or `sha256sum roof-atlas-hybrid-FULL-4MB.bin`.
2. In a dedicated Python environment install `python -m pip install "esptool>=5,<6"`. Use your actual port in place of COM7. Run the following from the download folder, checking the reported chip, flash size and device identity first.
3. If the device already has firmware, keep a verified rollback copy before any write. Use a fresh backup filename.

~~~sh
python -m esptool --chip esp32 --port COM7 flash-id
python -m esptool --chip esp32 --port COM7 --after no-reset read-flash 0x0 0x400000 private-before.bin
python -m esptool --chip esp32 --port COM7 --before no-reset --after no-reset verify-flash 0x0 private-before.bin
~~~

Keep the board in download mode between backup and verification so the installed app cannot change its settings. Stop on a mismatch or connection failure. Never publish a private backup.

4. Write the full image at **0x0**. Hold BOOT, tap RST/EN, then release BOOT if automatic download mode fails. The write command checks the transferred data. Disconnect the flasher and reset the CYD.

~~~sh
python -m esptool --chip esp32 --port COM7 write-flash 0x0 roof-atlas-hybrid-FULL-4MB.bin
~~~

5. To roll back to a verified previous full image on the same board, use the same write command with the private backup filename. A full restore also replaces any newer checkpoints.

`APP.bin` is a developer artifact for a matching bootloader and partition table with app0 selected at **0x10000**. Keep it away from offset zero. This project provides no resident VISI0NS serial OTA service. The default partition layout alone does not implement OTA or automatic rollback.

## Board adapter

The [pin mapping](../src/cyd.cpp) follows the [WANDERER 006 board](https://github.com/techrote/CYD-WANDERER/blob/b46048e8c3b8885acfb4f4f5aa286b9c0021b315/experiments/voxel-frontiers-003/platform/esp32/board.hpp).

| Function | Pins and settings |
|---|---|
| Display | SPI2 SCLK 14, MOSI 13, MISO 12, DC 2, CS 15, backlight 21, inverted ILI9341_2, 40 MHz |
| Touch | Independent VSPI SCLK 25, MISO 39, MOSI 32, CS 33, XPT rotation 0 |
| Orientation | LovyanGFX 5 in landscape and 4 in portrait. Touch maps from landscape to portrait as (y, 319 − x). |
| Flash | Classic ESP32 at 240 MHz. DIO flash at 40 MHz, default Arduino 4 MiB layout. No PSRAM. |
| Boot components | Bootloader 0x1000, partition table 0x8000, initial app0 selector 0xE000, app0 0x10000 with 0x140000 bytes available |

The firmware uses a single continuous LCD window. It byte-swaps each RGB565 block into a 5,120-byte DMA staging buffer after waiting for the prior transfer. The renderer can prepare the next strip while the LCD consumes this one. Touch sampling between strips preserves press and release edges while coalescing adjacent movements. Overflow cancels the held input and fences until release. Rotation also fences stale input. The render workspace, player state and staging buffer occupy internal heap, in addition to PlatformIO's static RAM figure.

Progress saves in the isolated NVS namespace `roof-atlas-v1`. A revision change starts a two-second settle period. The game defers writes while climbing and skips identical checkpoints. A successful write requires reading back the alternating record, verifying the sequence and checksum, and comparing the bytes. The previous valid record remains available during the write. The minimum retry interval is five seconds. Boot prefers the newest valid record and checks the saved world position before accepting it. Monitor `pending` and `writes` before disconnecting power during testing.

## Serial bench

Use 115200 baud and send one ASCII command per line. A serial terminal may reset the board when it opens the port.

| Command | Result |
|---|---|
| status | One JSON object with current counters and previous completed frame statistics |
| scene 0 through scene 7 | Jump to an area. This updates the playable campaign and may save. |
| style 0, 1, 2 | Stone, neon, hybrid respectively |
| quality 0, 1, 2, 3 | Auto, third, half, native respectively |
| rotate | Toggle physical orientation |
| recover | Return to the active checkpoint |
| bench | Run the reference 70-frame motion schedule in the chosen area |
| cancel | Abort an active benchmark. BOOT or touching the panel also cancels. |

The benchmark creates a separate temporary player with the current seed, area, style, quality and orientation. It leaves the active campaign and NVS alone. Six fixed ticks precede each frame. Auto uses a fixed tier schedule for comparisons, including half-resolution frames 31 and 60 before settling. Other qualities stay fixed. The firmware suppresses status traffic while timing. It reports all 70 render durations in microseconds on completion. Each duration includes drawing, touch sampling and DMA completion. It excludes simulation and the interframe yield. Use a common board, clock, seed, scene and matching camera inputs when comparing builds. These numbers cannot establish optical panel cadence.

The status counters distinguish skipped simulation ticks, input queue losses and renderer capacity overflows. `input_p95_ms` is the two-millisecond histogram upper bound from the first touch sample of each dispatched batch to completion of its next LCD transfer, across the session. Zero means no samples, or a p95 of at least 510 ms when `batches` is nonzero. It excludes physical sensor delay and panel scanout. Compare unpolled runs with separately logged status polling.

### Parallel sweeps

The [sweep runner](../tools/sweep.py) drives the resident benchmark on one or two running 007 boards. Install pyserial in your Python environment, close other serial clients and check the ports first. Use the same area, seed and board configuration on both. Leave both in the live scene with the menu and map closed. Avoid touching either panel during the sweep.

~~~sh
python -m pip install pyserial
python tools/sweep.py --ports COM14 COM19 --out build/pair-landscape
python tools/sweep.py --ports COM14 COM19 --styles hybrid neon --qualities auto third --cross --out build/pair-cross
~~~

Use only one port for a single-board matrix. Each style or quality list can select a subset. The default schedule compares the first cell on both boards and divides the remaining combinations between them. Use `--cross` to run the whole selection on both boards in different orders after the common baseline. This checks for device effects before attributing small differences to a rendering change.

The script checks the running build family, touch, NVS, area and orientation before the sweep. The status protocol does not expose a seed, commit or board identity. Record those separately and compare like-for-like. Each port gets its own worker and result file in argument order. Inspect the shared baseline before combining results. A fresh output directory is required. Keep local JSONL files private and publish only the reviewed measurements.

The runner does not flash, jump between scenes or command a reset. It attempts to restore each board's starting style and quality even on cancellation. A disconnect may prevent restoration. Run `python tests/test_sweep.py` to check scheduling and cancellation offline.

### Remaining physical checks

- Confirm a clean power cycle and verify the correct initial area and renderer with the expected checkpoint state.
- Try steering, looking, interactions, ladders, rotation during input, and a tap near each menu edge in both orientations.
- Check that a stored change survives a cold boot. Exercise falling back to the previous record using a disposable test save on a dedicated test device.
- Repeat the [four Auto passes](COM14-007.md) after renderer changes and compare warm frames and mesh rebuilds separately.
- Extend the stationary-camera endurance result with a 30-minute route including manual turns, climbs, area changes and deliberate idle periods. Check for resets and memory drift. Report the board and firmware hashes separately from host evidence.

### Acknowledgments

Board lineage and redistributed firmware dependencies include [Diviner](notices/Diviner-MIT.txt), [LovyanGFX](notices/LovyanGFX-1.2.32.txt), [XPT2046_Touchscreen](notices/XPT2046-v1.4.txt), [Arduino core](notices/LGPL-2.1.txt) and [ESP-IDF](notices/Apache-2.0.txt). See [platformio.ini](../platformio.ini) for source package pins.
