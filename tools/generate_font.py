"""Generates the font atlas of the text renderer. Needs numpy and Pillow.

Usage: python tools/generate_font.py path/to/DejaVuSansMono.ttf
The result is assets/fonts/dejavu_sans_mono.png. Every pixel holds the distance to the outline of the character,
so text stays sharp at any size. The numbers below are repeated in src/rendering/text/font_atlas.h.
"""

import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

OUTPUT = Path(__file__).resolve().parent.parent / "assets" / "fonts" / "dejavu_sans_mono.png"

FIRST_CHARACTER = 32
CHARACTERS = 224  # up to the end of Latin-1
COLUMNS = 16
WIDTH = 24
HEIGHT = 48
SPREAD = 6  # space around each character and the largest distance that is stored

DETAIL = 4  # the characters are drawn this much larger to measure the distance


def distance_to(mask, limit):
    """Distance of every pixel to the closest one in the mask, at most the limit."""
    distance = np.where(mask, 0.0, float(limit))
    padded = np.pad(mask, limit)
    height, width = mask.shape
    for y in range(-limit, limit + 1):
        for x in range(-limit, limit + 1):
            length = (x * x + y * y) ** 0.5
            if length < limit:
                shifted = padded[limit + y:limit + y + height, limit + x:limit + x + width]
                np.minimum(distance, np.where(shifted, length, limit), out=distance)
    return distance


def main():
    font = ImageFont.truetype(sys.argv[1], 40 * DETAIL)
    cell_width = (WIDTH + 2 * SPREAD) * DETAIL
    cell_height = (HEIGHT + 2 * SPREAD) * DETAIL
    rows = CHARACTERS // COLUMNS
    image = Image.new("L", (COLUMNS * cell_width, rows * cell_height))
    draw = ImageDraw.Draw(image)
    for i in range(CHARACTERS):
        code = FIRST_CHARACTER + i
        if 127 <= code < 160:
            continue  # control characters
        x = (i % COLUMNS) * cell_width + SPREAD * DETAIL
        y = (i // COLUMNS) * cell_height + (SPREAD + 38) * DETAIL
        draw.text((x, y), chr(code), font=font, fill=255, anchor="ls")

    inside = np.asarray(image) > 127
    limit = SPREAD * DETAIL
    distance = distance_to(~inside, limit) - distance_to(inside, limit)
    height, width = inside.shape
    distance = distance.reshape(height // DETAIL, DETAIL, width // DETAIL, DETAIL).mean(axis=(1, 3))
    values = np.clip(0.5 + 0.5 * distance / limit, 0.0, 1.0)
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray((values * 255.0 + 0.5).astype(np.uint8)).save(OUTPUT, optimize=True)


if __name__ == "__main__":
    main()
