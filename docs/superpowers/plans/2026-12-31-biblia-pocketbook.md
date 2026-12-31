# Biblia pre PocketBook: plán implementácie

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Offline aplikácia pre PocketBook s celou slovenskou Bibliou: výber miesta, čítanie, hľadanie, záložky a zvýraznenie.

**Architecture:** Python prevedie overený text do jedného súboru. `src/core` (bez InkView, testované na PC) číta text, rozoberá odkazy, hľadá, láme strany a ukladá stav. `src/ui` kreslí cez `platform.h`, ktorý má podobu pre čítačku a pre simulátor.

**Tech Stack:** C++17, zig z balíka `ziglang`, Python 3.12, InkView (SDK_6.3.0, vetva 6.5), cJSON.

**Spec:** `docs/superpowers/specs/2026-12-31-biblia-pocketbook-design.md`

**Vzor:** [checkers-pocketbook](https://github.com/misko903/checkers-pocketbook) (ďalej „Dáma“, GPL-3.0). Tento repozitár sa iba číta.

## Global Constraints

- V balíku je iba slovenský text. Znenie veršov sa nikdy nemení ani nedopĺňa.
- Text: presne 73 kníh, 1334 kapitol, 35 751 veršov.
- Aplikácia sa nikdy nepripája na internet.
- V `applications/` nesmie byť súbor s príponou knihy (`txt html rtf pdf epub fb2 doc md zip tar cbr cbz`). Stav, nastavenia a záznam sú v `system/biblia/` (`.cfg`, `.log`).
- Každý zápis je celý alebo žiadny (`writeFile` z Dámy).
- Rozhranie: en, sk, cs, de, pl, fr, es, it. Názvy a skratky kníh sú vždy slovenské.
- Menný priestor `biblia`, program `biblia-allwinner` a `biblia-rk3566`, makro `BIBLIA_VERSION`, názov v menu „Biblia“.
- Nič sa neposiela na GitHub ani do marketu bez pokynu.

## Review Focus

- Poškodený alebo chýbajúci `state.cfg` (vybitá batéria): aplikácia sa otvorí s predvolenými hodnotami. Test v úlohe 5.
- Zmena veľkosti písma uprostred kapitoly: čitateľ ostane pri tom istom verši. Test v úlohe 4.
- Odkaz mimo rozsahu („Jn 99“, „Jn 3,999“): hlásenie, nie pád ani iné miesto. Test v úlohe 2.
- Hľadanie častého slova („a“): výsledky sú obmedzené a obrazovka to povie. Test v úlohe 3.
- Pustenie prsta po podržaní verša: nesmie zároveň otočiť stranu. Test v úlohe 7.

## Súbory

| Súbor | Zodpovednosť |
|---|---|
| `tools/text.py` | prevod a kontrola textu |
| `data/bible.dat`, `data/TEXT-LICENSE` | text pre aplikáciu, vlastník práv a povolenie |
| `src/core/bible.*` | načítanie textu, knihy, kapitoly, verše |
| `src/core/reference.*` | rozbor odkazu |
| `src/core/search.*` | hľadanie bez diakritiky |
| `src/core/layout.*` | zalomenie kapitoly na strany |
| `src/core/state.*` | miesto, nastavenia, záložky, zvýraznenia |
| `src/core/i18n.*`, `desktop.*`, `src/ui/files.*`, `platform*` | prevzaté z Dámy a upravené |
| `src/ui/app.*`, `reader.cpp`, `picker.cpp`, `lists.cpp` | riadenie; čítanie; výber miesta; hľadanie, záložky, nastavenia |
| `tools/make.py`, `sim.py`, `package.py`, `check_screens.py`, `icon.py` | prevzaté z Dámy a upravené |

---

### Task 1: Text a jeho načítanie

**Files:** Create `tools/text.py`, `tools/make.py`, `tools/requirements.txt`, `data/bible.dat`, `data/TEXT-LICENSE`, `src/core/bible.{h,cpp}`, `tests/test.h`, `tests/test_main.cpp`, `tests/test_bible.cpp`, `.gitignore`, `LICENSE`

**Interfaces (Produces):**

```cpp
namespace biblia {
struct Place { int book = 0, chapter = 0, verse = 0; };   // všetko od 0
bool operator==(const Place&, const Place&); bool operator<(const Place&, const Place&);
struct Book { std::string name, abbr; std::vector<std::vector<std::string_view>> chapters; };
class Bible {
public:
    bool load(std::string data);            // false pri zlom formáte, objekt potom ostane prázdny
    const std::vector<Book>& books() const;
    std::string_view verse(const Place&) const;   // "" mimo rozsahu
    bool valid(const Place&) const;
    static constexpr int NEW_TESTAMENT = 46;      // index Matúša
};
std::string label(const Bible&, const Place&, bool withVerse);   // "Jn 3,16", "Jn 3"
}
```

Formát `bible.dat`: UTF-8, riadky končia `\n`. `#názov|skratka` začína knihu, `=` kapitolu, každý iný riadok je verš. `Bible` drží celý text v pamäti a verše sú pohľady doň; preto sa nedá kopírovať.

Skratky v poradí kníh: `Gn Ex Lv Nm Dt Joz Sdc Rút 1Sam 2Sam 1Kr 2Kr 1Krn 2Krn Ezd Neh Tob Jdt Est Jób Ž Prís Kaz Pies Múd Sir Iz Jer Nár Bar Ez Dan Oz Joel Am Abd Jon Mich Nah Hab Sof Ag Zach Mal 1Mach 2Mach Mt Mk Lk Jn Sk Rim 1Kor 2Kor Gal Ef Flp Kol 1Sol 2Sol 1Tim 2Tim Tít Flm Hebr Jak 1Pt 2Pt 1Jn 2Jn 3Jn Júd Zjv`

Zdroj Go Bible (big-endian). `Bible Data/Index`: u8 počet kníh; kniha = názov a skrátený názov (u16 dĺžka v bajtoch + UTF-8), u16 prvá kapitola, u16 počet kapitol, kapitola = u8 číslo súboru, u32 dĺžka **v znakoch**, u8 počet veršov. `Bible Data/<skrátený>/Index`: u16 dĺžka každého verša v znakoch. `<skrátený>/<skrátený> N`: u32 dĺžka, potom UTF-8.

- [ ] **Step 1:** `git init -b main`; `.gitignore` obsahuje `build/`, `dist/`, `data/source/`. `make.py`, `requirements.txt`, `tests/test.h`, `tests/test_main.cpp` a `LICENSE` prevziať z Dámy.
- [ ] **Step 2:** `python tools/text.py` overí SHA-256 `data/source/Biblia.jar` podľa návrhu a číta ho cez `zipfile` bez rozbalenia. Skončí chybou, ak nesedí počet 73/1334/35751, ak je verš prázdny, ak obsahuje `<`, `>` alebo nový riadok, alebo ak začína `#` či `=`. Názvy opraví na „1. Solúnčanom“; ostatné ponechá. Biele znaky na okrajoch verša oreže. Potom porovná slová každej knihy s modulom `SvkPS`; zhodovať sa musia všetky. Vypíše `73 books, 1334 chapters, 35751 verses, 73 books equal to SvkPS`.
- [ ] **Step 3:** `data/TEXT-LICENSE`: preklad, vlastník práv Spolok svätého Vojtecha, Trnava; elektronická verzia Peter Michalík, Zdenko Podobný, Viliam Púčik; doslovné `DistributionNotes` z modulu; veta, že sa naň nevzťahuje GPL.
- [ ] **Step 4: Failing tests** v `tests/test_bible.cpp` nad skutočným `data/bible.dat`:

```cpp
CHECK(b.books().size() == 73);
CHECK(b.books()[Bible::NEW_TESTAMENT].name == "Matúš");
CHECK(b.verse({0, 0, 0}) == "Na počiatku stvoril Boh nebo a zem.");
CHECK(b.verse({49, 2, 15}).substr(0, 23) == "Veď Boh tak miloval svet"sv.substr(0, 23));   // bajty, nie znaky
CHECK(b.books()[28].chapters.size() == 5 && b.books()[28].chapters[2].size() == 66);   // Náreky
CHECK(b.verse({49, 98, 0}).empty() && !b.valid({49, 2, 999}) && !b.valid({-1, 0, 0}));
CHECK(label(b, {49, 2, 15}, true) == "Jn 3,16");
Bible bad; CHECK(!bad.load("Verš bez knihy\n") && bad.books().empty()); CHECK(!bad.load(""));
```

- [ ] **Step 5:** `python tools/make.py test` zlyhá na chýbajúcom `bible.h`.
- [ ] **Step 6:** Implementovať `bible.{h,cpp}`.
- [ ] **Step 7:** `python tools/make.py test` vypíše `ALL TESTS PASSED`.
- [ ] **Step 8:** Commit `Text of the Bible and its loading`.

### Task 2: Odkazy

**Files:** Create `src/core/reference.{h,cpp}`, `src/core/fold.{h,cpp}`, `tests/test_reference.cpp`

**Interfaces:** Consumes `Bible`, `Place`. Produces:

```cpp
std::string fold(std::string_view utf8);   // malé písmená bez diakritiky; ostatné znaky ostanú
enum class RefResult { NotReference, OutOfRange, Ok };
RefResult parseReference(const Bible&, const std::string& text, Place& out);
```

Kniha sa pozná podľa skratky alebo podľa začiatku názvu dlhého aspoň 3 písmená, ak je jednoznačný; presná skratka má prednosť. Medzery a bodky v knihe sa ignorujú. Bez kapitoly je to kapitola 1, bez verša verš 1. Oddeľovač verša je `,` alebo `:`. Pri rozsahu `16-18` platí začiatok. Samotné slovo bez čísla je odkaz iba pri presnej skratke alebo celom názve.

- [ ] **Step 1: Failing tests:**

```cpp
CHECK(fold("Žalmy ĽŔÔ") == "zalmy lro");
ok("Jn 3,16", {49,2,15}); ok("jn3:16", {49,2,15}); ok("Ján 3", {49,2,0}); ok("1 Kor 13,4-7", {52,12,3});
ok("1. Korinťanom 13", {52,12,0}); ok("z 23", {20,22,0}); ok("Zjv", {72,0,0}); ok("Jób 3", {19,2,0});
CHECK(parse("Jn 99") == RefResult::OutOfRange); CHECK(parse("Jn 3,999") == RefResult::OutOfRange);
CHECK(parse("Jn 0") == RefResult::OutOfRange); CHECK(parse("Jn 99999999999") == RefResult::OutOfRange);
CHECK(parse("láska") == RefResult::NotReference); CHECK(parse("") == RefResult::NotReference);
```

- [ ] **Step 2:** Spustiť testy, zlyhajú. **Step 3:** Implementovať. **Step 4:** `ALL TESTS PASSED`. **Step 5:** Commit `References like Jn 3,16`.

### Task 3: Hľadanie

**Files:** Create `src/core/search.{h,cpp}`, `tests/test_search.cpp`

**Interfaces:** Consumes `Bible`, `fold`. Produces:

```cpp
struct Scope { int from = 0, to = 73; };                    // knihy [from, to)
struct Found { std::vector<Place> places; bool more = false; };
class Search {
public:
    explicit Search(const Bible&);                          // prevedený text si pripraví pri prvom hľadaní
    Found find(const std::string& query, Scope, size_t limit = 500);
};
```

Verš vyhovuje, ak obsahuje každé slovo dopytu ako začiatok niektorého slova. Text v úvodzovkách `"…"` sa hľadá ako súvislé spojenie. Dopyt bez písmen a číslic nič nenájde.

- [ ] **Step 1: Failing tests:** `"na pociatku stvoril"` má prvý výsledok `{0,0,0}`; `"NA POČIATKU"` a `"na pociatku"` dajú rovnaké miesta; `"\"boh tak miloval\""` obsahuje `{49,2,15}`; rozsah `{46,73}` nevráti knihu pod 46; `find("a", {}, 500)` má 500 miest a `more == true`; `find("  ,", {})` a `find("xqzw", {})` sú prázdne; výsledky sú v poradí Biblie.
- [ ] **Step 2:** Testy zlyhajú. **Step 3:** Implementovať. **Step 4:** `ALL TESTS PASSED`, celé hľadanie na PC pod 100 ms (vypísať čas). **Step 5:** Commit `Search without accents`.

### Task 4: Zalomenie strán

**Files:** Create `src/core/layout.{h,cpp}`, `tests/test_layout.cpp`

**Interfaces:** Consumes `Bible`. Produces:

```cpp
struct Piece { int x, y, w; std::string text; int verse; bool number; };   // y je stred riadka
struct Page { std::vector<Piece> pieces; int firstVerse, lastVerse; };
struct LayoutSpec { int width, height, lineHeight, space, title; };        // title: miesto nad 1. stranou
using Measure = std::function<int(const std::string& word, bool number)>;
std::vector<Page> layoutChapter(const std::vector<std::string_view>& verses, const LayoutSpec&, const Measure&);
int pageOfVerse(const std::vector<Page>&, int verse);                      // strana, kde verš začína
```

Verše idú za sebou v jednom odseku, žalmy a iná poézia tiež, lebo zdroj členenie nemá. Číslo verša sa neoddelí od prvého slova. Slovo širšie než riadok sa rozdelí po znakoch UTF-8.

- [ ] **Step 1: Failing tests** s `Measure` = 10 × počet znakov: všetky slová kapitoly Jn 3 sú na stranách práve raz a v poradí; žiadny kúsok nepresahuje `width` ani `height`; číslo a prvé slovo majú rovnaké `y`; slovo so 100 znakmi pri šírke 300 sa rozdelí a nič sa nestratí; Ž 119 (176 veršov) má viac strán a `pageOfVerse` je neklesajúce; pre každý verš po zalomení s dvojnásobným `lineHeight` leží verš na strane `pageOfVerse`; prázdna kapitola dá jednu prázdnu stranu.
- [ ] **Step 2:** Testy zlyhajú. **Step 3:** Implementovať. **Step 4:** `ALL TESTS PASSED`. **Step 5:** Commit `Pages of a chapter`.

### Task 5: Uložený stav

**Files:** Create `src/core/state.{h,cpp}`, `tests/test_state.cpp`; z Dámy `third_party/cjson/`, `src/ui/files.{h,cpp}` (priečinok záznamu `system/biblia`)

**Interfaces:** Consumes `Bible`, `Place`. Produces:

```cpp
struct State {
    Place place; bool opened = false;          // opened: už sa niečo čítalo
    int fontSize = 3, spacing = 1;             // 0..7, 0..2
    std::vector<Place> bookmarks;              // najnovšia prvá
    std::set<Place> highlights;
    std::vector<std::string> searches;         // najviac 10, najnovšie prvé
    void toggleBookmark(Place); void toggleHighlight(Place); void remember(const std::string& query);
};
std::string saveState(const State&, const Bible&);                  // JSON, "version": 1
State loadState(const std::string& json, const Bible&);             // neplatné časti vynechá
```

Miesta sa ukladajú ako `"Jn 3,16"`, aby prežili prípadnú zmenu textu.

- [ ] **Step 1: Failing tests:** uloženie a načítanie vráti rovnaký stav; `""`, `"{"`, `"[]"` a odrezaná polovica platného súboru dajú predvolený stav; `"Jn 99,1"` medzi záložkami sa vynechá a ostatné ostanú; `fontSize` 99 sa obmedzí na 7; dvojité `toggleBookmark` záložku odstráni; opakované hľadanie sa presunie dopredu bez kópie.
- [ ] **Step 2:** Testy zlyhajú. **Step 3:** Implementovať. **Step 4:** `ALL TESTS PASSED`. **Step 5:** Commit `Stored place, bookmarks and settings`.

### Task 6: Platforma, čítanie a simulátor

**Files:** Create `src/ui/platform.h`, `platform_inkview.cpp`, `platform_sim.cpp`, `app.{h,cpp}`, `reader.cpp`, `src/core/i18n.{h,cpp}`, `src/core/lang/*.inc`, `tools/sim.py`, `tests/test_texts.cpp`

**Interfaces:** Consumes úlohy 1 až 5. Produces k `platform.h` z Dámy navyše:

```cpp
void keyboard(const std::string& title, const std::string& start);   // výsledok príde do App::typed
std::string dataFile();                                              // cesta k bible.dat
```

a trieda `App` s verejnými `start show redraw tap(x,y) hold(x,y) typed(string) back menu home previous next exit`. Obrazovky: `enum class Screen { Books, Chapters, Verses, Reading, Search, Bookmarks, Settings, About }`.

Čítanie: hlavička s názvom knihy a kapitolou, dole `Knihy | Hľadať | Záložky` a strana v kapitole. Ťuknutie v ľavej tretine listuje späť, inde dopredu; na konci kapitoly sa ide na ďalšiu, pred prvou na poslednú stranu predošlej. Úplné prekreslenie každých 6 strán, inak čiastočné. Stav sa ukladá pri každom otočení. Ak sa text nedá načítať, obrazovka povie, že treba aplikáciu znova nainštalovať.

- [ ] **Step 1:** Prevziať z Dámy platformu, `i18n` a simulátor; simulátor vie navyše príkazy `hold x y` a `type text`.
- [ ] **Step 2: Failing test** `tests/test_texts.cpp`: každý z 8 jazykov má rovnaký počet textov ako angličtina a žiadny prázdny.
- [ ] **Step 3:** Implementovať čítanie a texty.
- [ ] **Step 4:** Testy prejdú; `python tools/sim.py` nad skriptom, ktorý otvorí Gn 1, prejde do Gn 2 a späť, vytvorí obrázky; pozrieť ich.
- [ ] **Step 5:** Commit `Reading`.

### Task 7: Výber miesta, hľadanie, záložky, nastavenia

**Files:** Create `src/ui/picker.cpp`, `src/ui/lists.cpp`, `tools/check_screens.py`; Modify `src/ui/app.{h,cpp}`

**Interfaces:** Consumes `App`, `parseReference`, `Search`, `State`.

Výber: mriežka skratiek kníh, oddelený Starý a Nový zákon; mriežka kapitol; mriežka veršov s voľbou „Celá kapitola“. Žalmy (150) sa musia zmestiť alebo stránkovať. Kniha s jednou kapitolou ide rovno na verše. Hľadať: klávesnica; odkaz otvorí verš, `OutOfRange` ukáže hlásenie, inak zoznam výsledkov s ukážkou verša, rozsahom (všetko, SZ, NZ, táto kniha) a pri `more` textom „prvých 500“. Podržanie verša: okno Záložka / Zvýrazniť / Zavrieť. Zvýraznený verš má sivé pozadie čitateľné aj v tmavom režime. Nastavenia: písmo A−/A+, riadkovanie.

- [ ] **Step 1: Failing checks** v `tools/check_screens.py` (simulátor): Knihy → Jn → 3 → 16 otvorí stranu s veršom 16; `type "Jn 3,16"` skončí tam isto; `type "Jn 99"` ostane na hľadaní s hlásením; `hold` a následné pustenie prsta nezmení stranu a otvorí okno; zmena písma ponechá verš; záložka prežije nové spustenie; 300 náhodných ťuknutí na 758×1024, 1072×1448, 1264×1680 a 1404×1872 v každom jazyku nespadne a žiadny text nepresahuje svoje políčko.
- [ ] **Step 2:** Kontroly zlyhajú. **Step 3:** Implementovať.
- [ ] **Step 4:** `python tools/check_screens.py` prejde; rozlíšenia bežia súbežne, celé do minúty. Obrázky pozrieť.
- [ ] **Step 5:** Commit `Choosing a place, search, bookmarks and settings`.

### Task 8: Balík pre čítačku

**Files:** Create `src/core/desktop.{h,cpp}`, `tests/test_desktop.cpp`, `tools/package.py`, `tools/icon.py`, `assets/{biblia.app,biblia.sh,icon.bmp,icon_f.bmp}`, `README.md`, `.github/workflows/build.yml`

**Interfaces:** Consumes všetko. Produces `dist/applications/biblia.app`, `dist/applications/biblia/{biblia,biblia-allwinner,biblia-rk3566,bible.dat,icon.bmp,icon_f.bmp,LICENSE,TEXT-LICENSE,cJSON-LICENSE}` a `dist/biblia-pocketbook.zip`.

Zápis do menu je do skupiny Všeobecné; pôvodný súbor sa uloží ako `view.json.biblia.bak`. Zoznam funkcií v stube `package.py` musí doplniť klávesnicu.

- [ ] **Step 1: Failing test:** `addMenuEntry` pridá položku do Všeobecných raz, druhé volanie vráti `false`, poškodený vstup vráti `false`.
- [ ] **Step 2:** Implementovať a prevziať balenie z Dámy; kontrola prípon kníh ostáva a zlyhanie zastaví balenie.
- [ ] **Step 3:** `inkview.h` a `hwconfig.h` z oficiálneho PocketBook SDK do `build/sdk` (postup je v `build.yml` Dámy); `python tools/package.py 0.1.0` vypíše oba programy a veľkosť zipu.
- [ ] **Step 4:** Commit `Package for the reader`.
- [ ] **Step 5: Na PB634 so zadávateľom:** inštalácia, čítanie, `Jn 3,16`, hľadanie, záložka, tmavý režim, tlačidlá, návrat na miesto po vypnutí, žiadna nová kniha v knižnici. Čas prvého hľadania a otočenia strany zapísať do záznamu; ak prvé hľadanie trvá nad 3 s, pripraviť prevedený text vopred pri prevode.
