# Parven elämä — 0.3.0 (kokeiluhaara)

25.12.2026. Tavoite on tehdä Mehiläispesän ydinajatuksesta entistä kiinnostavampi:
yksittäiset surinaoskillaattorit ovat myös toistensa naapureita. Parvi voi muuttaa
itse käyttäytymistään. Ei uusia erillisiä synteesimoottoreita, modulaatiomatriisia
tai efektipaneeleita, vaan neljä automoitavaa nuppia parvinäkymän alla.

## Soittaminen ja kokeilu

| Säädin | 0 % | Sopiva ensimmäinen kokeilu | 100 % |
|---|---|---|---|
| Yhteisö | Vanha yksilöllinen lento | 60–80 %, Lento 50–70 %, Sisällä 50 % | Vahva yhteinen lentosuunta ja kuningattarien vastaukset |
| Tahdistus | Vapaa vaihe | 15–40 %, Hajonta 15–35 %, 12–20 mehiläistä | Saman lajin oskillaattorit voivat lukittua lähes yhdeksi ääneksi |
| Kenno | Ei ylimääräisiä onteloresonansseja | 40–70 %, Sisällä 60–100 % | Voimakas neljän resonanssin väri |
| Siivet | Alkuperäinen surinan aaltomuoto | 40–80 %, esim. kimalainen tai ampiainen | Kaksi epäsymmetristä siiveniskua jaksoa kohti |

Kaikki neljä ovat oletuksena nollassa ja mukana morfipäissä. Pesä–Instrumentti
vaimentaa yhteislennon ja kuningattarien viestittelyn vaikutusta, sekä vähentää
Siivet-nupin vaikutusta, muttei estä tahdistusta. Taustapesä säilyy pesämäisenä
liukusäätimen asennosta riippumatta (Taustapesän oma määrä voi silti morfautua).
Kuuloketila on edelleen erillinen kuunteluvalinta.

MIDI: pitch bend ±2 puoliaskelta; modulaatiopyörä (CC1) lisää enintään 75
prosenttiyksikköä Tahdistusta, summa rajoitetaan sataan prosenttiin. Sustain
(CC64) pitää vapautetut nuotit soimassa. Uudet MIDI-ohjaimet ovat koko parvelle
yhteisiä, eivät MPE:tä.

## Miksi juuri nämä ratkaisut?

### Yhteislento

Lisätään aiempaan itsenäiseen liikkeeseen yhteinen hitaasti kiertävä tavoite ja
kolme paikallista voimaa: naapureita kohti vetäytyminen, nopeuksien yhdenmukaistaminen
ja aivan läheltä väistäminen. Naapuruus tarkistetaan noin 375 kertaa sekunnissa
(ohjaussilmukka noin 3 kHz), samalla kun ääni renderöityy näytetasolla. Voimat
ovat rajattuja, jotta kokonaisuus ei sinkoile hallitsemattomasti. Tämä on boids-
henkinen tyylittely, ei tarkka biologinen simulaatio. Parvet ovat nuottikohtaisia;
taustapesällä on oma yhteinen liike, kevyemmällä vahvuudella.

### Äänellinen tahdistuminen

Tavallisessa supersawissa oskillaattorit pysyvät irti toisistaan. Kuramoto-
henkisessä mallissa jokaisen oskillaattorin vaihetta verrataan saman nuotin
ja lajin keskimääräiseen vaiheeseen. Jos vaihe on jäljessä, hetkelliseen
taajuuteen lisätään pieni korjaus; jos edellä, vähennetään. Kytkentäkerroin
hengittää hitaasti (0,4–1,0) ja suurin taajuuskorjaus ennen säädinkertoimia
on min(30 Hz, 9 % oskillaattorin hetkellisestä taajuudesta). Vaiheita ei
nollata. Koherenssin kasvaessa yhteisen summan vahvistusta pienennetään, jotta
lukittuminen ei aiheuta pelkkää voimakkuuspiikkiä.

