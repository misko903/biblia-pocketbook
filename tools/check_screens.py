"""Goes through the screens on several displays and in all languages, also by random taps, and compares what is stored.
Fails when a text is out of the display or over another one, when something drawn was not shown or the program fell."""
import hashlib, json, os, random, re, shutil, subprocess, sys, zipfile
from concurrent.futures import ProcessPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make, sim
from PIL import Image, ImageDraw

SIZES = [(1072, 1448), (758, 1024), (1264, 1680), (600, 800), (1404, 1872)]
LANGS = 'sk cs en de pl fr es it hu hr sl pt nl ro uk'.split()
OUT = 'build/check'
TEXTS = 'sk la en de fr es pl'.split()  # in the order of the list
BOOKMARK, HIGHLIGHT, NOTE, COMPARE = (f'tap 536 {y}' for y in (505, 635, 765, 895))
HIGHLIGHTS, NOTES = 'tap 536 170', 'tap 870 170'
EDIT, DELETE, CONFIRM = 'tap 200 1244', 'tap 780 1244', 'tap 740 810'
JOHN, CHAPTER3, VERSE16 = 'tap 619 921', 'tap 452 180', 'tap 619 510'
HOME, READ, MARKS, SEARCH, MENU = (f'tap {x} 1400' for x in (107, 321, 536, 750, 965))
BOOKS = 'tap 200 50'  # the place in the header of the reading
FIELD, LARGER, SMALLER, UPDATE, ABOUT, TRANSLATION = 'tap 500 178', 'tap 922 242', 'tap 150 242', 'tap 300 1244', 'tap 780 1244', 'tap 500 1048'
VIEW = '{"applications":{},"view":{"groups":[{"title":"@General","apps":["PB_Calc"]}]}}'


class Reader:
    """One storage; its state stays between the runs."""
    def __init__(self, name, state=None, **env):
        self.name, self.bad, self.dir = name, [], f'{OUT}/{name}'
        shutil.rmtree(self.dir, ignore_errors=True)
        os.makedirs(self.dir + '/system/biblia')
        # the hint about the panel has a check of its own
        if not env.pop('hint', False):
            state = state or '{}'
            if re.match(r'\{\s*["}]', state): state = '{"panelShown":true' + (',' if '"' in state else '') + state[1:]
        if state is not None: open(self.file, 'w', encoding='utf8').write(state)
        self.size = env.pop('size', (1072, 1448))
        self.env = dict(env, SIM_STORAGE=self.dir)

    @property
    def file(self): return self.dir + '/system/biblia/state.cfg'

    def run(self, *script):
        log = sim.run('\n'.join(script), self.dir, self.size, **self.env)
        self.bad += [l for l in log if l not in ('keyboard', 'closed', 'panel') and not l.startswith('U ')]
        return log

    def state(self): return json.load(open(self.file, encoding='utf8'))
    def expect(self, what, value, wanted):
        if value != wanted: self.bad.append(f'{what}: {value!r}, not {wanted!r}')
    def place(self, wanted): self.expect('place', self.state().get('place'), wanted)
    def same(self, a, b, wanted=True):
        x, y = (open(f'{self.dir}/{n}.png', 'rb').read() for n in (a, b))
        self.expect(f'{a} is {b}', x == y, wanted)
    def result(self):
        # the library of the reader takes files with these endings for books, but does not look into system
        for folder, _, files in os.walk(self.dir):
            if 'system' in os.path.relpath(folder, self.dir).split(os.sep): continue
            self.bad += [f'looks like a book: {f}' for f in files if re.search(r'\.(txt|html?|rtf|pdf|epub|fb2|docx?|md|zip|tar|cb[rz]|mobi|prc|djvu?|chm)$', f, re.I)]
        return self.name, self.bad


def picker(_):
    r = Reader('picker')
    r.run(JOHN, CHAPTER3, VERSE16, 'shot picked', 'home')
    r.place('Jn 3,16')
    r.run(SEARCH, FIELD, 'type Ž 119,176', 'shot psalm', BOOKS, 'tap 452 448', 'shot psalms', 'tap 985 1256', 'shot verses', 'back', 'back', 'back', 'shot psalm2', 'home')
    r.same('psalm', 'psalm2')
    r.place('Ž 119,176')
    return r.result()


def searching(_):
    r = Reader('searching', '{"place":"Gn 1,1"}')
    r.run('shot reading', SEARCH, FIELD, 'type Jn 99', 'shot none', 'home')
    r.place('Gn 1,1')
    r.run(SEARCH, FIELD, 'type a', 'shot many', 'next', 'shot many2', 'previous', 'shot many3', 'next', 'tap 500 400', 'shot opened', 'back', 'shot many4', 'back', 'shot reading2', 'back')
    r.same('many', 'many3')
    r.same('many2', 'many4')
    r.same('many', 'many2', False)
    r.same('reading', 'none', False)
    r.run(SEARCH, FIELD, 'type xqzw', 'shot nothing', FIELD, 'cancel', 'shot nothing2', 'tap 660 280', 'tap 900 280', FIELD, 'type  ', 'shot recent', 'home')
    r.same('nothing', 'nothing2')
    r.expect('searches', r.state()['searches'], ['xqzw', 'a', 'Jn 99'])
    return r.result()


