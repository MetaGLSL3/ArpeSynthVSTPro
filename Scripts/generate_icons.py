import pathlib

from PIL import Image, ImageDraw

from generate_textures import PANELS, brushed

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUTPUT = ROOT / "Assets" / "Icon"
SIZE = 1024
SUPERSAMPLING = 4
UNITS = 128
STROKE = 7
WAVES = [("#ffb347", 14, 96, 28), ("#b8f26b", 34, 78, 24), ("#5bc8ff", 54, 60, 20), ("#c58bff", 74, 42, 16)]
ICON_SIZES = [(side, side) for side in (16, 24, 32, 48, 64, 128, 256)]


def bezier(points, steps=96):
    result = []
    for index in range(steps + 1):
        position = index / steps
        weights = [(1 - position) ** 3, 3 * (1 - position) ** 2 * position,
                   3 * (1 - position) * position ** 2, position ** 3]
        result.append(tuple(sum(weight * point[axis] for weight, point in zip(weights, points)) for axis in (0, 1)))
    return result


def wave(left, middle, swing):
    third = 40 / 6
    xs = [left + third * step for step in range(7)]
    first = [(xs[0], middle), (xs[1], middle - swing), (xs[2], middle - swing), (xs[3], middle)]
    second = [(xs[3], middle), (xs[4], middle + swing), (xs[5], middle + swing), (xs[6], middle)]
    return bezier(first) + bezier(second)


def logo():
    side = SIZE * SUPERSAMPLING
    scale = side / UNITS
    image = Image.new("RGBA", (side, side))
    draw = ImageDraw.Draw(image)
    draw.ellipse([2 * scale, 2 * scale, 126 * scale, 126 * scale], fill="#14161a")
    radius = STROKE * scale / 2
    for colour, left, middle, swing in WAVES:
        for x, y in wave(left, middle, swing):
            draw.ellipse([x * scale - radius, y * scale - radius, x * scale + radius, y * scale + radius], fill=colour)
    return image.resize((SIZE, SIZE), Image.Resampling.LANCZOS)


def installer():
    margin = 32
    tile = brushed(*PANELS["metal_header.png"]).resize((SIZE, SIZE), Image.Resampling.BICUBIC).convert("RGBA")
    mask = Image.new("L", (SIZE, SIZE))
    ImageDraw.Draw(mask).rounded_rectangle([margin, margin, SIZE - margin, SIZE - margin], radius=160, fill=255)
    image = Image.new("RGBA", (SIZE, SIZE))
    image.paste(tile, (0, 0), mask)
    draw = ImageDraw.Draw(image)
    draw.rounded_rectangle([margin, margin, SIZE - margin, SIZE - margin], radius=160, outline="#3a3e45", width=20)
    emblem = logo().resize((690, 690), Image.Resampling.LANCZOS)
    image.alpha_composite(emblem, (80, 80))
    draw.ellipse([520, 520, 960, 960], fill="#ffb347", outline="#14161a", width=24)
    draw.rectangle([694, 610, 786, 760], fill="#1c1e22")
    draw.polygon([(620, 740), (860, 740), (740, 870)], fill="#1c1e22")
    return image


def main():
    OUTPUT.mkdir(parents=True, exist_ok=True)
    application = logo()
    application.save(OUTPUT / "app_icon.png", optimize=True)
    application.resize((256, 256), Image.Resampling.LANCZOS).save(OUTPUT / "app_icon.ico", sizes=ICON_SIZES)
    setup = installer()
    setup.save(OUTPUT / "installer_icon.png", optimize=True)
    setup.resize((256, 256), Image.Resampling.LANCZOS).save(OUTPUT / "installer_icon.ico", sizes=ICON_SIZES)


if __name__ == "__main__":
    main()
