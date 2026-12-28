# Roof Atlas 009 · Tideworks on a classic CYD

**Experimental firmware.** The 009 release targets the browser. These optional board builds include the curved arches. The [published Hybrid application](https://github.com/techrote/roof-atlas/releases/tag/roof-atlas-009) passed a short touchscreen walk on COM9. Expect slow rendering in dense city views. Later development builds change the renderer and serial handling.

**Choose Hybrid for a first walk.** The three downloads use the same maps, controls and save format. The file name selects the first rendering style. You can change styles from the touchscreen.

| Startup style | What you see | Full image |
| --- | --- | --- |
| Hybrid | Solid buildings with luminous details | `roof-atlas-hybrid-FULL-4MB.bin` |
| Stone | Solid architecture and materials | `roof-atlas-stone-FULL-4MB.bin` |
| Neon | Glowing edges | `roof-atlas-neon-FULL-4MB.bin` |

## Check the board first

These images target the classic **ESP32-2432S028R** with a 4 MiB flash, 320 × 240 ILI9341 display and XPT2046 resistive touch. The board profile uses DIO flash at 40 MHz, a 240 MHz ESP32 and no PSRAM. Display CS is GPIO 15, backlight 21 and touch CS 33. Check your board and panel before continuing. Other display controllers, capacitive touch boards and ESP32-S3 boards need their own firmware.

**A full write replaces all 4 MiB, including installed apps, settings and saves.** If the board already has software, complete the backup below before writing. This procedure assumes an ordinary unencrypted development board. Stop if the chip, flash size or board profile differs, or the tool reports a protection warning.

## Prepare

1. Download one full image and its matching checksum list from the same release. If you have a ZIP, extract it. The commands below use Hybrid and port `COM7`. Substitute your chosen filename and actual serial port throughout. Linux ports may look like `/dev/ttyUSB0`.
2. From the download folder, compare the full file's SHA-256 with the **FULL** line in `roof-atlas-hybrid-SHA256SUMS.txt`. Use `Get-FileHash .\roof-atlas-hybrid-FULL-4MB.bin -Algorithm SHA256` in PowerShell, `sha256sum roof-atlas-hybrid-FULL-4MB.bin` on Linux or `shasum -a 256 roof-atlas-hybrid-FULL-4MB.bin` on macOS. The full file is exactly **4,194,304 bytes**. Stop on a mismatch.
3. Use a USB data cable, close any serial monitor and connect only the intended board. In a Python environment, install esptool 5 and identify the device.

```sh
python -m pip install "esptool>=5,<6"
python -m esptool --chip esp32 --port COM7 --after no-reset flash-id
```

Confirm the chip is a classic ESP32 and the detected size is 4 MB. Record the board identity privately. If automatic entry into download mode fails, hold **BOOT**, tap **RST/EN**, wait two seconds and release **BOOT**. Retry the command with `--before no-reset` immediately before `--after` if the adapter resets into ordinary play. Keep the board in download mode through verification. Run commands one at a time and stop on any error.

## Back up an existing installation

Use a new private filename for each board and backup. Skip this step only for a fresh board with nothing to preserve.

```sh
python -m esptool --chip esp32 --port COM7 --before no-reset --after no-reset read-flash 0x0 0x400000 private-before.bin
python -m esptool --chip esp32 --port COM7 --before no-reset --after no-reset verify-flash 0x0 private-before.bin
```

Continue only after verification succeeds. Record the backup's SHA-256 alongside the board identity, then keep both private. A flash dump can contain credentials. Leave the board powered and in download mode.

## Install and verify

Write **one FULL image at 0x0**. The image includes the bootloader, partition table, boot selector and application. It requires no separate erase or additional files.

```sh
python -m esptool --chip esp32 --port COM7 --before no-reset --after no-reset write-flash 0x0 roof-atlas-hybrid-FULL-4MB.bin
python -m esptool --chip esp32 --port COM7 --before no-reset --after no-reset verify-flash 0x0 roof-atlas-hybrid-FULL-4MB.bin
```

After verification succeeds, release BOOT and tap RST/EN. A fresh installation starts in **Resonance Hall**. Disconnect all power for five seconds and reconnect to check a cold boot. Try dragging forward and sideways, then open the menu and use **Rotate** twice.

### Visit Tideworks

Hold still on the touchscreen for about one second and release. Tap **Atlas → Visit Tideworks** in the upper right of the Atlas. Leave the pack on **Auto** to see Floodline in Stone or Hybrid. Drag vertically to walk, horizontally to turn and vertically from the left fifth of the screen to look up or down. Tap when a lift or action prompt appears.

Turn left at the first striped crossing. Take the west hoist down and follow the pipes to start the flood pumps. Select **Leave City** in the menu or walk back to the violet exit to return to your expedition. The pumps and three freight logs persist for the current session only. Main expedition checkpoints are saved separately.

Optional serial check at **115200 baud** with newline endings. Send `status` and look for `edition` 9 and the expected `build`. Send `tideworks` from the main expedition to visit, `status` to check `city` 1, then `return` to leave. Let any pending checkpoint write finish first. Opening a serial terminal may reset the board.

## Restore your backup

Close the serial monitor. Reconnect the **same board**, repeat the identification command, confirm its identity and compare the private backup's SHA-256 with your saved value. Restoring rolls back all flash contents, including newer progress.

```sh
python -m esptool --chip esp32 --port COM7 --before no-reset --after no-reset write-flash 0x0 private-before.bin
python -m esptool --chip esp32 --port COM7 --before no-reset --after no-reset verify-flash 0x0 private-before.bin
```

After verification, tap RST/EN with BOOT released. Without a previous backup, reinstalling a published full image gives a clean installation. It cannot recover earlier settings or saves.

**Developer files.** The optional `-APP.bin` is for a matching bootloader, partition table and selected app0 slot at **0x10000**. Never write it at zero. The companion JSON records the target, startup mode, offsets, lengths and SHA-256 values. Roof Atlas provides no resident OTA service or automatic rollback.
