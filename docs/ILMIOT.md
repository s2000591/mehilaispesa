# Ilmiöt — Mehiläispesä 0.3.1

25.12.2026. Toinen kokeiluerä samassa parven elämän haarassa. Tarkoitus on
lisätä uudenlaisia yksilöiden vuorovaikutuksia ilman erillistä
modulaatiomatriisia tai uusia synteesimoottoreita. Aiempi
[Parven elämä](PARVEN-ELAMA.md) ja sen demot säilyvät.

## Yksi uusi säädin

**Ilmiöt** (0–100 %) ottaa käyttöön paikallisen vaiheverkoston, tarttuvan
kiihtymyksen, hitaasti palautuvan väsymyksen ja instrumenttipuolella
nuottien yhteisten osasävelten vuorovaikutuksen. Nuppi on morfautuva,
automaatioitava ja oletusarvoltaan 0. Vihaisuus, Yhteisö ja Tahdistus
vaikuttavat edelleen.

| Kokeilu | Lähtöarvot |
|---|---|
| Kaksi vastavaiheista parvea | Instrumentti 96 %, Tiheys 16, Hajonta 3,5 %, Tahdistus 100 %, Yhteisö 85 %. Nosta Ilmiöt hitaasti 0:sta 100:aan. |
| Tarttuva levottomuus | Pesä–Instrumentti 28 %, Ilmiöt 85 %, Yhteisö 90 %, Vihaisuus 37 %, Tiheys 20. Pidä yksi nuotti pitkään. |
| Rajalla elävä parvi | Ilmiöt 65–90 %, Tahdistus 60–100 %, Hajonta 10–30 %, Yhteisö 60–90 %. Täsmällinen jakautumisraja riippuu vireestä ja parven tilasta. |
| Osasävelsopu | Instrumentti 100 %, Ilmiöt 72–100 %, Tahdistus 95 %, pieni Hajonta. Kokeile aluksi yhtä mehiläistä ääntä kohden, sitten muutamaa. |
| Väsymys | Ilmiöt ja Yhteisö korkealla. Pitkä nuotti, lyhyt lepo, sama nuotti uudelleen. Vertaa pitkän tauon jälkeen. |

Uudet presetit 28–31: Kaksijakoinen parvi, Tarttuva levottomuus,
Osasävelsopu ja Morfi: parven muisti. Kaikki 28 aiempaa presetindeksiä
ja parametrien tunnisteet säilyvät. Vain yksi uusi nuppi viiden nupin
samassa Parven elämä -rivissä. Parvinäkymän oranssinpunainen rengas seuraa
yksilön omaa kiihtymystä.

## Vaiheverkosto

0.3.0 kytkee saman nuotin ja lajin samaan vaihekeskiarvoon. Uusi
kytkentäverkosto laskee jokaiselle mehiläisparille etäisyyden mukaan
pienenevän naapuruuspainon (lento jatkuu sisäisesti myös
instrumenttipuolen pysähtyessä; virepaikan läheisyys painottuu siellä).
Lajit pysyvät erillään tämän vaihekytkennän osalta.

Jokaisella oskillaattorilla on toinen kahdesta yksinkertaisesta
vaihepreferenssistä, indeksin pariteetin mukaan. Pienellä Ilmiöt-arvolla
molemmat ryhmät vetävät puoleensa. Suurella arvolla erilaisten preferenssien
väliset linkit muuttuvat hylkiviksi ja yleisen keskiarvon vaikutus vähenee.
Naapuruus muuttuu lennon ja tiheyden mukana. Näin myös yksilöiden
virehajonta, hidas lentoliike ja väsymys vaikuttavat järjestäytymiseen.

Vaiheita ei nollata tai paloitella valmiiksi ryhmiksi. Kytkentä muuttaa
hetkellistä oskillaattorin taajuutta. Kahden preferenssin olemassaolo on
suunniteltu sääntö; syntyvien vaihe-erojen, lukittumisen ja hajoamisen
tarkka kehitys syntyy dynaamisesti. Täydessä vastavaiheessa parilliset
harmoniset voivat korostua ja parittomat vaimentua. Ääni ei ole
tarkoituksella aina täysin vakaa tai yhtä voimakas kuin yhtenä parvena.

