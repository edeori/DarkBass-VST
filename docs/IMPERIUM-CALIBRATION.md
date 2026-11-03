# Imperium DI/DG kalibráció — 0.1.3

A `docs/example/Imperium - bass DI.wav` a bemenet, a `DG.wav` a fizikai pedál
kimenete. Mindkét fájl 44,1 kHz, kétcsatornás, 281,6 másodperc. A felhasználó
visszaigazolta, hogy a pedál és a mentett AudioPluginHost beállítás egyezik.
A kiolvasott preset: `~/Documents/AudioPluginHost/presets/darkbass test.filtergraph`.
Az AU állapotból dekódolt, pontos paraméterek az
[imperium-host-state.xml](analysis/imperium-host-state.xml) fájlban vannak.
A hostban mentett AudioFilePlayer más DI-fájlra mutat; az összevetés kifejezetten
a felhasználó által megadott Imperium DI-t használja, nem azt a korábbi forrást.

| Paraméter | Érték |
| --- | --- |
| Drive | 43,81 / 48 |
| Character | 0,4 |
| Blend | 0,839 |
| Level | 0 dB |
| Bass | +3,4 dB |
| Low Mid | +3,8 dB, névleges 250 Hz |
| High Mid | +12 dB, névleges 3 kHz |
| Treble | 0 dB |
| Attack / Grunt | Flat / Boost |
| Distortion / bypass | bekapcsolva / kikapcsolva |

## Módosítás

A változtatás a DarkBass feldolgozási útjára vonatkozik. A torzítómag eredeti
BASSMVRK módja továbbra is elérhető a definíciós/regressziós tesztek számára.
A plugin az új, pedálhoz illesztett módot használja:

- A felső Drive-tartomány két egymásra rakódó erősítése közül a második,
  maximum +24 dB-es `preampDriveBoost` kimarad. Az első folyamatos erősítési
  görbe és a Drive paraméter tartománya megmarad.
- Az extra `driveBite` közép-visszakeverés kimarad: az eredeti kimeneti
  hálózat középtartományú bemélyedése nagy Drive mellett is érvényesül.
- A torzítás utáni sávszélesség nő. Az effektív CMOS aluláteresztő
  időállandó 330k × 47p, a végső Sallen-Key modell kapacitásai 0,5n/1,1n.
  Ezek modellparaméterek, nem a fizikai pedál alkatrészértékeinek azonosítása.
- Az automatikus wet/DI teljesítmény-illesztést fix **0,34** visszaerősítési
  tényező váltja fel. Így a torzítás szintfüggő kompresszióját és lecsengését
  nem normalizáljuk vissza a DI dinamikájára. A kézi Level megmarad.
- Az Attack/Grunt görbék a torzítómag bemenetére kerülnek. Kis jelnél azonos
  relatív szűrésként viselkednek, nagyobb jelnél a telítést is befolyásolják.
  A tiszta ág és az EQ/Level útvonal ettől független. Az állások és a mentett
  paraméterazonosítók változatlanok.

A paraméterértékek visszatölthetők, de aktív torzításnál a korábbi presetek
hangzása és hangereje szándékosan változik. A 0.1.2 dokumentumának Flat/Flat
hangzásmegőrzési állítása az akkori kapcsolóbővítésre vonatkozott; ez az új
kalibráció a Flat torzítási hangzást is módosítja.

## Ellenőrzési módszer

A kiindulás a 0.1.2-es, kapcsolókkal kiegészített implementáció volt. Az offline
renderer a tényleges AudioProcessoron futtatja a mentett állapotot, ugyanazzal a
DI-vel. 32 bites lebegőpontos WAV-ot ír, ezért a fájlformátum nem vágja le a
full-scale fölötti mintákat. A plugin által jelentett késleltetést eltávolítja.
Részlet renderelésekor két másodperc előzménnyel melegíti be a feldolgozást.

Illesztési részlet: 20–32 s. Külön ellenőrzési részletek: 5–17, 60–72,
100–112, 140–152, 200–212 és 240–252 s. Ezek ugyanazon felvétel eltérő szakaszai,
nem független hangszer/pedálbeállítások. Mindkét pluginváltozattal elkészült a
**teljes 281,6 másodperces render**.

