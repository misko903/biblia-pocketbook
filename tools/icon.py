"""Draws the icon: an open book with a cross, lines as thick as those of the icons in the menu of PocketBook. Needs Pillow."""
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

    def curve(a, b, c): return [tuple((1 - t) ** 2 * p + 2 * t * (1 - t) * q + t * t * r for p, q, r in zip(a, b, c)) for t in (i / 24 for i in range(25))]
    for side in (-1, 1):
        def m(points): return [(50 + side * x, y) for x, y in points]
        line(m(curve((0, 48), (16, 38), (40, 42))))
        line(m(curve((0, 88), (16, 78), (40, 82))))
        line(m([(40, 42), (40, 82)]))
    line([(50, 48), (50, 88)])
    line([(50, 9), (50, 36)])
    line([(40.5, 18), (59.5, 18)])
    im = im.resize((100, 100), Image.LANCZOS)
    im.save('assets/icon.bmp')
    ImageOps.invert(im).save('assets/icon_f.bmp')
    im.save('docs/icon.png')
