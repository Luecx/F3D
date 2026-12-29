"""Generates all textures of the race example. Needs numpy and Pillow.

Usage: python tools/generate_race_textures.py
"""

from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

import generate_forest_textures as common

OUTPUT = Path(__file__).resolve().parent.parent / "assets" / "textures" / "race"
FONT_NAMES = ("DejaVuSans-Bold.ttf", "arialbd.ttf", "LiberationSans-Bold.ttf")
SIZE = common.SIZE


def save(name, image):
    OUTPUT.mkdir(parents=True, exist_ok=True)
    if not isinstance(image, Image.Image):
        image = Image.fromarray((np.clip(image, 0, 1) * 255 + 0.5).astype(np.uint8))
    image.save(OUTPUT / name, optimize=True)


def asphalt():
    """Small stones in dark bitumen with faint lighter tracks."""
    rng = np.random.default_rng(21)
    grain = common.fbm(SIZE, 256, 2, rng, 0.7)
    stones = np.clip((common.tileable_noise(SIZE, 340, rng) - 0.62) * 5, 0, 1)
    patches = common.fbm(SIZE, 4, 5, rng)
    height = 0.6 * grain + 0.5 * stones
    color = common.mix([0.215, 0.22, 0.235], [0.33, 0.335, 0.35], grain * 0.7 + patches * 0.3)
    color = common.mix(color, np.array([0.47, 0.47, 0.48]), stones * 0.5)
    color *= (0.84 + 0.32 * patches)[..., None]
    save("asphalt_albedo.png", color)
    save("asphalt_normal.png", common.normal_map(height, 1.6))


def boost():
    """An arrow in the driving direction on a dark plate. Repeats along the road."""
    width, height = 512, 512
    y, x = np.mgrid[0:height, 0:width].astype(float)
    across = np.abs(x / width - 0.5) * 2
    along = (1 - y / height + across * -0.55) % 1.0    # the top of the image lies ahead
    distance = np.minimum(np.abs(along - 0.35), 1)
    arrow = np.clip((0.17 - distance) * 60, 0, 1) * np.clip((0.86 - across) * 40, 0, 1)
    border = np.clip((across - 0.93) * 60, 0, 1)
    save("boost_albedo.png", common.mix(np.full((height, width, 3), 0.05), np.array([1.0, 0.62, 0.06]), np.maximum(arrow, border)))
    save("boost_emission.png", common.mix(np.zeros((height, width, 3)), np.array([1.0, 0.50, 0.03]), np.maximum(arrow, border * 0.6)))


def load_font(size):
    for name in FONT_NAMES:
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            continue
    raise SystemExit("No bold font found, tried " + ", ".join(FONT_NAMES))


def banner(name, text, background, foreground):
    """Sign over the road, 8 times as wide as high."""
    width, height = 2048, 256
    image = Image.new("RGB", (width, height), background)
    draw = ImageDraw.Draw(image)
    draw.text((width / 2, height / 2), text, font=load_font(190), fill=foreground, anchor="mm")
    for side in (-1, 1):
        for i in range(4):
            x = width / 2 + side * (width / 2 - 60 - i * 78)
            draw.polygon([(x - 38, 0), (x + 2, 0), (x + 38, height), (x - 2, height)], fill=foreground)
    save(name, image)


def curve_sign():
    """Arrows to the left for the outside of a curve."""
    size = 256
    image = Image.new("RGB", (size * 2, size), (235, 235, 230))
    draw = ImageDraw.Draw(image)
    for i in range(3):
        x = 24 + i * 170
        draw.polygon([(x, size / 2), (x + 80, 14), (x + 150, 14), (x + 70, size / 2), (x + 150, size - 14), (x + 80, size - 14)], fill=(196, 22, 26))
    save("curve_sign.png", image)


if __name__ == "__main__":
    asphalt()
    boost()
    banner("banner_start.png", "START", (18, 120, 62), (245, 245, 240))
    banner("banner_checkpoint.png", "CHECKPOINT", (20, 78, 170), (245, 245, 240))
    banner("banner_finish.png", "ZIEL", (188, 24, 28), (245, 245, 240))
    curve_sign()
