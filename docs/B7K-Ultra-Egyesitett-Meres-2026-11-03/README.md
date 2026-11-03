# B7K Ultra — egyesített mérés

**Ez az egyetlen átadandó mérési gyűjtemény a pedálprojekthez.**

21 használhatóként nyilvántartott mérés, egységes 01–21 számozással. A mérési minőséget és a modellhez való alkalmasságot a riportok alapján külön kell értékelni. A hibás Bass-próba törölve lett ebből a csomagból. A 02-es mérés a ténylegesen elvégzett Bass-pótlás.

## Mit adj át?

A teljes `B7K-Ultra-Egyesitett-Meres-2026-11-03.zip` fájlt. Minden szükséges mérési WAV, részletes riport, pedálállás, pluginállapot és bypass-ellenőrzés benne van. Másik régi exportot nem kell mellé gyűjteni. A plugin forráskódját a pedálprojekt biztosítja.

## Hol mi van?

- `meresek/`: az egyesített, számozott mérési sor; minden almappában `report.md`, manifest, elemzés és WAV-ok.
- `MERESI-JEGYZEK.csv`: egyetlen táblázat az összes mérésről és a referencia-párokról.
- `meresi-terv.json`, `index.json`: az egyesített sor géppel olvasható leírása; a relatív útvonalak a csomagon belül működnek.
- `CODEX-ATADAS.md`: a pedálprojektben használható értelmezési útmutató.
- `bypass-ellenorzesek/`: az egyes felvételekhez ténylegesen használt ellenőrzések.
- `provenance/`: csak visszakövetés; nem további elvégzendő mérések.

## Egységes mérési jegyzék

| Új sorszám | Mérés | Riport | Összehasonlító referencia |
|---|---|---|---|
| 01 | Tiszta-alapallapot | [Riport](meresek/01-Tiszta-alapallapot/report.md) | A saját riport szerint |
| 02 | Bass-emeles | [Riport](meresek/02-Bass-emeles/report.md) | 03 |
| 03 | Bass-flat-referencia | [Riport](meresek/03-Bass-flat-referencia/report.md) | A saját riport szerint |
| 04 | Low-Mid-emeles-500Hz | [Riport](meresek/04-Low-Mid-emeles-500Hz/report.md) | A saját riport szerint |
| 05 | Low-Mid-250Hz | [Riport](meresek/05-Low-Mid-250Hz/report.md) | 04 |
| 06 | Low-Mid-1000Hz | [Riport](meresek/06-Low-Mid-1000Hz/report.md) | 04 |
| 07 | Low-Mid-flat | [Riport](meresek/07-Low-Mid-flat/report.md) | A saját riport szerint |
| 08 | High-Mid-emeles-1500Hz | [Riport](meresek/08-High-Mid-emeles-1500Hz/report.md) | A saját riport szerint |
| 09 | High-Mid-750Hz | [Riport](meresek/09-High-Mid-750Hz/report.md) | 08 |
| 10 | High-Mid-3000Hz | [Riport](meresek/10-High-Mid-3000Hz/report.md) | 08 |
| 11 | High-Mid-flat | [Riport](meresek/11-High-Mid-flat/report.md) | A saját riport szerint |
| 12 | Treble-emeles | [Riport](meresek/12-Treble-emeles/report.md) | A saját riport szerint |
| 13 | Tiszta-zaroreferencia | [Riport](meresek/13-Tiszta-zaroreferencia/report.md) | A saját riport szerint |
| 14 | Distortion-kis-Drive | [Riport](meresek/14-Distortion-kis-Drive/report.md) | A saját riport szerint |
| 15 | Drive-emeles | [Riport](meresek/15-Drive-emeles/report.md) | A saját riport szerint |
| 16 | Blend-kozep | [Riport](meresek/16-Blend-kozep/report.md) | A saját riport szerint |
| 17 | Blend-max-torzitott-referencia | [Riport](meresek/17-Blend-max-torzitott-referencia/report.md) | A saját riport szerint |
| 18 | Attack-lejto | [Riport](meresek/18-Attack-lejto/report.md) | 17 |
| 19 | Attack-emelkedo | [Riport](meresek/19-Attack-emelkedo/report.md) | 17 |
| 20 | Grunt-lejto | [Riport](meresek/20-Grunt-lejto/report.md) | 17 |
| 21 | Grunt-emelkedo | [Riport](meresek/21-Grunt-emelkedo/report.md) | 17 |

## A mérés értelmezése

Ez egy egységesen rendezett adatállomány, két külön időpontban felvett sorozatból. A számozás tematikus sorrend; nem állítja, hogy újra, megszakítás nélkül történt a mérés. A pótlások korábbi referenciákat használnak, ezért a sorozatok közötti drift nincs újraméréssel kizárva. A pontos időbélyegek és eredeti beállítások változatlanul megmaradtak.

A stimulus 2,6 másodperces, determinisztikus, alacsony szintű zajpróba volt. Ez nem teljes pedál-karakterizálás, kalibrált átviteli függvény vagy THD-mérés. Az Attack/Grunt állásokat a tényleges vízszintes / lejtő / emelkedő jel szerint kell értelmezni. A régi manifestekben szereplő abszolút helyi útvonalak származási adatok; a csomag használatakor az `index.json` relatív útvonalai az irányadók.
