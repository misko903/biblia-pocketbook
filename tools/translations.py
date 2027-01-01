"""Makes data/bible-<language>.dat from the files in data/source and checks them: python tools/translations.py
en, la, fr: https://ebible.org/Scriptures/<name>_vpl.zip, checked with a second source where there is one;
de, es, pl (and that second source): https://crosswire.org/ftpmirror/pub/sword/packages/rawzip/<name>.zip
The words of the verses are not changed. A verse the source does not have is "—", so that the others keep their numbers."""
import hashlib, os, re, struct, sys, zipfile, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import text as slovak  # also goes to the root of the project

CODES = '''GEN EXO LEV NUM DEU JOS JDG RUT 1SA 2SA 1KI 2KI 1CH 2CH EZR NEH TOB JDT EST JOB PSA PRO ECC SOL WIS SIR ISA JER LAM BAR
EZE DAN HOS JOE AMO OBA JON MIC NAH HAB ZEP HAG ZEC MAL 1MA 2MA MAT MAR LUK JOH ACT ROM 1CO 2CO GAL EPH PHI COL 1TH 2TH
1TI 2TI TIT PHM HEB JAM 1PE 2PE 1JO 2JO 3JO JUD REV'''.split()
DIGESTS = {'engDRA': '4607ce6022fcbfa0b7c30b3e855fe72fade92eefb34c8cf35a199c36ed558cb3', 'latVUC': 'e1fcace2c1a39bd37dfb2d4d413ca0ebda086f9a1aa6f71f2eb58fcede7faeaf',
           'francl': 'eeb978ce87697c232360decd3c210f8efa0a19d7cdc9397b2c1b0df9b51022f9', 'DRC': '1a7a01a07c6e15d66037aaf97a01877638cc8ba78b8369c39897d979a1bc83fe',
           'VulgClementine': '4871dd2b2ffbe1b8999c8f1f96e4f36d9efadc4a6174db0ee3b98b7c687b2904', 'GerAllioli1839': '364a12fa7747bc99b0ea99172d68341038928414cdb12556068040cc604ddea8',
           'SpaTorresAmat1884': 'b506573f35764599bd257063f3c4da3e6d1df8b596b99440528da11fe6d8a750', 'PolWujek1911': '3d6dee902c202b2420dc07161081bc47eeaa3ceca15002cbb72609e0b2ea0a86'}