Kytkentäverkko ja käyttäytymistilat päivitetään noin 375 Hz:llä,
vaihe-erot lasketaan tuoreista vaiheista noin 3 kHz:llä. Paikallinen ja
globaali vetovoima sekoittuvat ilman kovaa tilanvaihtoa. Äänen tiheys- ja
koherenssinormitus sekä turvaketju säilyvät.

## Kiihtymyksen tarttuminen ja muisti

Kullakin yksilöllä oma pysyvä temperamentti (0,15–0,85), kiihtymys ja
väsymys (0–1) sekä itsenäinen satunnaislähde. Kovahko MIDI-velocity
(>0,70) voi herättää parven ensimmäisen yksilön. Muut saavat kipinöitä
harvakseltaan omasta satunnaislähteestään; Yhteisö ja Vihaisuus
vaikuttavat leviämiseen. Naapurien tilat luetaan samasta vanhasta
ohjaushetkestä, joten yksilöiden päivitysjärjestys ei aiheuta keinotekoista
kerralla koko parven läpi kulkevaa leviämistä.

Kiihtymys lisää hetkellistä vihaisuutta, lentoa, kirkkautta ja
äänenvoimakkuutta (enintään 28 % suora amplitudilisä, lisäksi
aiemman Vihaisuus-mallin vaikutukset). Instrumenttipuolella se tuo
myös hieman pulssia ja virehuojuntaa.

Yksilö väsyy, kun se on kiihtynyt, ja asettuu lepotilaan.
Väsymys estää uuden syttymisen, kunnes se on palautunut tarpeeksi.
Palautuminen kestää tyypillisesti sekunteja. Tilat säilyvät myös
nuotin vapautuessa saman fyysisen äänipaikan sisällä ja väsymys
purkautuu tauolla. Tämä on synteesimoottorin tilamuistia, ei
käyttäytymisen oppimista eikä pysyvä projektiin tallennettava muisti.
Kimalaisen signaali on tarkoituksella heikompi ja ampiaisen/herhiläisen
vahvempi; kyse on soundin taiteellisista säännöistä, ei väitteestä
todellisten hyönteisten käyttäytymisestä.

## Nuottien osasävelten vuorovaikutus

Instrumenttipuolella lähellä yksinkertaista taajuussuhdetta olevien nuottien
saman lajin osasävelillä on vastavuoroinen vetovoima. MIDI-intervallista
valitaan pieni kokonaislukusuhde (esim. kvintti 3:2, kvartti 4:3,
suuri terssi 5:4, oktaavi 2:1, pieni terssi 6:5 tai suuri seksti 5:3).
Tritonukselle ei ole tässä mallissa linkkiä. Myös oktaavin ylittävä
kvintti ja kaksi oktaavia ovat tuettuja.

Vertailu: m * matalan äänen vaihe - n * korkean äänen vaihe.
Hetkellinen korjaus enintään min(18 Hz, 7,5 % oskillaattorin
taajuudesta) ennen osasävelkertoimella jakamista ja säätöjen
skaalausta. Vaikutus vähenee jyrkästi kohti pesäpään asentoa.
Lisäksi yhteisen osasävelen järjestäytyminen muuttaa hieman
pulssin osuutta. Tasavireisen terssin ja ideaalisen 5:4-suhteen
ero voi näkyä lievänä vireen siirtymänä. Tämä ei ole automaattinen
virittäjä tai MPE. Malli ei yritä tahdistaa kaikkia intervalleja.

## Kuunteludemoja

Renderöity haaran omalla DSP:llä ja turvaketjulla, 48 kHz stereo,
binauraalinen. Sama lähtötila A/B-vertailuissa, yhteinen
jälkivahvistus. Ei sampleja eikä ulkoista musiikkia.

