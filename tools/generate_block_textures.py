"""Generates the test textures of the block example. Needs numpy and Pillow.

One image is one square meter: a single color with a dashed cross through the
middle. So the lines stay away from the round edges of the blocks.

Usage: python tools/generate_block_textures.py
"""

from pathlib import Path

import numpy as np
from PIL import Image

import generate_forest_textures as common

OUTPUT = Path(__file__).resolve().parent.parent / "assets" / "textures" / "blocks"
SIZE = 512
LINE_WIDTH = 0.022     # in meters
DASHES = 4             # per meter
DASH_LENGTH = 0.56     # part of the distance between two dashes
LINE_STRENGTH = 0.85

GRAIN_SIZE = 1024
GRAIN_FREQUENCY = 128  # bumps per meter
GRAIN_STRENGTH = 0.6

COLORS = {
    "metal": (0.46, 0.44, 0.44),
    "orange": (0.95, 0.38, 0.08),
    "teal": (0.05, 0.50, 0.52),
}


def dashed_lines():
    """1 on the lines, 0 between them. Dashes are centered where the lines meet."""
    position = (np.arange(SIZE) + 0.5) / SIZE
    to_line = np.abs(position - 0.5)
    to_dash = np.abs((position * DASHES + 0.5) % 1.0 - 0.5) / DASHES
    line = np.clip((LINE_WIDTH / 2 - to_line) * SIZE + 0.5, 0, 1)
    dash = np.clip((DASH_LENGTH / DASHES / 2 - to_dash) * SIZE + 0.5, 0, 1)
    return np.maximum(np.outer(line, dash), np.outer(dash, line))


def plastic_grain():
    """Normal map with the fine, even bumps of molded plastic."""
    height = common.fbm(GRAIN_SIZE, GRAIN_FREQUENCY, 2, np.random.default_rng(5))
    return common.normal_map(height, GRAIN_STRENGTH)


if __name__ == "__main__":
    OUTPUT.mkdir(parents=True, exist_ok=True)
    lines = dashed_lines()[..., None] * LINE_STRENGTH
    for name, color in COLORS.items():
        image = np.array(color) * (1 - lines) + lines
        Image.fromarray((image * 255 + 0.5).astype(np.uint8)).save(OUTPUT / f"{name}.png", optimize=True)
    grain = plastic_grain()
    Image.fromarray((grain * 255 + 0.5).astype(np.uint8)).save(OUTPUT / "plastic_normal.png", optimize=True)