def looking_up(_):
    """The place of reading is not lost by looking elsewhere."""
    r = Reader('looking-up', '{"place":"Gn 20,5"}')
    r.run('shot a', SEARCH, FIELD, 'type Jn 3,16', 'shot b', 'back', 'back', 'shot c', 'home')
    r.same('a', 'c')
    r.place('Gn 20,5')
    r.run(SEARCH, FIELD, 'type Jn 3,16', 'home')  # closed while looking
    r.place('Jn 3,16')
    r.run(SEARCH, FIELD, 'type Ž 23,1', 'home')
    r.run(READ, 'shot d', 'home')  # the button back to it
    r.same('a', 'd')
    r.place('Gn 20,5')
    r.run(SEARCH, FIELD, 'type Jn 3,16', *['next'] * 3, 'back', 'back', 'home')  # reads on there: that is the new place
    r.expect('chapter', r.state()['place'][:4], 'Jn 4')
    r.run(SEARCH, FIELD, 'type mal', 'shot words', 'tap 500 380', 'home')
    r.place('Mal 1,1')
    r.run(SEARCH, FIELD, 'type mal', 'tap 500 480', 'home')
    r.expect('found, not the book', r.state()['place'][:3] == 'Mal', False)
    r.run(SEARCH, FIELD, 'type xqzw 3', 'shot hint', FIELD, 'type xqzw', 'shot none', FIELD, 'type ' + 'm' * 250, 'shot long', 'back', 'home')
    r.same('hint', 'none', False)
    return r.result()


def lists(_):
    r = Reader('lists', '{"place":"Jn 21,1"}')
    r.run(SEARCH, FIELD, 'type boh', 'next', 'next', 'shot a', 'menu', 'back', 'shot b', 'tap 500 400', 'tap 50 50', 'shot c', 'home')
    r.same('a', 'b')
    r.same('a', 'c')  # the arrow, not the cross that ends the application
    r.run('next', 'next', 'next', 'home')
    r = Reader('hold', '{"place":"Jn 21,25"}')
    r.run('shot a', 'hold 500 1300', 'shot b', 'home')
    r.same('a', 'b')
    return r.result()