Mielenkiintoisin alue on vapaan huojunnan ja vahvan lukittumisen välissä.
Hajonta ja Vihaisuus siirtävät tätä rajaa. Laajat detunet tai korkeammat
sävelkorkeudet voivat estää täyden lukittumisen. Mittaamme koherenssin R:n
(vaihevektorien keskiarvon pituus, 0–1) saman lajin ja nuotin ryhmissä.
R ei mittaa äänen musiikillista laatua.

### Kuningattarien vuorovaikutus

Vanha piippaus ja kvaakkaus saavat nyt yhteyden toisiinsa. Parillisen indeksin
kuningatar lähettää pitkän kutsun; sen päättyessä levossa oleva parittoman
indeksin kuningatar voi vastata 120–480 ms:n kuluttua. Todennäköisyys riippuu
Yhteisöstä ja liukusäätimestä. Vahvalla Yhteisöllä vastaaja voi odottaa kutsua
levossa autonomisen kvaakkauksen sijaan. Tämä tuottaa vaihtelevan
kutsun ja vastauksen, ei valmista rytmikuviota eikä eläimen äänen kopiota.

### Kennon sointi ja siiveniskut

Kennossa on neljä vaimennettua kaistanpäästöresonanssia (178, 317, 583, 1040 Hz),
Q-arvot 4–7 ja oikealle kanavalle pieni taajuussiirto. Kaistat normalisoidaan
ja sekoitetaan kuivaan signaaliin. Sisällä-nuppi kasvattaa kennon vaikutusta.
Tuloksena on kuvitteellinen pesän väritys, ei impulssivaste mitatusta pesästä.

Siivet lisää nykyiseen BLEP-korjattuun aaltoon toisen leveydeltään ja
vaihesijainniltaan hiukan muuttuvan pulssin; parametrien lajiriippuvuus
saa kimalaisen, hyttysen ja muut lajit värittymään eri tavoin. Molemmat
ovat tarkoituksellisesti synteettisiä kokeiluja. Ei äänitallenteita eikä
näytepohjaista synteesiä.

## Muut tekniset korjaukset

- Tiheyttä automoidessa mehiläisten tulo ja poistuminen vaimennetaan asteittain.
  Oskillaattorin taajuus sekä aaltomuotojen suhteet pehmennetään myös lajia vaihtamalla.
- Pesä–Instrumentti-liuku muuttaa kuuluvia sijainteja rikkomatta taustalla
  jatkuvaa fyysistä lentorataa. Parvinäkymä käyttää kuultua sijaintia.
- Doppler käyttää radiaalista nopeutta ja vaimentuu instrumentin puolella.
- Taustapesän huminan satunnaispäivitys ei enää riipu hostin lohkon pituudesta.
- Ohjaustaajuus, AM, DC-esto, äänenvoimakkuuden ja delayn pehmennys skaalautuvat
  näytteenottotaajuuden mukaan. ITD-puskuri pidennetty 256 näytteeseen (384 kHz).
- Aiempi Villapaita-alipäästö, kaiku ja ulostulon turvaketju säilyvät. Kirjaston
  submoduuliin ei tehty muutoksia.
- Tallennetuissa vanhoissa tiloissa puuttuvat uudet parametrit asetetaan
  nollaan. Vanhat parametrien ID:t ja 22 presetin indeksit säilyvät. Vanhojen
  soundien renderöinti ei ole bittitarkasti sama yleisten DSP-korjausten vuoksi.
- Uudet presetit 22–27 lisätty aiempien perään. Käyttöliittymän parvinäkymä on
  aiempaa matalampi neljän uuden nupin vuoksi.

## MP3-kuuntelukokeet