A spektrális összevetés 28 logaritmikus sávot használ 70–6500 Hz között,
8192 pontos Hann/Welch teljesítménybecsléssel. A konstans dB-szintkülönbséget
külön kivesszük, hogy a hangszínváltozást ne lehessen puszta halkítással javítani.
A burkolóhiba 100 ms-os RMS ablakok dB-különbségének szórása, a DG −60 dBFS
feletti ablakain. A valódi RMS-szintkülönbséget külön is közöljük.

Az elfogadási feltételek: minden vizsgált részleten legalább 35%-kal kisebb
spektrális alakhiba, kisebb átlagos burkolóhiba, véges teljes render full-scale
fölötti minták nélkül. Emellett az eredeti és az új torzítómód determinisztikus,
blokkmérettől független, szélsőséges bemeneten és automatizálva is stabil legyen;
a korábbi EQ/UI/kapcsoló/mentés/bypass tesztek maradjanak sikeresek.

Az analóg késleltetést és fázismenetet nem azonosítottuk, ezért nincs
mintánkénti nulltesztből képzett „pontossági” állítás. Az abszolút kimeneti szint
a felvételi lánc és a pedál Level/Master állását is tartalmazza. A zenei
felvételből nem különíthető el a hangszer saját felharmonikusa és a pedál THD-ja.
A megállapítás a hangszínre és a burkolóra vonatkozik, nem mért THD-egyezésre.

## Reprodukálás

A renderer a tesztkonfigurációban külön CMake cél:

```sh
cmake --build build/cmake/release --target DarkBassRender -j 8
build/cmake/release/DarkBassRender \
  "$PWD/docs/analysis/imperium-host-state.xml" \
  "$PWD/docs/example/Imperium - bass DI.wav" \
  "$PWD/build/analysis/imperium/after.wav" 0 281.6
python Tools/Analysis/compare_example.py \
  build/analysis/imperium/before.wav build/analysis/imperium/after.wav \
  --output docs/analysis/imperium-comparison.json
```

A Python elemzés numpy/scipy csomagokat igényel. A kiinduló renderer helyi
másolata: `build/analysis/imperium/DarkBassRender-0.1.2`. A nagy WAV-renderek és a
binárisok a gitből kizárt `build` alatt maradnak. A forrás DI/DG nem módosul.

A felvételhez illesztett állapot egyetlen pont a teljes szabályzótérben.
Más bemeneti szintek, más Drive/EQ/Attack/Grunt állások és más hangszerek továbbra
is külön validálást igényelnek; különösen a korábban bizonytalan Grunt Cut.
Hallgatási jóváhagyást nem helyettesít a numerikus javulás.

## Végleges eredmény

| Részlet kezdete | Spektrális hiba előtte / utána (dB) | Burkolóhiba előtte / utána (dB) | Új RMS eltérés a DG-től (dB) |
| ---: | ---: | ---: | ---: |
| 5 s | 6.48 / 2.54 | 3.41 / 2.15 | -0.35 |
| 20 s | 6.68 / 2.58 | 1.38 / 0.58 | -0.34 |
| 60 s | 6.49 / 2.31 | 1.66 / 0.35 | -1.23 |
| 100 s | 7.52 / 2.51 | 3.66 / 0.92 | -0.99 |
| 140 s | 6.95 / 2.62 | 1.28 / 0.44 | -1.04 |
| 200 s | 6.57 / 2.57 | 1.76 / 0.46 | -0.87 |
| 240 s | 6.71 / 2.57 | 1.38 / 0.69 | -0.37 |

Minden elfogadási feltétel teljesült. A teljes új render csúcsa 0.988930, full-scale fölötti minták száma 0 (előtte 41).
Az eredmények és forrásellenőrző összegek a [JSON riportban](analysis/imperium-comparison.json) vannak.

Release VST3/AU/Standalone build sikeres, teljes CTest 1/1 sikeres, 0 hiba.
Az új pedálmód külön végigfut az eredeti motor stabilitási/determinisztikussági
tesztjein. Az új Grunt-teszt a rögzített 43,81 Drive beállításon ellenőrzi,
hogy a kapcsoló nem pusztán kimeneti EQ: a kis- és nagyjelű erősítésaránya
1,54 dB-lel eltér. Az AU 0.1.3 telepítve, Apple AU-validálása sikeres.
Hallgatási tesztet a felhasználó tud végezni ugyanazzal a mentett hostállapottal.
