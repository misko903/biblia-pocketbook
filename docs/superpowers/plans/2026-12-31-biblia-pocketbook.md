# Bible for PocketBook: implementation plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** An offline application for PocketBook with the whole Slovak Bible: choosing a place, reading, search, bookmarks and highlighting.

**Architecture:** Python converts the verified text into one file. `src/core` (without InkView, tested on a PC) reads the text, parses references, searches, divides pages and stores the state. `src/ui` draws through `platform.h`, which has one form for the reader and one for the simulator.

**Tech Stack:** C++17, zig from the package `ziglang`, Python 3.12, InkView (SDK_6.3.0, branch 6.5), cJSON.

**Spec:** `docs/superpowers/specs/2026-12-31-biblia-pocketbook-design.md`

**Model:** [checkers-pocketbook](https://github.com/misko903/checkers-pocketbook) (“Checkers” below, GPL-3.0). That repository is only read.

## Global Constraints

- Only the Slovak text is in the package. The wording of the verses is never changed or added to.
- Text: exactly 73 books, 1334 chapters, 35,751 verses.
- The application never connects to the internet.
- There must be no file with the extension of a book in `applications/` (`txt html rtf pdf epub fb2 doc md zip tar cbr cbz`). The state, settings and log are in `system/biblia/` (`.cfg`, `.log`).
- Every write is whole or none (`writeFile` from Checkers).
- Interface: en, sk, cs, de, pl, fr, es, it. The names and abbreviations of books are always Slovak.
- Namespace `biblia`, programs `biblia-allwinner` and `biblia-rk3566`, macro `BIBLIA_VERSION`, name in the menu “Biblia”.
- Nothing is sent to GitHub or the market without an instruction.

## Review Focus

- A damaged or missing `state.cfg` (empty battery): the application opens with default values. Test in task 5.
- A change of the size of letters in the middle of a chapter: the reader stays at the same verse. Test in task 4.
- A reference out of range (“Jn 99”, “Jn 3,999”): a message, not a crash or another place. Test in task 2.
- Searching for a frequent word (“a”): the results are limited and the screen says so. Test in task 3.
- Lifting the finger after holding a verse: it must not turn the page as well. Test in task 7.

## Files

| File | Responsibility |
|---|---|
| `tools/text.py` | conversion and checking of the text |
| `data/bible.dat`, `data/TEXT-LICENSE` | the text for the application, the owner of the rights and the permission |
| `src/core/bible.*` | loading the text, books, chapters, verses |
| `src/core/reference.*` | parsing a reference |
| `src/core/search.*` | search without accents |
| `src/core/layout.*` | dividing a chapter into pages |
| `src/core/state.*` | place, settings, bookmarks, highlights |
| `src/core/i18n.*`, `desktop.*`, `src/ui/files.*`, `platform*` | taken from Checkers and adapted |
| `src/ui/app.*`, `reader.cpp`, `picker.cpp`, `lists.cpp` | control; reading; choosing a place; search, bookmarks, settings |
| `tools/make.py`, `sim.py`, `package.py`, `check_screens.py`, `icon.py` | taken from Checkers and adapted |

---

### Task 1: The text and its loading

**Files:** Create `tools/text.py`, `tools/make.py`, `tools/requirements.txt`, `data/bible.dat`, `data/TEXT-LICENSE`, `src/core/bible.{h,cpp}`, `tests/test.h`, `tests/test_main.cpp`, `tests/test_bible.cpp`, `.gitignore`, `LICENSE`

**Interfaces (Produces):**

```cpp
namespace biblia {
struct Place { int book = 0, chapter = 0, verse = 0; };   // all from 0
bool operator==(const Place&, const Place&); bool operator<(const Place&, const Place&);
struct Book { std::string name, abbr; std::vector<std::vector<std::string_view>> chapters; };
class Bible {
public:
    bool load(std::string data);            // false for a wrong format, the object then stays empty
    const std::vector<Book>& books() const;
    std::string_view verse(const Place&) const;   // "" out of range
    bool valid(const Place&) const;
    static constexpr int NEW_TESTAMENT = 46;      // index of Matthew
};
std::string label(const Bible&, const Place&, bool withVerse);   // "Jn 3,16", "Jn 3"
}
```

The format of `bible.dat`: UTF-8, lines end with `\n`. `#name|abbreviation` begins a book, `=` a chapter, every other line is a verse. `Bible` keeps the whole text in memory and the verses are views into it; that is why it cannot be copied.

Abbreviations in the order of books: `Gn Ex Lv Nm Dt Joz Sdc Rút 1Sam 2Sam 1Kr 2Kr 1Krn 2Krn Ezd Neh Tob Jdt Est Jób Ž Prís Kaz Pies Múd Sir Iz Jer Nár Bar Ez Dan Oz Joel Am Abd Jon Mich Nah Hab Sof Ag Zach Mal 1Mach 2Mach Mt Mk Lk Jn Sk Rim 1Kor 2Kor Gal Ef Flp Kol 1Sol 2Sol 1Tim 2Tim Tít Flm Hebr Jak 1Pt 2Pt 1Jn 2Jn 3Jn Júd Zjv`

The source, Go Bible (big-endian). `Bible Data/Index`: u8 number of books; a book = name and short name (u16 length in bytes + UTF-8), u16 first chapter, u16 number of chapters, a chapter = u8 number of the file, u32 length **in characters**, u8 number of verses. `Bible Data/<short>/Index`: u16 length of every verse in characters. `<short>/<short> N`: u32 length, then UTF-8.

- [ ] **Step 1:** `git init -b main`; `.gitignore` contains `build/`, `dist/`, `data/source/`. Take `make.py`, `requirements.txt`, `tests/test.h`, `tests/test_main.cpp` and `LICENSE` from Checkers.
- [ ] **Step 2:** `python tools/text.py` verifies the SHA-256 of `data/source/Biblia.jar` according to the design and reads it through `zipfile` without unpacking. It ends with an error if the counts 73/1334/35751 do not match, if a verse is empty, if it contains `<`, `>` or a new line, or if it begins with `#` or `=`. It corrects the names to “1. Solúnčanom” and leaves the others. It trims white space at the edges of a verse. Then it compares the words of every book with the module `SvkPS`; all must match. It prints `73 books, 1334 chapters, 35751 verses, 73 books equal to SvkPS`.
- [ ] **Step 3:** `data/TEXT-LICENSE`: the translation, the owner of the rights Spolok svätého Vojtecha, Trnava; the electronic edition by Peter Michalík, Zdenko Podobný, Viliam Púčik; the literal `DistributionNotes` from the module; a sentence that the GPL does not apply to it.
- [ ] **Step 4: Failing tests** in `tests/test_bible.cpp` over the real `data/bible.dat`:

```cpp
CHECK(b.books().size() == 73);
CHECK(b.books()[Bible::NEW_TESTAMENT].name == "Matúš");
CHECK(b.verse({0, 0, 0}) == "Na počiatku stvoril Boh nebo a zem.");
CHECK(b.verse({49, 2, 15}).substr(0, 23) == "Veď Boh tak miloval svet"sv.substr(0, 23));   // bytes, not characters
CHECK(b.books()[28].chapters.size() == 5 && b.books()[28].chapters[2].size() == 66);   // Lamentations
CHECK(b.verse({49, 98, 0}).empty() && !b.valid({49, 2, 999}) && !b.valid({-1, 0, 0}));
CHECK(label(b, {49, 2, 15}, true) == "Jn 3,16");
Bible bad; CHECK(!bad.load("Verš bez knihy\n") && bad.books().empty()); CHECK(!bad.load(""));
```

- [ ] **Step 5:** `python tools/make.py test` fails on the missing `bible.h`.
- [ ] **Step 6:** Implement `bible.{h,cpp}`.
- [ ] **Step 7:** `python tools/make.py test` prints `ALL TESTS PASSED`.
- [ ] **Step 8:** Commit `Text of the Bible and its loading`.

### Task 2: References

**Files:** Create `src/core/reference.{h,cpp}`, `src/core/fold.{h,cpp}`, `tests/test_reference.cpp`

**Interfaces:** Consumes `Bible`, `Place`. Produces:

```cpp
std::string fold(std::string_view utf8);   // small letters without accents; other characters stay
enum class RefResult { NotReference, OutOfRange, Ok };
RefResult parseReference(const Bible&, const std::string& text, Place& out);
```

A book is recognised by its abbreviation or by the beginning of its name at least 3 letters long, if it is unambiguous; an exact abbreviation has priority. Spaces and dots in the book are ignored. Without a chapter it is chapter 1, without a verse verse 1. The separator of the verse is `,` or `:`. For a range `16-18` the beginning counts. A word alone without a number is a reference only if it is an exact abbreviation or a whole name.

- [ ] **Step 1: Failing tests:**

```cpp
CHECK(fold("Žalmy ĽŔÔ") == "zalmy lro");
ok("Jn 3,16", {49,2,15}); ok("jn3:16", {49,2,15}); ok("Ján 3", {49,2,0}); ok("1 Kor 13,4-7", {52,12,3});
ok("1. Korinťanom 13", {52,12,0}); ok("z 23", {20,22,0}); ok("Zjv", {72,0,0}); ok("Jób 3", {19,2,0});
CHECK(parse("Jn 99") == RefResult::OutOfRange); CHECK(parse("Jn 3,999") == RefResult::OutOfRange);
CHECK(parse("Jn 0") == RefResult::OutOfRange); CHECK(parse("Jn 99999999999") == RefResult::OutOfRange);
CHECK(parse("láska") == RefResult::NotReference); CHECK(parse("") == RefResult::NotReference);
```

- [ ] **Step 2:** Run the tests, they fail. **Step 3:** Implement. **Step 4:** `ALL TESTS PASSED`. **Step 5:** Commit `References like Jn 3,16`.

### Task 3: Search

**Files:** Create `src/core/search.{h,cpp}`, `tests/test_search.cpp`

**Interfaces:** Consumes `Bible`, `fold`. Produces:

```cpp
struct Scope { int from = 0, to = 73; };                    // books [from, to)
struct Found { std::vector<Place> places; bool more = false; };
class Search {
public:
    explicit Search(const Bible&);                          // prepares the folded text at the first search
    Found find(const std::string& query, Scope, size_t limit = 500);
};
```

A verse matches if it contains every word of the query as the beginning of some word. Text in quotation marks `"…"` is searched for as a continuous phrase. A query without letters and digits finds nothing.

- [ ] **Step 1: Failing tests:** `"na pociatku stvoril"` has the first result `{0,0,0}`; `"NA POČIATKU"` and `"na pociatku"` give the same places; `"\"boh tak miloval\""` contains `{49,2,15}`; the scope `{46,73}` returns no book below 46; `find("a", {}, 500)` has 500 places and `more == true`; `find("  ,", {})` and `find("xqzw", {})` are empty; the results are in the order of the Bible.
- [ ] **Step 2:** The tests fail. **Step 3:** Implement. **Step 4:** `ALL TESTS PASSED`, a whole search on a PC under 100 ms (print the time). **Step 5:** Commit `Search without accents`.

### Task 4: Dividing into pages

**Files:** Create `src/core/layout.{h,cpp}`, `tests/test_layout.cpp`

**Interfaces:** Consumes `Bible`. Produces:

```cpp
struct Piece { int x, y, w; std::string text; int verse; bool number; };   // y is the middle of the line
struct Page { std::vector<Piece> pieces; int firstVerse, lastVerse; };
struct LayoutSpec { int width, height, lineHeight, space, title; };        // title: room above the 1st page
using Measure = std::function<int(const std::string& word, bool number)>;
std::vector<Page> layoutChapter(const std::vector<std::string_view>& verses, const LayoutSpec&, const Measure&);
int pageOfVerse(const std::vector<Page>&, int verse);                      // the page where the verse begins
```

The verses follow each other in one paragraph, psalms and other poetry too, because the source has no division. The number of a verse is not separated from its first word. A word wider than the line is split by UTF-8 characters.

- [ ] **Step 1: Failing tests** with `Measure` = 10 × the number of characters: all words of chapter Jn 3 are on the pages exactly once and in order; no piece exceeds `width` or `height`; the number and the first word have the same `y`; a word of 100 characters at the width 300 is split and nothing is lost; Ž 119 (176 verses) has several pages and `pageOfVerse` does not decrease; after a layout with double `lineHeight` every verse lies on the page `pageOfVerse`; an empty chapter gives one empty page.
- [ ] **Step 2:** The tests fail. **Step 3:** Implement. **Step 4:** `ALL TESTS PASSED`. **Step 5:** Commit `Pages of a chapter`.

### Task 5: The stored state

**Files:** Create `src/core/state.{h,cpp}`, `tests/test_state.cpp`; from Checkers `third_party/cjson/`, `src/ui/files.{h,cpp}` (folder of the log `system/biblia`)

**Interfaces:** Consumes `Bible`, `Place`. Produces:

```cpp
struct State {
    Place place; bool opened = false;          // opened: something has already been read
    int fontSize = 3, spacing = 1;             // 0..7, 0..2
    std::vector<Place> bookmarks;              // the newest first
    std::set<Place> highlights;
    std::vector<std::string> searches;         // at most 10, the newest first
    void toggleBookmark(Place); void toggleHighlight(Place); void remember(const std::string& query);
};
std::string saveState(const State&, const Bible&);                  // JSON, "version": 1
State loadState(const std::string& json, const Bible&);             // leaves out invalid parts
```

Places are stored as `"Jn 3,16"`, so that they survive a possible change of the text.

- [ ] **Step 1: Failing tests:** saving and loading returns the same state; `""`, `"{"`, `"[]"` and a cut-off half of a valid file give the default state; `"Jn 99,1"` among the bookmarks is left out and the others stay; `fontSize` 99 is limited to 7; `toggleBookmark` twice removes the bookmark; a repeated search moves to the front without a copy.
- [ ] **Step 2:** The tests fail. **Step 3:** Implement. **Step 4:** `ALL TESTS PASSED`. **Step 5:** Commit `Stored place, bookmarks and settings`.

### Task 6: Platform, reading and the simulator

**Files:** Create `src/ui/platform.h`, `platform_inkview.cpp`, `platform_sim.cpp`, `app.{h,cpp}`, `reader.cpp`, `src/core/i18n.{h,cpp}`, `src/core/lang/*.inc`, `tools/sim.py`, `tests/test_texts.cpp`

**Interfaces:** Consumes tasks 1 to 5. Produces, in addition to `platform.h` from Checkers:

```cpp
void keyboard(const std::string& title, const std::string& start);   // the result comes to App::typed
std::string dataFile();                                              // path to bible.dat
```

and the class `App` with public `start show redraw tap(x,y) hold(x,y) typed(string) back menu home previous next exit`. Screens: `enum class Screen { Books, Chapters, Verses, Reading, Search, Bookmarks, Settings, About }`.

Reading: a header with the name of the book and the chapter, at the bottom `Books | Search | Bookmarks` and the page within the chapter. A tap in the left third turns back, elsewhere forward; the end of a chapter leads to the next one, before the first page to the last page of the previous one. A full redraw every 6 pages, otherwise a partial one. The state is saved at every turn. If the text cannot be loaded, the screen says that the application must be installed again.

- [ ] **Step 1:** Take the platform, `i18n` and the simulator from Checkers; the simulator also knows the commands `hold x y` and `type text`.
- [ ] **Step 2: Failing test** `tests/test_texts.cpp`: each of the 8 languages has the same number of texts as English and none empty.
- [ ] **Step 3:** Implement reading and the texts.
- [ ] **Step 4:** The tests pass; `python tools/sim.py` over a script that opens Gn 1, goes to Gn 2 and back makes pictures; look at them.
- [ ] **Step 5:** Commit `Reading`.

### Task 7: Choosing a place, search, bookmarks, settings

**Files:** Create `src/ui/picker.cpp`, `src/ui/lists.cpp`, `tools/check_screens.py`; Modify `src/ui/app.{h,cpp}`

**Interfaces:** Consumes `App`, `parseReference`, `Search`, `State`.

Choosing: a grid of abbreviations of books, the Old and the New Testament apart; a grid of chapters; a grid of verses with the choice “Whole chapter”. The psalms (150) must fit or be divided into pages. A book with one chapter goes straight to the verses. Search: the keyboard; a reference opens the verse, `OutOfRange` shows a message, otherwise a list of results with a sample of the verse, a scope (all, OT, NT, this book) and for `more` the text “the first 500”. Holding a verse: a window Bookmark / Highlight / Close. A highlighted verse has a grey background readable in dark mode too. Settings: letters A−/A+, line spacing.

- [ ] **Step 1: Failing checks** in `tools/check_screens.py` (the simulator): Books → Jn → 3 → 16 opens the page with verse 16; `type "Jn 3,16"` ends at the same place; `type "Jn 99"` stays at the search with a message; `hold` and lifting the finger after it does not change the page and opens the window; a change of letters keeps the verse; a bookmark survives a new start; 300 random taps on 758×1024, 1072×1448, 1264×1680 and 1404×1872 in every language do not crash and no text exceeds its box.
- [ ] **Step 2:** The checks fail. **Step 3:** Implement.
- [ ] **Step 4:** `python tools/check_screens.py` passes; the resolutions run in parallel, all within a minute. Look at the pictures.
- [ ] **Step 5:** Commit `Choosing a place, search, bookmarks and settings`.

### Task 8: The package for the reader

**Files:** Create `src/core/desktop.{h,cpp}`, `tests/test_desktop.cpp`, `tools/package.py`, `tools/icon.py`, `assets/{biblia.app,biblia.sh,icon.bmp,icon_f.bmp}`, `README.md`, `.github/workflows/build.yml`

**Interfaces:** Consumes everything. Produces `dist/applications/biblia.app`, `dist/applications/biblia/{biblia,biblia-allwinner,biblia-rk3566,bible.dat,icon.bmp,icon_f.bmp,LICENSE,TEXT-LICENSE,cJSON-LICENSE}` and `dist/biblia-pocketbook.zip`.

The entry in the menu goes to the group General; the original file is saved as `view.json.biblia.bak`. The list of functions in the stub of `package.py` must have the keyboard added.

- [ ] **Step 1: Failing test:** `addMenuEntry` adds the item to General once, a second call returns `false`, a damaged input returns `false`.
- [ ] **Step 2:** Implement and take the packaging from Checkers; the check for extensions of books stays and its failure stops the packaging.
- [ ] **Step 3:** `inkview.h` and `hwconfig.h` from the official PocketBook SDK to `build/sdk` (the procedure is in `build.yml` of Checkers); `python tools/package.py 0.1.0` prints both programs and the size of the zip.
- [ ] **Step 4:** Commit `Package for the reader`.
- [ ] **Step 5: On the PB634 with the client:** installation, reading, `Jn 3,16`, search, a bookmark, dark mode, keys, the return to the place after turning off, no new book in the library. Write the time of the first search and of turning a page to the log; if the first search takes over 3 s, prepare the folded text in advance during the conversion.
