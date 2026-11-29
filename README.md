# Mehiläispesä

Parvisyntikka (VST3 + Standalone, Windows). Kuulostaa siltä, että olisit mehiläispesän vieressä
tai sisällä, ja yhdellä liukusäätimellä parven saa järjestymään soitettavaksi supersaw-ääneksi.

![Käyttöliittymä](samples/kayttoliittyma.png)

Jokainen nuotti synnyttää parven (1–24 mehiläistä). Jokainen mehiläinen on oma surinaoskillaattori
(polyBLEP-saha + kapea pulssi, siipien lyöntitaajuus ≈ nuotin taajuus), joka lentää omaa reittiään
kuulijan ympärillä. Etäisyys vaimentaa ja tummentaa (ilman vaimennus), liike tekee dopplerin.

Ääniketju: parvi (6 nuottia × enintään 24 mehiläistä) + taustapesä → tilaääni (stereo tai binauraalinen)
→ DC-esto → jousikaiku (kirjaston `kfx::Spring`) → turvaketju

## Säätimet

| Osio | Säätimet | Selitys |
|---|---|---|
| Pesä ↔ Instrumentti | liukusäädin | **Pesä**: mehiläiset surisevat omilla vireillään (hajonta noin oktaavin kolmannes), lepattavat ja lentävät ympärilläsi. **Instrumentti**: vireet järjestyvät tasavälein soitetun nuotin ympärille kuten supersawissa (keskellä tiheämmin, kuten JP-8000:ssa), lento pysähtyy ja parvi asettuu eteesi kaareksi. Välissä parvi laulaa nuottia, mutta huojuu ja lentää vielä |
| Parvi | Tiheys, Vihaisuus, Lento, Etäisyys | **Tiheys** = mehiläisiä nuottia kohti (instrumentissa supersawin äänten määrä). **Vihaisuus**: korkeampi ja kireämpi surina, nopeampi lento, lepatus ja syöksyt kohti päätä (ohi korvan). Instrumentin puolella vire alkaa vapista. **Lento** = nopeus ja vilkkaus. **Etäisyys** = korvan juuresta metrien päähän |
| Ääni | Hajonta, Kirkkaus, Attack, Release | **Hajonta**: pesässä vireiden hajonta, instrumentissa supersawin detune. **Attack** = kuinka nopeasti parvi saapuu (se lentää paikalle kauempaa) |
| Pesä | Taustapesä, Sisällä, Kuulokkeet | **Taustapesä** = jatkuva pesän humina, joka soi ilman nuottejakin: 16 kaukaista mehiläistä ja kaistanpäästetty kohina, joka sykkii hitaasti. **Sisällä**: 0 = pesän vieressä (pesä edessä, ilmava), 1 = pesän sisällä (joka puolella, tumma ja resonoiva). **Kuulokkeet** = binauraalinen tila |
| Ulos | Leveys, Kaiku, Viritys, Voimakkuus | Luonnollinen mehiläinen surisee noin A3:n (220 Hz) kohdalla |

**Kuulokkeet (binauraalinen):** jokaiselle mehiläiselle lasketaan korvien välinen aikaero
(Woodworthin kaava, enintään ~0,66 ms), pään varjo (kauempi korva hiljaisempi ja tummempi) ja takaa
tulevan äänen tummuus. Kuulokkeilla mehiläiset kiertävät pään ympäri. Kaiuttimilla pidä kytkin pois,
jolloin tila on tavallinen stereo. Kytkin ei kuulu presetteihin, joten presetin vaihto ei käännä sitä.

**Parvinäkymä** näyttää mehiläiset ylhäältä katsottuna: pää on keskellä nenä eteenpäin, ja renkaat
ovat 0,5, 1,5 ja 3 metrin kohdalla.

## Tehdaspresetit

| # | Preset | Näyte |
|---|---|---|
| 0 | Init | `samples/00_init.mp3` |
| 1 | Pesän vieressä | `samples/01_pesan_vieressa.mp3` |
| 2 | Pesän sisällä | `samples/02_pesan_sisalla.mp3` |
| 3 | Vihainen parvi | `samples/03_vihainen_parvi.mp3` |
| 4 | Ohilentäjä | `samples/04_ohilentaja.mp3` (kaksi mehiläistä lentää ympäri) |
| 5 | Puolivälissä | `samples/05_puolivalissa.mp3` |
| 6 | Mehiläis-supersaw | `samples/06_supersaw.mp3` |
| 7 | Vihainen supersaw | `samples/07_vihainen_supersaw.mp3` |
| 8 | Hunajapadi | `samples/08_hunajapadi.mp3` |
| 9 | Kuningatar | `samples/09_kuningatar.mp3` |

Kuulokkeilla kuunneltavaksi: `samples/10_kuulokkeet_ohilentaja.mp3` ja `samples/11_kuulokkeet_pesan_sisalla.mp3` (binauraalinen).

## Rakentaminen

```sh
git clone --recursive https://github.com/s2000591/mehilaispesa
# tai jo kloonatussa: git submodule update --init
cmake -B build -A x64
cmake --build build --config Release
```

GitHub Actions kääntää Windows-version jokaisesta pushista. Uusi julkaisu syntyy, kun
`CMakeLists.txt`:n versiota nostetaan.

Demot ja testit ilman JUCEa:

```sh
g++ -O2 -std=c++17 -Ilib/kirjasto/include tools/render.cpp -o render && ./render kansio
```

## Ideoita myöhemmäksi

- Ampiaiset ja kimalaiset (eri koko = eri vire ja lentotapa)
- Parvi seuraa hiirtä parvinäkymässä
- Kuningattaren "piippaus" (queen piping) erillisenä äänenä
