#!/usr/bin/env python3
"""Repair black pixels bordering non-black pixels in the two teapot sequences."""

from pathlib import Path
from tempfile import NamedTemporaryFile

import numpy as np
from PIL import Image


def repair_pixels(pixels: np.ndarray) -> tuple[np.ndarray, int]:
    """Average original 8-connected neighbours, including black neighbours."""
    rgb = pixels[:, :, :3]
    height, width = rgb.shape[:2]
    padded = np.pad(rgb, ((1, 1), (1, 1), (0, 0)))
    valid = np.pad(np.ones((height, width), dtype=np.uint8), 1)
    totals = np.zeros_like(rgb, dtype=np.uint32)
    counts = np.zeros((height, width), dtype=np.uint8)
    for dy in range(3):
        for dx in range(3):
            if (dy, dx) == (1, 1):
                continue
            totals += padded[dy : dy + height, dx : dx + width]
            counts += valid[dy : dy + height, dx : dx + width]

    replace = np.all(rgb == 0, axis=2) & np.any(totals != 0, axis=2)
    result = pixels.copy()
    # Round non-negative channel averages to the nearest integer, halves up.
    divisors = counts[replace, None].astype(np.uint32)
    result[replace, :3] = (totals[replace] + divisors // 2) // divisors
    return result, int(np.count_nonzero(replace))


def repair_file(path: Path) -> int:
    with Image.open(path) as image:
        if image.mode not in ("RGB", "RGBA"):
            raise ValueError(f"{path}: unsupported image mode {image.mode}")
        repaired, count = repair_pixels(np.array(image))
        info = image.info.copy()
    if not count:
        return 0

    with NamedTemporaryFile(dir=path.parent, suffix=".png", delete=False) as temp:
        temporary = Path(temp.name)
    try:
        Image.fromarray(repaired).save(temporary, **info)
        temporary.chmod(path.stat().st_mode)
        temporary.replace(path)
    finally:
        temporary.unlink(missing_ok=True)
    return count


def main() -> None:
    root = Path(__file__).resolve().parent / "anim"
    total = 0
    for name in ("crystal-teapot", "cloud-teapot"):
        folder = root / name
        if not folder.is_dir():
            raise FileNotFoundError(folder)
        paths = sorted(folder.glob("*.png"))
        if not paths:
            raise FileNotFoundError(f"No PNG images in {folder}")
        changed = 0
        for path in paths:
            count = repair_file(path)
            changed += count > 0
            total += count
            print(f"{path.relative_to(root)}: {count} pixels")
        print(f"{name}: processed {len(paths)} images, changed {changed}")
    print(f"Total: replaced {total} pixels")


if __name__ == "__main__":
    main()