| Demo | Kuunneltava kohta |
|---|---|
| [06-vastavaiheet.mp3](../samples/ilmiot/06-vastavaiheet.mp3) | Ilmiöt 0–100 % 3–10 s, paluu 17–21 s. Vaiheryhmien hajoaminen kuuluu noin 9 s kohdalla, paluu noin 19 s kohdalla. |
| [07-ketjureaktio.mp3](../samples/ilmiot/07-ketjureaktio.mp3) | 0–8 s perusparvi ilman uusia ilmiöitä, 8,5–30,5 s tarttuva kiihtymys. |
| [08-osasavelsopu.mp3](../samples/ilmiot/08-osasavelsopu.mp3) | Kaksi pidettyä testitaajuutta. 0–9 s ilman keskinäistä kytkentää, 9,5–18,5 s kytkettynä. Huomaa hienovarainen sävyn muutos. |
| [09-parven-muisti.mp3](../samples/ilmiot/09-parven-muisti.mp3) | Morfi pesästä instrumentiksi 3–11 s, takaisin 17–25 s. Kiihtymys ja väsymys jatkuvat morfin yli. |

```sh
g++ -O2 -std=c++17 -ISource -Ilib/kirjasto/include tools/render_swarm.cpp -o render_swarm
./render_swarm demos emergence
for wav in demos/*.wav; do ffmpeg -i "$wav" -c:a libmp3lame -b:a 128k "${wav%.wav}.mp3"; done
```

## Mittaukset ja regressiot

- Paikallisen vaiheverkon koe: ensimmäisen harmonisen vaihejärjestys
  R1=0,022 ja toisen R2=0,998, kun 16 oskillaattoria järjestäytyi
  kahteen lähes vastavaiheiseen ryhmään. Ilmiöt pois: R1≈0,999.
- Samassa 10 s kokeessa kiihtymys levisi 30 kertaa naapurilta, parven
  keskiarvo nousi lähes nollasta lähes yhteen ja laski takaisin.
- Väsymys ennen/uudelleen painettaessa 0,407/0,407; kahdeksan sekunnin
  tauon jälkeen 0,055.
- Kvintin vaihe-eron keskimääräinen kosini vapaana 0,009,
  kytkettynä 0,9997. Suuren terssin kytketyssä kokeessa 0,960.
  Tritonuksen vaihekorjaus 0 Hz.
- Kaikki 32 presetiä, lohkokoon riippumattomuus myös uusien ilmiöiden kanssa,
  6 ääntä, automaatio, hiljeneminen ja äärellinen ulostulo 8–384 kHz.
- 0.3.0:n kaikki 28 presetiä renderöitiin ennen ja jälkeen tämän
  muutoksen samalla G++-kääntäjällä. 1,33 s stereon PCM-hash
  (myös morfi/tiheys/tahdistus muutettuna keskellä) vastasi
  kaikissa 28 kokeessa bitilleen 0.3.0:aa Ilmiöt=0.
- ASan- ja UBSan-ajot läpäisty (vuototunnistus pois, ympäristö ei tue sitä). MP3-tiedostot dekoodattu; korkein huippu -3,4 dBFS.
- Uusi tilan tallennus ja vanhojen tilojen migraatio lisätty
  RenderTestiin. Windows CI kääntää pluginin ja ajaa headless SwarmTestin.

Rajaukset: vaihepreferenssejä on kaksi, ei mielivaltaista ryhmien
lukumäärää. Ilmiöt-vireen ja kiihtymyksen kynnykset ovat kokeellisia;
matemaattista kriittisyyttä ei ole osoitettu. Täydessä polyfoniassa
ja suurella Ilmiöt/Tahdistus-arvolla uusi verkko kuormittaa CPU:ta
enemmän kuin 0.3.0. Paras käytännön kompromissi voi olla 8–16 mehiläistä
ääntä kohti. DAW:ssa mitattava käyttökuorma ja uusi parvinäkymä
täytyy varmistaa oikeassa hostissa.

## Myöhemmin, kuuntelun jälkeen

Kokeiltavissa ovat muuttuvien vaihepreferenssien syntyminen täysin
paikallisesti (ilman kahta valmista temperamenttia), nuottien välinen
kiihtymysviestintä ja yksilöiden hitaasti oppiva verkosto. Ei uusia
nuppeja ennen kuin nykyisistä on kuuntelukokemuksia.
