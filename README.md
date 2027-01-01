# Mehiläispesä

Parvisyntikka (VST3 + Standalone, Windows). Kuulostaa siltä, että olisit mehiläispesän vieressä
tai sisällä, ja yhdellä liukusäätimellä parven saa järjestymään soitettavaksi supersaw-ääneksi.

![Käyttöliittymä](samples/kayttoliittyma.png)

Jokainen nuotti synnyttää parven (1–24 mehiläistä). Jokainen mehiläinen on oma surinaoskillaattori
(polyBLEP-saha + kapea pulssi, siipien lyöntitaajuus ≈ nuotin taajuus), joka lentää omaa reittiään
kuulijan ympärillä. Etäisyys vaimentaa ja tummentaa (ilman vaimennus), liike tekee dopplerin.

Ääniketju: parvi (6 nuottia × enintään 24 mehiläistä) → tilaääni (stereo tai binauraalinen) → nuottikohtainen
alipäästö ja suodinverho → + taustapesä → DC-esto → jousikaiku (kirjaston `kfx::Spring`) → turvaketju

## Kevennys 0.3.2

Kuorma yhdestä ytimestä (pilvikone, paras kolmesta vuorottaisesta ajosta): "Tarttuva levottomuus" noin 31 → 17 %, "Hunajasweep" 25 → 17 %, "Suodatettu supersaw" 22 → 16 % ja "Kimalaisbasso" 20 → 17 %. Muut parvipresetit vievät noin 40 % vähemmän. Mehiläiset lasketaan lohkoina kaksi rinnakkain (SSE2), ja koko parvelle yhteiset luvut lasketaan kerran.

- **Moottorin muutos ei muuta ääntä.** 46 presettiä ja asetusta sekä 160 satunnaista moottoriajoa (8–192 kHz, vaihtelevat lohkot, nuotit ja säädöt) olivat vanhalla kirjastolla bitilleen samoja kuin 0.3.1, myös ilman SSE2:ta.
- **Kirjasto päivitettiin** (käyttäjän luvalla 1.1.2027), ja suotimen ylinäytteistin on parempi kuin ennen. Suodinpreseteissä taso, huippu ja taajuuskaistat pysyivät 0,1 dB:n sisällä, mutta ääni tulee suotimesta 16–17 näytettä (noin 0,35 ms) myöhemmin.
- `SwarmTest` menee läpi. Ei kokeiltu DAWissa eikä kuunneltu.

## Säätimet

| Osio | Säätimet | Selitys |
|---|---|---|
| Pesä ↔ Instrumentti | liukusäädin, Morfi, Tallenna/Hae | **Pesä**: mehiläiset surisevat omilla vireillään (hajonta noin oktaavin kolmannes), lepattavat ja lentävät ympärilläsi. **Instrumentti**: vireet järjestyvät tasavälein soitetun nuotin ympärille kuten supersawissa (keskellä tiheämmin, kuten JP-8000:ssa), lento pysähtyy ja parvi asettuu eteesi kaareksi. Välissä parvi laulaa nuottia, mutta huojuu ja lentää vielä |
| Morfi | kytkin ja päät | Kun **Morfi** on päällä, liukusäädin vie myös kaikki nupit pesäpään tilasta instrumenttipään tilaan. **Tallenna pesä / Tallenna instr.** tallentaa nykyiset nupit kyseiseksi pääksi, **Hae** palauttaa pään nuppeihin muokattavaksi. Morfin aikana nupit himmenevät ja hunajapiste kehällä (ja keltainen luku) näyttää todellisen arvon. Ajat ja taajuudet morfautuvat logaritmisesti, Tiheys ja lajit vaihtuvat puolivälissä. Tallentamaton pää käyttää nuppien omia arvoja |
| Parvi | Tiheys, Vihaisuus, Lento, Etäisyys | **Tiheys** = mehiläisiä nuottia kohti (instrumentissa supersawin äänten määrä). **Vihaisuus**: korkeampi ja kireämpi surina, nopeampi lento, lepatus ja syöksyt kohti päätä (ohi korvan). Instrumentin puolella vire alkaa vapista. **Lento** = nopeus ja vilkkaus. **Etäisyys** = korvan juuresta metrien päähän |
| Ääni | Hajonta, Kirkkaus, Attack, Release | **Hajonta**: pesässä vireiden hajonta, instrumentissa supersawin detune. **Attack** = kuinka nopeasti parvi saapuu (se lentää paikalle kauempaa) |
| Lajit | Laji 1, Laji 2, Sekoitus | Ks. alla. **Sekoitus** = kuinka suuri osa parvesta on lajia 2 |
| Suodin | Suodin, Resonanssi, Ajo, Verho, Seuranta | Jokaisella nuotilla oma 4-napainen alipäästö (kirjaston Villapaita). **Verho** = suodinverhon määrä ±6 oktaavia, **Seuranta** = cutoff seuraa nuottia (keskipiste C4). Täysin auki ja Verho 0 = suodin ohitetaan kokonaan |
| Suodinverho | A, D, S, R | Nuottikohtainen ADSR |
| Pesä | Taustapesä, Sisällä, Kuulokkeet | **Taustapesä** = jatkuva pesän humina, joka soi ilman nuottejakin: 16 kaukaista mehiläistä ja kaistanpäästetty kohina, joka sykkii hitaasti. **Sisällä**: 0 = pesän vieressä (pesä edessä, ilmava), 1 = pesän sisällä (joka puolella, tumma ja resonoiva). **Kuulokkeet** = binauraalinen tila |
| Parven elämä | Yhteisö, Tahdistus, Kenno, Siivet, Ilmiöt | Naapurien yhteinen lento ja kuningattarien vastaukset, oskillaattorien vaiheiden kytkeytyminen, pesän onteloresonanssit, toinen epäsymmetrinen siivenisku. [Kokeilut, demot ja toteutus](docs/PARVEN-ELAMA.md). Ilmiöt-nuppi lisää paikallisen vaiheverkon, tarttuvan kiihtymyksen, väsymyksen ja osasävelten vuorovaikutuksen. [0.3.1:n ilmiöt](docs/ILMIOT.md) |
| Ulos | Leveys, Kaiku, Viritys, Voimakkuus | Luonnollinen mehiläinen surisee noin A3:n (220 Hz) kohdalla |

