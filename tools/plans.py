"""Divides the chapters among the days of the reading plans, about the same length every day: python tools/plans.py
Writes src/core/plans.inc from the Slovak text; the other translations follow the same days."""
import os
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
chapters, book, chapter = [], -1, -1  # [book, chapter, letters]
for line in open('data/bible.dat', encoding='utf8'):
    if line[0] == '#': book, chapter = book + 1, -1
    elif line[0] == '=':
        chapter += 1
        chapters.append([book, chapter, 0])
    elif line[0] != '!': chapters[-1][2] += len(line)


def divide(first, last, days):
    """The days begin where the sum of the letters is the nearest to an even share."""
    part = [c for c in chapters if first <= c[0] <= last]
    sums = [0]
    for c in part: sums.append(sums[-1] + c[2])
    starts = [0]
    for d in range(1, days):
        low, high = starts[-1] + 1, len(part) - (days - d)  # every day has something
        starts.append(min(range(low, high + 1), key=lambda i: abs(sums[i] - sums[-1] * d / days)))
    lengths = [sums[b] - sums[a] for a, b in zip(starts, starts[1:] + [len(part)])]
    print(f'{days} days, {len(part)} chapters, letters a day: {min(lengths)} to {max(lengths)}, {sums[-1] // days} on average')
    return [part[i][:2] for i in starts]


with open('src/core/plans.inc', 'w', encoding='utf8', newline='\n') as f:
    f.write('// Made by tools/plans.py: the book and the chapter where each day begins.\n')
    for name, *plan in (('BIBLE', 0, 72, 365), ('NEW_TESTAMENT', 46, 72, 90), ('GOSPELS', 46, 49, 30)):
        starts = divide(*plan)
        f.write(f'const unsigned char {name}[][2] = {{\n')
        for i in range(0, len(starts), 15): f.write('    ' + ' '.join('{%d, %d},' % tuple(s) for s in starts[i:i + 15]) + '\n')
        f.write('};\n')
