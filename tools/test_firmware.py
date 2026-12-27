"""Offline negative checks on the generated CYD packages, no SDK required."""
import argparse
from pathlib import Path

from pack_firmware import APP_OFFSET, MODES, ROOT, verify


def rejected(image, app, mode, case):
    try:
        verify(image, app, mode)
    except ValueError:
        return
    raise AssertionError("Accepted corrupt package: " + case)


def test(mode, location):
    stem = "roof-atlas-" + mode
    image = bytearray((location / (stem + "-FULL-4MB.bin")).read_bytes())
    app = bytearray((location / (stem + "-APP.bin")).read_bytes())
    verify(image, app, mode)
    rejected(image, app, MODES[(MODES.index(mode) + 1) % 3], "wrong renderer")
    rejected(image[:-1], app, mode, "truncated flash")
    rejected(image, app[:-1], mode, "truncated app")
    for index in (0, 0x1000, 0x8000, 0x9000, 0xE000, APP_OFFSET, 0x150000, -1):
        image[index] ^= 1
        rejected(image, app, mode, f"unexpected byte at {index:#x}")
        image[index] ^= 1
    for offset in (0, 2, 12, 28, 0x100, len(app) - 33, len(app) - 1):
        # A corrupted APP can also be embedded in a perfectly matching FULL.
        app[offset] ^= 1
        image[APP_OFFSET + offset] ^= 1
        rejected(image, app, mode, f"corrupted app at {offset:#x}")
        image[APP_OFFSET + offset] ^= 1
        app[offset] ^= 1
    print(f"{mode} passed 18 rejection checks")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--env", choices=MODES, action="append")
    parser.add_argument("--out", type=Path, default=ROOT / "dist")
    args = parser.parse_args()
    for name in args.env or MODES:
        test(name, args.out)
