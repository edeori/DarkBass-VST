# DarkBass 0.1.3 és DarkBass Neural 0.2.0 – AU összehasonlítás

A telepített két AU-t külön, offline, 256 mintás blokkokban rendereltem. A kiindulás a JUCE [eredeti mentése](../docs/analysis/imperium-host-state.xml). Drive 43,81/48, Character 40%, Blend 83,9%, Level 0 dB, Bass +3,4 dB, Lo Mid +3,8 dB (250 Hz), Hi Mid +12 dB (3 kHz), Treble 0 dB, Attack Flat, Grunt Boost, Distortion bekapcsolva. A mérés a két plugin közti eltérést vizsgálja, a host aktuális kábelezésétől függetlenül.

## Earth Elemental bass DI

A teljes 264 s hosszú mono forrást 44,1-ről 48 kHz-re konvertáltam polifázisú szűrővel, majd mindkét csatornára ugyanazt küldtem. A bal csatornán az első 0,5 s kimaradt. A teljes szint RMS dBFS, a sávokban 8192 mintás Hann-ablakos Welch teljesítménysűrűség integrálja szerepel dB-ben. A jobb szélső oszlopból kivontam a teljes szint eltérését.

| Sáv | JUCE | Neural | Különbség | Azonos RMS mellett |
|---|---:|---:|---:|---:|
| Teljes | −13,89 | −34,70 | −20,81 | 0 |
| 40–150 Hz | −14,72 | −36,85 | −22,13 | −1,32 |
| 150–600 Hz | −25,57 | −39,56 | −13,99 | +6,82 |
| 600–2000 Hz | −35,55 | −50,45 | −14,90 | +5,91 |
| 2–6 kHz | −25,86 | −49,07 | −23,21 | −2,40 |
| 6–12 kHz | −45,17 | −79,85 | −34,68 | −13,87 |

A bemeneti minták 74,37%-a átlépi a ±0,015849 küszöböt. A 20–40 s részleten a natív kernel önálló tesztjében a lágy korlátozás kiiktatása −36,21-ről −26,71 dBFS-re emelte a szintet. A JUCE ugyanitt −14,93 dBFS. A különbség a bemenet függvénye, fix utóerősítéssel nem korrigálható.

## Izolált Hi Mid próba

3111 Hz szinusz, 48 kHz, 2 s, 0,005 csúcs, többi EQ középállás. Az értékek a 2–6 kHz sávban, ugyanazon plugin semleges Hi Mid állásához képest értendők.

| Distortion | Hi Mid | JUCE | Neural |
|---|---:|---:|---:|
| Ki | −12 dB | −12 dB | −5,42 dB |
| Ki | +12 dB | +12 dB | +6,20 dB |
| Be | −12 dB | −12 dB | +0,02 dB |
| Be | +12 dB | +12 dB | +0,48 dB |

A [JUCE hangszínszabályzó](../Source/DSP/ToneStack.h) a keverés utáni jelet szűri. A [neurális modell](DarkBassNeural/Product.hpp) a tiszta EQ változását hozzáadja a torzított válaszhoz. Így a torzítás harmonikusaira a kívánt EQ-hatás nem érvényesül megfelelően. A Drive 91,3%-a és a maximális Hi Mid is kívül esik a tanított tartományon.

## Fizikai kontroll

A [korábban egyeztetett Imperium DI/DG pár](../docs/IMPERIUM-CALIBRATION.md) 60–72 s részletén, 44,1 kHz-en, bal csatornán, az első 0,5 s kihagyásával a pedál −15,31, a JUCE −16,54, a Neural −37,21 dBFS RMS. A neurális változat ezen a részleten 21,90 dB-lel halkabb a pedálnál. Ez az egy állás a JUCE korábbi kalibrációjában is szerepelt, általánosítás mérésére külön felvétel szükséges.
