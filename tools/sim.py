"""Runs the application on this computer and saves its screens: python tools/sim.py <script> <folder>
Shows only what the application asked the display to update. Needs Pillow and Roboto-Regular.ttf with Roboto-Bold.ttf (ROBOTO=<the regular one>)."""
import os, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make
from PIL import Image, ImageDraw, ImageFont, ImageOps
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(root)
FONT = os.environ.get('ROBOTO', r'C:\Windows\Fonts\Roboto-Regular.ttf')
fonts = {}
def font(size, bold=0):
    if (size, bold) not in fonts: fonts[size, bold] = ImageFont.truetype(FONT.replace('Regular', 'Bold') if bold else FONT, size)
    return fonts[size, bold]



def build():
    os.makedirs('build', exist_ok=True)
    big = font(1000), font(1000, 1)
    with open('build/roboto.txt', 'w') as f:
        for c in list(range(32, 0x180)) + list(range(0x218, 0x21c)) + list(range(0x400, 0x492)) + list(range(0x2010, 0x2027)) + [0x2212]:
            f.write(f'{c} {round(big[0].getlength(chr(c)))} {round(big[1].getlength(chr(c)))}\n')
    make.program('sim', make.CORE + ['src/ui/' + f for f in ('app.cpp', 'reader.cpp', 'picker.cpp', 'lists.cpp', 'icons.cpp', 'about.cpp', 'texts.cpp', 'home.cpp', 'plan.cpp', 'notes.cpp', 'files.cpp', 'platform_sim.cpp')])


def run(script, folder, size=(1072, 1448), **env):
    # SIM_DARK=1: as in the dark mode of the reader, which turns the display over
    e = dict(os.environ, SIM_SIZE='%dx%d' % size, **env)
    p = subprocess.run([os.path.abspath('build/sim.exe')], input=script.encode(), stdout=subprocess.PIPE, env=e, check=True)
    frame, screen = Image.new('L', size, 255), Image.new('L', size, 128)
    draw, log = ImageDraw.Draw(frame), []
    texts = []  # on the screen, to find those written over each other
    for line in p.stdout.decode('utf8').splitlines():
        a = line.split(' ', 6 if line[:2] == 'T ' else 5)
        if a[0] == 'F':
            x, y, w, h, g = map(int, a[1:])
            draw.rectangle((x, y, x + w - 1, y + h - 1), fill=g)
            texts = [t for t in texts if not (x <= (t[0] + t[2]) / 2 < x + w and y <= (t[1] + t[3]) / 2 < y + h  and h > 9)]
        elif a[0] == 'I':
            x, y, w, h = map(int, a[1:5])
            if x < 0 or y < 0 or x + w > size[0] or y + h > size[1]: log.append(f'OUTSIDE icon {a[1:5]}')
            frame.paste(Image.frombytes('L', (w, h), bytes.fromhex(a[5])), (x, y))
        elif a[0] == 'T':
            x, y, s, g, bold = map(int, a[1:6])
            draw.text((x, y), a[6], font=font(s, bold), anchor='lm', fill=g)
            box = (x, y - s * .36, x + draw.textlength(a[6], font=font(s, bold)), y + s * .36, a[6])
            if box[0] < 0 or box[1] < 0 or box[2] > size[0] + 1 or box[3] > size[1]: log.append(f'OUTSIDE {box}')
            texts.append(box)
        elif a[0] == 'U':
            x, y, w, h = map(int, a[1:5])
            screen.paste(frame.crop((x, y, x + w, y + h)), (x, y))
            log.append(line)
        elif a[0] == 'S':
            for i, t in enumerate(texts):
                for o in texts[i + 1:]:
                    if min(t[2], o[2]) - max(t[0], o[0]) > 2 and min(t[3], o[3]) - max(t[1], o[1]) > 2: log.append(f'OVER at {a[1]}: {t[4]} / {o[4]}')
            (ImageOps.invert(screen) if e.get('SIM_DARK') else screen).save(os.path.join(folder, a[1] + '.png'))
            if screen.tobytes() != frame.tobytes():
                log.append(f'NOT SHOWN at {a[1]}: {frame.getbbox()}')
        else:
            log.append(line)
    return log


if __name__ == '__main__':
    build()
    os.makedirs(sys.argv[2], exist_ok=True)
    print('\n'.join(run(open(sys.argv[1]).read(), sys.argv[2])))
