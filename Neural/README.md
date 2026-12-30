# DarkBass Neural 0.2.0

A natív pedál a JUCE DarkBass eredeti grafikáját, kezelőit, tartományait és alapértékeit használja. A 0.1.0 kísérleti Capture vezérlőjét megszüntettük. A régi kísérleti állapotok és automatizálások nem kompatibilisek. Az eredeti JUCE termék külön marad.

![A natív VST3 szerkesztője](Editor.png)

## Működés

A nyolc poti húzással állítható. A négy kapcsolónál kattints közvetlenül a kívánt feliratra. A sárga jelzi az aktív állást. A karra kattintva körbeléptethetsz, vízszintesen húzva is válthatsz. A Distortion kiiktatja a torzító ágat, az Engage a teljes pedált kapcsolja. Középre állított Mid potinál a hozzá tartozó frekvenciaváltás hatástalan.

A [21 fizikai felvételből](../docs/B7K-Ultra-Egyesitett-Meres-2026-11-03/) 16 eltérő állás áll rendelkezésre. A 01, 03, 07 és 11 a tiszta referencia átlagát adja, a 13 és 17 ismétlési próba. A 01 kézi bejegyzése egy pont, ennél a visszaigazolt kért állást vettük alapul. A 9 és 2 órás állást 20 és 70 százalékként közelítjük.

A tanítás közös, 48 mintás memóriájú, 24 tanh neuronos hálót és 256 együtthatós FIR ágat illeszt. A kezelők függvényében változnak mindkét ág kimeneti súlyai. A futó plugin egyetlen jelfeldolgozást végez, az együtthatókat 10 ms alatt simítja át. A modell 48 kHz-en dolgozik, más mintavételnél a motor konvertál. A C++ futtatáshoz nincs szükség Pythonra.

A Drive × Blend, Blend × Attack, Blend × Grunt és Mid × frekvencia összefüggést a kód előre megadja, a hozzájuk tartozó hangváltozást a modell illeszti. A 16 állás 16 tagot határoz meg, ezért további kölcsönhatások automatikus felismerését ez az adatkészlet nem igazolja. A Blend görbületét egyetlen középső pont határozza meg. A teszt idejére ezt a tagot elhagyjuk.

- A Character virtuális hangszínszabályzó az Attack két szélső válaszának különbségét használja. A Level digitális erősítés.
- A 20–50 százalékon kívüli Drive, az EQ-vágások, a nagy emelések és a nem mért együttes beállítások becslések.
- A gerjesztés −36 dBFS, a mérési lánc késleltetéséből 740 mintát távolítottunk el. A mérés tartalmazza a konverter és a reamp hatását. A ±0,015849 feletti jelre a prototípus lágy telítést alkalmaz, ezért erősebb DI-nél különösen fontos a fizikai visszamérés.

## Kihagyott teljes állások

Minden sorhoz önálló újratanítás készült a kérdéses állás teljes elhagyásával. Az ESR a négyzetes hibaösszeg osztva a referencia energiájával. Kisebb érték a jobb. A szomszédos összehasonlításhoz a 250 Hz, 750 Hz és Blend 100% állás modellkimenete szolgált. A két frekvenciaváltónál a két külső állás átlagát használtuk a hiányzó közép becslésére. A Blend próbán a tiszta és a teljesen torzított ág egyenlő súlyú. A bekapcsolt torzítás 0%-os Blend állásáról nincs külön mérés.

| Kihagyott beállítás | Szomszéd | FIR-becslés | Neurális hibrid |
|---|---:|---:|---:|
| Lo Mid 500 Hz | 0,02711 | 0,02984 | 0,03023 |
| Hi Mid 1,5 kHz | 0,07700 | 0,04350 | 0,04457 |
| Blend 50% | 0,39498 | 0,02176 | 0,02168 |

A [mért hibák](metrics.json) alapján a Blend és a Hi Mid becsülhető a választott szomszédnál pontosabban. A neurális korrekció előnye a FIR-hez képest nem meggyőző. Az összes állást felhasználó modell időablakos tesztjén a FIR átlagos ESR értéke 0,05126, a hibridé 0,05222.

Minden fájlban ugyanaz a 0,25 másodperces zaj ismétlődik. A tanítás [24512, 31500), a validáció [32012, 33500), a teszt [34012, 35800) mintákon fut. Csak a tanítási szakasznál átlagoljuk az ismétlést 48 000 mintával későbbről. Az eredmény független basszus DI-ra még nincs igazolva.

A következő [46 lépéses Audio Suite terv](https://github.com/edeori/moth-audio-suite/blob/a0672c3/docs/DarkBass-conditional.md) négy teljes Drive × Blend állást jelöl ki ellenőrzésre. A jelenlegi tanítószkript a régi mérés fájlszerkezetéhez készült. Az új sorozatot a tényleges kezelőértékekkel és új időablakokkal kell majd bekötni.

## Fordítás macOS-en

A repo gyökeréből, a szomszédos MothProduction-Shared-VST/MothEngine könyvtárral (tesztelve a c2cc6d5 verzióval). Az útvonalak a MOTH_ENGINE, MOTH_SDK és MOTH_AU_SDK CMake változókkal adhatók meg.

```sh
cmake -S Neural -B build/neural -DMOTH_VERSION=0.2.0 -DCMAKE_BUILD_TYPE=Release
cmake --build build/neural -j5
ctest --test-dir build/neural --output-on-failure
open build/neural/engine/DarkBassNeural.app
```

A VST3 ellenőrzése mind a 16 állásban, 127 és 512 mintás blokkokkal fut.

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
