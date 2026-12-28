"""Generates all textures of the forest example. Needs numpy and Pillow.

Usage: python tools/generate_forest_textures.py [name ...]
Without names all textures are written to assets/textures/forest, each in a process of its own.
"""

import math
import multiprocessing
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

OUTPUT = Path(__file__).resolve().parent.parent / "assets" / "textures" / "forest"
SIZE = 1024


# ---------------------------------------------------------------- helpers

def noise_axis(size, frequency):
    position = np.arange(size) * frequency / size
    low = position.astype(int)
    t = position - low
    return low, (low + 1) % frequency, t * t * t * (t * (t * 6 - 15) + 10)


def tileable_noise(size, frequency, rng, stretch=1):
    """Value noise with smooth interpolation that repeats at the borders. Values in 0..1."""
    frequency_y = max(1, frequency // stretch)
    grid = rng.random((frequency_y, frequency))
    low_y, high_y, ty = noise_axis(size, frequency_y)
    low_x, high_x, tx = noise_axis(size, frequency)
    rows = grid[low_y] * (1 - ty)[:, None] + grid[high_y] * ty[:, None]
    return rows[:, low_x] * (1 - tx) + rows[:, high_x] * tx


def fbm(size, frequency, octaves, rng, gain=0.5, stretch=1):
    result = np.zeros((size, size))
    amplitude, total = 1.0, 0.0
    for _ in range(octaves):
        if frequency > size // 2:
            break
        result += amplitude * tileable_noise(size, frequency, rng, stretch)
        total += amplitude
        amplitude *= gain
        frequency *= 2
    return result / total


def normalised(values):
    return (values - values.min()) / (values.max() - values.min())


def mix(a, b, t):
    t = t[..., None] if np.ndim(t) == 2 else t
    return np.asarray(a) * (1 - t) + np.asarray(b) * t


def normal_map(height, strength):
    """Tangent-space normals in OpenGL convention. The first row of an image is its top."""
    dx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) * strength
    dy = (np.roll(height, 1, 0) - np.roll(height, -1, 0)) * strength
    normal = np.dstack([-dx, -dy, np.ones_like(height)])
    normal /= np.linalg.norm(normal, axis=2, keepdims=True)
    return normal * 0.5 + 0.5


def save(name, image):
    OUTPUT.mkdir(parents=True, exist_ok=True)
    Image.fromarray((np.clip(image, 0, 1) * 255 + 0.5).astype(np.uint8)).save(OUTPUT / name, optimize=True)


def save_ground(name, color, height, strength):
    """The alpha channel holds the height, the terrain shader blends the layers with it."""
    save(f"{name}_albedo.png", np.dstack([color, normalised(height)]))
    save(f"{name}_normal.png", normal_map(height, strength))


def box_blur(image, radius):
    """Average over a square, computed with prefix sums."""
    for axis in (0, 1):
        padding = [(0, 0)] * 3
        padding[axis] = (radius + 1, radius)
        sums = np.cumsum(np.pad(image, padding), axis=axis)
        count = image.shape[axis]
        low = np.take(sums, np.arange(count), axis=axis)
        high = np.take(sums, np.arange(count) + 2 * radius + 1, axis=axis)
        image = (high - low) / (2 * radius + 1)
    return image


