# Bible for PocketBook: design

Status: approved on 31 December 2026; the section Text was then made more precise according to the verified source. Items marked “(my proposal)” were not explicitly requested by the client.

## Intent

A standalone application for PocketBook e-readers with the whole Bible **in Slovak**, which works offline. Compared with an EPUB it should be
faster in what people do most often with a Bible: open a particular place, read on and find a verse.

## Decided with the client

- The Old and the New Testament in Slovak. The Czech text does not go into the package.
- The text is the Catholic translation of Spolok svätého Vojtecha (SSV).

## What the application does (my proposal)

- **Opening:** continues where the reader stopped. The first time it shows the list of books.
- **Choosing a place:** book → chapter → verse, three taps. The books are in the order of the Catholic edition, the Old and the New Testament apart.
- **Reading:** continuous text with small verse numbers. Pages are turned by tapping the edge or with the keys; the end of a chapter
  leads to the next one. The size of letters and the line spacing can be set.
- **Search:** words regardless of accents and capitals, in the whole Bible, in one testament or in a book.
  A reference such as “Jn 3,16” opens the verse directly.
- **Holding a finger on a verse:** a bookmark or a highlight. The list of both is in the menu.
- **Dark mode** together with the reader (firmware 6.8 and newer).
- **Interface** in eight languages like the other applications. The names and abbreviations of books stay Slovak, because they belong to the translation.
- **About:** the name of the translation, SSV as the owner of the rights, the authors of the electronic edition, the wording of the permission.

```
+--------------------------------+
| <   Evanjelium podľa Jána 3  = |
|--------------------------------|
|  16 Veď Boh tak miloval svet,  |
|  že dal svojho jednorodeného   |
|  Syna, aby nezahynul nik, kto  |
|  v neho verí, ale aby mal      |
|  večný život. 17 ...           |
|--------------------------------|
|  Books     Search   Bookmarks  |
+--------------------------------+
```

## Outside the first version

Comparing translations, own notes, cross references, a reading plan, sound, downloading from the internet.

Change of 1 January 2027 (version 0.3.0): on request, more Catholic translations with a choice in the settings, seven languages of the interface,
updates from GitHub, comparing a verse in the translations, a bar at the bottom of all screens
and a home screen with the verse of the day and a reading plan were added (the days are divided by `tools/plans.py`). The translations, their rights and the conversion of the numbering of psalms are described in `README.md`, `data/TEXT-LICENSE` and
`placeIn` in `src/core/bible.h`.

## Text

The source is `Biblia.jar` (Go Bible, “Katolícky preklad, ver.5”) from [sk-spell](https://spell.linux.sk/biblia-sk/), SHA-256
`8a88c771c98ea1936104d3ebf06049b2203ba2e924c7064361179af2e15c2684`: 73 books, 1334 chapters, 35,751 verses, none empty,
without markup, 4.1 MB of text.

The module `SvkPS-20170319.zip` by the same authors serves for checking, SHA-256
`f2fdf392c70f3d6a19efd5f3013a13fa3cc625c3a4feb318d4524f878be227fa`. All 73 books have
the same words in the same order in both. The module only has some verses merged and Lamentations 1 to 4 stored outside verses; in `Biblia.jar`
they are separated correctly. So nothing needs to be added.

A conversion tool in Python makes one file for the application and the **build fails** if the number of books, chapters
or verses does not match, or if a verse is empty or contains markup. The text of the verses is not changed. Only the names of books are corrected (“Sonúnčanom”).

## Rights

The module states the permission of SSV to use the text in viewing programs, on the web and in mobile devices and to publish
the installation files. According to sk-spell it was given to Peter Michalík. The client decided that we use the text. The module marks the text
as “Copyrighted”, so the GPL of the application does not apply to it: in the repository it has its own file with the owner of the rights
and the wording of the permission.

## Approaches considered

1. **The text right in the package (proposed):** works at once and without the internet, the package has several MB.
2. **Downloading the text at the first start:** a smaller package, but dependent on someone else's server and Wi-Fi.
3. **EPUB:** the least work, but without a quick choice of a verse, a search of its own and highlighting by verses.

## Structure

The basis is [checkers-pocketbook](https://github.com/misko903/checkers-pocketbook): C++17, built with zig directly on
Windows, a simulator, a package for both kinds of processors, an entry in the menu of the reader, translations of the interface.

- `src/core`: the text and its file, parsing of references, search, bookmarks, division into pages. Without InkView, all tested on a PC.
- `src/ui`: the screens over `platform.h`. Compared with Checkers, holding a finger and entering text with the keyboard of the reader are added.
- `tools`: conversion and checking of the text, the simulator, packaging.
- Settings, the place of reading, bookmarks and the log are in `system/biblia/`. There must be no file with the extension of a book in `applications/`.
- Either the whole file is saved or nothing, so that an empty battery does not destroy the bookmarks.
- Turning pages uses a partial redraw and after several pages a full one, so that no ghosting remains.

## When it is done

- The check of the text passes without errors for all 73 books including Lamentations.
- The tests pass and the screens in the simulator are right at various resolutions and sizes of letters.
- Installation, reading, search, bookmarks, dark mode and the return to the last place work on the PB634.
- After a restart of the reader no false book has appeared among the books.

GitHub and the market are a separate step, only when the client says so.