**Lajit:**

| Laji | Vire pesässä | Luonne |
|---|---|---|
| Mehiläinen | nuotti (A3 ≈ luonnollinen) | alkuperäinen |
| Kimalainen | −¾ okt | matala, raskas ja hidas, paksu pyöreä surina |
| Ampiainen | +⅓ okt | ohut, terävä pulssi, hermostunut sahaava lento, paljon lepatusta |
| Herhiläinen | −1,2 okt | syvä ja uhkaava, isompi ja kovempi |
| Hyttynen | +1,4 okt | lähes siniaalto, hakeutuu korvan juureen (kuulokkeilla ärsyttävä) |
| Kärpänen | −⅙ okt | sahaa sinne tänne ja laskeutuu välillä hetkeksi (hiljenee ja istuu) |
| Kuningatar | +0,9 okt | piippaa (queen piping): pitkä tööt ja 3–8 lyhyen töötin sarja, jotka nousevat hieman. Joka toinen kuningatar vastaa kvaakkimalla: matalampia lyhyitä kvaakkuja |

Instrumentin puolella lajien vireet pyöristyvät lähimpään oktaaviin, joten parvi pysyy sävelessä, ja
kuningattarien piippaus ja kärpästen laskeutumiset sulautuvat jatkuvaksi ääneksi.

**Kuulokkeet (binauraalinen):** jokaiselle mehiläiselle lasketaan korvien välinen aikaero
(Woodworthin kaava, enintään ~0,66 ms), pään varjo (kauempi korva hiljaisempi ja tummempi) ja takaa
tulevan äänen tummuus. Kuulokkeilla mehiläiset kiertävät pään ympäri. Kaiuttimilla pidä kytkin pois,
jolloin tila on tavallinen stereo. Kytkin ei kuulu presetteihin, joten presetin vaihto ei käännä sitä.

**Parvinäkymä** näyttää mehiläiset ylhäältä katsottuna: pää on keskellä nenä eteenpäin, ja renkaat
ovat 0,5, 1,5 ja 3 metrin kohdalla.

**Ikkunan koko:** käyttöliittymää voi suurentaa ja pienentää vetämällä oikeasta alakulmasta (kuvasuhde
pysyy samana). Ensimmäisellä avauksella koko sovitetaan näytölle, ja valittu koko tallentuu projektiin.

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
| 10 | Kimalaisniitty | `samples/10_kimalaisniitty.mp3` |
| 11 | Ampiaisten pesä | `samples/11_ampiaisten_pesa.mp3` |
| 12 | Herhiläinen | `samples/12_herhilainen.mp3` |
| 13 | Hyttynen yöllä | `samples/13_hyttynen.mp3` (kokeile kuulokkeilla) |
| 14 | Kärpänen ikkunassa | `samples/14_karpanen.mp3` |
| 15 | Kuningatar piippaa | `samples/15_kuningatar_piippaa.mp3` |
| 16 | Sekaparvi | `samples/16_sekaparvi.mp3` (mehiläisiä ja 30 % ampiaisia) |
| 17 | Kimalaisbasso | `samples/17_kimalaisbasso.mp3` |
| 18 | Suodatettu supersaw | `samples/18_suodatettu_supersaw.mp3` |
| 19 | Hunajasweep | `samples/19_hunajasweep.mp3` |
| 20 | Morfi: pesästä soittimeksi | `samples/liuku_morfi_pesasta_soittimeksi.mp3` (liukusäädin 0 → 1 kymmenessä sekunnissa) |
| 21 | Morfi: ampiaisista kuningattariin | `samples/liuku_morfi_ampiaisista_kuningattariin.mp3` |
| 22 | Yhteinen lento | [MP3](samples/parven-elama/01-yhteinen-lento.mp3) |
| 23 | Kuningattarien kuoro | [MP3](samples/parven-elama/03-kuningattaret.mp3) |
| 24 | Parvi löytää vireen | [MP3](samples/parven-elama/02-tahdistus.mp3) |
| 25 | Vahakenno | [MP3](samples/parven-elama/04-kenno-ja-siivet.mp3) |
| 26 | Hyttysen lento | Uusi pesämäinen kuulokesoundi |
| 27 | Morfi: villi lento ja yhteinen vire | [MP3](samples/parven-elama/05-muodonmuutos.mp3) |
| 28 | Kaksijakoinen parvi | [MP3](samples/ilmiot/06-vastavaiheet.mp3) |
| 29 | Tarttuva levottomuus | [MP3](samples/ilmiot/07-ketjureaktio.mp3) |
| 30 | Osasävelsopu | [MP3](samples/ilmiot/08-osasavelsopu.mp3) |
| 31 | Morfi: parven muisti | [MP3](samples/ilmiot/09-parven-muisti.mp3) |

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

Lisää 0.3.0:n [DSP-kuuntelukokeet ja testaus](docs/PARVEN-ELAMA.md) sekä 0.3.1:n [Ilmiöt](docs/ILMIOT.md).

## Ideoita myöhemmäksi

- Parvi seuraa hiirtä parvinäkymässä
- Lajit eri väreillä parvinäkymässä

