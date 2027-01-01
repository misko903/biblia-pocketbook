"""Draws the icon: a fish, the old sign of Christians, with a cross, lines as thick as those of the icons in the menu of PocketBook. Needs Pillow."""
import os
from PIL import Image, ImageDraw, ImageOps
K, W = 8, 3.2  # drawn larger and made smaller; the line in points of the icon

if __name__ == '__main__':
    os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    im = Image.new('L', (100 * K, 100 * K), 255)
    d = ImageDraw.Draw(im)

    def line(points):
        p = [(x * K, y * K) for x, y in points]
        d.line(p, fill=0, width=round(W * K))
        for x, y in p: d.ellipse([x - W * K / 2, y - W * K / 2, x + W * K / 2, y + W * K / 2], fill=0)

    def curve(a, b, c): return [tuple((1 - t) ** 2 * p + 2 * t * (1 - t) * q + t * t * r for p, q, r in zip(a, b, c)) for t in (i / 96 for i in range(97))]
    # each side of the body goes on to the other end of the tail
    line(curve((8, 50), (42, 12), (74, 50)) + [(92, 70)])
    line(curve((8, 50), (42, 88), (74, 50)) + [(92, 30)])
    line([(40, 36), (40, 63)])
    line([(31.9, 44.1), (48.1, 44.1)])
    im = im.resize((100, 100), Image.LANCZOS)
    im.save('assets/icon.bmp')
    ImageOps.invert(im).save('assets/icon_f.bmp')
    im.save('docs/icon.png')
