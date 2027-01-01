# Biblia pre PocketBook: návrh

Stav: schválené 31. 12. 2026; časť Text potom upresnená podľa overeného zdroja. Položky označené „(môj návrh)“ si zadávateľ výslovne nevyžiadal.

## Zámer

Samostatná aplikácia pre čítačky PocketBook s celou Bibliou **v slovenčine**, ktorá funguje offline. Oproti EPUB-u má byť
rýchlejšia v tom, čo človek s Bibliou robí najčastejšie: otvoriť konkrétne miesto, čítať ďalej a nájsť verš.

## Rozhodnuté so zadávateľom

- Starý aj Nový zákon po slovensky. Český text sa do balíka nedáva.
- Text je katolícky preklad Spolku svätého Vojtecha (SSV).

## Čo aplikácia robí (môj návrh)

- **Otvorenie:** pokračuje na mieste, kde čitateľ skončil. Prvý raz ukáže zoznam kníh.
- **Výber miesta:** kniha → kapitola → verš, tri ťuknutia. Knihy sú v poradí katolíckeho vydania, Starý a Nový zákon oddelene.
- **Čítanie:** súvislý text s malými číslami veršov. Listuje sa ťuknutím na okraj alebo tlačidlami, na konci kapitoly
  sa pokračuje ďalšou. Veľkosť písma a riadkovanie sa dajú nastaviť.
- **Hľadanie:** slová bez ohľadu na diakritiku a veľké písmená, v celej Biblii, v jednom zákone alebo v knihe.
  Odkaz ako „Jn 3,16“ otvorí priamo verš.
- **Podržanie prsta na verši:** záložka alebo zvýraznenie. Zoznam oboch je v menu.
- **Tmavý režim** spolu s čítačkou (firmvér 6.8 a novší).
- **Rozhranie** v ôsmich jazykoch ako ostatné aplikácie. Názvy a skratky kníh ostávajú slovenské, lebo patria k prekladu.
- **O aplikácii:** názov prekladu, SSV ako vlastník práv, autori elektronickej verzie, znenie povolenia.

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
|  Knihy     Hľadať     Záložky  |
+--------------------------------+
```

## Mimo prvej verzie

Porovnanie prekladov, vlastné poznámky, krížové odkazy, plán čítania, zvuk, sťahovanie z internetu.

Zmena 1. 1. 2027 (verzia 0.3.0): na želanie pribudli ďalšie katolícke preklady s voľbou v nastaveniach, sedem jazykov rozhrania,
aktualizácia z GitHubu, porovnanie verša v prekladoch spodná lišta na všetkých obrazovkách
a domov s veršom dňa a plánom čítania (dni delí `tools/plans.py`). Preklady, ich práva a prevod číslovania žalmov opisujú `README.md`, `data/TEXT-LICENSE` a
`placeIn` v `src/core/bible.h`.

## Text

Zdrojom je `Biblia.jar` (Go Bible, „Katolícky preklad, ver.5“) zo [sk-spell](https://spell.linux.sk/biblia-sk/), SHA-256
`8a88c771c98ea1936104d3ebf06049b2203ba2e924c7064361179af2e15c2684`: 73 kníh, 1334 kapitol, 35 751 veršov, žiadny prázdny,
bez značiek, 4,1 MB textu.

Na kontrolu slúži modul `SvkPS-20170319.zip` od tých istých autorov, SHA-256
`f2fdf392c70f3d6a19efd5f3013a13fa3cc625c3a4feb318d4524f878be227fa`. Všetkých 73 kníh má v oboch
rovnaké slová v rovnakom poradí. Modul má len niektoré verše zlúčené a Náreky 1 až 4 uložené mimo veršov; v `Biblia.jar`
sú oddelené správne. Dopĺňať preto netreba nič.

Prevodný nástroj v Pythone vyrobí jeden súbor pre aplikáciu a **zostavenie zlyhá**, ak nesedí počet kníh, kapitol
alebo veršov, ak je verš prázdny alebo obsahuje značku. Text veršov sa nemení. Opravia sa len názvy kníh („Sonúnčanom“).

## Práva

Modul uvádza povolenie SSV používať text v prehliadacích programoch, na webe a v mobilných zariadeniach a zverejňovať
inštalačné súbory. Podľa sk-spell bolo dané Petrovi Michalíkovi. Zadávateľ rozhodol, že text použijeme. Text má v module
označenie „Copyrighted“, preto sa naň nevzťahuje GPL aplikácie: v repozitári má vlastný súbor s vlastníkom práv
a znením povolenia.

## Zvažované prístupy

1. **Text priamo v balíku (navrhnuté):** funguje hneď a bez internetu, balík má niekoľko MB.
2. **Stiahnutie textu pri prvom spustení:** menší balík, ale závislosť od cudzieho servera a Wi-Fi.
3. **EPUB:** najmenej práce, ale bez rýchleho výberu verša, vlastného hľadania a zvýrazňovania podľa veršov.

## Stavba

Základom je [checkers-pocketbook](https://github.com/misko903/checkers-pocketbook): C++17, zostavenie cez zig priamo na
Windows, simulátor, balík pre oba druhy procesorov, zápis do menu čítačky, preklady.

- `src/core`: text a jeho súbor, rozbor odkazov, hľadanie, záložky, zalomenie strán. Bez InkView, celé testované na PC.
- `src/ui`: obrazovky cez `platform.h`. Oproti Dáme pribudne podržanie prsta a zadávanie textu klávesnicou čítačky.
- `tools`: prevod a kontrola textu, simulátor, balenie.
- Nastavenia, miesto čítania, záložky a záznam sú v `system/biblia/`. V `applications/` nesmie byť súbor s príponou knihy.
- Ukladá sa celý súbor alebo nič, aby vybitá batéria nezničila záložky.
- Listovanie používa čiastočné prekreslenie a po niekoľkých stranách úplné, aby nezostávali tiene.

## Kedy je hotovo

- Kontrola textu prejde bez chýb pre všetkých 73 kníh vrátane Nárekov.
- Testy prejdú a obrazovky v simulátore sedia pri rôznych rozlíšeniach a veľkostiach písma.
- Na PB634 funguje inštalácia, čítanie, hľadanie, záložky, tmavý režim a návrat na posledné miesto.
- Po reštarte čítačky nepribudla medzi knihami žiadna falošná.

GitHub a market sú samostatný krok, až na pokyn zadávateľa.
