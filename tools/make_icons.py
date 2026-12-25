"""Draws the icons in res/ and the installer images. Needs Pillow: python -m pip install pillow

Every size is drawn separately with strokes on whole pixels, because scaling a large image down to
16 pixels makes the letters unreadable. The results are checked in, so this only has to be run
when the design changes.
"""

from pathlib import Path

from PIL import Image, ImageDraw

SIZES = [16, 20, 24, 28, 32, 40, 48, 64, 96, 128, 256]
SCALE = 16  # Draw enlarged, then reduce, to get smooth curves.


def draw_text(mask: ImageDraw.ImageDraw, size: int, margin: int) -> None:
    space = size - 2 * margin
    gap = max(1, round(space * 0.07))
    width = (space - 2 * gap) // 3
    stroke = max(1, min(round(size * 0.09), (width - 1) // 2))
    height = round(size * 0.6)
    left = margin + (space - 3 * width - 2 * gap) // 2
    top = (size - height) // 2
    bottom = top + height

    def rect(x0, y0, x1, y1, fill=255):
        mask.rectangle((x0 * SCALE, y0 * SCALE, x1 * SCALE - 1, y1 * SCALE - 1), fill=fill)

    def bowl(x0, y0, x1, y1):
        """A box with a hole in it whose right-hand corners are rounded."""
        for inset, fill in ((0, 255), (stroke, 0)):
            box = [(x0 + inset) * SCALE, (y0 + inset) * SCALE,
                   (x1 - inset) * SCALE - 1, (y1 - inset) * SCALE - 1]
            radius = max(0, width * 0.48 - inset) * SCALE
            mask.rounded_rectangle(box, radius, fill, corners=(False, True, True, False))

    # H
    x = left
    rect(x, top, x + stroke, bottom)
    rect(x + width - stroke, top, x + width, bottom)
    middle = top + (height - stroke) // 2
    rect(x, middle, x + width, middle + stroke)

    # D
    x += width + gap
    bowl(x, top, x + width, bottom)

    # R
    x += width + gap
    waist = middle + stroke
    leg = stroke * 1.15
    start = x + width * 0.4
    mask.polygon([(px * SCALE, py * SCALE) for px, py in (
        (start, waist - stroke / 2), (start + leg, waist - stroke / 2),
        (x + width, bottom), (x + width - leg, bottom))], fill=255)
    bowl(x, top, x + width, waist)
    rect(x, top, x + stroke, bottom)


def render(size: int, background: bool) -> Image.Image:
    big = size * SCALE
    text = Image.new("L", (big, big), 0)
    draw_text(ImageDraw.Draw(text), size, margin=max(1, round(size * 0.07)) if background else 0)
    text = text.resize((size, size), Image.BOX)

    if not background:
        image = Image.new("RGBA", (size, size), (255, 255, 255, 0))
        image.putalpha(text)
        return image

    plate = Image.new("L", (big, big), 0)
    ImageDraw.Draw(plate).rounded_rectangle((0, 0, big - 1, big - 1), big * 0.14, 255)
    image = Image.new("RGBA", (size, size), (0, 0, 0, 255))
    image.paste((255, 255, 255, 255), mask=text)
    image.putalpha(plate.resize((size, size), Image.BOX))
    return image


def save(path: Path, background: bool) -> None:
    images = [render(size, background) for size in SIZES]
    images[-1].save(path, sizes=[(size, size) for size in SIZES], append_images=images[:-1])


def installer_image(size: tuple[int, int], panel: int, logo: int, position: tuple[int, int]):
    """White, with a black panel of the given width on the left and the app icon on top."""
    image = Image.new("RGB", size, "white")
    image.paste("black", (0, 0, panel, size[1]))
    icon = render(logo, background=True)
    image.paste(icon, position, icon)
    return image


if __name__ == "__main__":
    root = Path(__file__).resolve().parent.parent
    save(root / "res" / "app.ico", background=True)
    save(root / "res" / "tray.ico", background=False)
    # The sizes are fixed by Windows Installer. The wizard writes its text on the white part.
    installer_image((493, 312), 164, 128, (18, 92)).save(root / "installer/dialog.jpg", quality=95)
    installer_image((493, 58), 0, 40, (441, 9)).save(root / "installer/banner.jpg", quality=95)
