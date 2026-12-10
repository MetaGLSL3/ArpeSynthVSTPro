import pathlib

from PIL import Image, ImageDraw

from generate_icons import logo
from generate_textures import PANELS, brushed

ROOT = pathlib.Path(__file__).resolve().parent.parent
ART = ROOT / "Installer" / "Art"
GENERATED = ROOT / "Installer" / "Generated"
WINDOW = (600, 420)
BUTTONS = {"button": 0, "button_hover": 18, "button_pressed": -30}


def surface(name, width, height):
    tile = brushed(*PANELS[name])
    image = Image.new("RGB", (width, height))
    for left in range(0, width, tile.width):
        for top in range(0, height, tile.height):
            image.paste(tile, (left, top))
    return image


def bevel(image, width):
    draw = ImageDraw.Draw(image)
    right, bottom = image.width - 1, image.height - 1
    draw.line([(0, bottom), (0, 0), (right, 0)], fill=(242, 244, 247), width=width)
    draw.line([(0, bottom), (right, bottom), (right, 0)], fill=(58, 62, 69), width=width)


def background():
    image = surface("metal_dark.png", WINDOW[0] + 1, WINDOW[1] + 1)
    ImageDraw.Draw(image).line([(16, 86), (WINDOW[0] - 16, 86)], fill=(255, 179, 71), width=1)
    return image


def emblem():
    return logo().resize((64, 64), Image.Resampling.LANCZOS)


def plate(shade):
    image = surface("metal_header.png", 100, 28).point(lambda value: max(0, min(255, value + shade)))
    bevel(image, 2)
    return image


def rtf(text):
    escaped = []
    for character in text:
        if character in "\\{}":
            escaped.append("\\" + character)
        elif character == "\n":
            escaped.append("\\par\n")
        elif ord(character) > 127:
            escaped.append(f"\\u{ord(character)}?")
        else:
            escaped.append(character)
    return "{\\rtf1\\ansi{\\fonttbl{\\f0 Segoe UI;}}\\f0\\fs18\n" + "".join(escaped) + "}"


def main():
    ART.mkdir(parents=True, exist_ok=True)
    GENERATED.mkdir(parents=True, exist_ok=True)
    background().save(ART / "back.png")
    emblem().save(ART / "emblem.png")
    for name, shade in BUTTONS.items():
        plate(shade).save(ART / f"{name}.png")
    licence = (ROOT / "LICENSE").read_text(encoding="utf-8")
    (GENERATED / "License.rtf").write_text(rtf(licence), encoding="ascii")


if __name__ == "__main__":
    main()