# language: source, second source, language in itself, title, numbering, sign between a chapter and a verse, about
TEXTS = {
    'en': ('engDRA', 'DRC', 'English', 'Douay-Rheims Bible', 'vulgate', ':', ['Catholic translation from the Latin Vulgate, revised by Bishop Richard Challoner, American edition of 1899.', 'Public domain. Electronic text: eBible.org (engDRA).']),
    'la': ('latVUC', 'VulgClementine', 'Latina', 'Vulgata Clementina', 'vulgate', ',', ['Biblia Sacra iuxta Vulgatam Clementinam, 1598.', 'Public domain. Electronic text: The Clementine Text Project, eBible.org (latVUC).']),
    'de': ('GerAllioli1839', None, 'Deutsch', 'Allioli-Bibel 1839', 'vulgate', ',', ['Katholische Übersetzung aus der Vulgata von Joseph Franz Allioli, vierte Auflage, Landshut 1839. Rechtschreibung der Ausgabe.', 'Gemeinfrei. Elektronischer Text: Emendatio (emendatio.reverdin.eu), CC0, CrossWire.']),
    'fr': ('francl', None, 'Français', 'Bible néo-Crampon Libre', 'hebrew', ',', ['Une modernisation de la traduction catholique française de Crampon.', 'Copyright © 2022 Fraternité de Tibériade. Creative Commons Attribution – Partage dans les mêmes conditions 4.0 (creativecommons.org/licenses/by-sa/4.0). Texte électronique : eBible.org (francl). Modifications : format du fichier, astérisques des notes supprimés, un tiret à la place du verset qui manque.']),
    'es': ('SpaTorresAmat1884', None, 'Español', 'Biblia de Torres Amat 1884', 'vulgate', ',', ['Traducción católica de la Vulgata por Félix Torres Amat, Barcelona 1883–1884. Ortografía de la edición.', 'Dominio público. Texto electrónico: Emendatio (emendatio.reverdin.eu), CC0, CrossWire.']),
    'pl': ('PolWujek1911', None, 'Polski', 'Biblia Jakuba Wujka 1911', 'vulgate', ',', ['Katolicki przekład z Wulgaty ks. Jakuba Wujka, wydanie z 1911 roku. Pisownia wydania.', 'Domena publiczna. Tekst elektroniczny: Emendatio (emendatio.reverdin.eu), CC0, CrossWire.']),
}
ABBR = {'en': 'DRC', 'la': 'VUL', 'de': 'ALL', 'fr': 'NCL', 'es': 'TA', 'pl': 'WUJ'}
NAMES = {
'en': '''Genesis|Gen Exodus|Ex Leviticus|Lev Numbers|Num Deuteronomy|Deut Joshua|Josh Judges|Judg Ruth|Ruth 1_Samuel|1Sam 2_Samuel|2Sam 1_Kings|1Kgs
2_Kings|2Kgs 1_Chronicles|1Chr 2_Chronicles|2Chr Ezra|Ezra Nehemiah|Neh Tobit|Tob Judith|Jdt Esther|Esth Job|Job Psalms|Ps Proverbs|Prov
Ecclesiastes|Eccl Song_of_Songs|Song Wisdom|Wis Sirach|Sir Isaiah|Isa Jeremiah|Jer Lamentations|Lam Baruch|Bar Ezekiel|Ezek Daniel|Dan Hosea|Hos
Joel|Joel Amos|Amos Obadiah|Obad Jonah|Jon Micah|Mic Nahum|Nah Habakkuk|Hab Zephaniah|Zeph Haggai|Hag Zechariah|Zech Malachi|Mal 1_Maccabees|1Mac
2_Maccabees|2Mac Matthew|Mt Mark|Mk Luke|Lk John|Jn Acts|Acts Romans|Rom 1_Corinthians|1Cor 2_Corinthians|2Cor Galatians|Gal Ephesians|Eph
Philippians|Phil Colossians|Col 1_Thessalonians|1Thes 2_Thessalonians|2Thes 1_Timothy|1Tim 2_Timothy|2Tim Titus|Tit Philemon|Phlm Hebrews|Heb
James|Jas 1_Peter|1Pt 2_Peter|2Pt 1_John|1Jn 2_John|2Jn 3_John|3Jn Jude|Jude Revelation|Rev''',
'la': '''Genesis|Gn Exodus|Ex Leviticus|Lv Numeri|Nm Deuteronomium|Dt Iosue|Ios Iudicum|Idc Ruth|Rt 1_Samuelis|1Sam 2_Samuelis|2Sam 1_Regum|1Rg
2_Regum|2Rg 1_Paralipomenon|1Par 2_Paralipomenon|2Par Esdras|Esd Nehemias|Ne Tobias|Tb Iudith|Idt Esther|Est Iob|Iob Psalmi|Ps Proverbia|Prv
Ecclesiastes|Eccl Canticum_Canticorum|Ct Sapientia|Sap Ecclesiasticus|Eccli Isaias|Is Ieremias|Ier Lamentationes|Lam Baruch|Bar Ezechiel|Ez Daniel|Dn
Osee|Os Ioel|Ioel Amos|Am Abdias|Abd Ionas|Ion Michaeas|Mi Nahum|Na Habacuc|Hab Sophonias|So Aggaeus|Ag Zacharias|Za Malachias|Mal 1_Machabaeorum|1Mac
2_Machabaeorum|2Mac Matthaeus|Mt Marcus|Mc Lucas|Lc Ioannes|Io Actus_Apostolorum|Act Romanos|Rom 1_Corinthios|1Cor 2_Corinthios|2Cor Galatas|Gal
Ephesios|Eph Philippenses|Phil Colossenses|Col 1_Thessalonicenses|1Th 2_Thessalonicenses|2Th 1_Timotheum|1Tim 2_Timotheum|2Tim Titum|Tit
Philemonem|Phlm Hebraeos|Heb Iacobi|Iac 1_Petri|1Pt 2_Petri|2Pt 1_Ioannis|1Io 2_Ioannis|2Io 3_Ioannis|3Io Iudae|Iud Apocalypsis|Apc''',
'de': '''Genesis|Gen Exodus|Ex Levitikus|Lev Numeri|Num Deuteronomium|Dtn Josua|Jos Richter|Ri Rut|Rut 1_Samuel|1Sam 2_Samuel|2Sam 1_Könige|1Kön
2_Könige|2Kön 1_Chronik|1Chr 2_Chronik|2Chr Esra|Esra Nehemia|Neh Tobit|Tob Judit|Jdt Ester|Est Ijob|Ijob Psalmen|Ps Sprichwörter|Spr Kohelet|Koh
Hohelied|Hld Weisheit|Weish Jesus_Sirach|Sir Jesaja|Jes Jeremia|Jer Klagelieder|Klgl Baruch|Bar Ezechiel|Ez Daniel|Dan Hosea|Hos Joel|Joel Amos|Am
Obadja|Obd Jona|Jona Micha|Mi Nahum|Nah Habakuk|Hab Zefanja|Zef Haggai|Hag Sacharja|Sach Maleachi|Mal 1_Makkabäer|1Makk 2_Makkabäer|2Makk Matthäus|Mt
Markus|Mk Lukas|Lk Johannes|Joh Apostelgeschichte|Apg Römer|Röm 1_Korinther|1Kor 2_Korinther|2Kor Galater|Gal Epheser|Eph Philipper|Phil Kolosser|Kol
1_Thessalonicher|1Thess 2_Thessalonicher|2Thess 1_Timotheus|1Tim 2_Timotheus|2Tim Titus|Tit Philemon|Phlm Hebräer|Hebr Jakobus|Jak 1_Petrus|1Petr
2_Petrus|2Petr 1_Johannes|1Joh 2_Johannes|2Joh 3_Johannes|3Joh Judas|Jud Offenbarung|Offb''',
'fr': '''Genèse|Gn Exode|Ex Lévitique|Lv Nombres|Nb Deutéronome|Dt Josué|Jos Juges|Jg Ruth|Rt 1_Samuel|1S 2_Samuel|2S 1_Rois|1R 2_Rois|2R 1_Chroniques|1Ch
2_Chroniques|2Ch Esdras|Esd Néhémie|Ne Tobie|Tb Judith|Jdt Esther|Est Job|Jb Psaumes|Ps Proverbes|Pr Ecclésiaste|Qo Cantique_des_Cantiques|Ct Sagesse|Sg
Siracide|Si Isaïe|Is Jérémie|Jr Lamentations|Lm Baruch|Ba Ézéchiel|Ez Daniel|Dn Osée|Os Joël|Jl Amos|Am Abdias|Ab Jonas|Jon Michée|Mi Nahum|Na
Habacuc|Ha Sophonie|So Aggée|Ag Zacharie|Za Malachie|Ml 1_Maccabées|1M 2_Maccabées|2M Matthieu|Mt Marc|Mc Luc|Lc Jean|Jn Actes_des_Apôtres|Ac Romains|Rm
1_Corinthiens|1Co 2_Corinthiens|2Co Galates|Ga Éphésiens|Ep Philippiens|Ph Colossiens|Col 1_Thessaloniciens|1Th 2_Thessaloniciens|2Th 1_Timothée|1Tm
2_Timothée|2Tm Tite|Tt Philémon|Phm Hébreux|He Jacques|Jc 1_Pierre|1P 2_Pierre|2P 1_Jean|1Jn 2_Jean|2Jn 3_Jean|3Jn Jude|Jude Apocalypse|Ap''',
'es': '''Génesis|Gn Éxodo|Ex Levítico|Lv Números|Nm Deuteronomio|Dt Josué|Jos Jueces|Jue Rut|Rut 1_Samuel|1Sam 2_Samuel|2Sam 1_Reyes|1Re 2_Reyes|2Re
1_Crónicas|1Cr 2_Crónicas|2Cr Esdras|Esd Nehemías|Neh Tobías|Tob Judit|Jdt Ester|Est Job|Job Salmos|Sal Proverbios|Prov Eclesiastés|Ecl
Cantar_de_los_Cantares|Cant Sabiduría|Sab Eclesiástico|Eclo Isaías|Is Jeremías|Jer Lamentaciones|Lam Baruc|Bar Ezequiel|Ez Daniel|Dan Oseas|Os Joel|Jl
Amós|Am Abdías|Abd Jonás|Jon Miqueas|Miq Nahúm|Nah Habacuc|Hab Sofonías|Sof Ageo|Ag Zacarías|Zac Malaquías|Mal 1_Macabeos|1Mac 2_Macabeos|2Mac Mateo|Mt
Marcos|Mc Lucas|Lc Juan|Jn Hechos|Hch Romanos|Rom 1_Corintios|1Cor 2_Corintios|2Cor Gálatas|Gál Efesios|Ef Filipenses|Flp Colosenses|Col
1_Tesalonicenses|1Tes 2_Tesalonicenses|2Tes 1_Timoteo|1Tim 2_Timoteo|2Tim Tito|Tit Filemón|Flm Hebreos|Heb Santiago|Sant 1_Pedro|1Pe 2_Pedro|2Pe
1_Juan|1Jn 2_Juan|2Jn 3_Juan|3Jn Judas|Jds Apocalipsis|Ap''',
'pl': '''Rodzaju|Rdz Wyjścia|Wj Kapłańska|Kpł Liczb|Lb Powtórzonego_Prawa|Pwt Jozuego|Joz Sędziów|Sdz Rut|Rt 1_Samuela|1Sm 2_Samuela|2Sm 1_Królewska|1Krl
2_Królewska|2Krl 1_Kronik|1Krn 2_Kronik|2Krn Ezdrasza|Ezd Nehemiasza|Ne Tobiasza|Tb Judyty|Jdt Estery|Est Hioba|Hi Psalmów|Ps Przysłów|Prz Koheleta|Koh
Pieśń_nad_Pieśniami|Pnp Mądrości|Mdr Syracha|Syr Izajasza|Iz Jeremiasza|Jr Lamentacje|Lm Barucha|Ba Ezechiela|Ez Daniela|Dn Ozeasza|Oz Joela|Jl Amosa|Am
Abdiasza|Ab Jonasza|Jon Micheasza|Mi Nahuma|Na Habakuka|Ha Sofoniasza|So Aggeusza|Ag Zachariasza|Za Malachiasza|Ml 1_Machabejska|1Mch 2_Machabejska|2Mch
Mateusza|Mt Marka|Mk Łukasza|Łk Jana|J Dzieje_Apostolskie|Dz Rzymian|Rz 1_Koryntian|1Kor 2_Koryntian|2Kor Galatów|Ga Efezjan|Ef Filipian|Flp Kolosan|Kol
1_Tesaloniczan|1Tes 2_Tesaloniczan|2Tes 1_Tymoteusza|1Tm 2_Tymoteusza|2Tm Tytusa|Tt Filemona|Flm Hebrajczyków|Hbr Jakuba|Jk 1_Piotra|1P 2_Piotra|2P
1_Jana|1J 2_Jana|2J 3_Jana|3J Judy|Jud Apokalipsa|Ap'''}
NAMES = {l: [(n.replace('_', ' ', 1).replace(' ', '. ', 1) if n[0].isdigit() else n).replace('_', ' ').split('|') for n in v.split()] for l, v in NAMES.items()}
# verses of the chapters of the Vulgate as the modules of CrossWire count them; its other five books are not used
VULG = {part: eval(open(f'tools/vulg.{part}', encoding='ascii').read(), {'__builtins__': {}}) for part in ('ot', 'nt')}


