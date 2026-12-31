<img src="docs/icon.png" width="100" align="right" alt="">

# Biblia pre PocketBook

Celá Biblia v slovenčine pre čítačky PocketBook, bez internetu. Neoficiálna aplikácia, s firmou PocketBook nesúvisí.

![Knihy, čítanie so zvýrazneným veršom, hľadanie a nastavenia](docs/screens.png)

- 73 kníh Starého a Nového zákona vrátane deuterokánonických, slovenský katolícky preklad
- Výber miesta tromi ťuknutiami: kniha, kapitola, verš; aplikácia sa otvorí tam, kde ste skončili
- Hľadanie slov bez ohľadu na diakritiku; slová v úvodzovkách musia stáť vedľa seba; odkaz ako `Jn 3,16` otvorí verš
- Záložky a zvýraznené verše: pri čítaní podržte prst na verši
- Osem veľkostí písma, tri riadkovania, tmavý režim spolu s čítačkou (firmvér 6.8 a novší)
- Listovanie ťuknutím, potiahnutím alebo tlačidlami
- Rozhranie: angličtina, čeština, francúzština, nemčina, poľština, slovenčina, španielčina, taliančina

**Stav:** skúšobná verzia. Vyskúšaná na PB634 (Verse Pro); na iných modeloch ju zatiaľ nikto neskúšal, ani verziu pre čip
RK3566 (InkPad One, Verta, PocketBook Q).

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
- `python tools/check_screens.py`: obrazovky na piatich rozlíšeniach a v ôsmich jazykoch, aj náhodným ťukaním
- `python tools/sim.py <skript> <priečinok>`: obrázky obrazoviek
- `python tools/package.py <verzia>`: balík pre oba druhy procesorov; `inkview.h` a `hwconfig.h` z PocketBook SDK patria do
  `build/sdk`, pozri [build.yml](.github/workflows/build.yml)
- `python tools/text.py`: vyrobí `data/bible.dat` zo súborov zo [sk-spell](https://spell.linux.sk/biblia-sk/) a skontroluje ho

## Licencia

Aplikácia GPL-3.0, cJSON v `third_party/` MIT. **Text Biblie pod GPL nepatrí:** vlastníkom práv je Spolok svätého Vojtecha,
Trnava, pozri [data/TEXT-LICENSE](data/TEXT-LICENSE).
