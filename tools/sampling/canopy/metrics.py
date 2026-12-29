"""Score the two synchronized, 24-frame Grow Ladder captures with NumPy.

Use a capture directory containing walk/ and pan/, each with poses.csv and
the nine little-endian RGB565 streams written by capture.cpp. Only the top
320 by 208 scene pixels count, excluding the HUD. Scores weight RGB equally
after scaling the original 5/6/5 codes to 0 through 255 without rounding.

rgb_mae and rgb_rmse compare each frame to Native. delta_rmse compares the
23 consecutive frame differences to Native, without looping or crossing
routes. This measures disagreement with Native motion, including animation
and changes in detail. half_exact_pct counts bit-identical Half pixels.
"""
import argparse
import csv
import io
from pathlib import Path
import sys

import numpy as np


FRAMES, HEIGHT, WIDTH, SCENE = 24, 240, 320, 208
METHODS = {
    "half": "Half", "edge": "Edge", "weave": "Weave",
    "stagger": "Staggered", "temporal": "Temporal", "contour": "Contour",
    "current": "Current", "ripple": "Ripple", "native": "Native",
}


def check_poses(folder):
    """Require one matching camera and tick for each method at every frame."""
    path = folder / "poses.csv"
    poses = {}
    seen = set()
    with path.open(encoding="utf-8", newline="") as stream:
        for row in csv.DictReader(stream):
            name, frame = row["method"], int(row["frame"])
            if name not in METHODS or not 1 <= frame <= FRAMES or (name, frame) in seen:
                raise ValueError(f"{path} has an unexpected or duplicate {name} frame {frame}")
            seen.add((name, frame))
            pose = tuple(float(row[k]) for k in ("x", "feet", "z", "yaw", "pitch"))
            if not np.isfinite(pose).all() or pose != poses.setdefault(frame, pose):
                raise ValueError(f"{path} has a camera mismatch at {name} frame {frame}")
            if int(row["tick"]) != 6 * frame:
                raise ValueError(f"{path} has an unexpected tick at {name} frame {frame}")
    if len(seen) != FRAMES * len(METHODS):
        raise ValueError(f"{path} is missing one or more method/frame pairs")
    moving = poses[1][:3] != poses[FRAMES][:3]
    if moving != (folder.name == "walk"):
        raise ValueError(f"{path} does not match the expected camera route")


def read_frames(folder, method):
    path = folder / f"{method}.rgb565"
    expected = FRAMES * HEIGHT * WIDTH * 2
    if path.stat().st_size != expected:
        raise ValueError(f"{path} must contain exactly {expected} bytes")
    return np.fromfile(path, dtype="<u2").reshape(FRAMES, HEIGHT, WIDTH)[:, :SCENE]


def score(pixels, native, half):
    # Work one channel at a time. Subtract signed values before rescaling
    # so a darkening pixel cannot wrap around to a large positive error.
    mae = mse = delta_mse = 0.0
    for shift, mask in ((11, 31), (5, 63), (0, 31)):
        error = ((pixels >> shift) & mask).astype(np.float64)
        error -= (native >> shift) & mask
        error *= 255.0 / mask
        mae += np.abs(error).mean()
        mse += np.square(error).mean()
        delta_mse += np.square(np.diff(error, axis=0)).mean()
    return mae / 3, np.sqrt(mse / 3), np.sqrt(delta_mse / 3), 100 * np.mean(pixels == half)


def report(root):
    output = io.StringIO()
    writer = csv.writer(output, lineterminator="\n")
    writer.writerow(("route", "method", "label", "rgb_mae", "rgb_rmse", "delta_rmse", "half_exact_pct"))
    for route in ("walk", "pan"):
        folder = root / route
        check_poses(folder)
        native, half = read_frames(folder, "native"), read_frames(folder, "half")
        for method, label in METHODS.items():
            values = score(read_frames(folder, method), native, half)
            writer.writerow([route, method, label, *(f"{value:.3f}" for value in values)])
    return output.getvalue()


def fixed_report(folder):
    """Freeze geometry, pose, lights, and art. Vary only the reconstruction."""
    output = io.StringIO()
    writer = csv.writer(output, lineterminator="\n")
    writer.writerow(("method", "mean_changed_percent", "peak_channel_step", "ever_changed"))
    for name in METHODS:
        frames = read_frames(folder, name)
        changing = frames[1:] != frames[:-1]
        peak = 0
        for shift, mask in ((11, 31), (5, 63), (0, 31)):
            def codes(values):
                return ((values >> shift) & mask).astype(np.int16)
            channel = codes(frames)
            peak = max(peak, int(np.abs(np.diff(channel, axis=0)).max()))
            if name == "ripple":
                difference = channel - codes(read_frames(folder, "weave"))
                if np.any(difference[:, ::2] + difference[:, 1::2]):
                    raise ValueError("Ripple pair changed channel energy")
        if name == "current" and peak > 1:
            raise ValueError("Current exceeded one code")
        if changing.any() != (name in ("current", "temporal", "ripple")):
            raise ValueError(f"Unexpected phase response for {name}")
        writer.writerow((name, f"{100*changing.mean():.4f}", peak, changing.any(axis=0).sum()))
    return output.getvalue()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path, help="Capture directory containing walk/ and pan/")
    parser.add_argument("--output", "-o", type=Path, help="CSV path, default ROOT/metrics.csv, or - for stdout")
    parser.add_argument("--fixed", action="store_true", help="Check phase-only output in fixed/")
    args = parser.parse_args()
    try:
        result = fixed_report(args.root / "fixed") if args.fixed else report(args.root)
        target = args.output or args.root / ("fixed.csv" if args.fixed else "metrics.csv")
        if target == Path("-"):
            sys.stdout.write(result)
        else:
            target.write_text(result, encoding="utf-8", newline="")
    except (KeyError, OSError, ValueError, csv.Error) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    main()
