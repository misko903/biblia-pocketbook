<img src="docs/icon.png" width="100" align="right" alt="">

# Biblia pre PocketBook

Celá Biblia v slovenčine a v ďalších šiestich jazykoch pre čítačky PocketBook. Na čítanie netreba internet. Neoficiálna aplikácia, s firmou PocketBook nesúvisí.

![Domov s veršom dňa, čítanie, výber prekladu a porovnanie prekladov](docs/screens.png)

- 73 kníh Starého a Nového zákona vrátane deuterokánonických, slovenský katolícky preklad
- Ďalšie katolícke preklady, vyberajú sa v nastaveniach alebo ťuknutím na skratku prekladu pri čítaní: pozri [Preklady](#preklady)
- Domov s veršom dňa, pokračovaním v čítaní a poslednou záložkou; ukáže sa pri prvom otvorení v daný deň, inak sa aplikácia otvorí tam, kde ste skončili. Verš dňa sa dá skryť a potom sa Domov sám neotvára, ak nemáte zapnutý plán čítania
- Plán čítania: celá Biblia na 365 dní, Nový zákon na 90 alebo evanjeliá na 30; vynechaný deň plán len posunie a ostatné čítanie má vlastné miesto
- Výber miesta tromi ťuknutiami: kniha, kapitola, verš; pri čítaní ťuknite hore na názov kapitoly
- Hľadanie slov bez ohľadu na diakritiku; slová v úvodzovkách musia stáť vedľa seba; odkaz ako `Jn 3,16` otvorí verš
- Záložky a zvýraznené verše: pri čítaní podržte prst na verši
- Porovnanie verša vo všetkých prekladoch: to isté okno; ťuknutím na preklad v ňom čítate ďalej
- Osem veľkostí písma, tri riadkovania, tmavý režim spolu s čítačkou (firmvér 6.8 a novší)
- Systémová lišta čítačky nezaberá miesto: potiahnite prstom zhora nadol, ťuknite na čierne ouško so šípkou pri hornom okraji alebo na voľné miesto v hlavičke; aplikácia na to pri prvom spustení raz upozorní
- Listovanie ťuknutím, potiahnutím alebo tlačidlami
- Rozhranie: angličtina, čeština, francúzština, holandčina, chorvátčina, maďarčina, nemčina, poľština, portugalčina, rumunčina,
  slovenčina, slovinčina, španielčina, taliančina, ukrajinčina
- Aktualizácia priamo z čítačky, len keď o ňu požiadate; inak sa aplikácia na internet nepripája

**Stav:** skúšobná verzia. Vyskúšaná na PB634 (Verse Pro); na iných modeloch ju zatiaľ nikto neskúšal, ani verziu pre čip
RK3566 (InkPad One, Verta, PocketBook Q).

## Preklady

| Jazyk | Preklad | Práva |
|---|---|---|
| slovenčina | Slovenský katolícky preklad, SZ 1955, NZ 1986 | Spolok svätého Vojtecha, Trnava |
| latinčina | Vulgata Clementina | voľné dielo |
| angličtina | Douay-Rheims Bible, 1899 | voľné dielo |
| nemčina | Allioli-Bibel, 1839 | voľné dielo |
| francúzština | Bible néo-Crampon Libre, 2022 | Fraternité de Tibériade, CC BY-SA 4.0 |
| španielčina | Torres Amat, 1884 | voľné dielo |
| poľština | Biblia Jakuba Wujka, 1911 | voľné dielo |

Okrem francúzskeho sú to staré preklady so starším jazykom a pravopisom: novšie sú chránené a nesmú sa voľne šíriť. Voľný katolícky
preklad do češtiny, maďarčiny ani taliančiny sme nenašli.

Záložky a zvýraznené verše platia vo všetkých prekladoch. Po prepnutí ostanete na tom istom mieste, aj keď sa žalmy číslujú inak
(slovenský Ž 23 je v preklade z Vulgáty Ž 22). Hľadá sa vo vybranom preklade; slovenské skratky kníh platia v každom.

## Inštalácia

1. Rozbaľte `biblia-pocketbook.zip` a priečinok `applications` skopírujte do koreňa úložiska čítačky.
2. Čítačku odpojte, úplne vypnite a zapnite. Aplikácia je medzi vlastnými, bez ikony.
3. Raz ju otvorte: pridá sa s ikonou medzi Všeobecné. Čítačku ešte raz vypnite a zapnite.

Miesto čítania, záložky, nastavenia a záznam sú v `system/biblia`. Pôvodné menu čítačky ostáva v
`system/profiles/default/config/desktop/view.json.biblia.bak`. V úložisku nevznikajú žiadne súbory, ktoré by čítačka
pokladala za knihy.

## Vývoj

Treba Python s balíkmi z `tools/requirements.txt`; jediný prekladač je zig z nich.

- `python tools/make.py test`: testy textu, odkazov, hľadania, strán a uloženého stavu
- `python tools/check_screens.py`: obrazovky na piatich rozlíšeniach a v pätnástich jazykoch, aj náhodným ťukaním
- `python tools/sim.py <skript> <priečinok>`: obrázky obrazoviek
- `python tools/package.py <verzia>`: balík pre oba druhy procesorov; `inkview.h` a `hwconfig.h` z PocketBook SDK patria do
  `build/sdk`, pozri [build.yml](.github/workflows/build.yml)
- `python tools/text.py`: vyrobí `data/bible.dat` zo súborov zo [sk-spell](https://spell.linux.sk/biblia-sk/) a skontroluje ho
- `python tools/translations.py`: vyrobí ostatné preklady zo súborov z [eBible.org](https://ebible.org) a [CrossWire](https://crosswire.org)

## Licencia

Aplikácia GPL-3.0, cJSON a miniz v `third_party/` MIT. **Texty Biblie pod GPL nepatria:** práva k slovenskému má Spolok
svätého Vojtecha, Trnava, francúzsky je pod CC BY-SA 4.0, ostatné sú voľné diela, pozri [data/TEXT-LICENSE](data/TEXT-LICENSE).
