"""Generates the textures of burning wood for the block example. Needs numpy and Pillow.

One image covers one log: the width runs once around it, the height from one end to the other.

Usage: python tools/generate_fire_textures.py
"""

from pathlib import Path

import numpy as np
from PIL import Image

import generate_forest_textures as common

OUTPUT = Path(__file__).resolve().parent.parent / "assets" / "textures" / "blocks"
SIZE = 1024
PIECES_AROUND = 9
PIECES_ALONG = 15


def charred_pieces(rng):
    """Charcoal breaks into rough rectangles. Returns the distance to the next crack and a random value per piece."""
    rows, columns = np.mgrid[0:SIZE, 0:SIZE] / SIZE
    x = columns * PIECES_AROUND + (common.fbm(SIZE, 6, 4, rng) - 0.5) * 1.6
    y = rows * PIECES_ALONG + (common.fbm(SIZE, 6, 4, rng) - 0.5) * 1.6
    offsets = rng.random((PIECES_ALONG, PIECES_AROUND, 2))
    values = rng.random((PIECES_ALONG, PIECES_AROUND))
    nearest = np.full((SIZE, SIZE), 1e6)
    second = np.full((SIZE, SIZE), 1e6)
    value = np.zeros((SIZE, SIZE))
    for i in (-1, 0, 1):
        for j in (-1, 0, 1):
            row, column = np.floor(y).astype(int) + i, np.floor(x).astype(int) + j
            offset = offsets[row % PIECES_ALONG, column % PIECES_AROUND] * 0.7 + 0.15
            distance = np.abs(column + offset[..., 0] - x) ** 1.6 + np.abs(row + offset[..., 1] - y) ** 1.6
            closer = distance < nearest
            second = np.where(closer, nearest, np.minimum(second, distance))
            value = np.where(closer, values[row % PIECES_ALONG, column % PIECES_AROUND], value)
            nearest = np.minimum(nearest, distance)
    return second - nearest, value


def smooth(low, high, x):
    t = np.clip((x - low) / (high - low), 0, 1)
    return t * t * (3 - 2 * t)


if __name__ == "__main__":
    rng = np.random.default_rng(21)
    to_crack, value = charred_pieces(rng)
    fine = common.fbm(SIZE, 64, 4, rng)
    fibres = common.fbm(SIZE, 96, 3, rng, stretch=12)
    patches = common.normalised(common.fbm(SIZE, 4, 4, rng))

    height = smooth(0.0, 0.35, to_crack) * (0.7 + 0.3 * value) + 0.12 * fibres + 0.08 * fine
    color = common.mix([0.035, 0.030, 0.028], [0.10, 0.092, 0.088], fibres * 0.6 + value * 0.4)
    ash = smooth(0.52, 0.75, patches + 0.35 * (fine - 0.5)) * smooth(0.05, 0.3, to_crack)
    color = common.mix(color, [0.46, 0.44, 0.42], ash * 0.65)

    # The cracks glow, in the hottest places also the surface around them.
    hot = smooth(0.45, 0.85, 1.0 - patches + 0.3 * (fine - 0.5))
    glow = (1.0 - smooth(0.0, 0.03 + 0.20 * hot, to_crack)) * smooth(0.05, 0.5, hot) + 0.35 * hot**3 * value
    glow = np.clip(glow, 0, 1)[..., None]
    emission = glow * np.array([1.0, 0.42, 0.10]) ** (1.0 + 0.9 * (1.0 - glow))

    OUTPUT.mkdir(parents=True, exist_ok=True)
    for name, image in (("charcoal", color), ("charcoal_glow", emission), ("charcoal_normal", common.normal_map(height, 5.0))):
        Image.fromarray((np.clip(image, 0, 1) * 255 + 0.5).astype(np.uint8)).save(OUTPUT / f"{name}.png", optimize=True)
