# Pedálmérés alapján finomított EQ — 2026-11-03

A `B7K-Ultra-Egyesitett-Meres-2026-11-03/index.json` 21 felvételét vizsgáltuk.
Az eredeti csomag változatlan: mind a 268 SHA-256 ellenőrzőösszeg egyezik.
Az összes fizikai állás, dekódolt AU/pluginállapot, időbélyeg, bypass-ellenőrzés,
korreláció, klippelés és koherencia az
[elemzési eredményben](analysis/pedal-eq-fit-2026-11-03.json) található.

## Módszer és elfogadási feltételek

A megvalósítás előtti ellenőrzési terv: a megbízható tiszta felvételekből relatív
EQ-görbéket becsülni, a görbealak eltérését csökkenteni, megőrizni a semleges
állapotot és a dB-paraméterek jelentését, majd ellenőrizni a mintavételi
frekvenciákat, automatizálást, sztereó állapotot, bypass működést és mentéseket.

4096 pontos Hann/Welch kereszt-spektrumból H1 becslés (`Sxy/Sxx`) készült az
illesztett `reference.wav` és `stimulus.wav` alapján. A felvételek aránya
nagyrészt kiejti a közös analóg jelutat. Csak a mindkét felvételben 0,9 feletti
koherenciájú, 80–10000 Hz közötti pontokat használtuk, 90–9500 Hz logaritmikus
rácsra interpolálva. Az 50 Hz-es zavar nem vesz részt az illesztésben. A csomag
nyers kimeneti spektrumát nem tekintettük átviteli függvénynek.

Robusztus RBJ-illesztés: középfrekvencia/polcfelező frekvencia, harangszűrő Q,
emelés és külön konstans szinteltolás. Az utóbbi két változó csak az elemzésben
szerepel: a fizikai potméterállás és a teljes jelút szintje nem kalibrált.
A pluginba a kerekített frekvencia és Q került. A ±12 dB paramétertartomány,
a középállás egységerősítése, az automatizálási azonosítók és a kapcsolók
névleges feliratai megmaradtak. A Q változása is 30 ms alatt simul át.

## Beépített finomítás

| Mérés / tiszta referencia | Sáv / névleges kapcsoló | Illesztett Hz | Q | Régi / illesztett alakhiba (dB RMS) |
| --- | --- | ---: | ---: | ---: |
| 02 / 03 | Bass | 159 | 0,707 | 0,439 / 0,116 |
| 05 / 03 | Low Mid 250 | 376 | 0,436 | 0,941 / 0,087 |
| 04 / 03 | Low Mid 500 | 551 | 0,432 | 0,660 / 0,064 |
| 06 / 03 | Low Mid 1000 | 1106 | 0,460 | 0,639 / 0,089 |
| 09 / 07 | High Mid 750 | 705 | 0,492 | 0,438 / 0,085 |
| 08 / 07 | High Mid 1500 | 1506 | 0,428 | 0,669 / 0,083 |
| 10 / 07 | High Mid 3000 | 3111 | 0,441 | 0,586 / 0,154 |
| 12 / 11 | Treble | 566 | 0,707 | 1,678 / 0,236 |

A számok a vizsgált példány adott emelési állásának effektív görbéjét írják le.
A 250 Hz-es állás 376 Hz-es becslése különösen újramérendő; nem változott meg a
kapcsoló névleges jelentése. A pótló kapcsolóméréseknél a teljes harang
becsléséhez tiszta referenciát használtunk; az eredeti összehasonlító referenciák
(05/06 → 04, 09/10 → 08) megmaradtak az auditban. A sorozatok közötti drift
nincs kizárva, a becsült konstans eltérések kb. −0,04…+0,46 dB közöttiek.

Az alakhibák azonos illesztett amplitúdó és szinteltolás mellett, a fenti rácson
számolt **illesztési** hibák. Nem független tesztadatokon mért eredmények, nem a
korábbi `candidate.wav` teljes hibája, és nem a teljes plugin minőségi pontszáma.
A vágási állásokat és a végállásokat nem mérték; ott a szimmetrikus RBJ görbe
mérnöki extrapoláció. A korábbi presetek aktív EQ-val emiatt másképp szólnak.

## Miért maradt meg a torzítás és az abszolút hangerő?

A tiszta 01/03/07/11/13 pontok teljes szintkülönbsége 13,51–13,96 dB.
Ez tartalmazza a DAC/reamp/ADC láncot és a pedál Master 9 óra állását.
Egy általános −14 dB plugin-korrekció nem következik belőle.

A 14–17 pontokban a fizikai Drive változtatásakor a kimeneti szint erősen
változik. A plugin meglévő automatikus wet-szintillesztése eltérhet ettől,
de egyetlen halk zajpróba nem választja szét a gain-törvényt, az analóg
bemeneti szintet és a nemlineáris átvitelt. A 18–21 kapcsolómérések alatt a
plugin Character végig 0,4 maradt; ezek nem azonos állású plugin-összevetések.
A 21-es mérés eredeti illesztése ráadásul megbízhatatlan (korreláció 0,464).
Ezek alapján a CMOS/JFET modell, a Drive, a Character és a wet-szintillesztő
átírása most nem lenne kellően alátámasztott.

A következő torzítási illesztéshez több ismert bemeneti szint, Drive-állás,
külön Attack/Grunt állások és mindkét sorozatban friss tiszta/bypass referencia
szükséges. A mostani változtatás az adatokkal alátámasztható EQ-finomítás.

## Reprodukálás és ellenőrzés

Python környezetben `numpy` és `scipy` szükséges:

```sh
python Tools/Analysis/fit_pedal_eq.py > /tmp/pedal-eq-fit.json
./build.sh Release --with-tests
```

A tesztek 24 relatív hardveres ellenőrzőpontot vizsgálnak 0,45 dB tűréssel,
a tényleges C++ ToneStack válaszán. Megmaradtak az eredeti RBJ-szűrő definíciós
ellenőrzései; az EQ-közép/polc tesztjei az új frekvenciákra vonatkoznak.
44,1/48/96 kHz-en futnak az egységerősítés, ±12 dB, automatizálás és sztereó
függetlenség tesztjei, továbbá a teljes korábbi DSP/processor/UI regressziós sor.

Eredmény: Release VST3, AU és Standalone build sikeres; CTest 1/1 sikeres,
0 hiba. A helyi csomagok ad-hoc aláírásának ellenőrzése sikeres. Az elkészült
csomagok a `build/VST3`, `build/AU` és `build/Standalone` mappákban vannak.
Ez a futás nem telepítette a DAW által használt AU-t; új hallgatási vagy fizikai
mérés nem történt.

A 0.1.2-es kiegészítés külön Attack/Grunt kapcsolókat ad a wet jelúthoz,
a torzítómag átírása nélkül. A felhasználható relatív kapcsolóhatás és a
21-es felvétel korlátai a [kapcsolóelemzésben](PEDAL-SWITCH-CALIBRATION.md) szerepelnek.
