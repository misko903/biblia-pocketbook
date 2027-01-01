"""Makes data/bible.dat from data/source/Biblia.jar and checks it: python tools/text.py
Both sources come from https://spell.linux.sk/biblia-sk/. The words of the verses are never changed.
Lines of the result: "!key|value" at the beginning says what it is, "#name|abbreviation" begins a book, "=" a chapter, every other line is a verse."""
import hashlib, os, re, struct, sys, zipfile, zlib
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SOURCES = {'data/source/Biblia.jar': '8a88c771c98ea1936104d3ebf06049b2203ba2e924c7064361179af2e15c2684',
           'data/source/SvkPS-20170319.zip': 'f2fdf392c70f3d6a19efd5f3013a13fa3cc625c3a4feb318d4524f878be227fa'}
ABBR = '''Gn Ex Lv Nm Dt Joz Sdc Rút 1Sam 2Sam 1Kr 2Kr 1Krn 2Krn Ezd Neh Tob Jdt Est Jób Ž Prís Kaz Pies Múd Sir Iz Jer Nár Bar
Ez Dan Oz Joel Am Abd Jon Mich Nah Hab Sof Ag Zach Mal 1Mach 2Mach Mt Mk Lk Jn Sk Rim 1Kor 2Kor Gal Ef Flp Kol 1Sol 2Sol
1Tim 2Tim Tít Flm Hebr Jak 1Pt 2Pt 1Jn 2Jn 3Jn Júd Zjv'''.split()
NAMES = {'1. Sonúnčanom': '1. Solúnčanom'}  # a mistake of the source

HEAD = '''!id|sk
!language|Slovenčina
!title|Slovenský katolícky preklad
!abbr|SSV
!numbering|hebrew
!sign|,
!about|Starý zákon 1955, Nový zákon 1986. Vlastník práv: Spolok svätého Vojtecha, Trnava.
!about|Elektronická verzia: Peter Michalík, Zdenko Podobný, Viliam Púčik (spell.linux.sk/biblia-sk).
!about|“Spolok Svätého Vojtecha, Trnava is owner of the publishing rights for texts of old testament and new testament in Slovak catholic translation. We grant permission for using this texts of Bible in computer viewing programms, internet online bibles and mobile devices, and publishing this installation files on the internet.”
'''


def go_bible(path):
    """[(name, [[verse]])]; lengths in the file are in characters, not bytes."""
    z = zipfile.ZipFile(path)
    d, p, books = z.read('Bible Data/Index'), 1, []

    def utf():
        nonlocal p
        n = struct.unpack_from('>H', d, p)[0]
        p += 2 + n
        return d[p - n:p].decode('utf8')
    for _ in range(d[0]):
        name, short = utf(), utf()
        count = struct.unpack_from('>HH', d, p)[1]
        chapters = [struct.unpack_from('>BIB', d, p + 4 + 6 * i) for i in range(count)]
        p += 4 + 6 * count
        raw = z.read(f'Bible Data/{short}/Index')
        lengths, texts, at, k, book = struct.unpack(f'>{len(raw) // 2}H', raw), {}, {}, 0, []
        for f, size, verses in chapters:
            if f not in texts:
                texts[f], at[f] = z.read(f'Bible Data/{short}/{short} {f}')[4:].decode('utf8'), 0
            assert sum(lengths[k:k + verses]) == size, (name, len(book) + 1)
            chapter = []
            for n in lengths[k:k + verses]:
                chapter.append(texts[f][at[f]:at[f] + n].strip())
                at[f] += n
            k += verses
            book.append(chapter)
        assert k == len(lengths) and all(at[f] == len(texts[f]) for f in texts), name
        books.append((NAMES.get(name, name), book))
    return books


def words(text):
    return re.findall(r'\w+', re.sub('<[^>]*>', ' ', text).lower())


def sword_words(path):
    """Words of every book in the SWORD module, in the order of its index: the blocks also keep replaced verses."""
    z, books = zipfile.ZipFile(path), []
    for part in ('ot', 'nt'):
        s, data, index = (z.read(f'modules/texts/ztext/svkps/{part}.{e}') for e in ('bzs', 'bzz', 'bzv'))
        blocks = [zlib.decompress(data[o:o + n]) for o, n, _ in struct.iter_unpack('<III', s) if n]
        text = ' '.join(blocks[b][o:o + n].decode('utf8') for b, o, n in struct.iter_unpack('<IIH', index) if n)
        books += [words(t) for t in re.split(r'(?<=type="book"/>)', text) if words(t)]
    return books


def main():
    for path, digest in SOURCES.items():
        assert hashlib.sha256(open(path, 'rb').read()).hexdigest() == digest, path
    books = go_bible('data/source/Biblia.jar')
    verses = [v for _, b in books for c in b for v in c]
    counts = len(books), sum(len(b) for _, b in books), len(verses)
    assert counts == (73, 1334, 35751) and len(ABBR) == 73, counts
    for v in verses:
        assert v and not re.search(r'[<>\r\n\0\ufffd]', v) and v[0] not in '#=', v
    mine = {' '.join(words(' '.join(v for c in b for v in c))) for _, b in books}
    other = [' '.join(w) for w in sword_words('data/source/SvkPS-20170319.zip')]
    equal = sum(o in mine for o in other)
    assert (len(other), equal) == (73, 73), (len(other), equal)
    with open('data/bible.dat', 'w', encoding='utf8', newline='\n') as f:
        f.write(HEAD)
        for (name, book), abbr in zip(books, ABBR):
            f.write(f'#{name}|{abbr}\n' + ''.join('=\n' + ''.join(v + '\n' for v in c) for c in book))
    print('%d books, %d chapters, %d verses, ' % counts + f'{equal} books equal to SvkPS')


if __name__ == '__main__':
    sys.exit(main())