def ebible(name):
    z = zipfile.ZipFile(f'data/source/{name}.zip')
    books = {c: [] for c in CODES}
    for line in z.read(f'{name}_vpl.txt').decode('utf-8-sig').splitlines():
        code, chapter, verse, words = re.match(r'(\w{3}) (\d+):(\d+) (.*)$', line).groups()
        book, chapter, verse = books[code], int(chapter), int(verse)
        if chapter == len(book) + 1: book.append([])
        assert chapter == len(book), line
        while len(book[-1]) < verse - 1: book[-1].append('')
        assert verse == len(book[-1]) + 1, line
        book[-1].append(words)
    return [books[c] for c in CODES]


def crosswire(name):
    z, out, folder = zipfile.ZipFile(f'data/source/{name}.zip'), [], f'modules/texts/ztext/{name.lower()}/'
    for part in ('ot', 'nt'):
        s, data, index = (z.read(folder + part + e) for e in ('.bzs', '.bzz', '.bzv'))
        blocks = [zlib.decompress(data[o:o + n]) if n else b'' for o, n, _ in struct.iter_unpack('<III', s)]
        verses = [re.sub('<[^>]*>', '', blocks[b][o:o + n].decode('utf8')) if n else '' for b, o, n in struct.iter_unpack('<IIH', index)]
        at = 2  # a module, a testament, a book and a chapter have an entry of their own
        for counts in VULG[part]:
            at, book = at + 1, []
            for n in counts:
                book.append(verses[at + 1:at + 1 + n])
                at += 1 + n
            out.append(book)
        assert at == len(verses), (name, part)
    return out[:73]


