# Attack és Grunt — 0.1.2

Külön háromállású, automatizálható `attack` és `grunt` paraméter került a pluginba.
Értékek: 0 = Cut, 1 = Flat, 2 = Boost. Alapérték: Flat. A régi mentésekből hiányzó
paraméterek a meglévő migrációval Flat állást kapnak, így a korábbi hangzás és a
Character automatizálása megmarad. A Character továbbra is az eredeti torzítómag
folyamatos makrója; az új kapcsolók ettől függetlenül működnek.

## A mérések felhasználása

A csomag indexe szerinti 18–21 felvételeket a megjelölt 17-es referenciához
viszonyítottuk. A 17-es állás: Drive 12 óra, Blend maximum, EQ közép, Attack és
Grunt Flat. A plugin a kapcsolómérések alatt változatlan Character 0,4 állásban
volt, tehát a hardverfelvételek egymáshoz viszonyított hatását becsüljük.

| Mérés | Fizikai jel | Pluginállás | Polc | Frekvencia | Polcerősítés | Teljes sávú relatív erősítés |
| --- | --- | --- | --- | ---: | ---: | ---: |
| 18 | Attack ↘ | Attack Cut | magas | 1885 Hz | −1,081 dB | −1,522 dB |
| 19 | Attack ↗ | Attack Boost | magas | 1298 Hz | +8,146 dB | +4,266 dB |
| 20 | Grunt ↘ | Grunt Boost | mély | 518 Hz | +9,537 dB | +0,500 dB |
| 21 | Grunt ↗ | Grunt Cut | mély | 2346 Hz | −9,854 dB | −1,420 dB |

A polcok elsőrendűek. A frekvencia a pólus és a zérus geometriai közepe;
a válasz itt éri el a polcerősítés felét dB-ben. Az általános relatív erősítés
is a kapcsoló mért hatásának része. A különböző felvételi sorozatok közötti
szintdrift azonban ebben is benne lehet.

Az elemzés H1 kereszt-spektrális becslést használ (4096 pontos Hann/Welch),
csak a mindkét felvételben 0,9 feletti koherenciájú pontokkal. A 80–6000 Hz
közötti érvényes pontokból 90–5800 Hz logaritmikus rács és robusztus illesztés
készül. Az 50 Hz-es zavar és a magas tartomány zajdominált pontjai kimaradnak.
Az illesztési RMS hiba rendre 0,172 / 0,588 / 0,272 / 0,748 dB.
Ezek illesztési hibák, nem független felvételeken mért pluginpontossági értékek.

A **21-es Grunt Cut közelítés ideiglenes**: az eredeti időillesztés megbízhatatlan,
a korreláció 0,464. A használható koherens spektrális pontok egy relatív
amplitúdóközelítést megengednek, de nem igazolják a fázis/időmenetet, és nem
helyettesítik az újramérést. A 200 Hz alatti válasz különösen bizonytalan.
A többi felvételnél is fennáll a sorozatok közötti drift lehetősége.

## Jelút és korlátok

A kapcsolók szűrése **a torzítómag és a wet-szintillesztő után, a Blend előtt**
fut, a négyszeres mintavételi frekvencián. Így csak a torzított jelet érinti,
és a wet-szintillesztő nem semlegesíti a mért kapcsolóhatást. Ez a pedál mért
kimeneti hangszínváltozásának modellje; nem az analóg, torzítás előtti
Attack/Grunt áramkör rekonstrukciója. Nagyobb bemeneti szinteken a pedál
felharmonikus és dinamikai viselkedése eltérhet ettől.

Flat/Flat állásban a szűrők pontos bypass együtthatókat és egységerősítést
használnak. A paraméterváltás 30 ms alatt simul át, az együtthatók frissítése
nem allokál. A két kapcsoló együtt egymás után kapcsolt szűrőként működik;
együttes nem-Flat hardvermérés nem áll rendelkezésre, ezért ez extrapoláció.
Torzítás kikapcsolva, Blend = 0 vagy teljes bypass esetén nincs hatásuk.

## Tesztterv és reprodukálás

Az implementáció ellenőrzési feltételei: külön vezérlés, mind a kilenc kombináció
véges kimenete, semleges állásban a korábbi minták pontos megőrzése, régi/új
állapotbetöltés, UI/host kötés, blokkmérettől független feldolgozás és a dry/bypass
út függetlensége. A mért relatív válasz 200/500/1000/3000/5000 Hz-es pontjai
1,2 dB tűréssel ellenőrzöttek; ez a bizonytalanabb Grunt Cut közelítést is lefedi.

A tesztek 44,1/48/96 kHz host mintavételnél ellenőrzik a válaszokat és a tényleges
szinuszos feldolgozást. A korábbi EQ-, CMOS-, állapot-, bypass- és UI-tesztek
megmaradtak. A felület normál és minimális méretben is ellenőrizendő.

```sh
python Tools/Analysis/fit_pedal_switches.py > /tmp/pedal-switch-fit.json
./build.sh Release --with-tests --install-au
```

Python függőségek: numpy és scipy. Az összes fizikai/pluginállás, a felvételek
minőségi adatai és az illesztés a
[JSON eredményben](analysis/pedal-switch-fit-2026-11-03.json) található.
A forrásmérések változatlanok.

## Ellenőrzési eredmény

A 0.1.2 Release VST3/AU/Standalone build sikeres. A teljes CTest sor sikeres
(1/1, 0 hiba), beleértve az új mérési, mintafeldolgozási, kompatibilitási és
jelút-teszteket. A normál 936×768 és minimum 624×512 méretű felület képei
ellenőrizve: az Attack/Grunt feliratok, kapcsolók és állásjelzések elférnek.
A telepített AU Info.plist verziója 0.1.2, Apple AU-validálása sikeres.
A korábbi AU a buildscript által létrehozott biztonsági másolatban megmaradt.
DAW-hallgatási teszt és új fizikai pedálmérés nem történt.

## 0.1.3 frissítés

Az Imperium DI/DG felvétel alapján a kapcsolószűrők a torzítómag bemenetére
kerültek, az automatikus wet-szintillesztő helyét pedig fix visszaerősítés vette át.
A kisjelű szűrőgörbék változatlanok, nagyobb jelnél a kapcsolók a telítést is
befolyásolják. A fenti jelútleírás és teljes régi hangzás megőrzése a 0.1.2-re
vonatkozik; az új működést az [Imperium kalibráció](IMPERIUM-CALIBRATION.md) írja le.