def save_cutout(name, image):
    """Halves the size and spreads the colors into the transparent area, so that no dark fringes appear."""
    image = image.resize((image.width // 2, image.height // 2), Image.LANCZOS)
    pixels = np.asarray(image).astype(float) / 255
    alpha = pixels[..., 3:]
    color, weight = pixels[..., :3] * alpha, alpha.copy()
    result, known = np.zeros_like(color), np.zeros_like(alpha)
    for radius in (0, 2, 6, 16, 48, 150):
        blurred_color, blurred_weight = color, weight
        if radius:
            blurred = box_blur(np.dstack([color, weight]), radius)
            blurred_color, blurred_weight = blurred[..., :3], blurred[..., 3:]
        fill = (known == 0) & (blurred_weight > 0.004)
        result = np.where(fill, blurred_color / np.maximum(blurred_weight, 1e-6), result)
        known = np.maximum(known, fill)
    average = color.sum((0, 1)) / weight.sum()
    save(name, np.dstack([np.where(known > 0, result, average), alpha[..., 0]]))


def stamp(color, height, sprite_color, sprite_height, mask, row, column, base):
    """Puts a sprite on a tileable texture. It only covers what lies lower."""
    size = height.shape[0]
    rows = (np.arange(mask.shape[0]) + row) % size
    columns = (np.arange(mask.shape[1]) + column) % size
    area = np.ix_(rows, columns)
    top = base + sprite_height
    visible = mask & (top > height[area])
    height[area] = np.where(visible, top, height[area])
    color[area] = np.where(visible[..., None], sprite_color, color[area])


def rotated_grid(radius, angle):
    y, x = np.mgrid[-radius:radius + 1, -radius:radius + 1].astype(float)
    return x * math.cos(angle) + y * math.sin(angle), -x * math.sin(angle) + y * math.cos(angle)


# ---------------------------------------------------------------- ground

def ground_litter():
    """Dead leaves, needles and twigs on dark soil."""
    rng = np.random.default_rng(1)
    height = fbm(SIZE, 8, 6, rng) * 0.4
    color = mix([0.13, 0.085, 0.05], [0.24, 0.17, 0.10], fbm(SIZE, 32, 4, rng))
    palette = np.array([[0.42, 0.25, 0.11], [0.34, 0.20, 0.10], [0.50, 0.33, 0.15], [0.27, 0.17, 0.09], [0.45, 0.36, 0.18], [0.36, 0.33, 0.14]])
    for i in range(3600):
        length = rng.uniform(16, 34)
        radius = int(length) + 2
        u, v = rotated_grid(radius, rng.uniform(0, 2 * math.pi))
        u = u / length
        v = v / length
        width = 0.42 * np.sqrt(np.clip(1 - u * u, 0, 1)) * (1 - 0.35 * u)
        mask = np.abs(v) < width * (0.9 + 0.1 * np.cos(u * 30))
        curl = rng.uniform(0.0, 0.5)
        vein = np.exp(-(v * 26) ** 2) + 0.35 * np.exp(-((np.abs(np.mod(u * 6 - np.abs(v) * 5, 1) - 0.5) - 0.5) * 9) ** 2)
        shade = palette[rng.integers(len(palette))] * rng.uniform(0.6, 1.15)
        sprite = shade * (1 - 0.35 * vein + 0.2 * v / 0.4)[..., None]
        stamp(color, height, sprite, 0.10 + curl * v * v + 0.04 * u, mask, rng.integers(SIZE), rng.integers(SIZE), 0.25 + 0.35 * i / 3600)
    for i in range(900):
        length = rng.uniform(14, 60)
        u, v = rotated_grid(int(length) + 2, rng.uniform(0, 2 * math.pi))
        thickness = rng.uniform(0.9, 2.4)
        mask = (np.abs(u) < length) & (np.abs(v + 2 * np.sin(u / 15)) < thickness)
        shade = np.array([0.30, 0.21, 0.13]) * rng.uniform(0.5, 1.2)
        stamp(color, height, np.broadcast_to(shade, mask.shape + (3,)), 0.12 - 0.02 * (v / thickness) ** 2, mask, rng.integers(SIZE), rng.integers(SIZE), 0.55)
    color *= (0.45 + 0.75 * normalised(height))[..., None]
    save_ground("litter", color, height, 7)


def ground_grass():
    """Short grass and moss seen from above."""
    rng = np.random.default_rng(2)
    height = fbm(SIZE, 8, 5, rng) * 0.3
    color = mix([0.09, 0.11, 0.035], [0.17, 0.20, 0.07], fbm(SIZE, 16, 5, rng))
    tone = fbm(SIZE, 4, 4, rng)
    for i in range(26000):
        length = rng.uniform(9, 24)
        radius = int(length) + 2
        u, v = rotated_grid(radius, rng.uniform(0, 2 * math.pi))
        t = np.clip(u / length * 0.5 + 0.5, 0, 1)
        bend = rng.uniform(-4, 4) * t * t
        mask = (np.abs(u) < length) & (np.abs(v - bend) < 1.9 * (1 - t) + 0.45)
        row, column = rng.integers(SIZE), rng.integers(SIZE)
        dryness = np.clip((tone[row, column] - 0.45) * 2 + rng.uniform(-0.3, 0.3), 0, 1)
        shade = mix([0.27, 0.40, 0.10], [0.46, 0.46, 0.18], dryness) * rng.uniform(0.65, 1.15)
        sprite = shade * (0.45 + 0.65 * t)[..., None]
        stamp(color, height, sprite, 0.25 * t, mask, row - radius, column - radius, rng.uniform(0.1, 0.5))
    color *= (0.5 + 0.6 * normalised(height))[..., None]
    save_ground("grass", color, height, 4)


def ground_pebbles():
    """Rounded river stones of two sizes."""
    rng = np.random.default_rng(3)
    height = fbm(SIZE, 64, 3, rng) * 0.12
    color = mix([0.20, 0.17, 0.13], [0.36, 0.31, 0.24], fbm(SIZE, 64, 4, rng))
    palette = np.array([[0.42, 0.40, 0.37], [0.30, 0.30, 0.31], [0.52, 0.47, 0.40], [0.38, 0.32, 0.26], [0.56, 0.54, 0.50], [0.27, 0.29, 0.28], [0.44, 0.33, 0.27]])
    grain = fbm(SIZE, 64, 4, rng)
    for low, high, count in ((8, 18, 5200), (20, 46, 640), (46, 74, 90)):
        for _ in range(count):
            length = rng.uniform(low, high)
            u, v = rotated_grid(int(length) + 3, rng.uniform(0, 2 * math.pi))
            u = u / length
            v = v / (length * rng.uniform(0.62, 0.92))
            power = rng.uniform(2.0, 2.8)
            angle = np.arctan2(v, u)
            wobble = 1 + 0.05 * np.sin(angle * 3 + rng.uniform(0, 6)) + 0.03 * np.sin(angle * 5 + rng.uniform(0, 6))
            distance = (np.abs(u) ** power + np.abs(v) ** power) ** (1 / power) * wobble
            mask = distance < 1
            dome = np.sqrt(np.clip(1 - distance ** 2.4, 0, 1))
            row, column = rng.integers(SIZE), rng.integers(SIZE)
            area = np.ix_((np.arange(mask.shape[0]) + row) % SIZE, (np.arange(mask.shape[1]) + column) % SIZE)
            shade = palette[rng.integers(len(palette))] * rng.uniform(0.75, 1.2)
            band = 1 + 0.12 * np.sin(u * rng.uniform(4, 14) + v * rng.uniform(0, 6)) * (rng.random() < 0.4)
            sprite = shade * ((0.75 + 0.5 * grain[area]) * band * (0.45 + 0.55 * dome))[..., None]
            stamp(color, height, sprite, dome * length / 74 * 0.8, mask, row, column, rng.uniform(0.05, 0.16))
    save_ground("pebbles", color, height, 9)


def ground_rock():
    """Layered grey rock with cracks and lichen."""
    rng = np.random.default_rng(4)
    warp_x = (fbm(SIZE, 4, 5, rng) - 0.5) * 190
    warp_y = (fbm(SIZE, 4, 5, rng) - 0.5) * 190
    rows, columns = np.mgrid[0:SIZE, 0:SIZE]
    warped = lambda image: image[(rows + warp_y).astype(int) % SIZE, (columns + warp_x).astype(int) % SIZE]
    ridges = lambda frequency: 1 - np.abs(2 * warped(fbm(SIZE, frequency, 5, rng)) - 1)
    large = warped(fbm(SIZE, 4, 7, rng, 0.55))
    cracks = np.clip((ridges(6) - 0.955) / 0.045, 0, 1) + 0.6 * np.clip((ridges(13) - 0.965) / 0.035, 0, 1)
    fine = fbm(SIZE, 64, 4, rng, 0.6)
    height = large + 0.10 * fine - 0.13 * np.clip(cracks, 0, 1)
    color = mix([0.25, 0.245, 0.235], [0.50, 0.48, 0.45], np.clip((large - 0.3) * 2.2, 0, 1))
    color *= (0.72 + 0.56 * fine)[..., None]
    color *= (1 - 0.55 * np.clip(cracks, 0, 1))[..., None]
    lichen = np.clip((fbm(SIZE, 10, 6, rng, 0.62) - 0.57) * 9, 0, 1) * 0.6
    color = mix(color, np.array([0.46, 0.47, 0.34]) * (0.7 + 0.5 * fine)[..., None], lichen)
    save_ground("rock", color, height, 16)


# ---------------------------------------------------------------- bark

def bark():
    """Rough bark with long vertical furrows. Repeats in both directions."""
    rng = np.random.default_rng(5)
    rows, columns = np.mgrid[0:SIZE, 0:SIZE]
    warp = (fbm(SIZE, 6, 5, rng) - 0.5) * 90
    warped = lambda image: image[rows, (columns + warp).astype(int) % SIZE]
    ridge = lambda frequency, stretch: np.abs(2 * warped(fbm(SIZE, frequency, 2, rng, 0.35, stretch)) - 1)
    # The furrows run where the noise crosses its middle, short cross cracks split the plates.
    plates = np.clip(ridge(20, 6) * 4.5, 0, 1) * (0.55 + 0.45 * np.clip(ridge(36, 5) * 5, 0, 1))
    plates *= 0.75 + 0.25 * np.clip(np.abs(2 * fbm(SIZE, 14, 3, rng) - 1) * 7, 0, 1)
    fine = fbm(SIZE, 64, 4, rng, 0.6, 3)
    height = 0.75 * plates ** 0.8 + 0.25 * fine
    color = mix([0.10, 0.075, 0.06], [0.52, 0.43, 0.35], np.clip(height * 1.15 - 0.1, 0, 1))
    color *= (0.65 + 0.7 * fbm(SIZE, 6, 5, rng))[..., None]
    moss = np.clip((fbm(SIZE, 5, 6, rng) - 0.54) * 6, 0, 1) * 0.45
    color = mix(color, np.array([0.19, 0.24, 0.08]) * (0.5 + 0.8 * height)[..., None], moss)
    save("bark_albedo.png", color)
    save("bark_normal.png", normal_map(height, 7))


def birch_bark():
    """White bark with dark horizontal lenticels."""
    rng = np.random.default_rng(6)
    fine = fbm(SIZE, 32, 5, rng, 0.6)
    streaks = tileable_noise(SIZE, 128, rng)[:, (np.arange(SIZE) // 8)]
    color = mix([0.60, 0.57, 0.52], [0.84, 0.82, 0.77], np.clip(fbm(SIZE, 5, 5, rng) * 0.7 + streaks * 0.45, 0, 1))
    height = 0.5 + 0.12 * fine + 0.08 * streaks
    for i in range(330):
        large = i < 34
        length = rng.uniform(60, 170) if large else rng.uniform(10, 60)
        thickness = rng.uniform(9, 26) if large else rng.uniform(1.4, 4.5)
        extent_x, extent_y = int(length) + 2, int(thickness * 2.4) + 2
        y, x = np.mgrid[-extent_y:extent_y + 1, -extent_x:extent_x + 1].astype(float)
        row, column = rng.integers(SIZE), rng.integers(SIZE)
        area = np.ix_((np.arange(y.shape[0]) + row) % SIZE, (np.arange(y.shape[1]) + column) % SIZE)
        edge = np.abs(y) / thickness + (x / length) ** 2 + (fine[area] - 0.5) * (2.4 if large else 0.9)
        amount = np.clip((1 - edge) * 3, 0, 1) * 0.92
        color[area] = mix(color[area], np.array([0.10, 0.085, 0.075]) * (0.6 + 0.8 * fine[area])[..., None], amount)
        height[area] -= 0.22 * amount
    color *= (0.85 + 0.3 * fine)[..., None]
    save("birch_bark_albedo.png", color)
    save("birch_bark_normal.png", normal_map(height, 6))


# ---------------------------------------------------------------- leaves, drawn at twice the size

def rgba(color, factor=1.0):
    return tuple(int(np.clip(c * factor, 0, 1) * 255) for c in color) + (255,)


def draw_leaf(draw, x, y, angle, length, width, color):
    """A leaf with a light midrib and one darker half."""
    direction, side = np.array([math.cos(angle), math.sin(angle)]), np.array([-math.sin(angle), math.cos(angle)])
    t = np.linspace(0, 1, 15)
    profile = width * np.sin(math.pi * t ** 0.8) ** 0.85
    base = np.array([x, y])
    middle = base + t[:, None] * length * direction
    left, right = middle + profile[:, None] * side, middle - profile[:, None] * side
    draw.polygon([tuple(p) for p in np.vstack([middle, left[::-1]])], fill=rgba(color, 0.86))
    draw.polygon([tuple(p) for p in np.vstack([middle, right[::-1]])], fill=rgba(color, 1.08))
    for i in range(3, 13, 2):
        reach = min(i + 2, 14)
        for border in (left, right):
            draw.line([tuple(middle[i]), tuple(middle[i] * 0.15 + border[reach] * 0.85)], fill=rgba(color, 1.22), width=2)
    draw.line([tuple(middle[0]), tuple(middle[-1])], fill=rgba(color, 1.45), width=4)


def leaf_twig(name, seed, leaf_length, leaf_width, colors, twig_color, density):
    """A spray of twigs with leaves. The stem starts at the bottom centre."""
    rng = np.random.default_rng(seed)
    size = SIZE * 2
    image = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    leaves = []

    def grow(x, y, angle, length, thickness, depth):
        steps = 9
        for i in range(steps):
            nx, ny = x + math.cos(angle) * length / steps, y + math.sin(angle) * length / steps
            draw.line([(x, y), (nx, ny)], fill=rgba(twig_color, rng.uniform(0.8, 1.1)), width=max(2, int(thickness * (1 - 0.6 * i / steps))))
            x, y = nx, ny
            angle += rng.uniform(-0.12, 0.12)
            if depth > 0 and 1 <= i <= 7:
                side = 1 if i % 2 else -1
                grow(x, y, angle + side * rng.uniform(0.6, 0.95), length * rng.uniform(0.42, 0.62), thickness * 0.6, depth - 1)
            if depth < 2:
                if rng.random() < density:
                    leaves.append((x, y, angle + rng.choice([-1, 1]) * rng.uniform(0.45, 1.25)))
        leaves.append((x, y, angle))

    grow(size / 2, size - 6, -math.pi / 2, size * 0.72, 16, 2)
    order = rng.permutation(len(leaves))
    for rank, index in enumerate(order):
        x, y, angle = leaves[index]
        scale = rng.uniform(0.7, 1.15)
        length = leaf_length * scale
        tip = (x + math.cos(angle) * length, y + math.sin(angle) * length)
        if not all(8 < value < size - 8 for value in tip):
            continue
        color = np.array(colors[rng.integers(len(colors))]) * rng.uniform(0.85, 1.12) * (0.45 + 0.65 * rank / len(leaves))
        draw_leaf(draw, x, y, angle, length, leaf_width * scale, color)
    save_cutout(name, image)


def beech_leaves():
    leaf_twig("beech_leaves.png", 7, 168, 46, [[0.29, 0.44, 0.10], [0.24, 0.40, 0.09], [0.37, 0.50, 0.13]], [0.24, 0.17, 0.12], 0.48)


def birch_leaves():
    leaf_twig("birch_leaves.png", 12, 112, 38, [[0.40, 0.52, 0.13], [0.33, 0.47, 0.11], [0.52, 0.55, 0.15]], [0.22, 0.14, 0.11], 0.52)


def spruce_branch():
    """A flat spruce branch. The stem starts at the bottom centre."""
    rng = np.random.default_rng(9)
    size = SIZE * 2
    image = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)

    def twig(x, y, angle, length, thickness):
        steps = max(4, int(length / 7))
        droop = rng.uniform(-0.004, 0.004)
        for i in range(steps):
            t = i / steps
            nx, ny = x + math.cos(angle) * length / steps, y + math.sin(angle) * length / steps
            draw.line([(x, y), (nx, ny)], fill=rgba([0.22, 0.14, 0.08]), width=max(2, int(thickness * (1 - 0.7 * t))))
            young = t ** 3
            for side in (-1, 1):
                for _ in range(2):
                    needle = rng.uniform(26, 40) * (1 - 0.35 * t)
                    direction = angle + side * rng.uniform(0.45, 0.95)
                    color = mix([0.10, 0.20, 0.085], [0.25, 0.37, 0.12], np.float64(young)) * rng.uniform(0.7, 1.3)
                    draw.line([(x, y), (x + math.cos(direction) * needle, y + math.sin(direction) * needle)], fill=rgba(color), width=4)
            x, y = nx, ny
            angle += droop

    def branch(x, y, angle, length, depth):
        count = int(length / 92) if depth else 0
        for i in range(count):
            t = (i + 0.6) / count
            side = 1 if i % 2 else -1
            px, py = x + math.cos(angle) * length * t, y + math.sin(angle) * length * t
            branch(px, py, angle + side * rng.uniform(0.7, 0.95), length * (0.56 if depth == 2 else 0.4) * (1.05 - t) * rng.uniform(0.85, 1.1) + 50, depth - 1)
        twig(x, y, angle, length, 13 if depth == 2 else 6)

    branch(size / 2, size - 4, -math.pi / 2, size * 0.93, 2)
    save_cutout("spruce_branch.png", image)


def fern_frond():
    """A fern frond that starts at the bottom centre."""
    rng = np.random.default_rng(10)
    width, height = SIZE, SIZE * 2
    image = Image.new("RGBA", (width, height), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    count = 25
    for i in range(count):
        t = i / (count - 1)
        y = height * (0.90 - 0.87 * t)
        reach = width * 0.46 * math.sin(math.pi * min(1.0, (t * 0.86 + 0.14))) ** 0.75 * (1 - 0.25 * t) + 6
        for side in (-1, 1):
            angle = (-0.32 - 0.35 * t) * 1.0
            direction = np.array([side * math.cos(angle), math.sin(angle)])
            color = np.array([0.23, 0.40, 0.09]) * rng.uniform(0.8, 1.15) + np.array([0.08, 0.07, 0.01]) * t
            leaflets = max(4, int(reach / 21))
            for j in range(leaflets):
                s = j / leaflets
                p = np.array([width / 2, y]) + direction * reach * s
                length = (width * 0.040) * (1 - s) ** 0.6 * (1 - 0.45 * t) + 5
                for up in (-1, 1):
                    leaflet_angle = math.atan2(direction[1], direction[0]) + up * 1.05 * side
                    draw_leaf(draw, p[0], p[1], leaflet_angle, length, length * 0.26, color)
            end = np.array([width / 2, y]) + direction * reach
            draw.line([(width / 2, y), tuple(end)], fill=rgba(color, 0.8), width=4)
    draw.line([(width / 2, height), (width / 2, height * 0.03)], fill=rgba([0.30, 0.30, 0.10]), width=9)
    save_cutout("fern.png", image)


TEXTURES = [ground_litter, ground_grass, ground_pebbles, ground_rock, bark, birch_bark, beech_leaves, birch_leaves, spruce_branch, fern_frond]

if __name__ == "__main__":
    chosen = [texture for texture in TEXTURES if len(sys.argv) == 1 or texture.__name__ in sys.argv[1:]]
    processes = [multiprocessing.Process(target=texture) for texture in chosen]
    for process in processes:
        process.start()
    for process in processes:
        process.join()
    sys.exit(any(process.exitcode for process in processes))
