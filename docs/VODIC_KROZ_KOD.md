# Vodič kroz kod

Ovaj vodič se čita uz otvoren kod. Ide datoteku po datoteku, redom kojim jedna zavisi od druge, i za svaku funkciju kaže šta radi, zašto postoji i na šta treba paziti. Isječci su prepisani iz koda.

**Kako čitati**

- Prvi put pročitaj dijelove 1, 2 i 3. Poslije njih znaš gdje se šta nalazi.
- Zatim otvori datoteku u Visual Studiju i ovdje njeno poglavlje.
- Na kraju svakog većeg poglavlja je **Provjeri se**: pitanja na koja bi trebalo da znaš odgovor bez gledanja.
- Dio 14 su pitanja za odbranu s kratkim odgovorima.

**Sadržaj**

1. [Šta aplikacija radi](#1-šta-aplikacija-radi)
2. [Kako je kod podijeljen](#2-kako-je-kod-podijeljen)
3. [Jedan klik od početka do kraja](#3-jedan-klik-od-početka-do-kraja)
4. [Osnove C++ i natID-a koje se stalno ponavljaju](#4-osnove-c-i-natid-a-koje-se-stalno-ponavljaju)
5. [Podaci i obračun bez GUI-a](#5-podaci-i-obračun-bez-gui-a)
6. [Baza](#6-baza)
7. [PlanStore, centar aplikacije](#7-planstore-centar-aplikacije)
8. [Pokretanje, prozor i meni](#8-pokretanje-prozor-i-meni)
9. [Ekrani za unos](#9-ekrani-za-unos)
10. [Putovanja, karta, kalendar i uputstvo kao ekrani](#10-putovanja-karta-kalendar-i-uputstvo-kao-ekrani)
11. [Crtanje](#11-crtanje)
12. [Resursi, prevodi, CMake, testovi i setup](#12-resursi-prevodi-cmake-testovi-i-setup)
13. [Gdje se šta mijenja](#13-gdje-se-šta-mijenja)
14. [Pitanja za odbranu](#14-pitanja-za-odbranu)

---

# 1. Šta aplikacija radi

Flight Planner poredi povratna putovanja. Korisnik unese:

- **gradove** koje razmatra i okvirnu cijenu noćenja,
- **prevoz**: polaske i povratke s datumima i cijenama,
- po želji **smještaje** i **lokalni prevoz** od aerodroma do smještaja.

Aplikacija za svaki grad spoji svaki polazak sa svakim povratkom i izračuna koliko cijelo putovanje košta:

```
ukupno = karte + dodatni troškovi + cijena noćenja × broj noćenja + lokalni prevoz
```

Primjer iz `example.db`: polazak 10.04. za 29,99 + 18,00 EUR, povratak 14.04. za 64,00 + 25,00 EUR, hostel 39,00 EUR i voz FEX 4,40 EUR u oba smjera.

| Stavka | Račun | EUR |
|---|---|---|
| Karte | 29,99 + 64,00 | 93,99 |
| Dodatni troškovi | 18,00 + 25,00 | 43,00 |
| Smještaj | 4 × 39,00 | 156,00 |
| Lokalni prevoz | 2 × 4,40 | 8,80 |
| **Ukupno** | | **301,79** |

To je prvi red na ekranu Putovanja. Karta, kalendar, PDF, CSV i kod za dijeljenje samo prikazuju ili prenose iste podatke.

---

# 2. Kako je kod podijeljen

Glavno pravilo: **svaki dio poznaje samo dijelove ispod sebe.**

```
 main.cpp, Application.h                          pokretanje
        |
 MainWindow   MenuBar   ToolBar   DialogSettings   DialogCode
        |                                          prozor, meni, datoteke
 MainView (SideBar + Pages)
        |
 ViewTrips  ViewCities  ViewTransports  ViewStays  ViewTransfers
 ViewMap  ViewCalendar  ViewGuide                  ekrani
        |                            |
        |              TripPainter  MapPainter  CalendarPainter  GuidePainter
        |                            |             crtanje
        |                         Drawing.h        boje i pomoćne funkcije
        |
 PlanStore                                         otvoren plan, filter, izbor
    |          |            |            |
 Database  TripPlanner  PlaceCatalog  ShareCode  Csv
    |          |            |            |
 Model.h, Format                                   podaci i pretvaranja
```

Šta time dobijamo:

- **Obračun ne zna za prozore.** Donja dva reda nemaju nijednu GUI kontrolu, pa ih `tests/CoreTests.cpp` provjerava bez pokretanja aplikacije.
- **SQL je samo u `Database.cpp`.** Ako se promijeni tabela, znaš gdje da gledaš.
- **Ekrani se međusobno ne poznaju.** Svi čitaju iz `PlanStore`-a i on ih obavijesti kad se nešto promijeni.
- **Crtanje je odvojeno od miša i prozora**, pa se ista kartica crta na ekranu i u PDF-u.

### Sve datoteke na jednom mjestu

| Datoteka | Uloga | Dio |
|---|---|---|
| `Model.h` | strukture podataka | 5.1 |
| `Format` | datumi, novac, tekst | 5.2 |
| `TripPlanner` | spajanje i obračun putovanja | 5.3 |
| `PlaceCatalog` | gradovi i aerodromi s koordinatama | 5.4 |
| `Csv` | izvoz i uvoz tabela | 5.5 |
| `ShareCode` | plan kao kratak tekst | 5.6 |
| `Database` | SQLite | 6 |
| `PlanStore` | otvoren plan i obavještavanje ekrana | 7 |
| `main.cpp`, `Application.h` | pokretanje | 8.1 |
| `MainWindow.h`, `MenuBar.h`, `ToolBar.h`, `MenuIDs.h` | prozor, meni, datoteke | 8 |
| `MainView.h`, `SideBar.h` | lijeva traka i promjena ekrana | 8.5 |
| `DialogSettings.h`, `DialogCode.h` | dijalozi | 8.6 |
| `TextTable.h` | tabela s podacima iz memorije | 9.1 |
| `Page.h`, `CityItemsPage.h` | zajednički dio ekrana | 9 |
| `ViewCities.h`, `ViewTransports.h`, `ViewStays.h`, `ViewTransfers.h` | ekrani za unos | 9 |
| `ViewTrips.h`, `ViewMap.h`, `ViewCalendar.h`, `ViewGuide.h` | ekrani za pregled | 10 |
| `Drawing.h` | boje i male funkcije za crtanje | 11.1 |
| `TripPainter`, `CalendarPainter`, `MapPainter`, `GuidePainter` | crtanje | 11 |

Zašto su neke klase samo u `.h`? Ekrani su male klase koje koristi samo jedna druga datoteka, pa je praktičnije da su na jednom mjestu. Tako su pisani i natID primjeri. Veći kod koji koristi više datoteka ima `.h` (šta postoji) i `.cpp` (kako radi).

---

# 3. Jedan klik od početka do kraja

Najlakši način da se razumije cjelina je pratiti jedan klik. Korisnik je na ekranu Prevoz popunio formu i kliknuo **Dodaj**.

1. **`EditPage`** (`Page.h`): dugme `_btnAdd` pozove `saveForm(0)`. Nula znači "novi zapis".
2. **`ViewTransports::saveForm`**: pročita polja, napravi `Transport`, provjeri ga funkcijom `check`. Ako je uključeno "Dodaj i povratak", napravi i drugi `Transport`.
3. **`PlanStore::save`**: proslijedi zapis bazi.
4. **`Database::save`**: izračuna sljedeći ID, izvrši `INSERT` u transakciji. Plan je u tom trenutku **već na disku**.
5. **`PlanStore::reload`**: ponovo učita cijeli plan iz baze i pošalje događaj `Data`.
6. Svi ekrani koji su se prijavili dobiju `Data` i ponovo napune svoje tabele. Kalendar dobije nove opcije.
7. **`PlanStore::search`**: pozove `TripPlanner::plan`, dobije nova putovanja i pošalje `Trips`, pa `Selection`.
8. Tabela putovanja se napuni, a kartica i karta nacrtaju izabrano putovanje.
9. Kontrola se vrati u `EditPage`, koji iznad tabele ispiše da je zapis dodan.

Ekran Prevoz ne zna da karta postoji. On samo kaže `PlanStore`-u "snimi ovo".

Zbog koraka 4 nema dugmeta "Sačuvaj": svaka izmjena je odmah u datoteci. "Sačuvaj kao" pravi kopiju plana pod drugim imenom i otvara je.

---

# 4. Osnove C++ i natID-a koje se stalno ponavljaju

Ovo je kratak podsjetnik. Kad u kodu naiđeš na nešto od ovoga, vrati se ovdje.

### Lambda i `std::function`

Lambda je funkcija napisana na mjestu gdje treba. U uglastim zagradama je ono što joj treba izvana.

```cpp
_btnSearch.onClick([this]() { search(); });
```

Čita se: "kad se dugme klikne, pozovi `search()` **ovog** objekta". `[this]` omogućava pristup članovima klase. `[fn, extension]` kopira te dvije promjenljive, a `[&store]` pamti referencu.

`std::function<void(td::INT4)>` je promjenljiva u koju stane bilo koja funkcija koja prima `td::INT4` i ne vraća ništa. Koristi se kad jedna klasa treba pozvati nešto što ne poznaje. Primjer: `SideBar` ne zna šta su ekrani, samo pozove `_onSelected(page)`.

### `const`, `&` i `*`

- `const City& city`: čitam originalni objekat bez kopiranja i ne mijenjam ga.
- `City& city`: funkcija će promijeniti original.
- `const City* city`: može biti i `nullptr`, tj. "nema ga". Zato se poslije `findByID` uvijek provjerava.
- `const` iza funkcije (`int x() const`): funkcija ne mijenja objekat.

### `enum class`

Skup imenovanih vrijednosti. Za razliku od običnog `enum`-a, ne pretvara se sam u broj, pa kompajler javi grešku ako zamijeniš `Direction` i `TransportKind`. Kad broj stvarno treba (za bazu ili padajuću listu), piše se `static_cast<int>(kind)`.

### Anonimni `namespace { }`

Na vrhu `.cpp` datoteka. Sve u njemu vidi samo ta datoteka. Tu su konstante i pomoćne funkcije koje niko drugi ne treba.

### `constexpr`

Konstanta poznata već pri kompajliranju. Imena konstanti počinju s `c`: `cMaxAmount`, `cPi`.

### Destruktor koji čisti za sobom (RAII)

Objekat u destruktoru oslobodi ono što je zauzeo. Zato u kodu nema ručnog brisanja:

- `dp::Transaction` u destruktoru poništi izmjene ako nije pozvan `commit()`,
- `dp::IStatementPtr` sam oslobodi SQL naredbu,
- `std::unique_ptr<gui::Shape>` sam obriše oblik,
- `std::ofstream` sam zatvori datoteku.

### `virtual`, `override` i `= 0`

`virtual` funkciju izvedena klasa može zamijeniti. `override` kaže kompajleru "ovo zamjenjuje funkciju iz osnovne klase", pa javi grešku ako se potpis ne poklapa. `= 0` znači da je izvedena klasa **mora** napisati. natID na taj način poziva naš kod: `onDraw`, `onResize`, `onClick`, `onActionItem`.

### Lista inicijalizacije

```cpp
ViewStays(PlanStore& store)
: CityItemsPage(store, ...)
, _price(td::decimal2)
, _gl(7, 4)
{
```

Dio između `:` i `{` pravi članove prije nego što počne tijelo konstruktora. Članovi se prave **redoslijedom kojim su napisani u klasi**. Zato je u `MainWindow` `_store` napisan prije `_view`: ekrani ga koriste čim nastanu.

### natID pojmovi

| Pojam | Značenje |
|---|---|
| `td::String` | tekst u UTF-8; `c_str()` daje običan `const char*` |
| `td::INT4` | cijeli broj od 4 bajta, isto što i `int` |
| `td::Date` | datum; razlika i poređenje rade kao s brojevima |
| `td::Variant` | vrijednost čiji se tip zna tek pri radu, koristi je baza i tabela |
| `gui::Window` | prozor |
| `gui::View` | sadržaj koji sadrži kontrole i raspored |
| `gui::Canvas` | površina po kojoj sami crtamo |
| `gui::GridLayout` | raspored u redove i kolone |
| `gui::GridComposer` | puni `GridLayout` red po red |
| `gui::HorizontalLayout` | kontrole u jednom redu; `appendSpacer()` je opruga koja gura ostalo udesno |
| `tr("kljuc")` | tekst na izabranom jeziku |
| `":map"` | resurs s ID-em `map` iz `main.xml` |

`GridComposer` se čita kao tabela na ekranu:

```cpp
gc.appendRow(_lblPrice) << _price << _lblNote << _note;   // četiri ćelije u jednom redu
gc.appendRow(_table, 0);                                  // 0 = zauzmi sve kolone
```

### Zašto drugi `tr` negdje ima `gui::` ispred

Unutar klase izvedene iz natID kontrole može se pisati `tr(...)`. U običnim klasama (`TripPainter`) i u listi inicijalizacije, prije nego što osnovna klasa nastane, piše se `gui::tr(...)`. Rezultat je isti.

---

# 5. Podaci i obračun bez GUI-a

## 5.1. `Model.h`: strukture podataka

Datoteka samo opisuje podatke. Nema prozora, baze ni računanja.

### Novac

```cpp
using Cents = td::INT4;
// Najveci pojedinacni iznos (20.000 EUR): ni godinu dana nocenja ne prelazi opseg INT4
constexpr Cents cMaxAmount = 2000000;
```

`Cents` je samo drugo ime za `td::INT4`. 59,90 EUR se čuva kao `5990`.

Zašto ne `double`? Računar decimalne brojeve čuva u binarnom obliku, a 0,10 tamo nema tačan zapis, kao što 1/3 nema tačan decimalni zapis. Pri sabiranju se pojave iznosi poput 0,30000000000000004. Cijeli broj centi tu grešku nema, a i poređenje `==` radi ispravno.

Najveći dozvoljen iznos je 20.000 EUR. Tako ni 365 noćenja po najvećoj cijeni ne prelazi najveći `INT4` (oko 2,1 milijarde): 365 × 2.000.000 = 730.000.000.

### Vrste

```cpp
enum class Direction : td::INT4 { Outbound = 0, Return };
enum class TransportKind : td::INT4 { Plane = 0, Bus, Train, Ship, Other };
enum class TransferKind : td::INT4 { Bus = 0, Metro, Tram, Train, Taxi, Walk, Other };
enum class TransferUse : td::INT4 { Both = 0, Arrival, Departure };

constexpr int cTransportKinds = 5;
constexpr int cTransferKinds = 7;
constexpr int cTransferUses = 3;
```

Vrijednosti se u bazu upisuju kao broj (`Plane` = 0, `Bus` = 1...). Zato se **redoslijed ne smije mijenjati**: stari planovi bi odjednom imali autobuse umjesto aviona. Nova vrsta se dodaje na kraj ili prije nego što se planovi počnu koristiti.

Konstante `cTransportKinds` itd. govore koliko vrijednosti ima. Koriste se da se provjeri da li je broj iz tuđeg koda ili datoteke u rasponu.

### Zapisi

```cpp
struct Transport
{
    td::INT4 id = 0;
    td::INT4 cityID = 0;
    Direction direction = Direction::Outbound;
    TransportKind kind = TransportKind::Plane;
    td::String origin;
    td::String destination;
    td::Date date;
    Cents price = 0;
    Cents extra = 0;            // prtljag, sjediste, rezervacija...
    td::String note;

    Cents total() const { return price + extra; }
};
```

- `id` je broj zapisa u bazi. **`id == 0` svuda znači "još nije snimljen" ili "nema ga".**
- `cityID` povezuje prevoz s gradom, isto kao strani ključ u bazi.
- Vrijednosti iza `=` su početne, pa novi `Transport` nikad nema slučajan sadržaj.
- `total()` je u strukturi jer se računa samo iz njenih polja.

`City`, `Stay` i `Transfer` rade isto. Kod `Transfer` obrati pažnju na dvije oznake "vrijedi za sve": `stayID == 0` (bilo koji smještaj) i prazan `station` (bilo koja stanica).

### Omiljeno putovanje

```cpp
struct Favorite
{
    td::INT4 outboundID = 0;
    td::INT4 returnID = 0;
    td::INT4 stayID = 0;

    bool operator==(const Favorite& f) const
    {
        return outboundID == f.outboundID && returnID == f.returnID && stayID == f.stayID;
    }
};
```

Putovanje se ne snima u bazu, jer se uvijek iznova računa. Zato se omiljeno pamti kao **tri ID-a** koja ga jednoznačno određuju: polazak, povratak i smještaj. `operator==` nam dozvoljava da napišemo `a == b`.

### `PlanData` i `findByID`

`PlanData` je cijeli plan: pet vektora, po jedan za svaku tabelu.

```cpp
template <typename T>
const T* findByID(const std::vector<T>& items, td::INT4 id)
{
    for (const auto& item : items)
        if (item.id == id)
            return &item;
    return nullptr;
}
```

`template` znači da kompajler sam napravi verziju za `City`, `Transport`, `Stay`... Uslov je samo da tip ima polje `id`. Bez šablona bismo istu petlju pisali četiri puta.

## 5.2. `Format`: datumi, novac i tekst

Sve funkcije su u `namespace fmt`, pa se zovu npr. `fmt::money(...)`.

### Datum kao broj dana

```cpp
int fmt::dayNumber(const td::Date& date)
{
    const std::chrono::year_month_day day(std::chrono::year(date.getYear()), std::chrono::month(static_cast<unsigned>(date.getMonth())),
                                          std::chrono::day(static_cast<unsigned>(date.getDay())));
    return static_cast<int>(std::chrono::sys_days(day).time_since_epoch().count());
}
```

Vraća broj dana od 1.1.1970. Broj noćenja je tada obično oduzimanje, i ne moramo misliti o dužini mjeseca, prestupnoj godini ni prelasku u novu godinu: 02.01.2027. minus 30.12.2026. daje 3. Račun radi `std::chrono` iz C++20.

### Čitanje datuma

```cpp
bool fmt::parseDate(const std::string& text, td::Date& date)
{
    int year = 0, month = 0, day = 0;
    char rest = 0;
    const std::string value = trim(text);
    if (std::sscanf(value.c_str(), "%4d-%2d-%2d%c", &year, &month, &day, &rest) != 3 &&
        std::sscanf(value.c_str(), "%2d.%2d.%4d%c", &day, &month, &year, &rest) < 3)
        return false;
    if (rest != 0 && rest != '.')
        return false;
    if (year < 1901 || year > 4000 || month < 1 || month > 12 || day < 1)
        return false;
    td::Date parsed(year, month, day);
    if (parsed.getDay() != day)     // td::Date bi 31.2. tiho pretvorio u 28.2.
        return false;
    date = parsed;
    return true;
}
```

Prihvata `2027-04-09` i `9.4.2027.`. Redoslijed provjera:

1. `sscanf` pokuša prvi oblik, pa drugi. `%4d` znači "broj od najviše 4 cifre". Vraća koliko je vrijednosti pročitao.
2. `rest` uhvati znak iza datuma. Dozvoljena je samo tačka na kraju, pa se `2027-04-09abc` odbija.
3. Provjeri se raspon.
4. `td::Date` bi 31.2. sam ispravio u 28.2. Zato se poredi dan prije i poslije: ako se promijenio, datum ne postoji.

`date` i `shortDate` pišu datum za prikaz, a `isoDate` oblik `GGGG-MM-DD` za bazu i CSV. U tom obliku abecedni redoslijed je isti kao vremenski, pa baza može sortirati po tekstu.

### Ispis novca

```cpp
std::string number(Cents cents, bool groupThousands)
{
    const bool negative = cents < 0;
    long long value = negative ? -static_cast<long long>(cents) : cents;
    std::string whole = std::to_string(value / 100);
    if (groupThousands)
        for (int pos = static_cast<int>(whole.size()) - 3; pos > 0; pos -= 3)
            whole.insert(static_cast<size_t>(pos), 1, thousandsSign);
    char decimals[4];
    std::snprintf(decimals, sizeof(decimals), "%c%02d", decimalSign, static_cast<int>(value % 100));
    return (negative ? "-" : "") + whole + decimals;
}
```

- `value / 100` su euri, `value % 100` centi.
- Petlja ide od kraja broja i na svaka tri mjesta umetne znak za hiljade.
- `%02d` dopuni jednocifrene cente nulom: 5 centi postaje `,05`.

`money` dodaje " EUR" i znak za hiljade, a `amount` ih izostavlja, jer se koristi u CSV-u i u računu na kartici.

`setLanguage` mijenja samo znakove u brojevima: engleski `1,234.50`, francuski `1 234,50`, ostali `1.234,50`. **Datum je na svim jezicima dd.mm.gggg**, jer natID polje za datum uvijek koristi taj oblik. Kad bi tabela pisala drugačije od polja, 05/03 bi moglo značiti dva različita dana.

### Čitanje novca

`parseMoney` se koristi pri uvozu CSV-a. Problem je što `1.234` može biti hiljadu dvjesta trideset četiri, a `1.23` jedan i 23 centa. Pravilo je u ovom redu:

```cpp
const bool hasDecimals = lastSign != std::string::npos && value.size() - lastSign - 1 <= 2;
```

Posljednja tačka ili zarez je decimalni znak **samo ako iza nje stoje jedna ili dvije cifre**. Sve ostale tačke i zarezi se preskaču kao znak za hiljade. Slovo ili minus prekida čitanje, pa se neispravan red ne uveze.

### Poređenje naziva

```cpp
std::string fmt::fold(const td::String& text)
{
    const std::string source(text.c_str());
    std::string result;
    for (size_t i = 0; i < source.size();)
    {
        std::string letter = source.substr(i, letterLength(static_cast<unsigned char>(source[i])));
        i += letter.size();
        if (letter.size() == 1)
            letter[0] = static_cast<char>(std::tolower(static_cast<unsigned char>(letter[0])));
        else
            for (const LetterGroup& group : cLetters)
                if (std::strstr(group.variants, letter.c_str()))
                    letter = group.base;
        result += letter;
    }
    return trim(result);
}
```

`fold` pretvara "BEČ" i "bec" u isti tekst. Da bi se razumjela petlja, treba znati kako radi UTF-8: slovo `b` zauzima jedan bajt, a `č` dva. Prvi bajt govori dužinu, i to računa `letterLength`. Petlja uzima slovo po slovo:

- jedan bajt: `tolower`,
- više bajtova: traži se u tabeli `cLetters`; ako je npr. u grupi za `c`, zamijeni se s `c`.

`words` podijeli tekst na riječi, `containsAll` provjeri da li su sve tražene riječi prisutne, a `samePlace` to uradi u oba smjera:

```cpp
bool fmt::samePlace(const td::String& a, const td::String& b)
{
    const std::vector<std::string> first = words(fold(a));
    const std::vector<std::string> second = words(fold(b));
    return containsAll(first, second) || containsAll(second, first);
}
```

Zato su "BER" i "Berlin BER" ista stanica, a "Berlin ZOB" i "Berlin BER" nisu. To je potrebno da se lokalni prevoz s aerodroma pronađe i kad je naziv upisan kraće.

### Skraćivanje teksta

```cpp
td::String fmt::clip(const td::String& text, size_t nBytes)
{
    std::string value(text.c_str());
    if (value.size() <= nBytes)
        return text;
    size_t end = nBytes;
    while (end > 0 && (static_cast<unsigned char>(value[end]) & 0xC0) == 0x80)
        --end;
    return td::String(value.substr(0, end).c_str());
}
```

U bazu ide najviše 200 bajtova. Kad bismo odsjekli tačno na 200, mogli bismo presjeći `č` na pola i dobiti neispravan znak. Svaki "nastavak" UTF-8 slova počinje bitovima `10`; to provjerava `(bajt & 0xC0) == 0x80`. Petlja se vraća unazad dok ne dođe do početka slova.

## 5.3. `TripPlanner`: obračun

Najvažniji dio aplikacije. Klasa ima samo `static` funkcije: ne pamti ništa, nego iz podataka i filtera uvijek izračuna isti rezultat. Zato se lako testira.

- `TripFilter` su uslovi pretrage, tačno ono što je na ekranu Putovanja.
- `Trip` je jedan rezultat s cijelim računom. Sadrži **kopije** grada, prevoza i smještaja, a ne pokazivače, pa ostaje ispravan i kad korisnik u međuvremenu obriše original.
- `CityStatus` broji šta je za grad uneseno.
- `NextStep` je sljedeći korak koji korisnik treba uraditi.

### `plan`: četiri petlje

```cpp
std::vector<Trip> TripPlanner::plan(const PlanData& data, const TripFilter& filter)
{
    std::vector<Trip> trips;
    for (const City& city : data.cities)
    {
        if (filter.cityID != 0 && city.id != filter.cityID)
            continue;
        const std::vector<Stay> stays = staysForCity(data, city, filter.allStays);

        for (const Transport& out : data.transports)
        {
            if (out.cityID != city.id || out.direction != Direction::Outbound)
                continue;
            if (filter.useEarliest && out.date < filter.earliest)
                continue;

            for (const Transport& back : data.transports)
            {
                if (back.cityID != city.id || back.direction != Direction::Return)
                    continue;
                if (filter.useLatest && back.date > filter.latest)
                    continue;
                const int nights = nightsBetween(out, back);
                if (nights < 0 || nights < filter.minNights || nights > filter.maxNights)
                    continue;

                for (const Stay& stay : stays)
                {
                    Trip trip = makeTrip(city, out, back, stay, nights);
                    if (filter.useTransfers)
                        addTransfers(trip, data, filter);
                    if (filter.maxCost == 0 || trip.total <= filter.maxCost)
                        trips.push_back(trip);
                }
            }
        }
    }
    sort(trips, filter.sortBy);
    return trips;
}
```

Čitaj ga izvana prema unutra:

1. **Gradovi.** Ako je u filteru izabran jedan, ostali se preskaču (`continue`).
2. **Polasci** u taj grad, koji nisu prije najranijeg datuma.
3. **Povratci** iz njega, koji nisu poslije najkasnijeg datuma. Ovdje se računa broj noćenja i odbacuje sve izvan granica, uključujući povratak prije polaska.
4. **Smještaji.** Za svaku kombinaciju napravi se `Trip`, doda lokalni prevoz i provjeri budžet.

Budžet je posljednji jer se ukupna cijena zna tek na kraju.

Ovo je "gruba sila": isprobavaju se sve kombinacije, pa se najbolja sigurno ne može propustiti. Broj koraka za grad je polasci × povratci × smještaji. S 10 polazaka, 10 povrataka i 5 smještaja to je 500 kombinacija, što računar završi prije nego što korisnik primijeti.

### `staysForCity`: koji smještaji ulaze u račun

Tri slučaja:

| Stanje | Šta se koristi |
|---|---|
| nema unesenih smještaja | jedan "smještaj" s ID-em 0 i okvirnom cijenom grada |
| ima ih, "Svi smještaji" je isključeno | samo najjeftiniji |
| ima ih, "Svi smještaji" je uključeno | svi, svaki daje posebno putovanje |

Prvi slučaj omogućava da se prijedlog dobije čim postoji grad i prevoz.

### `makeTrip` i `addTransfer`

`makeTrip` popuni `Trip` i izračuna trošak bez lokalnog prevoza. `vehicles` počinje od 2, jer su polazak i povratak već dva prevozna sredstva. `addTransfer` doda cijenu, čekanje i broj vozila jedne vožnje. `addTransfers` ga pozove najviše dva puta: za dolazak i za odlazak.

### `bestTransfer`: izbor lokalnog prevoza

```cpp
const Transfer* TripPlanner::bestTransfer(const PlanData& data, td::INT4 cityID, td::INT4 stayID,
                                          const td::String& station, bool forArrival,
                                          TransferSort first, TransferSort second)
{
    const TransferUse wrongUse = forArrival ? TransferUse::Departure : TransferUse::Arrival;
    const Transfer* best = nullptr;
    for (const auto& t : data.transfers)
    {
        if (t.cityID != cityID || t.use == wrongUse)
            continue;
        if (t.stayID != 0 && t.stayID != stayID)
            continue;
        if (!t.station.isEmpty() && !fmt::samePlace(t.station, station))
            continue;
        if (!best || transferLess(t, *best, first, second))
            best = &t;
    }
    return best;
}
```

Prvo se odbace oni koji ne odgovaraju: drugi grad, pogrešan smjer, drugi smještaj, druga stanica. Od preostalih se pamti najbolji do sada (`best`). Pokazivač pokazuje na element u `data.transfers`, pa se ništa ne kopira. Ako nijedan ne odgovara, ostaje `nullptr`.

Dolazak i odlazak se biraju odvojeno, jer možeš sletjeti na jedan aerodrom, a poletjeti s drugog.

### `transferLess`: poređenje po dva kriterija

```cpp
bool TripPlanner::transferLess(const Transfer& a, const Transfer& b, TransferSort first, TransferSort second)
{
    if (sortKey(a, first) != sortKey(b, first))
        return sortKey(a, first) < sortKey(b, first);
    if (sortKey(a, second) != sortKey(b, second))
        return sortKey(a, second) < sortKey(b, second);
    // Oba kriterija su ista: jeftiniji, pa brzi, pa prvi uneseni
    if (a.price != b.price)
        return a.price < b.price;
    if (a.totalMinutes() != b.totalMinutes())
        return a.totalMinutes() < b.totalMinutes();
    return a.id < b.id;
}
```

Vraća `true` ako je `a` bolji od `b`. Prvo se poredi prvi kriterij; samo ako su isti, gleda se drugi. Primjer s kriterijima "cijena, zatim čekanje":

| | Cijena | Čekanje |
|---|---|---|
| autobus X7 + U7 | 4,40 | 14 |
| voz FEX | 4,40 | 12 |

Cijena je ista, pa pobjeđuje FEX jer se kraće čeka. Na kraju se poredi ID, da rezultat bude uvijek isti i kad je sve drugo jednako.

`sortKey` izabrani kriterij pretvori u broj. Postoje dvije funkcije s istim imenom, jedna za `Transfer`, druga za `Trip`. Kompajler ih razlikuje po parametrima (to se zove preklapanje, *overloading*). Za najduži boravak se vraća `-t.nights`: sortira se od manjeg ka većem, pa negativan broj okrene redoslijed.

### `sort`

```cpp
void TripPlanner::sort(std::vector<Trip>& trips, TripSort sortBy)
{
    // stable_sort: putovanja koja su po svemu ista zadrzavaju redoslijed
    std::stable_sort(trips.begin(), trips.end(), [sortBy](const Trip& a, const Trip& b)
    {
        if (sortKey(a, sortBy) != sortKey(b, sortBy))
            return sortKey(a, sortBy) < sortKey(b, sortBy);
        // Pri istoj vrijednosti prednost ima jeftinije, zatim duze, pa ranije putovanje
        if (a.total != b.total)
            return a.total < b.total;
        if (a.nights != b.nights)
            return a.nights > b.nights;
        return a.outbound.date < b.outbound.date;
    });
}
```

Treći parametar je lambda koja kaže da li `a` ide prije `b`. `std::stable_sort` čuva prethodni redoslijed jednakih elemenata, pa redovi u tabeli ne skaču bez razloga.

### `cityStatus` i `nextStep`

`cityStatus` prebroji polaske, povratke i ispravne parove. Iz toga ekran Gradovi u koloni Stanje napiše npr. "Nedostaje povratak". `nextStep` odlučuje šta piše u traci "Korak 1 od 3".

**Provjeri se**

- Zašto je `Trip` kopija, a ne skup pokazivača?
- Šta se desi ako grad nema nijedan smještaj?
- Zašto se budžet provjerava posljednji?
- Zašto se za najduži boravak vraća negativan broj?

## 5.4. `PlaceCatalog`: gradovi i aerodromi

Katalog je tekstualna datoteka `res/data/places.csv` s 410 mjesta. Jedan red je jedno mjesto:

```
C;Beč;Vienna,Wien;AT;48.2085;16.3721
A;VIE;Beč;AT;48.1103;16.5697
```

`C` je grad s drugim nazivima, a `A` aerodrom s gradom kojem pripada.

### `load`

Čita red po red, podijeli ga po `;` i napravi `Place`. Dvije stvari vrijedi zapamtiti:

- `lat.imbue(std::locale::classic())` kaže da je decimalni znak tačka. Na računaru s bosanskim postavkama bi se `48.2085` inače moglo pročitati kao 48.
- Svi nazivi se unaprijed "folduju" u `keys`, da pretraga ne mora to raditi svaki put.

### `find`

```cpp
const Place* PlaceCatalog::find(const td::String& text) const
{
    const std::string key = fmt::fold(text);
    if (key.empty())
        return nullptr;
    for (const auto& place : _places)
        if (std::find(place.keys.begin(), place.keys.end(), key) != place.keys.end())
            return &place;

    // IATA kod kao posebna rijec, npr. "Berlin BER". Mora biti napisan velikim slovima.
    const std::vector<std::string> rawWords = fmt::words(text.c_str());
    for (const Place& place : _places)
        if (place.isAirport && std::find(rawWords.begin(), rawWords.end(), place.name.c_str()) != rawWords.end())
            return &place;

    // Naziv grada unutar duzeg naziva, npr. "Berlin Hauptbahnhof"
    const std::vector<std::string> textWords = fmt::words(key);
    for (const auto& place : _places)
    {
        if (place.isAirport)
            continue;
        for (const std::string& name : place.keys)
            if (fmt::containsAll(textWords, fmt::words(name)))
                return &place;
    }
    return nullptr;
}
```

Tri pokušaja, od najsigurnijeg ka najslobodnijem:

1. cijeli tekst je tačno naziv, drugi naziv ili kod: "Wien", "VIE",
2. kod aerodroma je jedna od riječi: "Berlin BER". Mora biti velikim slovima, da obična riječ ne bude slučajno prepoznata kao kod,
3. ime grada je dio dužeg teksta: "Berlin Hauptbahnhof".

Redoslijed je bitan: "Berlin BER" mora naći aerodrom, a ne grad Berlin.

### `regionOf`

Vraća dio svijeta na osnovu koordinata. Karta prikazuje samo Evropu, pa se za New York mora znati da avion treba otići lijevo. Podjela je gruba i radi s nekoliko poređenja, a koordinate smo koristili umjesto države da bi radilo i za gradove koje korisnik sam upiše. Granica Afrike i Azije je kosa linija niz Crveno more.

## 5.5. `Csv`: izvoz i uvoz

CSV je obična tekstualna tabela: jedan red je jedan zapis, a polja su odvojena s `;`. Otvaraju je Excel i LibreOffice.

`writeRow` upisuje jedan red. `cBom` su tri bajta na početku datoteke po kojima Excel zna da je tekst UTF-8; bez njih umjesto `č` prikaže pogrešne znakove.

### Navodnici

Šta ako napomena sadrži `;`? Polje se tada stavi u navodnike, a navodnik unutar polja se udvostruči:

```
Beč; "VIE"      postaje      "Beč; ""VIE"""
```

To radi `quote`, a `split` radi obrnuto:

```cpp
std::vector<std::string> csv::split(const std::string& line)
{
    std::vector<std::string> fields(1);
    bool quoted = false;
    for (size_t i = 0; i < line.size(); ++i)
    {
        const char ch = line[i];
        if (quoted)
        {
            if (ch != '"')
                fields.back() += ch;
            else if (i + 1 < line.size() && line[i + 1] == '"')
                fields.back() += line[++i];
            else
                quoted = false;
        }
        else if (ch == '"')
            quoted = true;
        else if (ch == ';')
            fields.emplace_back();
        else
            fields.back() += ch;
    }
    return fields;
}
```

`quoted` pamti da li smo unutar navodnika. Unutar njih `;` je običan znak. Dva navodnika zaredom su jedan navodnik iz teksta (`++i` preskoči drugi).

### `readTransports`

Za svaki red redom provjeri: broj polja, vrstu, smjer, datum i iznose. Ako nešto ne valja, **broj reda** se upiše u `badLines` i ide se dalje. Korisnik poslije vidi tačno koji redovi nisu uvezeni, a ispravni jesu.

Rezultat su `ImportedTransport` zapisi s **nazivom** grada, ne ID-em, jer ID u tuđem planu može biti nešto drugo.

`writeTrips` prima funkciju `translate`, pa CSV ne mora znati za natID prevode. U testovima se može dati bilo koja druga funkcija.

## 5.6. `ShareCode`: plan kao tekst za poruku

Cilj je da se plan pošalje kao tekst koji se zalijepi u poruku: `PLAN1-AAZQcm...`. Jedno putovanje ima oko 200 znakova, a cijeli primjer (6 gradova, 17 prevoza) oko 1200.

Ideja ima tri koraka:

```
podaci  --Writer-->  bajtovi  --toText-->  slova koja prolaze kroz svaku aplikaciju
```

### Korak 1: mali brojevi zauzimaju malo mjesta

```cpp
void number(long long value)
{
    unsigned long long rest = value < 0 ? static_cast<unsigned long long>(-value) * 2 - 1
                                        : static_cast<unsigned long long>(value) * 2;
    while (rest > 127)
    {
        _bytes += static_cast<char>((rest & 127) | 128);
        rest >>= 7;
    }
    _bytes += static_cast<char>(rest);
}
```

`INT4` bi uvijek zauzeo 4 bajta, a većina brojeva je mala. Zato svaki bajt nosi 7 bitova broja, a osmi bit znači "ima još". Broj 5 zauzme jedan bajt, 5900 dva.

Prvi red rješava negativne brojeve: 0, -1, 1, -2, 2 postaju 0, 1, 2, 3, 4. Paran broj je pozitivan, neparan negativan.

Primjer za 200 (poslije množenja s 2 je 400, binarno `11 0010000`):

| Bajt | Sadržaj | Značenje |
|---|---|---|
| 1 | `1 0010000` | donjih 7 bitova, ima još |
| 2 | `0 0000011` | gornji bitovi, kraj |

### Korak 2: isti tekst se piše jednom

`Writer::text` pamti sve tekstove. "Sarajevo SJJ" se pojavljuje deset puta, ali se cijeli upiše samo prvi put, a kasnije se upiše njegov redni broj. Nula znači "slijedi novi tekst".

### Korak 3: bajtovi u slova (Base64)

Bajt može imati 256 vrijednosti, i mnoge od njih se ne mogu poslati porukom. Zato se koriste 64 sigurna znaka. 64 = 2⁶, znači svaki znak nosi 6 bitova:

```
3 bajta = 24 bita = 4 znaka po 6 bitova
```

```cpp
std::string toText(const std::string& bytes)
{
    std::string text;
    int buffer = 0, nBits = 0;
    for (const char byte : bytes)
    {
        buffer = (buffer << 8) | static_cast<unsigned char>(byte);
        nBits += 8;
        while (nBits >= 6)
        {
            nBits -= 6;
            text += cAlphabet[(buffer >> nBits) & 63];
        }
        buffer &= 63;                       // ostaju samo jos neupisani biti
    }
    if (nBits > 0)
        text += cAlphabet[(buffer << (6 - nBits)) & 63];
    return text;
}
```

`buffer` je međuspremnik u kojem se bitovi skupljaju. `<< 8` napravi mjesto za novi bajt, `| byte` ga upiše. Čim ima barem 6 bitova, uzme se gornjih 6 (`>> nBits`), a `& 63` ostavi samo njih. `toBytes` radi obrnuto i stane na prvom znaku koji nije iz abecede, pa kod smije biti usred poruke.

### Provjera da kod nije oštećen

`checkSum` izračuna broj koji zavisi od svakog bajta i njegovog mjesta. Upiše se na kraj. Pri čitanju se izračuna ponovo; ako je neko odsjekao ili pogrešno prepisao kod, brojevi se ne slažu i `decode` vraća `false`.

### `Reader`: ne vjeruj tuđim podacima

Kod dolazi od druge osobe, pa se svaki broj provjerava:

```cpp
int number(int minValue, int maxValue)
{
    const long long value = number();
    if (value < minValue || value > maxValue)
        _ok = false;
    return _ok ? static_cast<int>(value) : minValue;
}
```

Poslije prve greške `_ok` ostaje `false`, sve dalje vraća bezopasne vrijednosti, a petlje `for (size_t n = in.count(); n > 0 && in.isOk(); --n)` se prekidaju. `decode` prepiše rezultat u `plan` tek na samom kraju, pa neispravan kod ništa ne pokvari.

### ID-evi

U kodu se ne šalju ID-evi iz baze, nego **redni brojevi** (`positionOf`): "prevoz pripada trećem gradu". Primalac pravi novu praznu bazu u kojoj ID-evi kreću od 1, pa su redni brojevi ujedno i novi ID-evi.

**Provjeri se**

- Zašto kod ima prefiks `PLAN1-`? (Po njemu se nađe u poruci, a broj je verzija zapisa.)
- Koliko bajtova zauzme broj 100? (Dva: 100 × 2 = 200, a to je više od 127.)
- Šta se desi ako neko pošalje pola koda?

---

# 6. Baza

## 6.1. Tabele: `res/data/schema.sql`

Plan je jedna SQLite datoteka. Za SQLite ne treba server: cijela baza je jedan `.db` fajl.

| Tabela | Sadržaj |
|---|---|
| `plan_info` | broj verzije, po njemu se prepoznaje naš plan |
| `city` | gradovi |
| `transport` | polasci i povratci, `city_id` pokazuje na grad |
| `stay` | smještaji |
| `transfer` | lokalni prevoz |
| `favorite` | omiljena putovanja, tri ID-a kao zajednički ključ |

```sql
CREATE TABLE transport (
    id INTEGER PRIMARY KEY,
    city_id INTEGER NOT NULL,
    direction INTEGER NOT NULL,         -- 0 polazak, 1 povratak
    kind INTEGER NOT NULL,              -- 0 avion, 1 autobus, 2 voz, 3 brod, 4 drugo
    origin TEXT NOT NULL,
    destination TEXT NOT NULL,
    travel_date TEXT NOT NULL,
    price INTEGER NOT NULL,
    extra INTEGER NOT NULL,
    note TEXT NOT NULL,
    FOREIGN KEY (city_id) REFERENCES city (id));
```

Iznosi su cijeli brojevi (centi), datumi tekst `GGGG-MM-DD`. Indeksi na kraju datoteke ubrzavaju traženje po gradu.

Aplikacija ne pravi tabele sama. `tools/make_plans.py` iz ove šeme napravi `empty.db` i `example.db`, a novi plan je kopija praznog.

## 6.2. `Database`: čitanje

```cpp
bool Database::loadStays(std::vector<Stay>& stays)
{
    dp::IStatementPtr stat(_db->createStatement(
        "SELECT id, city_id, name, night_price, note FROM stay ORDER BY city_id, night_price, id"));
    Stay stay;
    dp::Columns cols(stat->allocBindColumns(5));
    cols << "id" << stay.id << "city_id" << stay.cityID << "name" << stay.name
         << "night_price" << stay.nightPrice << "note" << stay.note;
    if (!stat->execute())
        return failed(stat);
    while (stat->moveNext())
        stays.push_back(stay);
    return true;
}
```

Isti obrazac kao u predavanju `04_SQLwCpp`:

1. `createStatement` pripremi SQL.
2. `allocBindColumns(5)` rezerviše mjesto za pet kolona.
3. `cols << "id" << stay.id ...` **veže** kolonu za promjenljivu. Još ništa nije pročitano.
4. `execute` pokrene upit.
5. Svaki `moveNext` pročita sljedeći red i **sam upiše vrijednosti u vezane promjenljive**. Vraća `false` kad redova više nema.
6. `push_back` doda kopiju u vektor.

Zato je `Stay stay;` napravljen jednom, prije petlje: baza ga puni iznova u svakom krugu.

Vrste se ne mogu vezati direktno jer su `enum class`. U `loadTransports` se pročitaju u `td::INT4`, pa pretvore sa `static_cast`. Datum se čita kao tekst i pretvara s `fmt::parseDate`.

`load` pročita sve u privremeni `loaded`, a u `data` ga prepiše samo ako je sve uspjelo.

## 6.3. Pisanje

```cpp
bool Database::writeStay(const char* sql, const Stay& stay)
{
    TextParam name(stay.name), note(stay.note);
    td::INT4 cityID = stay.cityID, id = stay.id;
    Cents price = stay.nightPrice;
    dp::IStatementPtr stat(_db->createStatement(sql));
    dp::Params par(stat->allocParams());
    par << cityID << name.value() << price << note.value() << id;
    return run(stat);
}
```

Vrijednosti se **ne lijepe u SQL tekst**. Na njihovom mjestu je `?`, a šalju se odvojeno kao parametri. Dvije koristi:

- naziv `Hotel 'Kod Đure'` ne može pokvariti naredbu,
- niko ne može kroz polje ubaciti svoj SQL (*SQL injection*).

`INSERT` i `UPDATE` imaju isti redoslijed parametara, s ID-em na kraju, pa ih izvršava ista funkcija:

```cpp
bool Database::save(Stay& stay)
{
    if (!_db)
        return false;
    if (stay.id != 0)
        return writeStay("UPDATE stay SET city_id=?, name=?, night_price=?, note=IFNULL(?,'') WHERE id=?", stay);
    stay.id = nextID("SELECT id FROM stay ORDER BY id DESC LIMIT 1");
    return stay.id != 0 &&
        writeStay("INSERT INTO stay (city_id, name, night_price, note, id) VALUES (?,?,?,IFNULL(?,''),?)", stay);
}
```

`id != 0` znači izmjenu. Inače se nađe sljedeći ID i upiše u `stay.id` (zato je parametar `Stay&`, a ne `const`), da pozivalac zna koji je zapis nastao.

### `IFNULL(?,'')`

Kolone su `NOT NULL`. natID prazan tekst šalje bazi kao `NULL`, pa je snimanje grada bez napomene u početku padalo s "NOT NULL constraint failed: city.note". `IFNULL(?,'')` znači: ako je stigao `NULL`, upiši prazan tekst.

### `TextParam`

`td::Variant` za tekst mora unaprijed znati koliko mjesta treba. `TextParam` napravi parametar od 200 bajta i skrati duži tekst funkcijom `clip`. Klasa postoji da se to ne ponavlja za svako polje.

### `nextID`

Uzme najveći postojeći ID i doda 1. Prazna tabela daje 1. Koristi se `ORDER BY id DESC LIMIT 1`, jer `MAX(id)` u praznoj tabeli vraća `NULL`.

## 6.4. Transakcije

```cpp
bool Database::run(dp::IStatementPtr& stat)
{
    dp::Transaction tr(_db);
    if (!stat->execute())
        return failed(stat);                        // destruktor transakcije vraca staro stanje
    if (tr.commit())
        return true;
    _db->getErrorStr(_error);
    return false;
}
```

Transakcija znači "sve ili ništa". `dp::Transaction` je počne u konstruktoru. `commit()` je potvrdi. Ako izađemo iz funkcije bez toga, destruktor vrati staro stanje.

Najviše se vidi kod brisanja grada, gdje se izvršava pet naredbi:

```cpp
bool Database::removeCity(td::INT4 id)
{
    return executeWithID({
        "DELETE FROM favorite WHERE outbound_id IN (SELECT id FROM transport WHERE city_id=?)",
        "DELETE FROM transfer WHERE city_id=?",
        "DELETE FROM stay WHERE city_id=?",
        "DELETE FROM transport WHERE city_id=?",
        "DELETE FROM city WHERE id=?" }, id);
}
```

Redoslijed je bitan: prvo omiljena putovanja, jer se do njih dolazi preko prevoza koji još postoji, pa prevoz, i na kraju grad. Kad bi treća naredba pala, bez transakcije bi ostao grad s pola obrisanih podataka.

## 6.5. Otvaranje plana

`Database::open` prvo poveže **novu** bazu i pročita `plan_info`. Tek ako je to ispravan plan, zamijeni staru (`_db = pDB`). Ako korisnik izabere pogrešnu datoteku, stari plan ostaje otvoren.

Vitičaste zagrade usred funkcije nisu greška: naredba (`stat`) mora biti oslobođena prije nego što se oslobodi baza, a blok joj ograniči život.

**Provjeri se**

- U kojem trenutku `stay` dobije vrijednosti iz baze?
- Zašto se u SQL piše `?`?
- Šta uradi destruktor transakcije?

---

# 7. `PlanStore`, centar aplikacije

`PlanStore` drži otvoreni plan, filter, rezultate i izbor. Svi ekrani dobiju referencu na **isti** objekat.

## 7.1. Obavještavanje (obrazac Observer)

```cpp
enum class Change { Plan, Data, Trips, Selection, City };
```

```cpp
void PlanStore::notify(Change change)
{
    for (const auto& listener : _listeners)
        listener(change);
}
```

Ekran se u konstruktoru prijavi s `addListener` i preda funkciju. `notify` ih sve redom pozove. `PlanStore` ne zna ko sluša, a ekrani ne znaju jedan za drugog.

| Događaj | Kad | Ko najviše koristi |
|---|---|---|
| `Plan` | otvoren je drugi plan, stari ID-evi ne vrijede | forme se isprazne |
| `Data` | promijenili su se podaci | tabele za unos, kalendar, karta |
| `Trips` | nova lista putovanja | tabela putovanja, lista kod karte |
| `Selection` | izabrano drugo putovanje | kartica, karta, kalendar |
| `City` | izabran je drugi grad za unos | padajuće liste s gradovima |

## 7.2. Otvaranje

```cpp
bool PlanStore::openPlan(const td::String& fileName)
{
    if (!exists(fileName) || !_db.open(fileName))
        return false;
    _fileName = fileName;
    _selected = -1;
    _currentCity = 0;
    _filter.cityID = 0;             // ID grada iz starog plana ovdje nista ne znaci
    _data = PlanData();
    _trips.clear();
    notify(Change::Plan);
    return reload();
}
```

Redoslijed je važan: prvo se očisti sve staro i pošalje `Plan`, pa se tek onda učitavaju novi podaci. Kad bi forma zadržala stari ID, "Sačuvaj izmjenu" bi promijenilo pogrešan zapis u novom planu.

`createPlan` kopira predložak (`empty.db` ili `example.db`) i otvori kopiju. `savePlanAs` kopira trenutni plan.

## 7.3. `reload` i `search`

```cpp
bool PlanStore::reload()
{
    if (!_db.load(_data))
        return false;
    if (!city(_currentCity))        // grad je obrisan ili je plan tek otvoren
        _currentCity = _data.cities.empty() ? 0 : _data.cities.front().id;
    notify(Change::Data);
    search();
    return true;
}
```

Poslije svake izmjene učita se cijeli plan. Moglo bi se mijenjati samo ono što je dodano, ali ovako su podaci u memoriji **uvijek isti kao u bazi**, a plan je mali.

```cpp
void PlanStore::search()
{
    const bool hadSelection = selectedTrip() != nullptr;
    const Favorite oldKey = hadSelection ? selectedTrip()->key() : Favorite();
    _trips.clear();
    for (const Trip& trip : TripPlanner::plan(_data, _filter))
        if (!_favoritesOnly || isFavorite(trip))
            _trips.push_back(trip);

    // Isto putovanje ostaje izabrano ako i dalje postoji, inace se bira prvo
    _selected = _trips.empty() ? -1 : 0;
    if (hadSelection)
        for (size_t i = 0; i < _trips.size(); ++i)
            if (_trips[i].key() == oldKey)
                _selected = static_cast<int>(i);
    notify(Change::Trips);
    notify(Change::Selection);
}
```

Prije nove pretrage zapamti se ključ izabranog putovanja (tri ID-a). Poslije se traži isto putovanje, da korisniku izbor ne pobjegne na prvi red svaki put kad promijeni filter.

## 7.4. Snimanje

U `PlanStore.h` su redovi poput:

```cpp
bool save(City& city) { return _db.save(city) && reload(); }
```

`&&` ne računa desnu stranu ako je lijeva `false`. Znači: učitaj ponovo samo ako je snimanje uspjelo.

Polazak i povratak se snimaju zajedno. Ako drugi ne uspije, prvi se obriše:

```cpp
bool PlanStore::save(Transport& outbound, Transport& inbound)
{
    if (!_db.save(outbound))
        return false;
    if (!_db.save(inbound))
    {
        _db.removeTransport(outbound.id);
        return false;
    }
    return reload();
}
```

`hasSame` traži prevoz sa svim istim podacima, jer bi dva ista reda samo udvostručila prijedloge. Koristi ga ekran Prevoz i uvoz iz CSV-a.

`importTransports` za svaki red nađe grad po nazivu ili ga napravi iz kataloga, pa doda prevoz. `reload` se poziva jednom, na kraju, a ne za svaki red.

## 7.5. Kod za dijeljenje

`planCode` upiše cijeli plan. `tripCode` napravi mali plan samo s izabranim putovanjem: jedan grad, dva prevoza i, ako postoje, smještaj i lokalni prevoz.

`createFromCode` napravi **novu** datoteku i u nju upiše primljene zapise. Tako tuđi plan nikad ne pregazi tvoj. ID se postavi na 0, pa `Database::save` dodijeli 1, 2, 3..., što se poklapa s rednim brojevima iz koda.

## 7.6. Putanje

```cpp
fs::path toPath(const td::String& fileName)
{
    return fs::path(reinterpret_cast<const char8_t*>(fileName.c_str()));
}
```

Tekst u natID-u je UTF-8, a Windows bi običan `char*` protumačio po svojim postavkama, pa se folder `Đorđe` ne bi našao. `char8_t` izričito kaže "ovo je UTF-8".

`dataFolder` vraća mjesto za korisničke podatke, koje je na svakom sistemu drugačije. `#if defined(_WIN32)` se rješava pri kompajliranju: u program uđe samo grana za taj sistem.

`copyPlan` poslije kopiranja doda dozvolu za pisanje. Predložak je u `Program Files`, gdje može biti samo za čitanje.

**Provjeri se**

- Koja se dva događaja pošalju kad korisnik klikne drugi red u tabeli putovanja? (Samo jedan: `Selection`.)
- Zašto se poslije snimanja ponovo čita cijela baza?
- Zašto primljeni plan ide u novu datoteku?

---

# 8. Pokretanje, prozor i meni

## 8.1. `main.cpp` i `Application.h`

```cpp
int main(int argc, const char* argv[])
{
    Application app(argc, argv);
    td::String language = app.getProperties()->getValue("translation", "BA");
    language.toUpper();                     // verzija 0.1 je cuvala mala slova
    // Jezik koji nije u DevRes.xml
    const std::string supported = " BA EN DE FR SE LV ";
    if (supported.find(" " + std::string(language.c_str()) + " ") == std::string::npos)
        language = "BA";
    fmt::setLanguage(language);
    app.init(language);
    // natID nema zapis brojeva za svedski i latvijski, pa oni koriste isti kao bosanski
    if (language == td::String("SE") || language == td::String("LV"))
        mu::getMainThreadRegionals()->update(language.c_str(), ',', '.');
    return app.run();
}
```

1. `Application app(argc, argv)` pokrene natID.
2. `getProperties()->getValue("translation", "BA")` pročita sačuvani jezik; `"BA"` je vrijednost ako još ništa nije sačuvano.
3. Provjeri se da je jezik podržan. Razmaci oko `" BA EN ..."` su tu da se traži cijela riječ.
4. `fmt::setLanguage` postavi znakove u brojevima, a `app.init` učita prevode.
5. Švedski i latvijski nemaju natID zapis brojeva, pa im se zada isti kao bosanskom.
6. `app.run()` pokrene petlju događaja i vrati se tek kad se program zatvori.

`Application` ima jednu ulogu: natID ga pita koji je početni prozor (`createInitialWindow`), a on napravi `MainWindow`.

## 8.2. `MainWindow.h`

Glavni prozor sadrži sve ostalo:

```cpp
PlanStore _store;           // prije ekrana, jer ga oni koriste
MenuBar _menuBar;
ToolBar _toolBar;
MainView _view;
```

Redoslijed članova je redoslijed nastanka, a obrnut redoslijed nestanka. `_store` mora nastati prije ekrana i nestati poslije njih.

Konstruktor postavi naslov, meni, traku i sadržaj, otvori posljednji plan i pokrene prvu pretragu.

### Koji plan se otvara

`openLastPlan` pokuša plan zapamćen u postavkama. Ako ga više nema, `openStandardPlan` otvori `plan.db` u folderu korisnika, a pri prvom pokretanju ga napravi iz praznog predloška. `rememberPlan` zapiše putanju svaki put kad se plan promijeni.

### Dijalozi za datoteke

natID dijalog **ne čeka** odgovor na mjestu poziva. Predamo mu funkciju koju pozove kad korisnik završi. Zato `askSave` prima `fn`:

```cpp
void askSave(DlgID dlgID, const char* titleKey, const char* pattern, const char* defaultName,
             const std::function<void(const td::String&)>& fn)
{
    const char* extension = pattern + 1;        // "*.db" -> ".db"
    gui::SaveFileDialog::show(this, tr(titleKey), { { describeType(pattern), pattern } }, static_cast<td::UINT4>(dlgID),
                              [fn, extension](gui::FileDialog* pDlg)
    {
        if (pDlg->getStatus() == gui::FileDialog::Status::OK)
            fn(withExtension(pDlg->getFileName(), extension));
    }, defaultName);
}
```

Primjer poziva se čita: "pitaj za naziv, a kad ga dobiješ, napravi plan". `askSave` doda nastavak ako nedostaje, pa ostali kod o tome ne misli. `pattern + 1` preskoči zvjezdicu: od `"*.db"` ostaje `".db"`.

### Meni i alatna traka

```cpp
bool onActionItem(gui::ActionItemDescriptor& aiDesc) override
{
    const auto [menuID, firstSubMenuID, lastSubMenuID, actionID] = aiDesc.getIDs();
    switch (menuID)
    {
        case cMenuApp:
            if (actionID == cActSettings)
                showSettings();
            return true;
        case cMenuPlan:
            onPlanAction(actionID);
            return true;
        case cMenuView:
            if (actionID >= 1 && actionID <= static_cast<int>(PageID::Count))
                _view.showPage(static_cast<PageID>(actionID - 1));
            return true;
        case cMenuExchange:
            onExchangeAction(actionID);
            return true;
        case cMenuHelp:
            if (actionID == cActGuide)
                _view.showPage(PageID::Guide);
            else
                gui::getApplication()->showDefaultAbout(static_cast<td::UINT4>(DlgID::About), tr("about"));
            return true;
    }
    return false;
}
```

Svaka stavka menija ima dva broja iz `MenuIDs.h`: kojem meniju pripada i koja je radnja. **Alatna traka šalje iste brojeve kao meni**, pa se ista stvar ne piše dvaput. Redak s uglastim zagradama (`const auto [menuID, ...]`) raspakuje četiri vrijednosti odjednom.

Funkcija vraća `true` kad je akcija obrađena.

### CSV i PDF

`writeCsv` otvori datoteku i pozove funkciju koja u nju piše. Na kraju provjeri `file.fail()`, jer upis može pasti i na pola, npr. kad je disk pun.

`writePDF` prvo obriše staru datoteku. natGUI ponekad sam doda još jedan `.pdf`, pa se tada datoteka preimenuje u naziv koji je korisnik izabrao.

### Uvoz iz koda

1. `showPasteCode` otvori `DialogCode`.
2. Na OK se pozove `onClick`, a on pročita plan iz dijaloga.
3. `savePlanFromCode` pita gdje da se snimi.
4. `createFromCode` napravi novi plan.

`cleanFileName` ukloni znakove koje Windows ne dozvoljava u nazivu datoteke, jer naziv plana dolazi od druge osobe.

`isDialogOpen` sprečava da se isti dijalog otvori dva puta.

## 8.3. `MenuBar.h` i `MenuIDs.h`

`MenuBar` napravi pet podmenija. Broj stavki se zada unaprijed (`_plan(cMenuPlan, tr("menuPlan"), 6)`), i separatori se broje. Treći parametar u `initAsActionItem` je prečica: `"n"` je Ctrl+N.

```cpp
enum class PageID : int { Trips = 0, Cities, Transports, Stays, Transfers, Map, Calendar, Guide, Count };
```

`PageID` je redoslijed ekrana. Isti redoslijed imaju meni Prikaz, lijeva traka i `Pages`, pa se broj stavke direktno pretvara u ekran. `Count` na kraju nije ekran, nego njihov broj.

## 8.4. `ToolBar.h`

Pet dugmadi. natID svako dugme napravi široko koliko natpis, pa su razmaci između ikona bili nejednaki. `label` izmjeri najduži natpis i kraće dopuni razmacima s obje strane.

## 8.5. `SideBar.h` i `MainView.h`

`MainView` stavi traku lijevo i ekrane desno. `Pages` je `ViewSwitcher`: svi ekrani postoje cijelo vrijeme, a vidi se jedan. Zato filter ili započet unos ostane kad odeš na drugi ekran i vratiš se.

`SideBar` je canvas koji crta ikone i natpise. natID ima gotov `VerticalNavigator`, ali mu se ne mogu zadati boje, pa se izabrana stavka slabo vidjela u svijetloj temi.

```cpp
void onPrimaryButtonPressed(const gui::InputDevice& inputDevice) override
{
    const int item = static_cast<int>(inputDevice.getFramePoint().y / itemHeight());
    if (item < 0 || item >= cItems || item == _selected)
        return;
    select(static_cast<PageID>(item));
    _onSelected(static_cast<PageID>(item));
}
```

Koja je stavka kliknuta računa se dijeljenjem: visina klika podijeljena visinom jedne stavke. Ako je stavka visoka 60, klik na 130 daje 130 / 60 = 2, znači treća.

`select` samo promijeni izgled, a `_onSelected` javi `MainView`-u da prikaže ekran. Odvojeni su jer se ekran može promijeniti i iz menija, i tada traka treba samo označiti stavku.

## 8.6. Dijalozi

`DialogSettings` ima jezik, polazni grad i natpise na traci. Upiše ih u postavke tek na OK. Promjena jezika traži ponovno pokretanje, jer se svi natpisi učitavaju pri pravljenju prozora.

`DialogCode` ima jedno polje za kod. Njegov `onClick` vraća `false` ako kod nije ispravan, i dijalog tada ostane otvoren uz poruku. Glavni prozor klik dobije **prije** dijaloga, zato oba čitaju kod istom funkcijom `readPlan`.

---

# 9. Ekrani za unos

Četiri ekrana (Gradovi, Prevoz, Smještaji, Lokalni prevoz) rade isto: forma gore, tabela dolje. Zajedničko je napisano jednom:

```
gui::View
  Page               poruka iznad tabele, čitanje iznosa
    EditPage         tabela i dugmad Dodaj / Sačuvaj izmjenu / Obriši / Očisti formu
      ViewCities
      CityItemsPage      izbor grada i "Prikaži sve gradove"
        ViewTransports
        ViewStays
        ViewTransfers
    TripSearch, MapTripList, ViewCalendar     koriste samo poruku
```

## 9.1. `TextTable.h`: tabela iz memorije

natID `TableEdit` prikazuje dataset. Naši redovi nisu direktno iz baze (npr. "Spremno, kombinacija: 6" se računa), pa `TextTable` napravi dataset u memoriji.

```cpp
void fill(const std::vector<Row>& rows)
{
    _filling = true;
    clean();
    _ids.clear();
    beginUpdate();
    for (const auto& row : rows)
    {
        auto& cells = getEmptyRow();
        // Vlastita kopija: natID broji najvise 15 dijeljenja istog teksta
        for (size_t i = 0; i < getNumberOfColumns(); ++i)
            cells[i].setValue(i < row.cells.size() ? td::String(row.cells[i].c_str()) : td::String());
        push_back();
        _ids.push_back(row.id);
    }
    endUpdate();
    if (!rows.empty())
        selectRow(0, false);
    _filling = false;
}
```

- `_ids` pamti ID svakog reda. Kad korisnik klikne treći red, `_ids[2]` kaže koji je to zapis.
- `_filling` je `true` dok program puni tabelu. Tabela i tada javlja promjenu izbora, a to nije klik korisnika, pa se preskače.
- `td::String(...c_str())` namjerno pravi novu kopiju. natID za isti tekst dijeli memoriju i broji koliko ga objekata koristi, ali najviše 15. Kad je "Berlin" bio u više redova, u tabeli se vidio pokvaren tekst.

`selectID` označi red po ID-u, a da to ne protumači kao klik.

## 9.2. `Page.h`

### `CityCombo`

Padajuća lista zna samo redni broj izabrane stavke. `CityCombo` uz to pamti ID grada. Kad se lista ponovo puni, `fill` zapamti stari ID i vrati izbor. `onUserSelection` zanemari promjene koje nastanu tokom punjenja (`_filling`); bez toga se brisao tekst koji je korisnik već upisao.

### `StepBar`

Red "Korak 1 od 3" s dugmetom. Sluša događaj `Data`, pita `store.nextStep()` i promijeni tekst i dugme.

### `Page`

`showInfo` ispred poruke stavi ✓, a `showError` ⚠. Razlika je u znaku, a ne u boji, jer natID boju teksta može samo dodati, ne i vratiti.

`showDatabaseError` je ozbiljna greška, pa otvara poseban prozor s porukom iz SQLite-a.

`getCents` pročita polje i pretvori ga u cente: `llround(value * 100)`. Zaokruživanje je potrebno jer polje vraća `double`, pa bi 0,29 × 100 moglo dati 28,999.

### `EditPage`: obrazac Template Method

Osnovna klasa zna **kada** se nešto radi, a ekran **kako**:

```cpp
virtual bool saveForm(td::INT4 id) = 0;
virtual bool removeItem(td::INT4 id) = 0;
virtual void showItem(td::INT4 id) = 0;
virtual void clearForm() = 0;
virtual td::String deleteInfo() const { return tr("deleteInfo"); }
virtual td::String addedInfo() const { return tr("statusAdded"); }
// Poziva se kad forma predje s novog zapisa na postojeci ili obrnuto
virtual void onEditChanged() {}
```

Dugme Dodaj je, na primjer, napisano jednom za sva četiri ekrana:

```cpp
_btnAdd.onClick([this]()
{
    if (saveForm(0))
    {
        setEditID(0);
        showInfo(addedInfo());
    }
});
```

`_editID` govori šta je u formi: 0 je novi zapis, inače ID zapisa koji se mijenja. `setEditID` prema tome uključi ili isključi Sačuvaj izmjenu i Obriši.

### Prvi red "+ Novi unos"

```cpp
void fillTable(std::vector<TextTable::Row> rows)
{
    rows.insert(rows.begin(), { 0, { tr("newRow") } });
    _table.fill(rows);
    for (const auto& row : rows)
        if (row.id == _editID)
            return _table.selectID(_editID);
    setEditID(0);
}
```

GTK u tabeli **uvijek** drži jedan red označen, a klik na već označen red ne javlja ništa. Ranije je prvi zapis izgledao izabran, a forma je bila prazna i klik nije radio. Zato prvi red ima ID 0 i znači "novi zapis". Sada oznaka u tabeli uvijek odgovara onome što je u formi.

Pri brisanju se prvo pita za potvrdu. Lambda kopira `id`, jer se do odgovora korisnika `_editID` može promijeniti.

Na događaj `Plan` forma se prazni. Inače bi zapis iz starog plana mogao promijeniti zapis s istim ID-em u novom.

## 9.3. `CityItemsPage.h`

Prevoz, smještaj i lokalni prevoz pripadaju gradu, pa dijele izbor grada.

```cpp
void changeCity()
{
    if (_editID != 0)
    {
        setEditID(0);
        clearForm();
    }
    onCityChanged();
    refreshTable();
}
```

Kad je u formi otvoren postojeći zapis, a izabere se drugi grad, forma se prazni. Ako korisnik tek upisuje novi zapis, upisano ostaje.

Izabrani grad je zajednički za sve ekrane: `_store.setCurrentCity` pošalje `City`, pa Smještaji odmah prikažu isti grad kao Prevoz.

`connectToStore` se poziva **na kraju** konstruktora izvedene klase. Da se prijava uradi u konstruktoru `CityItemsPage`, događaj bi mogao stići dok polja ekrana još ne postoje.

## 9.4. `ViewCities.h`

- Izbor iz kataloga popuni ime, državu i koordinate (`fillFromCatalog`).
- `_name.onFinishEdit` isto pokuša kad korisnik sam upiše ime.
- Koordinate su skrivene iza kvačice, jer većini ne trebaju.
- `saveForm` ne dozvoljava isti grad dva puta; poredi se s `fold`, pa su "Beč" i "bec" isti grad.
- `describe` iz `CityStatus` napravi tekst za kolonu Stanje.
- Novi grad odmah postane izabran, pa je u Prevozu već namješten.

## 9.5. `ViewTransports.h`

Najveći ekran za unos, jer snima polazak i povratak odjednom.

`suggestPlaces` popuni Od i Do: polazak ide od polaznog grada iz postavki do izabranog grada, a povratak obrnuto. Kad se promijeni smjer, lambda na `_direction` zamijeni ta dva polja.

`canAddReturn` kaže kada je "Dodaj i povratak" moguće: samo za **novi polazak**. `updateReturnFields` prema tome uključi ili isključi polja za povratak.

```cpp
const char* check(const Transport& t) const
{
    if (t.origin.isEmpty() || t.destination.isEmpty())
        return "errPlaces";
    if (!fmt::isSet(t.date))
        return "errDate";
    if (t.price <= 0)
        return "errPrice";
    if (_store.hasSame(t))
        return "errDuplicate";
    return nullptr;
}
```

`check` vraća **ključ** poruke, a ne tekst, jer se prevodi tek pri prikazu. `nullptr` znači da je sve u redu.

U `saveForm` je povratak kopija polaska sa zamijenjenim mjestima i svojim datumom i cijenom. Provjere idu redom i staju na prvoj grešci. Datum povratka se sam pomjeri ako je prije polaska.

## 9.6. `ViewStays.h`

Najkraći ekran i najbolji za učenje. U njemu se vidi šta svaki ekran mora napisati: `saveForm`, `removeItem`, `showItem`, `clearForm` i `refreshTable`.

```cpp
bool saveForm(td::INT4 id) override
{
    if (!checkCity())
        return false;
    Stay stay;
    stay.id = id;
    stay.cityID = _city.selectedID();
    stay.name = fmt::trim(_name.getText());
    stay.nightPrice = getCents(_price);
    stay.note = fmt::trim(_note.getText());
    if (stay.name.isEmpty())
        showError(tr("errName"));
    else if (!_store.save(stay))
        showDatabaseError();
    else
    {
        if (id == 0)
            clearForm();
        return true;
    }
    return false;
}
```

Pročitaj polja, provjeri, snimi. `true` znači da `EditPage` smije ispisati poruku o uspjehu.

## 9.7. `ViewTransfers.h`

- Lista smještaja zavisi od grada, pa `fillStays` uz nazive puni i `_stayIDs`. Prva stavka ima ID 0: "bilo koji smještaj".
- Kad korisnik upiše liniju `559 + U7`, prebroji se znak `+` i broj vozila se postavi na 2.
- Pješačenje ima 0 prevoznih sredstava.
- Tabela se sortira istom funkcijom `transferLess` koju koristi i obračun. Zato je prvi red onaj koji bi i pretraga izabrala.

**Provjeri se**

- Šta znači `_editID == 0`?
- Koja funkcija odlučuje **kada** se zove `saveForm`, a koja **šta** on radi?
- Zašto `connectToStore` nije u konstruktoru `CityItemsPage`?

---

# 10. Putovanja, karta, kalendar i uputstvo kao ekrani

Ovi ekrani imaju par klasa: **canvas** (miš, veličina, natID) i **painter** (podaci i crtanje). Ovdje su canvas klase, a painteri u dijelu 11.

## 10.1. `ViewTrips.h`

`SplitterLayout` dijeli ekran na dva dijela s pomičnom granicom: lijevo `TripSearch`, desno `TripPanel`.

**`TripSearch::search`** pročita sve filtere u `TripFilter`, provjeri ih i preda `PlanStore`-u. Padajuće liste i kvačice pokreću pretragu odmah, a ukucani brojevi tek na dugme Pretraži, da se ne računa poslije svake cifre. Izabrano sortiranje se pamti u postavkama.

**`refresh`** od svakog `Trip` napravi red tabele. ID reda je ovdje **indeks u listi**, jer putovanje nema svoj ID.

**`TripPanel`** sluša `Selection`, preda putovanje kartici i promijeni natpis dugmeta u "Ukloni iz omiljenih" ako je već omiljeno.

**`TripCanvas::saveToPDF`** je primjer koristi od odvojenog paintera:

```cpp
void onDraw(const gui::Rect&) override
{
    // PDF je uvijek svijetao i velicine A4 (72 tacke po incu)
    if (_exporting)
        _painter.draw(pageSize(), false);
    else
        _painter.draw(_size, gui::Application::isDarkMode());
}
```

Isti kod crta ekran i PDF. Za PDF se samo zada veličina A4 (595 × 842 tačke, 72 po inču) i svijetla tema.

## 10.2. `ViewMap.h`

`MapCanvas` prevodi miš u naredbe painteru:

| Događaj | Radnja |
|---|---|
| pritisak | zapamti tačku |
| vučenje | `pan`, ali tek poslije 3 piksela, da drhtaj ruke ne bude pomjeranje |
| puštanje bez vučenja | klik na grad: izaberi najjeftinije putovanje za njega |
| točkić | `zoom` oko kursora |

### Animacija

`startAnimation` traži od natID-a da stalno zove `onDraw`. Vrijeme mjeri `_timer`:

```cpp
void onDraw(const gui::Rect&) override
{
    if (isAnimating() && !_painter.setTime(_timer.getDurationInSeconds()))
        asyncCall(&_stopLater);
    _painter.draw(gui::Application::isDarkMode());
}
```

`setTime` vrati `false` kad je animacija gotova. Zaustavlja se s `asyncCall`, tj. odmah **poslije** crtanja. Kad se zaustavljala usred `onDraw`, natID je više nije mogao pokrenuti.

Animacija zavisi od proteklih sekundi, a ne od broja slika, pa traje jednako na brzom i sporom računaru.

## 10.3. `ViewCalendar.h`

Dugmad mijenjaju mjesec, a klik na dan ispiše opcije tog dana. Kad se izabere putovanje, kalendar sam pređe na mjesec polaska.

## 10.4. `ViewGuide.h`

Klik na karticu uputstva otvara ekran o kojem kartica govori. `cardAt` u painteru kaže koja je kartica ispod miša.

---

# 11. Crtanje

Koordinatni početak je **gore lijevo**; `x` raste udesno, a `y` nadole. Zadaju se u tačkama ekrana.

## 11.1. `Drawing.h`

```cpp
enum class Mark : unsigned char { Outbound, Return, Stay, Transfer, Extra };
```

Boje imaju značenje, i ono je isto na karti, kartici i kalendaru: plavo je polazak, narandžasto povratak, zeleno smještaj, ljubičasto lokalni prevoz, a zlatno dodatni trošak. Painteri pamte **oznaku** (`Mark`), a ne boju. Boja se uzme tek pri crtanju:

```cpp
palette.color(Mark::Return)
```

```cpp
struct Palette
{
    td::ColorID back, panel, text, muted, line;     // kartica i kalendar
    td::ColorID sea, land, border;                  // karta
    td::ColorID bar, selected;                      // lijeva traka i izabrana stavka u njoj
    td::ColorID marks[5];                           // redom kao Mark
    td::ColorID onMark;                             // tekst preko obojene podloge

    td::ColorID color(Mark mark) const { return marks[static_cast<int>(mark)]; }

    static const Palette& get(bool darkMode)
    {
        using ID = td::ColorID;
        static const Palette light{ ID::White, ID::Lavender, ID::Black, ID::DimGray, ID::LightGray,
                                    ID::LightSteelBlue, ID::GhostWhite, ID::DarkGray, ID::Lavender, ID::White,
                                    { ID::RoyalBlue, ID::Chocolate, ID::SeaGreen, ID::DarkOrchid, ID::DarkGoldenRod }, ID::White };
        static const Palette dark{ ID::SysCtrlBack, ID::DarkSlateGray, ID::White, ID::Silver, ID::DimGray,
                                   ID::MidnightBlue, ID::DarkSlateGray, ID::SlateGray, ID::SysCtrlBack, ID::Black,
                                   { ID::DodgerBlue, ID::DarkOrange, ID::MediumSeaGreen, ID::MediumOrchid, ID::GoldenRod }, ID::White };
        return darkMode ? dark : light;
    }
};
```

Tako ista oznaka u svijetloj temi bude tamnija, a u tamnoj svjetlija, da se uvijek vidi. Kad želiš promijeniti boje aplikacije, mijenjaš samo ovu strukturu.

`draw::text`, `draw::roundedBox` i `draw::dot` su kratki omotači da se isti red ne ponavlja.

## 11.2. `TripPainter`: kartica putovanja

Radi u dva koraka:

1. **`setTrip`** putovanje pretvori u listu koraka (`Step`): polazak, vožnja do smještaja, boravak, vožnja nazad, povratak. Vožnje koje ne postoje se preskoče.
2. **`draw`** nacrta zaglavlje, korake i troškove. Svaka od tih funkcija vraća `y` na kojem je stala, pa sljedeća zna odakle da počne.

U `drawSteps` visina reda zavisi od prozora: `std::clamp(vrijednost, 42, 62)` je drži u tim granicama. Vremenska linija su krugovi povezani linijom od sredine jednog reda do sredine sljedećeg.

U `drawCosts` je širina svakog dijela trake srazmjerna njegovom udjelu: `barWidth * part.cost / _trip.total`.

Dok nema nijednog prijedloga, `drawGuide` umjesto kartice nacrta tri koraka do prvog.

Istu listu koraka koristi i animacija na karti, pa se redoslijed ne određuje na dva mjesta.

## 11.3. `CalendarPainter`: mjesec

Glavno pitanje je u koji kvadrat ide koji dan.

```cpp
int weekday(int dayNumber)
{
    return (dayNumber + 3) % 7;
}
```

`offset` je dan u sedmici kojim mjesec počinje (0 = ponedjeljak). April 2027. počinje u četvrtak, pa je `offset` 3 i prvi dan ide u četvrtu kolonu:

```
ćelija = offset + dan - 1
kolona = ćelija % 7
red    = ćelija / 7
```

`% 7` je ostatak dijeljenja (kolona), a `/ 7` cijeli dio (sedmica). Broj sedmica je `(offset + brojDana + 6) / 7`; dodavanje 6 zaokružuje naviše.

`dateAt` radi obrnuto: iz tačke miša izračuna kolonu, red i dan.

Zelena traka boravka počinje na pola dana polaska i završava na pola dana povratka. Ako opcija ima više nego što stane, na kraju piše npr. `+3`.

`moveMonths` mjesec i godinu pretvori u jedan broj (`godina * 12 + mjesec - 1`), doda pomak i vrati nazad. Tako prelaz iz decembra u januar ne treba poseban slučaj.

## 11.4. `MapPainter`: karta

Najveći painter. Podijeljen je na: koordinate, pogled, rute, crtanje i animaciju.

### Od Zemlje do ekrana

**Prvi korak, projekcija.** Zemlja je okrugla, a ekran ravan.

```cpp
gui::Point MapPainter::project(const GeoPoint& p)
{
    const double lat = p.lat * cPi / 180;
    return gui::Point(p.lon * cPi / 180, -std::log(std::tan(cPi / 4 + lat / 2)));
}
```

To je Mercatorova projekcija: `x` je geografska dužina, a `y = -ln(tan(π/4 + širina/2))`. Uglovi su u radijanima, zato `* cPi / 180`. Minus je tu jer `y` na ekranu raste nadole, a sjever treba biti gore. Ova projekcija čuva oblike, pa države izgledaju kako smo navikli.

**Drugi korak, pogled.**

```cpp
gui::Point MapPainter::toScreen(const gui::Point& world) const
{
    const double scale = _fitScale * _zoom;
    return gui::Point((world.x - _center.x) * scale + _size.width / 2, (world.y - _center.y) * scale + _size.height / 2);
}
```

Oduzmi centar pogleda, pomnoži skalom i pomjeri na sredinu prozora. `_fitScale` je skala pri kojoj cijela Evropa stane, a `_zoom` koliko je korisnik približio.

Prvi korak se za granice država radi jednom, pri učitavanju. Pri pomjeranju se ponavlja samo drugi, koji je običan račun.

### Granice država

`load` čita `europe.txt`. Red koji počinje s `P` je poligon države, a `D` sporna granica; iza slova je broj tačaka pa parovi dužina i širina. Za svaki se odmah izračuna okvir (lijevo, desno, gore, dolje). Kasnije se poligon čiji okvir nije u prozoru uopšte ne crta.

`updateShapes` preračuna tačke samo ako se pogled promijenio (`_shapesValid`).

**Sporne granice** (Kosovo i Krim) su isprekidane. Obje susjedne teritorije su tu liniju već nacrtale punu, pa se prvo pređe debljom linijom u boji kopna, a preko nje se nacrta isprekidana. Karta time ne zauzima stav, samo označava da granica nije opšte priznata.

### Zumiranje oko miša

```cpp
void MapPainter::zoom(double factor, const gui::Point& around)
{
    const double newZoom = std::clamp(_zoom * factor, minZoom(), cMaxZoom);
    // Tacka ispod kursora ostaje na istom mjestu
    const double dx = around.x - _size.width / 2, dy = around.y - _size.height / 2;
    const double change = (1 / _zoom - 1 / newZoom) / _fitScale;
    _center.x += dx * change;
    _center.y += dy * change;
    _zoom = newZoom;
    limitView();
}
```

Tačka ispod kursora mora ostati na istom mjestu. `dx` je njena udaljenost od sredine prozora u pikselima. Ta udaljenost je u svijetu `dx / skala` prije i poslije zumiranja; za razliku se pomjeri centar.

### Rub karte

Podaci postoje samo za Evropu i njenu okolinu. Kad bi se pogled pomjerio dalje, vidjela bi se samo boja mora. Zato se poslije svakog pomjeranja i zumiranja zove `limitView`:

```cpp
void MapPainter::limitView()
{
    _shapesValid = false;
    if (_size.width < 1)
        return;                     // velicina prozora jos nije poznata
    _zoom = std::max(_zoom, minZoom());
    // Rub prozora moze doci najdalje do ruba karte
    const gui::Point nw = project(cMapNorthWest), se = project(cMapSouthEast);
    const double halfWidth = _size.width / 2 / (_fitScale * _zoom), halfHeight = _size.height / 2 / (_fitScale * _zoom);
    _center.x = std::max(nw.x + halfWidth, std::min(_center.x, se.x - halfWidth));
    _center.y = std::max(nw.y + halfHeight, std::min(_center.y, se.y - halfHeight));
}
```

`minZoom` je zum pri kojem karta tačno pokriva prozor, pa se više od toga ne može udaljiti. Zatim se ograniči centar: mora biti udaljen od ruba karte barem pola prozora.

### Rute

`addRoute` nađe koordinate oba kraja. `locate` prvo pita katalog, a ako stanica nije poznata, uzme koordinate samog grada. Nepoznata mjesta se skupljaju u `_missing` i ispišu iznad liste.

**Avion ide lukom, a autobus, voz i brod pravo.** Obje linije su ista vrsta krive, kvadratna Bezierova. Određuju je tri tačke: početak, kraj i kontrolna tačka koja krivu "vuče" prema sebi.

```cpp
gui::Point MapPainter::controlPoint(const gui::Point& from, const gui::Point& to, TransportKind kind)
{
    // Uvijek lijevo od smjera kretanja: zato se linije polaska i povratka razdvajaju
    const double bend = kind == TransportKind::Plane ? 0.28 : 0;        // 0 = prava linija
    const double dx = to.x - from.x, dy = to.y - from.y;
    return gui::Point((from.x + to.x) / 2 + dy * bend, (from.y + to.y) / 2 - dx * bend);
}
```

Uzme se sredina puta i pomjeri **ulijevo od smjera kretanja**. Vektor (dy, -dx) je smjer okrenut za 90°. Povratak ima suprotan smjer, pa mu je "lijevo" na drugoj strani i dvije linije se same razdvoje. `bend = 0` ostavlja tačku na sredini, i kriva postane prava linija.

```cpp
gui::Point MapPainter::curvePoint(const Curve& curve, double t)
{
    const double a = (1 - t) * (1 - t), b = 2 * t * (1 - t), c = t * t;
    return gui::Point(a * curve.from.x + b * curve.ctrl.x + c * curve.to.x, a * curve.from.y + b * curve.ctrl.y + c * curve.to.y);
}
```

`t` ide od 0 (početak) do 1 (kraj):

```
B(t) = (1-t)² · početak  +  2t(1-t) · kontrolna  +  t² · kraj
```

Za `t = 0` ostane samo početak, za `t = 1` samo kraj.

Prave linije polaska i povratka bi se poklopile, pa `screenCurve` svaku pomjeri 4 tačke ulijevo.

### Ciljevi van Evrope

`directionOf` za svaki dio svijeta kaže kuda linija ide: Sjeverna Amerika lijevo, Južna dolje lijevo, Afrika dolje, Azija desno, Australija dolje desno. `stepsToEdge` izračuna koliko je do ruba, a `placeOnScreen` cilj stavi još toliko **iza** ruba. Da je tačno na rubu, linije polaska i povratka bi se tamo spojile i izgledalo bi da grad leži na rubu karte. Naziv grada se piše uz rub.

### Sličice vozila

`symbolFor` vraća tačke nacrtane oko (0, 0), okrenute udesno. `drawVehicle` ih prebaci na kartu lambdom `place`: poveća, okrene za ugao i pomjeri. Okretanje tačke (x, y) za ugao je:

```
x' = x·cos - y·sin
y' = x·sin + y·cos
```

Ugao za avion daje `atan2(dy, dx)`, gdje su `dx` i `dy` smjer krive u toj tački (izvod). Autobus, voz i brod se ne okreću, jer bi bili naopako; samo se preslikaju lijevo ili desno (`flip`).

### Animacija po koracima

`addSteps` uzme korake s kartice i svakom da trajanje: vožnja 2,8 s, zadržavanje 1,6 s. `drawAnimation` nađe korak u kojem smo:

```cpp
size_t current = 0;
double start = 0;
while (current + 1 < _steps.size() && _time >= start + _steps[current].seconds)
{
    if (_steps[current].route >= 0)
        drawRoute(_routes[_steps[current].route], 1, palette);
    start += _steps[current].seconds;
    ++current;
}
const AnimationStep& step = _steps[current];
```

Oduzima se trajanje prethodnih koraka dok se ne dođe do trenutnog. Rute koje su prošle nacrtaju se cijele, trenutna do `t`, a buduće se ne vide.

Dio krive od 0 do `t` je opet Bezierova kriva s bližom kontrolnom tačkom. Zato `drawRoute` ne mora crtati mnogo malih linija.

### Klik na grad

`markerAt` traži najbliži grad u krugu od 14 tačaka. Porede se **kvadrati** udaljenosti, pa korijen nije potreban.

## 11.5. `GuidePainter`: uputstvo

Osam kartica u dvije kolone. Boja kruga govori kojoj grupi kartica pripada:

| Boja | Kartice | Značenje |
|---|---|---|
| plava | 1, 2, 3 | osnovni koraci |
| zelena | 4, 5 | po želji |
| narandžasta | 6, 7, 8 | pregled i dijeljenje |

natID tekst na canvasu ne prelama sam. `wrap` dodaje riječ po riječ i mjeri širinu; kad red postane preširok, počne novi:

```cpp
std::vector<td::String> GuidePainter::wrap(const td::String& text, double width, gui::Font::ID font)
{
    std::vector<td::String> lines;
    std::istringstream words(text.c_str());
    td::String line;
    for (std::string word; words >> word;)
    {
        const td::String longer = line.isEmpty() ? td::String(word.c_str()) : draw::join(line, " ", word.c_str());
        gui::Size size;
        gui::DrawableString::measure(longer, size, font);
        if (size.width > width && !line.isEmpty())
        {
            lines.push_back(line);
            line = word.c_str();
        }
        else
            line = longer;
    }
    lines.push_back(line);
    return lines;
}
```

Prelama se samo kad se promijeni veličina prozora (`setSize`), a ne pri svakom crtanju.

**Provjeri se**

- Zašto painter pamti `Mark`, a ne boju?
- Šta se promijeni kad korisnik zumira: `project` ili `toScreen`?
- Zašto se linije polaska i povratka ne preklapaju?
- U kojoj je koloni 15. april 2027? (Ćelija 3 + 15 - 1 = 17, 17 % 7 = 3, dakle četvrta kolona, četvrtak.)

---

# 12. Resursi, prevodi, CMake, testovi i setup

## 12.1. Folder `res`

| Datoteka | Čemu služi |
|---|---|
| `DevRes.xml` | naziv, autor, verzija i lista jezika; odavde je i prozor O programu |
| `main.xml` | ID-evi slika i datoteka. Kod piše `":map"` i ne zna putanju |
| `tr/main_XX.xml` | tekstovi aplikacije na jednom jeziku |
| `tr/natGUI_XX.xml` | tekstovi samog natID-a (dugmad, O programu) |
| `icons/` | ikone; izvorni SVG je u `tools/icons` |
| `data/schema.sql` | tabele |
| `data/empty.db`, `example.db` | prazan plan i primjer. Cijene u primjeru su izmišljene |
| `data/places.csv` | gradovi i aerodromi |
| `data/europe.txt` | granice država |

## 12.2. Prevodi

Svi tekstovi su u jednoj tabeli u `tools/make_translations.py`:

```
ključ|bosanski|engleski|njemački|francuski|švedski|latvijski
```

Skripta iz nje napravi šest XML datoteka. Uz to provjeri da svaki ključ iz koda postoji u tabeli i da nema neiskorištenih. Kad mijenjaš tekst, mijenjaj tabelu i pokreni skriptu; izmjene direktno u XML-u bi se izgubile.

## 12.3. Folder `tools`

Tri Python skripte. **Aplikaciji nisu potrebne pri radu**; njihov rezultat je već u `res`.

- `make_translations.py`: prevodi,
- `make_plans.py`: `empty.db` i `example.db` iz `schema.sql`,
- `make_map_data.py`: granice i katalog iz otvorenih podataka (Natural Earth, GeoNames, OpenFlights).

## 12.4. CMake

`CMakeLists.txt` nađe natID SDK, učita njegove module i uključi `flightPlanner.cmake`, koji napravi program:

```cmake
file(GLOB FLIGHTPLANNER_SOURCES ${CMAKE_CURRENT_LIST_DIR}/src/*.cpp)
file(GLOB FLIGHTPLANNER_INCS ${CMAKE_CURRENT_LIST_DIR}/src/*.h)
```

`GLOB` uzme sve `.cpp` datoteke iz `src`. Lista se pravi pri konfiguraciji, pa poslije **nove** datoteke treba u CMake GUI-ju ponovo kliknuti Generate.

`target_link_libraries` povezuje program s tri biblioteke: `mainUtils` (osnovni tipovi), `natGUI` (prozori) i `dataProvider` (baza). Riječi `debug` i `optimized` biraju verziju za Debug i Release.

`NOMINMAX` je potreban jer Windows ima makroe `min` i `max`, koji bi pokvarili `std::min` i `std::max`.

natID na Windowsu crta preko GTK-a. Kompajliranje prolazi i bez njega, ali pokretanje stane s greškom `0xc0000135`, tj. "nedostaje DLL". Zato CMake upozori ako nema foldera `natID.SDK\bin\GTK`.

## 12.5. Testovi

`tests/CoreTests.cpp` provjerava sve što nema GUI: formate, obračun, katalog, CSV, kod za dijeljenje i pravu bazu. Uključuju se opcijom `FLIGHTPLANNER_BUILD_TESTS`.

`CHECK(izraz)` poveća brojač uspješnih ili ispiše red koji je pao. Primjer:

```cpp
CHECK(trips[0].nights == 3 && trips[0].total == 6000 + 1000 + 5000 + 3 * 5000);
```

Očekivani iznos je izračunat ručno i upisan u test. Ako neko kasnije pokvari formulu, test padne.

Najkorisniji su granični slučajevi: povratak prije polaska, budžet tačno jednak cijeni, prazna tabela, oštećen kod, 31. februar.

## 12.6. Setup

`setup/makeSetup.ps1` (Windows) i `setup/makeSetup.sh` (macOS, Linux) rade isto:

1. naprave Release verziju,
2. iz `FlightPlanner.template.xml` naprave konfiguraciju s pravom putanjom,
3. pozovu natID alat `SetupCollector`, koji pokupi program, biblioteke i resurse i napravi instalaciju.

Dvije stvari je trebalo riješiti:

- **GTK biblioteke.** Lista u natID-u je za stariju verziju, pa skripta napravi novu od DLL-ova koji stvarno postoje.
- **Švedski i latvijski.** natID nema `SE.xml` i `LV.xml`, a SetupCollector ih traži. natID folder ne mijenjamo, nego se njegovi resursi kopiraju u privremeni folder i tamo dopune datotekama iz `setup/Regionals`.

Na Windowsu nastanu dva fajla koja idu zajedno: `Flight Planner.msi` i `Install_Flight Planner.exe`. Drugi provjeri da li računar ima Microsoftov C++ runtime, po potrebi ga ponudi za preuzimanje i onda pokrene MSI. natID korisniku ne treba.

### Izgled i jezici instalacije

SetupCollector pravi instalaciju samo na engleskom i nema opciju za druge jezike. Zato `makeSetup.ps1` na kraju pozove `setup/styleSetup.ps1`, koji uredi gotov MSI.

MSI je zapravo mala baza podataka. Ima tabele kao što su `Dialog` (prozori), `Control` (dugmad i tekstovi), `ControlEvent` (šta se desi na klik) i `File` (datoteke). Mijenja se SQL naredbama preko Windows Installera, slično kao što aplikacija radi sa SQLite bazom. Skripta uradi ovo:

1. **Uređuje prozore.** Svi su iste veličine: lijevo slika, desno naslov i sadržaj. `Move-Control` mijenja položaj postojećih kontrola, a `Add-Control` dodaje nove. Osnovni font se zadaje promjenljivom `DefaultUIFont`, jer bi Windows Installer inače koristio stari sistemski font.
2. **Dodaje prozor za izbor jezika** (`LanguageDlg`) sa šest dugmadi, prije glavnog prozora.
3. **Zamjenjuje tekstove promjenljivim.** Na dugmetu više ne piše `Install`, nego `[T_WelcomeDlg_Next]`. Klik na jezik upiše vrijednosti u sve te promjenljive, pa se naredni prozori otvore na tom jeziku.
4. **Mijenja ime programa.** U projektu je `appFlightPlanner.exe`, a korisnik vidi `Flight Planner.exe`. Prečice i ikona se prepišu na isto ime.
5. **Skraćuje putanju.** SetupCollector pravi folder firme i u njemu folder programa, pa bi nastalo `Flight Planner\Flight Planner`. Program ide pravo u `C:\Program Files\Flight Planner`.
6. **Omogućava instalaciju preko stare verzije.** Setup dobije novu oznaku (`ProductCode`), a uklanjanje stare verzije se pomjeri prije kopiranja datoteka.

Sliku `setup/picture.bmp` pravi `tools/make_setup_picture.py` iz istih podataka `europe.txt` od kojih je napravljena karta u aplikaciji.

Tekstovi su u `setup/setupTexts.txt`, po jedan red za svaki natpis: prozor, kontrola, pa šest prevoda odvojenih znakom `|`.

### Deinstalacija

Uz program se instalira `Uninstall.cmd`. On u registru nađe oznaku pod kojom Windows vodi Flight Planner i pokrene `msiexec /x`, isto što uradi i Windows u **Settings → Apps**. Planovi su u `%LOCALAPPDATA%\FlightPlannerNatID`, odvojeno od programa, pa ostaju sačuvani.

### Kako se pravi

U Visual Studiju: izaberi **Release**, desni klik na projekat **setup**, Build. Rezultat je u folderu `setup-output`.

---

# 13. Gdje se šta mijenja

| Želim... | Mijenjam |
|---|---|
| drugi tekst na ekranu | tabelu u `tools/make_translations.py`, pa pokrenem skriptu |
| druge boje | `Palette` u `Drawing.h` |
| drugačiju formulu troška | `makeTrip` i `addTransfer` u `TripPlanner.cpp`, i test |
| novi način sortiranja | `TripSort` i `cTripSorts` u `TripPlanner.h`, `sortKey` u `TripPlanner.cpp`, listu `_sort` u `ViewTrips.h`, prevod |
| novi grad u katalogu | red u `res/data/places.csv` |
| novo polje kod prevoza | `Model.h`, `schema.sql`, `make_plans.py`, čitanje i pisanje u `Database.cpp`, formu u `ViewTransports.h`, `ShareCode.cpp`, `Csv.cpp`, prevod |
| novi ekran | novu `View` klasu, `PageID` u `MenuIDs.h`, `Pages` u `MainView.h`, listu u `MenuBar.h`, ikonu i natpis u `SideBar.h`, `main.xml` |
| novu stavku menija | broj u `MenuIDs.h`, stavku u `MenuBar.h`, obradu u `MainWindow.h` |
| drugu brzinu animacije | `cRouteSeconds` i `cStopSeconds` u `MapPainter.cpp` |

**Vježba.** Najbolji način da provjeriš da li razumiješ kod je mala izmjena. Tri prijedloga, od lakšeg ka težem:

1. Promijeni trajanje animacije i boju povratka u svijetloj temi.
2. Dodaj sortiranje "Najraniji polazak". Trebaju ti `TripSort`, `cTripSorts`, `sortKey` (vrati `fmt::dayNumber(t.outbound.date)`), lista u `ViewTrips.h` i jedan prevod.
3. Na karticu dodaj prosječnu cijenu po noći. Podaci su već u `Trip`; pazi na 0 noćenja, jer se nulom ne smije dijeliti.

---

# 14. Pitanja za odbranu

**Ukratko, kako aplikacija radi?**
Korisnik unese gradove i prevoz. Program za svaki grad spoji svaki polazak sa svakim povratkom, doda smještaj i lokalni prevoz, izračuna ukupnu cijenu i poreda rezultate.

**Zašto isprobavaš sve kombinacije? Zar to nije sporo?**
Tako se najbolja ne može propustiti. Podatke unosi korisnik, pa ih je malo. S 10 polazaka, 10 povrataka i 5 smještaja to je 500 kombinacija po gradu.

**Kolika je složenost?**
Za jedan grad polasci × povratci × smještaji, a za svaku kombinaciju se dva puta prođe kroz lokalni prevoz.

**Šta bi uradio kad bi podataka bilo mnogo?**
Povratke bih unaprijed grupisao po gradu i sortirao po datumu, da se ne prolazi kroz sve, i tražio samo prvih N rezultata.

**Zašto je novac cijeli broj?**
`double` ne može tačno zapisati npr. 0,10, pa bi se pri sabiranju pojavile greške. Centi kao cijeli broj su uvijek tačni.

**Zašto SQLite, a ne tekstualna datoteka?**
Cijeli plan je jedna datoteka bez servera, a imam transakcije, upite i tipove. natID ga podržava kroz `dataProvider`.

**Šta je transakcija i gdje je koristiš?**
Grupa naredbi od kojih uspiju sve ili nijedna. Najvažnija je kod brisanja grada, koje briše i njegov prevoz, smještaj i omiljena putovanja.

**Kako se štitiš od SQL injection-a?**
Vrijednosti se šalju kao parametri (`?`), nikad se ne lijepe u tekst naredbe.

**Kako karta zna da je izabrano drugo putovanje?**
Prijavljena je kod `PlanStore`-a kao slušalac. Klik u tabeli pozove `selectTrip`, a `PlanStore` svima pošalje događaj `Selection`. To je obrazac Observer.

**Koji još obrazac koristiš?**
Template Method: `EditPage` određuje kada se snima i briše, a svaki ekran napiše kako.

**Zašto si odvojio painter od canvasa?**
Da se isto crta na ekranu i u PDF-u, i da crtanje ne zavisi od miša i prozora.

**Kako si nacrtao krivu liniju?**
Kvadratnom Bezierovom krivom. Kontrolna tačka je sredina puta pomjerena ulijevo od smjera kretanja.

**Kako geografske koordinate pretvaraš u piksele?**
Mercatorovom projekcijom u ravan, pa skaliranjem i pomjeranjem u prozor.

**Kako radi animacija?**
natID stalno zove `onDraw`. Iz proteklog vremena izračunam u kojem sam koraku i dokle je vozilo stiglo, i nacrtam to stanje.

**Kako plan stane u kratak tekst?**
Mali brojevi zauzimaju jedan bajt, tekst koji se ponavlja piše se jednom, a bajtovi se pretvore u 64 sigurna znaka. Na kraju je kontrolni zbir.

**Šta ako neko pošalje pokvaren kod?**
Kontrolni zbir se ne slaže i uvoz se odbije. I kad bi se slagao, svaki broj se provjerava prije upotrebe.

**Šta je bilo najteže?**
Nekoliko stvari se vidjelo tek na Windowsu: natID prazan tekst šalje bazi kao `NULL`, animacija se ne smije zaustaviti usred crtanja, a tabela uvijek drži jedan red označen. Svaka je opisana u svom poglavlju.

**Kako si testirao?**
Logiku i bazu automatskim testovima bez GUI-a, a ekrane ručno na Windowsu, na svim jezicima i u obje teme.

**Šta bi dodao dalje?**
Stvarne cijene s interneta, više valuta i putovanja kroz više gradova.
