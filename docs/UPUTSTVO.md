# Uputstvo za korištenje

Kratka verzija ovog uputstva je i u aplikaciji, na ekranu **Uputstvo**.

Da odmah vidiš kako izgleda popunjen plan, izaberi **Plan > Otvori primjer**. Cijene u primjeru su izmišljene. Na svoj plan se vraćaš preko **Plan > Otvori moj plan**.

Za prvi prijedlog su dovoljna tri koraka: grad, prevoz, pa ekran Putovanja. Red na vrhu ekrana kaže koji je sljedeći.

## 1. Dodaj gradove

Na ekranu **Gradovi** izaberi grad iz kataloga ili upiši naziv. Država i koordinate se popune same. Upiši okvirnu cijenu noćenja i pritisni **Dodaj**.

Kolona **Stanje** pokazuje šta gradu još nedostaje, npr. „Nedostaje povratak".

Na svim ekranima za unos važi isto: dok je označen prvi red **+ Novi unos**, dodaješ novi zapis. Klikom na drugi red ga otvaraš, pa ga možeš izmijeniti ili obrisati.

Grad van kataloga možeš dodati ručno. Ako želiš da se vidi na karti, uključi **Prikaži koordinate** i upiši geografsku širinu i dužinu.

## 2. Unesi prevoz

Na ekranu **Prevoz** izaberi grad i vrstu, pa upiši datum, cijenu i dodatne troškove (npr. kofer). Svaki grad treba bar jedan polazak i jedan povratak. Dok je uključeno **Dodaj i povratak istom rutom**, oba se unose odjednom.

- Kad promijeniš smjer, polazište i odredište se zamijene.
- Aerodrom upiši s kodom, npr. `Berlin BER`. Tako karta zna tačno mjesto.
- Svoj grad promijeni u **Postavkama**, pa će se nuditi kao polazište.

## 3. Smještaj

Dovoljna je okvirna cijena iz koraka 1. Ako upoređuješ konkretne hotele, unesi ih na ekranu **Smještaji**. Oni tada zamjenjuju okvirnu cijenu.

## 4. Lokalni prevoz

Na ekranu **Lokalni prevoz** unesi kako stižeš od aerodroma ili stanice do smještaja.

| Polje | Primjer |
|---|---|
| Stanica | `BER` (prazno: vrijedi za svaku) |
| Smještaj | konkretan hotel ili „Bilo koji smještaj" |
| Linija | `559` ili `559 + U7` |
| Cijena | 10,00 |
| Vožnja i čekanje | u minutama |
| Broj prevoznih sredstava | popuni se iz linije: `559 + U7` su dva |
| Vrijedi za | oba smjera, samo dolazak ili samo odlazak |

Tabelu možeš sortirati po cijeni, čekanju i broju prevoznih sredstava, s prvim i drugim kriterijem.

## 5. Uporedi putovanja

Ekran **Putovanja** spaja sve polaske i povratke istog grada. Ukupno je:

karte + dodatni troškovi + cijena noćenja × broj noćenja + lokalni prevoz u oba smjera

- **Ograniči datume** uključuje najraniji polazak i najkasniji povratak.
- **Budžet** 0 znači bez ograničenja.
- **Svi smještaji** prikazuje svaki smještaj kao poseban prijedlog. Inače se uzima najjeftiniji.
- **Lokalni prevoz biraj po** određuje koji transfer aplikacija uzima kad ih ima više.
- Poslije kucanja vrijednosti pritisni **Pretraži**. Liste i kvadratići djeluju odmah.

Desno je kartica izabranog putovanja. **PDF izvještaj** je snima, a **Dodaj u omiljena** čuva putovanje u planu.

## 6. Karta i kalendar

**Karta**: klik na prijedlog lijevo crta rutu, puna linija je polazak, a isprekidana povratak. Povlačenjem pomjeraš kartu, točkićem zumiraš. Sporne granice (Kosovo i Krim) su isprekidane. Klik na grad bira njegov najjeftiniji prijedlog. **Pokreni animaciju** prikazuje put korak po korak. Ako je grad van Evrope, linija izlazi s karte u njegovom smjeru.

**Kalendar**: plavo su polasci, narandžasto povratci, a zelena traka je trajanje izabranog putovanja. Klik na dan ispisuje sve opcije tog dana.

## 7. Pošalji plan nekome

U meniju **Izvoz i uvoz** izaberi **Kopiraj kod plana** ili **Kopiraj kod izabranog putovanja**, pa kod zalijepi u poruku. Primalac izabere **Uvezi iz koda**, zalijepi cijelu poruku i izabere gdje da snimi plan. Njegov postojeći plan se ne mijenja.

## Čuvanje i datoteke

Svaka izmjena se odmah upisuje u otvoreni plan, pa nema dugmeta „Sačuvaj". Pri sljedećem pokretanju otvara se isti plan.

- **Novi plan** pravi praznu datoteku.
- **Sačuvaj plan kao** pravi kopiju i nastavlja rad u njoj. Tako isprobaš drugu varijantu, a stara ostane.
- **Otvori moj plan** otvara tvoj osnovni plan.
- **Izvoz i uvoz** snima prevoz ili rezultate kao CSV, tabelu koju otvara Excel. Izmijenjeni CSV s prevozom možeš uvesti nazad; uvoz dodaje nove zapise i ne briše postojeće.

Red koji već postoji u planu se pri uvozu preskače. CSV za uvoz ima kolone odvojene sa `;`:

```
city;direction;type;from;to;date;price_eur;extra_eur;note
Berlin;outbound;plane;Sarajevo SJJ;Berlin BER;2027-04-09;59,00;25,00;kofer
Berlin;return;bus;Berlin ZOB;Sarajevo;2027-04-14;75,00;0,00;
```

`direction` je `outbound` ili `return`, a `type` je `plane`, `bus`, `train`, `ship` ili `other`.

## Uklanjanje programa

Pokreni `Uninstall.cmd` u folderu programa (obično `C:\Program Files\Flight Planner`) ili otvori Settings → Apps u Windowsu. Planovi ostaju u `%LOCALAPPDATA%\FlightPlannerNatID`, pa ih obriši ručno ako ti više ne trebaju.
