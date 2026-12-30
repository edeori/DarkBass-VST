# DarkBass Neural 0.1.0

A prototípus a fizikai pedál 16 rögzített állását modellezi a teljes mérőlánccal együtt. Az eredeti DarkBass plugin kimenetét nem használtuk tanításhoz. A mérésből a potméterek köztes állásai és a különböző játékdinamikákra adott válasz még nem következnek megbízhatóan.

![A natív szerkesztő](Editor.png)

## Kipróbálás

A **Capture** választja ki a mért állást. A **Neural** bekapcsolva a neurális korrekcióval tanított modellt használja, kikapcsolva az önálló lineáris FIR szűrőt. Ugyanazon a bemeneten érdemes összehasonlítani őket. A **Mix** a plugin száraz és feldolgozott jelének aránya. A pedál Blend állása a profil része.

Az **Input Pad** alapértéke −24 dB, a kimenet automatikusan kompenzálja. A modell a csillapítás után ±0,015849 értékre korlátozza a bemenetet, ezért erősebb DI-nél torzíthat. A mérőjel reprodukálásához 48 kHz, 0 dB pad, 100% Mix és 0 dB Output kell.

## Adatok és korlátok

A [21 eredeti felvétel](../docs/B7K-Ultra-Egyesitett-Meres-2026-11-03/) mindegyikében ugyanaz a 12 000 mintás zaj kétszer szerepel, −36 dBFS szinten. A 2,6 másodperces fájlban csak 0,25 másodperc az egyedi aktív jel. A fizikai válasz igazítása 740 minta. A jel és a csend RMS-szintje közti különbség csak 8,94–23,44 dB. A 01 kézi bejegyzése egy pont, ennél a profilnál a kért beállításra támaszkodunk.

A 01, 03, 07 és 11 a középre állított tiszta hang ismétlései. A 13 és 17 külön ellenőrző ismétlés. A tanítás mindkét zajismétlés azonos időablakát használja. Az első zajon a tanítás [24512, 31500), a validáció [32012, 33500), a teszt [34012, 35800) mintákon fut. Az ismétlés eltolása 48 000 minta. Az 512 mintás szünet meghaladja a szűrő memóriáját. A teszt ugyanabból a mérőjelből származik, a basszusgitáros ellenőrzés még hiányzik.

A 256 együtthatós FIR mellett a hibrid modell 48 bemeneti mintát, 24 közös tanh neuront és profilonként külön kimenetet használ. A validáció alapján a 30. tanítási kör súlyai kerültek a C++ kódba. A futtatáshoz nem kell Python.

Az ESR a négyzetes hibaösszeg és a referencia energiájának hányadosa. Kisebb érték a jobb. A [részletes eredmények](metrics.json) alapján csak a 15 és 18 javult.

| Profil | FIR | Hibrid |
| --- | ---: | ---: |
| 16 állás átlaga | 0,05126 | 0,05202 |
| 15 Drive 12 | 0,03005 | 0,02981 |
| 18 Attack Down | 0,04766 | 0,04741 |

## Következő fizikai mérés

1. Rögzítsük az interfész és a reamp erősítését, a bypass jelutat, a zajszintet és a tényleges kezelőállásokat. Tartsuk meg a nyers és az igazított jeleket, a kalibrációt és az időeltolást.
2. Első körben mérjük újra a két legnagyobb hibájú állást, a 14 Drive 9 és a 21 Grunt Up profilt. Kontrollként ismételjük meg a 01 Clean és 15 Drive 12 állást az elején és a végén is.
3. Mindegyiknél használjunk halk, közepes és erős kalibrált bemenetet, több különböző hosszú zajjelet, tranzienseket és saját basszus DI-t. Ellenőrizzük a túlvezérlést a konvertereken. Egész felvételeket különítsünk el validálásra és tesztre.
4. A folytonos modellhez mérjük végig a Drive és Blend kombinációit, EQ-vágásokat és emeléseket, frekvenciaváltásokat, valamint az Attack és Grunt összes állását. Hagyjunk ki teljes beállításokat is a köztes értékek előrejelzésének ellenőrzésére.

## Fordítás macOS-en

A repo gyökeréből, a szomszédos MothProduction-Shared-VST/MothEngine könyvtárral (tesztelve a b926524 verzióval). Az útvonalak a MOTH_ENGINE, MOTH_SDK és MOTH_AU_SDK CMake változókkal adhatók meg.

```sh
cmake -S Neural -B build/neural -DCMAKE_BUILD_TYPE=Release
cmake --build build/neural -j5
ctest --test-dir build/neural --output-on-failure
open build/neural/engine/DarkBassNeural.app
```

A VST3 ellenőrzése mind a 16 állásban, mindkét módban, 127 és 512 mintás blokkokkal fut.

```sh
python3.12 -m venv build/neural-env
source build/neural-env/bin/activate
python -m pip install -r Neural/requirements.txt
python Neural/verify.py build/neural/engine/DarkBassNeural.vst3
```

Az opcionális újratanítás felülírja a Weights.hpp és metrics.json fájlokat. A paritáspróba a PyTorch és a C++ kimenetét veti össze.

```sh
export DARKBASS_PARITY="$PWD/build/neural/parity.bin"
python Neural/train.py
cmake --build build/neural -j5
ctest --test-dir build/neural --output-on-failure
python Neural/verify.py build/neural/engine/DarkBassNeural.vst3
```
