<img src="docs/icon.png" width="100" align="right" alt="">

# Bible for PocketBook

The whole Catholic Bible in seven languages for PocketBook e-readers. Reading needs no internet. An unofficial application, not affiliated with PocketBook.

> [!TIP]
> ## 📲 Install it from the [PB Community Market](https://misko903.github.io/pocketbook-market/#biblia)
> The easiest way: the market installs the Bible right on the reader with one tap and offers its new versions.
>
> 1. [**Download the market**](https://github.com/misko903/pocketbook-market/releases/latest/download/market-pocketbook.zip), unpack it and copy the folder `applications` to the root of the storage of the reader, merging it with the one already there.
> 2. Disconnect the reader and open **PB Community Market** among the applications. If it is not there, restart the reader.
> 3. Find **Bible** and tap Install.
>
> Without the market: [manual installation](#manual-installation).

![Home with the verse of the day, reading, the choice of translation and a comparison of translations](docs/screens.png)

- 73 books of the Old and New Testament including the deuterocanonical ones
- Seven Catholic translations, chosen in the settings or by tapping the abbreviation of the translation while reading: see [Translations](#translations)
- Home with the verse of the day, the place to continue reading and the latest bookmark; it appears at the first opening on a given day, otherwise the application opens where you stopped. The verse of the day can be hidden, and then Home does not open by itself unless a reading plan is on
- Reading plans: the whole Bible in 365 days, the New Testament in 90 or the Gospels in 30; a missed day only moves the plan, and your other reading keeps its own place
- A place chosen with three taps: book, chapter, verse; while reading, tap the name of the chapter at the top
- Search that ignores accents; words in quotation marks must stand next to each other; a reference such as `Jn 3,16` opens the verse
- Bookmarks and highlighted verses: hold your finger on a verse while reading
- Notes to verses: the same window; while reading, an icon at the margin shows them, and a tap on it opens the note. All of them are in Bookmarks
- A verse compared in all translations: the same window; tap a translation there to read on in it
- Eight sizes of letters, three line spacings, dark mode together with the reader (firmware 6.8 and newer)
- The system panel of the reader takes no room: swipe down from the top, tap the black tab with an arrow at the upper edge or an empty place in the header; the application points this out once, at the first start
- Pages turned by tapping, swiping or with the keys
- Interface: Croatian, Czech, Dutch, English, French, German, Hungarian, Italian, Polish, Portuguese, Romanian, Slovak, Slovenian, Spanish, Ukrainian
- Updates right from the reader, only when you ask for them; otherwise the application does not connect to the internet

**Status:** test version. Tried on the PB634 (Verse Pro); nobody has tried it on other models yet, nor the version for the
RK3566 chip (InkPad One, Verta, PocketBook Q).

## Translations

| Language | Translation | Rights |
|---|---|---|
| Slovak | Slovenský katolícky preklad, OT 1955, NT 1986 | Spolok svätého Vojtecha, Trnava |
| Latin | Vulgata Clementina | public domain |
| English | Douay-Rheims Bible, 1899 | public domain |
| German | Allioli-Bibel, 1839 | public domain |
| French | Bible néo-Crampon Libre, 2022 | Fraternité de Tibériade, CC BY-SA 4.0 |
| Spanish | Torres Amat, 1884 | public domain |
| Polish | Biblia Jakuba Wujka, 1911 | public domain |

Apart from the Slovak and the French one, these are old translations with older language and spelling: newer ones are protected and must not be
distributed freely. We have not found a free Catholic translation into Czech, Hungarian or Italian.

Bookmarks, highlighted verses and notes are shared by all translations. After switching you stay at the same place, even where the psalms are numbered
differently (Psalm 23 of the Slovak translation is Psalm 22 in those made from the Vulgate). The search goes through the chosen translation;
the Slovak abbreviations of books work in every one.

## Manual installation

1. Download [bible-pocketbook.zip](https://github.com/misko903/bible-pocketbook/releases/latest/download/bible-pocketbook.zip), unpack it and copy the folder `applications` to the root of the storage of the reader.
2. Disconnect the reader, turn it off completely and on again. The application is among the user applications, without an icon.
3. Open it once: it adds itself with an icon to the group General. Turn the reader off and on once more.

The place of reading, bookmarks, notes, settings and the log are in `system/biblia`. The original menu of the reader stays in
`system/profiles/default/config/desktop/view.json.biblia.bak`. No files that the reader would take for books are created in the storage.

## Development

You need Python with the packages from `tools/requirements.txt`; the only compiler is zig, which is one of them.

- `python tools/make.py test`: tests of the text, references, search, pages and the stored state
- `python tools/check_screens.py`: the screens on five resolutions and in fifteen languages, also by random taps
- `python tools/sim.py <script> <folder>`: pictures of the screens
- `python tools/package.py <version>`: the package for both kinds of processors; `inkview.h` and `hwconfig.h` from the PocketBook SDK belong in
  `build/sdk`, see [build.yml](.github/workflows/build.yml)
- `python tools/text.py`: makes `data/bible.dat` from the files of [sk-spell](https://spell.linux.sk/biblia-sk/) and checks it
- `python tools/translations.py`: makes the other translations from the files of [eBible.org](https://ebible.org) and [CrossWire](https://crosswire.org)

The project is kept in English: documentation, code, commits, issues and releases.

## Licence

The application is under GPL-3.0, cJSON and miniz in `third_party/` under MIT. **The texts of the Bible are not under the GPL:** the rights to the
Slovak one belong to Spolok svätého Vojtecha, Trnava, the French one is under CC BY-SA 4.0 and the others are in the public domain, see [data/TEXT-LICENSE](data/TEXT-LICENSE).
