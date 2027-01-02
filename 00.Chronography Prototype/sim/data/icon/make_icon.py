"""Draws the program's icon: a ring of time that loops back on itself, you on it as a bright
dot and your Echo a fainter one behind. Each size is drawn for itself, bolder when small.

Run from anywhere: python make_icon.py  (needs Pillow). Writes app.ico beside this file."""
import math
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

SIZES = [16, 20, 24, 32, 40, 48, 64, 128, 256]
RING, YOU, ECHO, GROUND = (130, 220, 255), (255, 77, 230), (185, 140, 255), (20, 24, 38)
OVER = 8  # drawn this many times larger, then shrunk


def draw(size):
    n = size * OVER
    small = size <= 32
    middle, radius = n / 2, n * (0.31 if small else 0.30)
    width = n * (0.11 if small else 0.075)
    base = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    ImageDraw.Draw(base).rounded_rectangle([0, 0, n - 1, n - 1], radius=n * 0.22, fill=GROUND + (255,))

    def point(degrees, r=radius):  # clockwise from three o'clock, as on the screen
        a = math.radians(degrees)
        return middle + r * math.cos(a), middle + r * math.sin(a)

    def disc(d, centre, r, colour):
        x, y = centre
        d.ellipse([x - r, y - r, x + r, y + r], fill=colour)

    ring = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(ring)
    start, end = -35, 265  # open at the upper right, where it comes round again
    for k in range(start, end):  # brighter towards its head
        alpha = int(90 + 165 * (k - start) / (end - start))
        d.line([point(k), point(k + 2)], fill=RING + (alpha,), width=int(width))
        disc(d, point(k), width / 2, RING + (alpha,))
    # the arrow head
    tip, back = point(end + 34), end
    head = width * (1.35 if small else 1.5)
    d.polygon([tip, point(back, radius + head), point(back, radius - head)], fill=RING + (255,))

    glow = ring.filter(ImageFilter.GaussianBlur(n * 0.045))
    base.alpha_composite(glow)
    base.alpha_composite(ring)

    dots = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(dots)
    disc(d, point(65), n * (0.13 if small else 0.115), ECHO + (170,))
    disc(d, point(145), n * (0.17 if small else 0.14), YOU + (255,))
    base.alpha_composite(dots.filter(ImageFilter.GaussianBlur(n * 0.04)))
    base.alpha_composite(dots)
    disc(ImageDraw.Draw(base), point(145), n * 0.05, (255, 225, 250, 255))
    return base.resize((size, size), Image.LANCZOS)


images = [draw(size) for size in SIZES]
images[-1].save(Path(__file__).with_name("app.ico"), format="ICO", sizes=[(s, s) for s in SIZES],
                append_images=images[:-1])
