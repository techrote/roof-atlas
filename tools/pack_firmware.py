"""Package and verify local PlatformIO builds. No serial or network access."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import struct

ROOT = Path(__file__).resolve().parents[1]
MODES = ("stone", "neon", "hybrid")
FLASH = 4 * 1024 * 1024
APP_OFFSET = 0x10000
SLOT = 0x140000
# Exact default ESP32 DIO/40MHz/4MB platform artifacts specified by platformio.ini.
# Changing the SDK or the board profile requires reviewing the boot chain again.
APP0 = "f94c5d786a7a8fab06ac5d10e33bf37711a6697636dc037559ea19cc410a17f0"
PARTITIONS = "148b959cbff1c38aa8e1d5c0ba9d612c54997b945e56a63f41223eef650653a1"
BOOT = "3d234a7471f67b013686dabd4dee7c1fa915c9928463616a94bc9297acf1abf8"


def sha(data):
    return hashlib.sha256(data).hexdigest()


def require(condition, description):
    if not condition:
        raise ValueError(description)


def check_image(raw):
    """Validate header, segment bounds, XOR checksum and appended ESP32 digest."""
    require(len(raw) >= 64 and raw[:1] == b"\xe9" and 1 <= raw[1] <= 16,
            "Missing ESP application header")
    require(raw[2:4] == b"\x02\x20" and raw[12:14] == b"\0\0" and raw[23] == 1,
            "Expected ESP32, DIO, 4MB, 40MHz and appended digest")
    offset, check = 24, 0xEF
    for _ in range(raw[1]):
        require(offset + 8 <= len(raw), "Truncated segment header")
        size = struct.unpack_from("<I", raw, offset + 4)[0]
        offset += 8
        require(offset + size <= len(raw), "Truncated segment")
        for value in raw[offset:offset + size]:
            check ^= value
        offset += size
    offset |= 15
    require(offset + 33 == len(raw) and raw[offset] == check, "Invalid ESP checksum")
    require(hashlib.sha256(raw[:-32]).digest() == raw[-32:], "Invalid ESP digest")


def check_mode(app, mode):
    found = [m for m in MODES if ("roof-atlas/" + m).encode() + b"\x00" in app]
    require(found == [mode], "Wrong or ambiguous startup renderer")


def assemble(build, mode, app0):
    boot = (build / "bootloader.bin").read_bytes()
    table = (build / "partitions.bin").read_bytes()
    app = (build / "firmware.bin").read_bytes()
    require(sha(boot) == BOOT, "Unexpected bootloader")
    require(sha(table) == PARTITIONS, "Unexpected partition table")
    require(sha(app0) == APP0, "Unexpected app0 selector")
    check_image(boot)
    check_image(app)
    require(len(app) <= SLOT, "Application exceeds app0")
    check_mode(app, mode)
    files = [(0x1000, boot), (0x8000, table), (0xE000, app0), (APP_OFFSET, app)]
    image = bytearray(b"\xff" * FLASH)
    for start, payload in files:
        image[start:start + len(payload)] = payload
    return bytes(image), app


def verify(image, app, mode):
    require(len(image) == FLASH, "Wrong flash size")
    require(sha(image[0xE000:0x10000]) == APP0, "Wrong selector")
    # Reconstruct the complete binary, including every erased gap.
    boot_size = 17536  # exact size of BOOT above
    expected = bytearray(b"\xff" * FLASH)
    boot = image[0x1000:0x1000 + boot_size]
    table = image[0x8000:0x8C00]
    require(sha(boot) == BOOT and sha(table) == PARTITIONS, "Wrong boot chain")
    expected[0x1000:0x1000 + boot_size] = boot
    expected[0x8000:0x8C00] = table
    expected[0xE000:APP_OFFSET] = image[0xE000:APP_OFFSET]
    expected[APP_OFFSET:APP_OFFSET + len(app)] = app
    require(expected == image, "Full image fails application or erased-range comparison")
    require(len(app) <= SLOT, "Application exceeds app0")
    check_mode(app, mode)
    check_image(app)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--env", choices=MODES, action="append", help="repeat to select builds")
    parser.add_argument("--out", type=Path, default=ROOT / "dist")
    parser.add_argument("--verify", action="store_true", help="recheck existing packages without the SDK")
    parser.add_argument("--boot-app0", type=Path, help="override default PlatformIO boot_app0.bin")
    args = parser.parse_args()
    args.out.mkdir(exist_ok=True, parents=True)
    package_root = Path(os.getenv("PLATFORMIO_PACKAGES_DIR", Path(os.getenv(
        "PLATFORMIO_CORE_DIR", Path.home() / ".platformio")) / "packages"))
    selector = args.boot_app0 or package_root / "framework-arduinoespressif32/tools/partitions/boot_app0.bin"
    for mode in args.env or MODES:
        stem = "roof-atlas-" + mode
        full = args.out / (stem + "-FULL-4MB.bin")
        app = args.out / (stem + "-APP.bin")
        if not args.verify:
            merged, payload = assemble(ROOT / ".pio/build" / mode, mode, selector.read_bytes())
            verify(merged, payload, mode)
            full.write_bytes(merged)
            app.write_bytes(payload)
        verify(full.read_bytes(), app.read_bytes(), mode)
        records = {p.name: {"sha256": sha(p.read_bytes()), "bytes": p.stat().st_size,
                            "offset": hex(0 if p == full else APP_OFFSET)} for p in [full, app]}
        manifest = {"target": "ESP32-2432S028R", "startup": mode, "files": records}
        files = {
            stem + ".json": json.dumps(manifest, indent=2) + "\n",
            stem + "-SHA256SUMS.txt": "".join(f"{v['sha256']}  {k}\n" for k, v in records.items())
        }
        for name, text in files.items():
            path = args.out / name
            if not args.verify:
                path.write_bytes(text.encode())
            require(path.read_bytes() == text.encode(), "Metadata mismatch in " + name)
        print(f"{mode} verified, app {app.stat().st_size} bytes, full SHA-256 {records[full.name]['sha256']}")


if __name__ == "__main__":
    main()