def clean(t):
    return re.sub(r'\s+', lambda m: '\xa0' if set(m[0]) & set('\xa0\u202f') else ' ', t).strip(' \xa0')


def main():
    for name, digest in DIGESTS.items():
        assert hashlib.sha256(open(f'data/source/{name}.zip', 'rb').read()).hexdigest() == digest, name
    for lang, (source, second, own, title, numbering, sign, about) in TEXTS.items():
        get = lambda s: ebible(s) if s in ('engDRA', 'latVUC', 'francl') else crosswire(s)
        books = [[[clean(v) for v in c] for c in b] for b in get(source)]
        if lang == 'la': books = [[[re.sub(r'[\[\]]', '', v) for v in c] for c in b] for b in books]  # signs for the beginning of a poem
        if lang == 'fr': books = [[[v.replace('*', '') for v in c] for c in b] for b in books]  # of notes that are not here
        gaps = []
        for i, b in enumerate(books):
            for k, c in enumerate(b):
                while c and not c[-1]: c.pop()
                gaps += [f'{NAMES[lang][i][1]} {k + 1},{n + 1}' for n, v in enumerate(c) if not v]
                b[k] = [v or '—' for v in c]
        verses = [v for b in books for c in b for v in c]
        assert len(books) == 73 and all(b and all(b) for b in books), lang
        assert sum(map(len, books)) in (1333, 1334, 1335) and len(verses) > 35500, (lang, sum(map(len, books)), len(verses))
        assert len(gaps) <= 2, (lang, gaps)
        for v in verses: assert not re.search(r'[<>\r\n\0\ufffd*]', v) and v[0] not in '#=!', (lang, v)
        names = NAMES[lang]
        plain = [re.sub(r'\W', '', x[1].lower()) for x in names]
        assert len(names) == 73 == len(set(plain)) and all(len(x) == 2 for x in names), (lang, len(names))
        equal = ''
        if second:
            a = {(i, k, n): slovak.words(v) for i, b in enumerate(books) for k, c in enumerate(b) for n, v in enumerate(c)}
            b = {(i, k, n): slovak.words(v) for i, b in enumerate(get(second)) for k, c in enumerate(b) for n, v in enumerate(c) if v}
            same = sum(a.get(p) == v for p, v in b.items())
            equal = f', {same} of {len(b)} equal to {second}'
            # the other edition is spelled otherwise (honour, honor); no verse may say something else
            other = [f'{names[p[0]][1]} {p[1] + 1},{p[2] + 1}' for p, v in b.items() if len(set(a.get(p, ())) & set(v)) < .5 * len(set(v))]
            equal += f', {len(other)} different: {other[:30]}'
            assert same > .8 * len(b) and len(other) < .005 * len(b), equal
        with open(f'data/bible-{lang}.dat', 'w', encoding='utf8', newline='\n') as f:
            f.write(f'!id|{lang}\n!language|{own}\n!title|{title}\n!abbr|{ABBR[lang]}\n!numbering|{numbering}\n!sign|{sign}\n' + ''.join(f'!about|{a}\n' for a in about))
            for (name, abbr), book in zip(names, books):
                f.write(f'#{name}|{abbr}\n' + ''.join('=\n' + ''.join(v + '\n' for v in c) for c in book))
        print(lang, sum(map(len, books)), 'chapters', len(verses), 'verses, not in the source:', gaps, equal)


if __name__ == '__main__':
    sys.exit(main())