def recovery(_):
    """Bookmarks survive a damaged file."""
    good = '{"place":"Jn 3,16","bookmarks":["Jn 1,1","Gn 1,1"]}'
    r = Reader('recovery', good)
    r.run('next', 'home')
    whole = open(r.file, encoding='utf8').read()
    open(r.file, 'w', encoding='utf8').write(whole[:len(whole) // 2])
    r.run('next', 'home')
    r.expect('bookmarks', r.state().get('bookmarks'), ['Jn 1,1', 'Gn 1,1'])
    r.expect('damaged one is kept', os.path.exists(r.file + '.bad') and open(r.file + '.bad', encoding='utf8').read(), whole[:len(whole) // 2])
    return r.result()


def corners(_):
    """Every button is closed also when the display shows only its darkest points: from its middle there is no way out."""
    r = Reader('corners', '{"place":"Jn 3,16"}')
    r.run(BOOKS, 'shot books', 'back', 'hold 500 600', 'shot window', 'back', SEARCH, 'shot search', 'back', MENU, 'shot settings', 'home')
    for shot, x, y in (('books', 70, 175), ('window', 536, 490), ('search', 800, 150), ('settings', 100, 280), ('settings', 90, 1285)):
        im = Image.open(f'{r.dir}/{shot}.png').point(lambda g: 0 if g < 64 else 255)
        ImageDraw.floodfill(im, (x, y), 128)
        r.expect(f'{shot} {x} {y} is open', im.getpixel((3, 700)) == 128 or im.getpixel((536, 110)) == 128, False)
    return r.result()


def updating(_):
    """The whole way of an update, with a folder in the place of the internet, and the return of the previous version."""
    r = Reader('updating', '{"place":"Jn 3,16","bookmarks":["Jn 1,1"]}')
    own, net = r.dir + '/applications/biblia', 'build/check-net'  # not in the storage
    os.makedirs(own)
    os.makedirs(net, exist_ok=True)
    def put(name, text): open(f'{own}/{name}', 'w', newline='\n').write(text)
    def get(name): return open(f'{own}/{name}').read() if os.path.exists(f'{own}/{name}') else None
    def release(version, damaged=False):
        with zipfile.ZipFile(net + '/bible-pocketbook.zip', 'w') as z:
            for f in ('biblia', 'biblia-allwinner', 'biblia-rk3566'): z.writestr('applications/biblia/' + f, 'new ' + f)
        digest = hashlib.sha256(open(net + '/bible-pocketbook.zip', 'rb').read()).hexdigest()
        url = f'https://github.com/misko903/bible-pocketbook/releases/download/v{version}/bible-pocketbook.zip'
        json.dump([{'tag_name': 'v' + version, 'assets': [{'name': 'bible-pocketbook.zip', 'browser_download_url': url,
                   'digest': 'sha256:' + ('0' * 64 if damaged else digest)}]}], open(net + '/releases', 'w'))
    def old():
        for f in ('biblia', 'biblia-allwinner', 'biblia-rk3566'): put(f, 'old ' + f)
    old()
    r.env['SIM_NET'] = net
    install = 'tap 740 810'
    release('1.2.3')
    r.run(MENU, UPDATE, 'shot newest', install, 'back', 'home')
    r.expect('the same version', get('biblia'), 'old biblia')
    release('1.10.0', damaged=True)
    r.run(MENU, UPDATE, 'shot found', install, 'shot failed', 'back', 'home')
    r.expect('damaged', (get('biblia'), get('biblia.old')), ('old biblia', None))
    release('1.10.0')
    r.expect('closed', 'closed' in r.run(MENU, UPDATE, 'tap 330 810', UPDATE, install, 'shot done', install), True)
    r.expect('installed', (get('biblia'), get('biblia.old'), get('update.pending')), ('new biblia', 'old biblia', ''))
    r.expect('bookmarks', r.state()['bookmarks'], ['Jn 1,1'])
    r.run('home')  # the new one starts well
    r.expect('confirmed', (get('biblia.old'), get('biblia-rk3566.old'), get('update.pending')), (None, None, None))
    # a new version that does not start: the second start returns the previous one
    old()
    r.run(MENU, UPDATE, install, install)
    launcher = open('assets/biblia.app', encoding='utf8').read().replace('/mnt/ext1/applications/biblia\n', os.path.abspath(own).replace('\\', '/') + '\n').replace('exec ', 'exit 0 # ')
    for wanted in (('new biblia', 'old biblia'), ('old biblia', None)):
        subprocess.run([shutil.which('sh') or 'sh', '-s'], input=launcher.encode(), check=True)
        r.expect('after a start', (get('biblia'), get('biblia.old')), wanted)
    r.expect('left over', sorted(f for f in os.listdir(own) + os.listdir(r.dir + '/system/biblia') if 'update' in f or '.old' in f or '.new' in f), [])
    return r.result()


def translations(_):
    """Another translation opens at the same place, with the same marks; the way back is the same."""
    r = Reader('translations', '{"place":"Ž 23,1","font":3,"bookmarks":["Jn 1,1"],"highlights":["Ž 23,2","Ž 12,9"],"searches":["boh"]}')
    choose = lambda text: (MENU, TRANSLATION, f'tap 500 {202 + 166 * TEXTS.index(text)}')
    r.run('shot sk', MENU, TRANSLATION, 'shot list', 'back', 'back', *choose('en'), 'shot en', 'home')
    s = r.state()
    r.expect('English', (open(r.dir + '/system/biblia/text.cfg').read(), s['place'], s['font'], s['bookmarks'], s['highlights'], s['searches']), ('en\n', 'Ž 23,1', 3, ['Jn 1,1'], ['Ž 12,9', 'Ž 23,2'], ['boh']))
    r.run('shot en2', *choose('sk'), 'shot sk2', *choose('sk'), 'back', 'shot sk3', 'home')  # the one that is read stays
    r.same('en', 'en2')
    r.same('sk', 'sk2')
    r.same('sk', 'sk3')
    r.expect('marks', (r.state()['bookmarks'], r.state()['highlights']), (['Jn 1,1'], ['Ž 12,9', 'Ž 23,2']))
    for text in TEXTS[1:]:
        before = len(r.state()['bookmarks'])
        r.run(*choose(text), 'shot ' + text, BOOKS, 'shot books-' + text, 'back', MENU, ABOUT, 'shot about-' + text, 'back', 'back', SEARCH, FIELD, 'type Jn 3,16',
              'shot john-' + text, 'hold 500 600', BOOKMARK, 'home')
        r.expect(text, (abs(len(r.state()['bookmarks']) - before), 'Jn 1,1' in r.state()['bookmarks']), (1, True))
    r.run(*choose('sk'), 'home')
    r.place('Jn 3,16')
    # a new reader begins with the text in its language, also the next time; the one who has been reading Slovak stays there
    for lang, text in (('de', 'de'), ('cs', 'sk'), ('uk', 'en'), ('hu', 'en')):
        n = Reader('first-' + lang, SIM_LANG=lang, hint=True)
        n.run('back', JOHN, CHAPTER3, VERSE16, 'next', 'previous', 'shot a', 'home')  # without the sign of the chosen verse
        n.run('shot b', 'home')
        n.same('a', 'b')
        n.expect('first text', open(n.dir + '/system/biblia/text.cfg').read(), text + '\n')
        r.bad += n.bad
    n = Reader('first-stays', '{"place":"Jn 3,16"}', SIM_LANG='de')
    n.run('next', 'home')
    n.expect('text', os.path.exists(n.dir + '/system/biblia/text.cfg'), False)
    r.bad += n.bad
    return r.result()


def comparing(_):
    bad = []
    for name, place in (('comparing', 'Jn 3,1'), ('comparing-long', 'Est 8,9')):
        r = Reader(name, json.dumps({'place': place}))
        r.run('shot page', 'hold 500 600', COMPARE, 'shot compare', *['next', 'shot next'] * 4, 'previous', 'back', 'shot page2', 'hold 500 600', COMPARE, 'tap 500 500', 'shot other', 'home')
        r.same('page', 'page2')
        r.expect('another text', os.path.exists(r.dir + '/system/biblia/text.cfg'), True)
        r.expect('chapter', r.state()['place'].split(',')[0], place.split(',')[0])
        bad += r.result()[1]
    return 'comparing', bad


def bar(_):
    """The bar at the bottom leads from every screen to every other."""
    r = Reader('bar', '{"place":"Gn 20,5"}')
    main = {'home': HOME, 'read': READ, 'search': SEARCH, 'marks': MARKS, 'settings': MENU}
    r.run('shot read0')
    for a, x in main.items():
        r.run(*sum(([x, f'shot {a}-1', y, x, f'shot {a}-{b}'] for b, y in main.items()), []), 'home')
        for b in main: r.same(f'{a}-1', f'{a}-{b}')
    r.same('read0', 'read-1')
    r.run(BOOKS, 'shot books-1', JOHN, READ, BOOKS, 'shot from-chapters', MENU, ABOUT, MENU, 'shot from-about', TRANSLATION, READ, 'shot from-texts', 'home')
    r.same('from-chapters', 'books-1')
    r.same('from-about', 'settings-1')
    r.same('from-texts', 'read0')
    r.place('Gn 20,5')
    n = Reader('bar-first')
    n.run('shot a', READ, 'shot b', 'home')  # nothing to read yet
    n.same('a', 'b')
    r.bad += n.bad
    return r.result()


def system_panel(_):
    """Pulled down from the top or by a tap on the free part of the header; the buttons there and the pages stay as they are."""
    r = Reader('panel', '{"place":"Gn 20,5"}')
    for what, steps, wanted in (('pulled', ['pull 536 10 400'], True), ('from a button', ['pull 200 50 300'], True), ('tap', ['tap 800 40'], True), ('tab', ['tap 536 10'], True), ('home', [HOME, 'tap 800 40'], True),
                                ('button', [BOOKS], False), ('down the page', ['pull 536 600 900'], False), ('window', ['hold 500 600', 'pull 536 10 400'], False), ('page', ['next', 'previous'], False)):
        r.expect(what, 'panel' in r.run('shot a', *steps, 'shot b', 'home'), wanted)
        if wanted and what != 'home': r.same('a', 'b')
        if wanted: r.place('Gn 20,5')
    return r.result()


def panel_hint(lang):
    """Said once at the start; any tap, a key or the pulling itself puts it away."""
    bad = []
    for i, size in enumerate(SIZES):
        r = Reader(f'hint-{lang}-{i}', '{"place":"Gn 20,5"}' if (i + LANGS.index(lang)) % 2 else None, size=size, hint=True, SIM_LANG=lang)
        r.run('shot hint', 'home')
        bad += r.result()[1]
    if lang == 'sk':
        for i, (step, opens) in enumerate((('tap 500 900', False), ('tap 536 340', False), ('next', False), ('back', False), ('pull 536 10 400', True))):
            r = Reader(f'hint-away-{i}', '{"place":"Gn 20,5"}', hint=True)
            r.expect(step, 'panel' in r.run('shot hint', step, 'shot after', 'home'), opens)
            r.run('shot again', 'home')
            r.same('hint', 'after', False)
            r.same('after', 'again')
            r.place('Gn 20,5')
            bad += r.result()[1]
    return 'hint-' + lang, bad


def first_of_day(_):
    """The home screen comes once a day, and nothing on it loses the place of reading."""
    r = Reader('home', '{"place":"Gn 20,5","bookmarks":["Flp 4,13"]}', SIM_DAY='739999')
    card, mark, compare, goes_on, last = 'tap 500 450', 'tap 300 794', 'tap 750 794', 'tap 500 990', 'tap 500 1206'
    r.run('shot home', mark, 'shot marked', mark, 'shot home2', compare, 'shot compared', 'back', 'shot home3',
          card, 'shot verse', 'back', 'shot home4', last, 'shot last', 'back', goes_on, 'shot reading', 'home')
    for n in '234': r.same('home', 'home' + n)
    r.same('home', 'marked', False)
    r.same('home', 'verse', False)
    r.place('Gn 20,5')
    r.expect('bookmarks', r.state()['bookmarks'], ['Flp 4,13'])
    r.run('shot again', 'home')  # the second time that day
    r.same('reading', 'again')
    r.run(HOME, compare, 'tap 500 500', 'shot other', READ, 'home')  # another translation from there
    r.place('Gn 20,5')
    r.env['SIM_DAY'] = '740000'
    r.run('shot next-day', 'home')
    r.same('home', 'next-day', False)
    return r.result()


def verse_hidden(_):
    """The verse of the day can be put away and shown again; while it is away, no day begins at home."""
    r = Reader('hidden', '{"place":"Gn 20,5","bookmarks":["Flp 4,13"]}', SIM_DAY='739999')
    change, goes_on = 'tap 940 262', 'tap 500 430'  # the cards below move up
    r.run('shot shown', change, 'shot hidden', 'home')
    r.same('shown', 'hidden', False)
    r.env['SIM_DAY'] = '740000'
    r.run('shot start', HOME, 'shot hidden2', goes_on, 'shot reading', 'home')
    r.same('hidden', 'hidden2')
    r.same('start', 'reading')
    r.place('Gn 20,5')
    r.run(HOME, change, 'shot back', 'home')
    r.same('back', 'hidden', False)
    r.env['SIM_DAY'] = '739999'
    r.run('shot shown2', 'home')  # another day: at home again
    r.same('shown', 'shown2')
    return r.result()


def plan(_):
    """The reading of the plan has its own place, ends with a question and never moves the other reading."""
    r = Reader('plan', '{"day":740000,"place":"Jak 5,1","bookmarks":["Flp 4,13"]}', SIM_DAY='740000')
    choose, gospels, card, done, answer, close = 'tap 900 155', 'tap 500 484', 'tap 300 1000', 'tap 852 962', 'tap 750 770', 'tap 300 770'
    state = lambda *keys: tuple(r.state().get(k) for k in keys)
    r.run('shot start', HOME, choose, 'shot none', gospels, 'shot chosen', 'back', 'shot home', card, 'shot first', 'next', 'shot second', 'home')
    r.expect('begun', state('plan', 'origin', 'inPlan'), (3, 'Jak 5,1', True))
    r.expect('at', r.state()['place'] == r.state()['planAt'] and r.state()['place'][:3] == 'Mt ', True)
    before = r.state()['place']
    r.run('shot second2', 'home')
    r.place(before)
    r.run(READ, 'shot own', 'home')  # closed in the middle of it, then to the other reading
    r.same('start', 'own')
    r.expect('left', state('place', 'inPlan', 'origin'), ('Jak 5,1', None, None))
    r.run(HOME, card, 'shot second3', *['next'] * 40, 'shot ask', close, 'shot end', 'next', 'shot ask2', answer, 'shot done', READ, 'shot own2', 'home')
    r.same('second', 'second3')
    r.same('ask', 'ask2')
    r.same('start', 'own2')
    r.expect('one day', state('planDone', 'planDay', 'place', 'inPlan', 'planAt'), ([0, 0, 1], 740000, 'Jak 5,1', None, None))
    r.run(HOME, 'shot done2', done, 'shot undone', 'home')  # the same button takes it back
    r.same('done', 'done2')
    r.same('home', 'undone')
    r.run(HOME, done, 'home')
    r.env['SIM_DAY'] = '740005'  # some days later: the second day is still waiting
    r.run('shot later', done, 'home')
    r.expect('two days', state('planDone', 'planDay'), ([0, 0, 2], 740005))
    r.run(HOME, card, 'next', SEARCH, FIELD, 'type Jn 3,16', 'shot found', 'home')  # looking elsewhere from it
    r.expect('elsewhere', state('place', 'origin', 'inPlan'), ('Jn 3,16', 'Jak 5,1', None))
    r.run(HOME, card, BOOKS, JOHN, CHAPTER3, VERSE16, 'home')  # another place of reading was chosen
    r.expect('chosen', state('place', 'origin', 'inPlan'), ('Jn 3,16', None, None))
    r.run(HOME, choose, 'tap 500 196', 'tap 950 690', 'shot bible', gospels, 'shot gospels', 'tap 950 690', 'tap 120 690', 'home')
    r.expect('each has its own', state('plan', 'planDone'), (3, [1, 0, 2]))
    r.run(HOME, choose, 'tap 280 1250', 'shot again', close, 'tap 280 1250', answer, 'shot begins', 'tap 800 1250', 'shot off', 'back', 'shot without', 'home')
    r.expect('off', state('plan', 'planDone'), (None, [1, 0, 0]))
    open(r.file, 'w', encoding='utf8').write('{"panelShown":true,"place":"Jak 5,1","plan":3,"planDone":[0,0,29],"verseHidden":true}')
    r.env['SIM_DAY'] = '740006'
    r.run('shot last', 'tap 852 402', 'shot finished', 'tap 300 440', 'shot finished2', 'home')  # the plan brings the home screen also without the verse
    r.expect('finished', state('planDone'), ([0, 0, 30],))
    r.env['SIM_DAY'] = '740007'
    r.run('shot finished3', 'tap 300 440', 'shot all', 'home')
    return r.result()


def plan_screens(lang):
    bad = []
    for i, size in enumerate(SIZES):
        n = LANGS.index(lang)
        r = Reader(f'plan-{lang}-{i}', json.dumps({'place': 'Jn 3,16', 'bookmarks': ['Sir 1,1'], 'plan': (i + n) % 3 + 1, 'planDone': [(i * 97 + n * 31) % 366, (i * 23 + n * 7) % 91, (i * 7 + n * 3) % 31],
                   'planDay': 740000 if i % 2 else 1}), size=size, SIM_LANG=lang, SIM_DAY='740000')
        unit = min(size[0] * 1000 // 1072, size[1] * 1000 // 1448)
        tap = lambda x, y: f'tap {x * unit // 1000} {y * unit // 1000}'
        r.run(tap(107, 1400) if size[0] == 1072 else 'shot start', 'shot home', tap(900, 155), 'shot plan', f'tap {size[0] // 4} {size[1] - 190 * unit // 1000}', 'shot again', 'back', f'tap {size[0] * 3 // 4} {size[1] - 190 * unit // 1000}', 'shot off', 'home')
        r.expect('off', r.state().get('plan'), None)
        bad += r.result()[1]
    return 'plan-' + lang, bad


def home_screen(lang):
    bad = []
    for i, size in enumerate(SIZES):
        r = Reader(f'home-{lang}-{i}', '{"place":"Ž 119,90","bookmarks":["Sir 1,1"]}' if i % 2 else None, size=size, SIM_LANG=lang,
                   SIM_DAY=str(740001 + 5 * LANGS.index(lang) + i), SIM_HOUR=str(7 * (i % 3) + 5))
        r.run('shot home', 'tap %d %d' % tuple(v * min(size[0] * 1000 // 1072, size[1] * 1000 // 1448) // 1000 for v in (940, 262)), 'shot hidden', 'home')
        r.expect('hidden', r.state().get('verseHidden'), True)
        bad += r.result()[1]
    return 'home-' + lang, bad


def not_written(_):
    """Says once that the state cannot be written, and ends nevertheless."""
    r = Reader('not-written', '{"place":"Jn 3,1"}')
    os.makedirs(r.file + '.tmp')  # in the way of the file
    r.expect('closed', 'closed' in r.run('next', 'shot said', 'back', 'shot page', 'next', 'shot page2', 'home'), True)
    r.same('said', 'page', False)
    r.place('Jn 3,1')
    os.rmdir(r.file + '.tmp')
    r.run('next', 'shot fine', 'home')
    r.expect('written', r.state()['place'] != 'Jn 3,1', True)
    return r.result()


def long_verse(_):
    """A page in the middle of a verse is opened again."""
    r = Reader('long-verse', '{"place":"Est 8,9","font":7,"spacing":2}', size=(600, 800))
    r.run('shot a0', *sum((['next', f'shot a{i}', 'home'] for i in (1,)), []))
    for i in range(1, 4):
        r.run(f'shot b{i}', 'next', f'shot a{i + 1}', 'home')
        r.same(f'a{i}', f'b{i}')
        r.same(f'a{i}', f'a{i + 1}', False)
    r.expect('in the middle of a verse', os.path.exists(r.file), True)
    return r.result()


def marks(_):
    r = Reader('marks', '{"place":"Jn 3,1"}')
    r.run('next', 'shot page', 'hold 500 600', 'shot window', 'next', 'previous', 'shot window2', 'tap 536 1200', 'shot page2',
          'hold 500 600', BOOKMARK, 'hold 500 600', HIGHLIGHT, 'shot marked', 'home')
    r.same('page', 'page2')  # the finger that goes up after holding does not turn the page
    r.same('window', 'window2')
    r.same('page', 'marked', False)
    s = r.state()
    r.expect('one of each', (len(s.get('bookmarks', [])), s.get('bookmarks')), (1, s.get('highlights')))
    r.run('shot again', MARKS, 'shot bookmarks', HIGHLIGHTS, 'shot highlights', 'tap 500 300', 'shot opened', 'back', 'shot highlights2', 'home')
    r.same('marked', 'again')  # after a new start
    r.same('highlights', 'highlights2')
    r.place(s['bookmarks'][0])
    return r.result()


def notes(_):
    """Written, shown at the edge of the page, changed and deleted; only after a question."""
    r = Reader('notes', '{"place":"Jn 3,1"}')
    def stored(wanted): r.expect('notes', [n['text'] for n in r.state().get('notes', [])], wanted)
    r.run('next', 'shot page', 'hold 500 600', NOTE, 'cancel', 'shot cancelled', 'hold 500 600', NOTE, 'type  ', 'shot empty', 'hold 500 600', NOTE, 'type prvá ž', 'shot noted', 'kill')
    stored(['prvá ž'])  # at once, not only at the end
    r.same('page', 'cancelled')
    r.same('page', 'empty')
    r.same('page', 'noted', False)
    verse = r.state()['notes'][0]['verse']
    r.run('shot again', 'hold 500 600', NOTE, 'shot open', 'back', 'shot again2', 'hold 500 600', NOTE, EDIT, 'cancel', 'shot open2', EDIT, 'type druhá', 'shot changed', 'home')
    stored(['druhá'])
    r.same('noted', 'again')
    r.same('again', 'again2')
    r.same('open', 'open2')
    r.same('open', 'changed', False)
    # from the list to the note, to the verse and back; the search keeps its own keyboard
    r.run('shot reading', MARKS, NOTES, 'shot list', 'tap 500 300', 'shot from-list', 'tap 870 1244', 'shot verse', 'back', 'shot list2', 'back', 'shot reading2',
          MARKS, 'tap 500 300', EDIT, 'cancel', SEARCH, FIELD, 'type boh', 'shot found', 'home')
    r.same('list', 'list2')
    r.same('reading', 'reading2')
    stored(['druhá'])
    r.run('hold 500 600', NOTE, DELETE, 'shot ask', 'back', 'shot kept', EDIT, 'type  ', 'shot ask2', 'back', 'home')
    stored(['druhá'])
    r.same('ask', 'ask2')
    r.run('hold 500 600', NOTE, DELETE, CONFIRM, 'shot deleted', 'home')
    stored([])
    r.same('page', 'deleted')
    # at the edge: the exact one even where two verses begin on one line; a note of a psalm counted in another way
    r = [r, Reader('notes-edge', json.dumps({'place': 'Ž 117,1', 'font': 0, 'notes': [{'verse': f'Ž 117,{v}', 'text': f'x{v}'} for v in (1, 2)]}))]
    r[1].run('shot page', 'tap 1040 285', 'shot first', 'back', 'tap 1040 370', 'shot second', 'home')
    r[1].same('first', 'second', False)
    r[1].same('page', 'first', False)
    r[1].same('page', 'second', False)
    r += [Reader('notes-vulgate', json.dumps({'place': 'Ž 23,1', 'notes': [{'verse': 'Ž 23,1', 'text': 'pastier'}]}))]
    open(r[2].dir + '/system/biblia/text.cfg', 'w', newline='\n').write('la\n')
    r[2].run('shot page', MARKS, NOTES, 'shot list', 'tap 500 300', 'shot note', EDIT, 'type pastor', 'home')
    r[2].expect('notes', r[2].state()['notes'], [{'verse': 'Ž 23,1', 'text': 'pastor'}])
    return 'notes', sum((x.result()[1] for x in r), [])


def note_screens(lang):
    """Long ones, many of them and words without spaces."""
    bad = []
    texts = ['Najneobhospodarovávateľnejšieho' * 10, 'slovo ' * 400, 'krátka', 'a' * 70 + ' ' + 'ď' * 70]
    for i, size in enumerate(SIZES):
        r = Reader(f'note-{lang}-{i}', json.dumps({'place': 'Ž 119,1', 'font': 2 * i % 8, 'notes': [{'verse': f'Ž 119,{v}', 'text': texts[v % 4]} for v in range(1, 177)]}), size=size, SIM_LANG=lang)
        unit = min(size[0] * 1000 // 1072, size[1] * 1000 // 1448)
        at = lambda x, y, up=0: f'tap {size[0] * x // 1072} {size[1] - up * unit // 1000 if up else y * unit // 1000}'
        r.run('shot page', f'hold {size[0] // 2} {size[1] // 2}', 'shot window', 'back', 'next', 'shot page2', at(536, 0, 48), at(900, 170), 'shot list', 'next', 'shot list2', 'previous', at(500, 760), 'shot long', 'back',
              at(500, 300), 'shot pages', 'next', 'shot pages2', 'next', 'next', 'previous', at(536, 0, 204), 'shot ask', 'home')
        r.same('list', 'list2', False)
        r.same('pages', 'pages2', False)
        bad += r.result()[1]
    return 'note-' + lang, bad


def letters(_):
    r = Reader('letters', '{"place":"Ž 119,90"}')
    for script in ([LARGER] * 6, [SMALLER] * 9, ['tap 850 438'], ['tap 220 438']):
        r.run('shot x', MENU, *script, 'shot settings', 'back', 'shot reading', 'home')
        r.place('Ž 119,90')
    r.expect('size', r.state()['font'], 0)
    return r.result()


def turning(_):
    r = Reader('turning', '{"place":"Mal 3,24"}')
    r.run('shot a', 'next', 'shot b', 'previous', 'shot c', 'swipe 800 300 700', 'home')
    r.same('a', 'c')
    r.place('1 Mach 1,1')
    r.run('tap 100 700', 'home')
    r.expect('book', r.state()['place'][:4], 'Mal ')
    for place, key in (('Zjv 22,21', 'next'), ('Gn 1,1', 'previous')):  # the ends of the Bible
        r = Reader('turning-' + key, json.dumps({'place': place}))
        r.run('shot a', key, key, 'shot b', 'home')
        r.same('a', 'b')
    return r.result()


def damaged(_):
    r = Reader('damaged', '{"place":"Jn 3')
    r.run('shot books', 'home')
    r.env['SIM_TEXT'] = 'nothing'
    r.run('shot broken', 'next', 'menu', 'hold 500 500', 'tap 500 1400', 'shot broken2', 'back')
    r.same('broken', 'broken2')
    return r.result()


def language(lang):
    r = Reader('lang-' + lang, SIM_LANG=lang)
    os.makedirs(r.dir + '/system/config/desktop')
    view = r.dir + '/system/config/desktop/view.json'
    open(view, 'w').write(VIEW)
    r.run('shot note', 'back', 'shot books', 'tap 90 210', 'tap 100 180', 'shot verses', 'tap 536 175', 'shot reading', 'hold 500 500', 'shot window', 'back',
          SEARCH, FIELD, 'type ' + {'sk': 'boh', 'cs': 'boh', 'de': 'gott', 'fr': 'dieu', 'es': 'dios', 'pl': 'bóg'}.get(lang, 'god'), 'shot found', FIELD, 'type xqzw', 'shot none', FIELD, 'type Jn 99', 'shot no-place', 'back', MARKS, 'shot bookmarks', HIGHLIGHTS,
          'shot highlights', NOTES, 'shot no-notes', MENU, 'shot settings', UPDATE, 'shot offline', 'back', ABOUT, 'shot about', 'back', 'back', 'home')
    r.expect('menu', json.load(open(view, encoding='utf8'))['view']['groups'][0]['apps'], ['PB_Calc', 'U_biblia'])
    r.expect('backup', open(view + '.biblia.bak').read(), VIEW)
    r.run('shot second')  # nothing said the second time
    r.same('second', 'note', False)
    return r.result()


def monkey(job):
    size, seed = job
    rnd = random.Random(seed)
    r = Reader(f'monkey-{size[0]}-{seed}', '{"place":"%s","font":%d,"spacing":%d}' % (rnd.choice(['Ž 119,1', 'Jn 1,1', 'Abd 1,1']), seed % 8, seed % 3), size=size, SIM_LANG=LANGS[seed % len(LANGS)])
    open(r.dir + '/system/biblia/text.cfg', 'w').write(TEXTS[seed % 7])
    script = []
    for i in range(300):
        x, y = rnd.randrange(size[0]), rnd.choice((rnd.randrange(size[1]), rnd.randrange(size[1] // 14, size[1]), size[1] - 20))
        if x < size[0] // 8 and y < size[1] // 12: continue  # the cross ends the application
        script.append(rnd.choice([f'tap {x} {y}'] * 12 + [f'hold {x} {y}', 'next', 'previous', 'type boh', 'type Ž 119', 'cancel', 'menu', f'swipe {x} {size[0] - x} {y}', f'pull {x} {y} {size[1] - y}']))
        if i % 12 == 0: script.append('shot last')
    r.run(*script, 'shot last')
    r.bad = [b for b in r.bad if b != 'no keyboard']
    return r.result()


def run_job(job): return job[0](job[1])


if __name__ == '__main__':
    sim.build()
    os.makedirs(OUT, exist_ok=True)
    jobs = [(f, 0) for f in (picker, searching, looking_up, lists, recovery, corners, updating, translations, comparing, bar, system_panel, first_of_day, verse_hidden, plan, not_written, long_verse, marks, notes, letters, turning, damaged)] + [(f, l) for f in (language, home_screen, plan_screens, panel_hint, note_screens) for l in LANGS]
    jobs += [(monkey, (s, i * 5 + k)) for i in range(2) for k, s in enumerate(SIZES)]
    jobs = [j for j in jobs if not sys.argv[1:] or j[0].__name__ in sys.argv[1:]]  # only some: check_screens.py marks
    with ProcessPoolExecutor(make.JOBS) as pool:
        results = list(pool.map(run_job, jobs))
    for name, bad in results: print('FAIL' if bad else 'ok  ', name, *bad[:4], sep='\n     ' if bad else ' ')
    failed = sum(bool(b) for _, b in results)
    print('ALL SCREENS PASSED' if not failed else f'FAILED: {failed}')
    sys.exit(failed != 0)