Kaikki on renderöity tämän haaran Engine.h:lla ja kirjaston turvaketjulla:
48 kHz stereo, sama testinuotti MIDI 57 ja Kuulokkeet päällä. Kaikilla demoilla
on sama jälkivahvistus sekä lyhyet alku- ja loppuhäivytykset. Ei ulkoista
äänigeneraattoria tai muuta musiikkia. Aloita kohtuullisella kuunteluvoimakkuudella.

| Demo | Kuunneltava kohta |
|---|---|
| [01-yhteinen-lento.mp3](../samples/parven-elama/01-yhteinen-lento.mp3) | 0–8 s itsenäinen lento, 8,5–16,5 s Yhteisö 95 %. Sama lähtötila. |
| [02-tahdistus.mp3](../samples/parven-elama/02-tahdistus.mp3) | 0–3 s vapaa parvi, 3–12 s nousu täyteen tahdistukseen, 14–17 s paluu. Hajonta 13 %. |
| [03-kuningattaret.mp3](../samples/parven-elama/03-kuningattaret.mp3) | 20 s Kuningattarien kuoro. Diagnostiikka laski 15 vastaanotettua vastauslaukaisua. |
| [04-kenno-ja-siivet.mp3](../samples/parven-elama/04-kenno-ja-siivet.mp3) | 0–6 s perusääni, 6,5–12,5 s Siivet 95 %, 13–19 s samat siivet + Kenno 100 %. Sama lähtötila. |
| [05-muodonmuutos.mp3](../samples/parven-elama/05-muodonmuutos.mp3) | 0–2 s villi lento, 2–10 s morfi instrumentiksi, 13–21 s takaisin pesään. |

Toistaminen ilman JUCEa:

```sh
g++ -O2 -std=c++17 -ISource -Ilib/kirjasto/include tools/render_swarm.cpp -o render_swarm
./render_swarm demos
for wav in demos/*.wav; do ffmpeg -i "$wav" -c:a libmp3lame -b:a 128k "${wav%.wav}.mp3"; done
```

## Testaus

```sh
g++ -O2 -std=c++17 -ISource -Ilib/kirjasto/include tests/SwarmTest.cpp -o SwarmTest
./SwarmTest
```

Ajetut moottoritestit: 28 tehdaspresetin ääni ja huippuarvo, 7 vuorovaikutus-
laukaisua 12 s:n kuningatarajossa, pedaali ja panic, PCM:n äärellisyys,
6 äänen polyfonia, morfi/tiheys/MIDI/ITD-automaatio ja release-tausta
8/44,1/48/96/192/384 kHz:n näytteenottotaajuuksilla. Erillisessä taustapesä-
testissä 17 ja 512 näytteen lohkoilla erotus oli 0, samoin liukusäädintä
verrattaessa asennoissa 0 ja 1. Tahdistuskokeessa R kasvoi noin 0,20:stä
0,99:ään. MP3:t dekoodattiin ja huiput jäivät alle -3,5 dBFS.

CI: Windows-rakennus ajaa jatkossa SwarmTestin CTestillä ennen artefaktin
pakkausta. JUCE-tason RenderTestiin lisätty uuden tilan tallennuksen ja
vanhan tilan latauksen tarkistukset; nämä vaativat erillisen JUCE-ajon
(MH_BUILD_TESTS=ON). Käyttöliittymän ulkoasu ja DAW:n automaatio varmistettava
oikeassa hostissa. Käytännön CPU-kuormaa, hyönteisten luonnonmukaisuutta ja
soundien miellyttävyyttä ei voi päätellä pelkästä moottoritestistä.

## Seuraavaksi kuuntelun perusteella

- Eri lajien roolien voimakkuuksien hienosäätö, etenkin kuningattarien vuoropuhelu.
- Pieni visualisointi tahdistumisesta ja kutsuista (ei tarpeen ennen kuuntelukokeita).
- Jos tahdistus on liian helppo saada täysin lukkoon, hienosäädetään säätökäyrää
  eikä lisätä uutta parametria.
