"""Draws the icon: a book with a fish, the old sign of Christians, on its cover. Needs Pillow."""
import os
from PIL import Image, ImageDraw, ImageOps
K = 24  # drawn larger and made smaller


def curve(a, b, c, d, n):
    return [tuple((1 - t) ** 3 * p + 3 * t * (1 - t) ** 2 * q + 3 * t * t * (1 - t) * r + t ** 3 * s for p, q, r, s in zip(a, b, c, d)) for t in (i / n for i in range(n + 1))]


if __name__ == '__main__':
    os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    im = Image.new('L', (100 * K, 100 * K), 255)
    d = ImageDraw.Draw(im)

    def line(points, width):
        p, r = [(x * K, y * K) for x, y in points], width * K / 2
        d.line(p, fill=0, width=round(width * K))
        for x, y in p: d.ellipse([x - r, y - r, x + r, y + r], fill=0)

    # the cover and its back
    d.rounded_rectangle([14 * K, 5 * K, 86 * K, 95 * K], 9 * K, fill=0)
    d.rounded_rectangle([17.4 * K, 8.4 * K, 82.6 * K, 91.6 * K], 6 * K, fill=255)
    line([(26, 7), (26, 93)], 3.4)
    # the fish: the upper side goes on to the lower end of the tail, the lower one is its mirror
    x, y, w, h, tail = 32, 50, 45, 14, 10
    side = curve((x, y), (x + .2 * w, y - 1.2 * h), (x + .5 * w, y - 1.55 * h), (x + .8 * w, y), 120)
    (x1, y1), (x2, y2) = side[-2:]
    k = .06 * w / (x2 - x1)
    side += curve((x2, y2), (x2 + (x2 - x1) * k, y2 + (y2 - y1) * k), (x + .94 * w, y + .75 * tail), (x + w, y + tail), 40)[1:]
    line(side, 3)
    line([(a, 2 * y - b) for a, b in side], 3)
    im = im.resize((100, 100), Image.LANCZOS)
    im.save('assets/icon.bmp')
    ImageOps.invert(im).save('assets/icon_f.bmp')
    im.save('docs/icon.png')
