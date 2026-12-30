# Flight Planner 1.0

Desktop aplikacija (C++20, natID) koja za više gradova spaja polaske, povratke, smještaj i lokalni prevoz, pa prijedloge putovanja rangira po ukupnom trošku, dužini boravka, čekanju ili broju prevoznih sredstava. Radi za jednog putnika. Sve podatke unosi korisnik, aplikacija ništa ne preuzima s interneta.

Projekat iz predmeta PZI. Autor: Vedad Kozica, AE2.

![Ekran Putovanja](docs/slike/ekran.png)

![Karta s izabranim putovanjem](docs/slike/karta.png)

## Instalacija

Sa stranice [Releases](https://github.com/VampireCake/FlightPlannerNatID/releases) preuzmi ZIP za Windows, raspakuj ga i pokreni **Install_Flight Planner.exe**. Oba fajla iz ZIP-a moraju ostati u istom folderu. Ako na računaru nema Microsoftovog C++ runtime-a, instalater ga ponudi za preuzimanje. natID nije potreban.

Na početku se bira jezik instalacije. Ako je starija verzija već instalirana, setup je sam zamijeni. Pošto instalater nije digitalno potpisan, Windows može prikazati upozorenje "Windows protected your PC": klikni **More info**, pa **Run anyway**.

Za uklanjanje pokreni `Uninstall.cmd` iz foldera programa ili koristi Settings → Apps. Sačuvani planovi ostaju u `%LOCALAPPDATA%\FlightPlannerNatID`.

## Šta može

- **Gradovi**: katalog 197 gradova i 213 aerodroma s koordinatama, okvirna cijena noćenja. Kolona Stanje kaže šta gradu nedostaje.
- **Prevoz**: polazne i povratne opcije (avion, autobus, voz, brod, drugo) s cijenom i dodatnim troškovima. Polazak i povratak se unose jednom formom.
- **Smještaji**: više alternativa za isti grad.
- **Lokalni prevoz**: npr. linija 559 od aerodroma do hotela, s cijenom, vožnjom, čekanjem i brojem prevoznih sredstava.
- **Putovanja**: filteri (datumi, noćenja, budžet), pet načina rangiranja, omiljena putovanja, kartica s obračunom i PDF izvještaj.
- **Karta Evrope** (canvas): avion ide lukom, a autobus, voz i brod pravom linijom. Za cilj van Evrope linija izlazi s karte u tom smjeru. Zumiranje, pomjeranje i animacija puta korak po korak.
- **Kalendar** (canvas): svi polasci i povratci po danima i trajanje izabranog putovanja.
- **Plan je SQLite datoteka**: svaka izmjena se odmah čuva; može se praviti novi plan, otvoriti drugi i sačuvati kopija.
- **Dijeljenje**: plan ili jedno putovanje se kopira kao kratak tekst i pošalje porukom; primalac ga uveze kao novi plan.
- CSV izvoz i uvoz prevoza, CSV izvoz rezultata.
- Uputstvo u samoj aplikaciji, svijetla i tamna tema.
- Jezici: bosanski, engleski, njemački, francuski, švedski, latvijski.

Uputstvo za korisnika: [docs/UPUTSTVO.md](docs/UPUTSTVO.md). Objašnjenje koda: [docs/VODIC_KROZ_KOD.md](docs/VODIC_KROZ_KOD.md).

## Kompajliranje

Potrebno: CMake 3.18+, kompajler s C++20 (Windows: Visual Studio s C++ alatima) i natID.

1. Folderi `natID.SDK` i `natID.Utils` moraju biti u korisničkom folderu (Windows: `C:\Users\ime`).
2. Sa stranice [natID Releases](https://github.com/idzafic/natID/releases) preuzmi `bin_*` arhivu za svoj sistem i raspakuj je u `natID.SDK/bin`. Verzija biblioteka mora odgovarati verziji SDK-a.
   Na Windowsu treba i folder `natID.SDK\bin\GTK`. Nalazi se samo u arhivi `natIDSDKAllInOne_win_x64_*` (posljednja je u izdanju 4.2.0). Bez njega se projekat kompajlira, ali se program ne pokreće (greška `0xc0000135`).
3. U folderu projekta:

```
cmake -S . -B build
cmake --build build --config Release
```

U Visual Studiju: otvori `build/FlightPlannerSol.sln` (ili `.slnx`) i pokreni `appFlightPlanner`. Na Linuxu i macOS-u dodaj `-DCMAKE_BUILD_TYPE=Release` prvoj naredbi. Drugu lokaciju SDK-a zadaje `-DNATID_SDK_ROOT=...`.

Ako si ranije imao `build` folder iz verzije 0.1, obriši ga prije prvog kompajliranja.

## Testovi

```
cmake -S . -B build -DFLIGHTPLANNER_BUILD_TESTS=ON
cmake --build build --config Release --target coreTests
```

Pokreni `coreTests` s putanjom do `res/data` kao argumentom. Testovi provjeravaju obračun, filtere, izbor lokalnog prevoza, katalog, CSV, kod za dijeljenje i pravu bazu. Na Windowsu `natID.SDK\bin` mora biti u `PATH`.

## Pravljenje setupa

| Sistem | Naredba | Rezultat |
|---|---|---|
| Windows | `powershell -ExecutionPolicy Bypass -File setup\makeSetup.ps1` | MSI i `Install_Flight Planner.exe`, koji idu zajedno |
| macOS | `sh setup/makeSetup.sh` | .pkg |
| Linux | `sh setup/makeSetup.sh` (potreban `patchelf`) | .deb |

U Visual Studiju se MSI pravi i bez komandne linije: izaberi **Release**, pa Build na projektu `setup`.

Skripte naprave Release verziju i pozovu natID `SetupCollector`. Rezultat je u folderu `setup-output`, koji se pri svakom pokretanju pravi iznova. Instalacija se pravi na sistemu za koji je namijenjena.

natID SDK nema `Regionals` datoteke za švedski i latvijski, pa ih skripta doda iz `setup/Regionals` u privremenu kopiju. Sam SDK se ne mijenja. Na Windowsu `setup/styleSetup.ps1` zatim uredi gotov MSI: izgled prozora, izbor jezika i tekstovi iz `setup/setupTexts.txt`.

## Struktura

| Dio | Datoteke |
|---|---|
| Podaci | `Model.h`, `Format`, `PlaceCatalog` |
| Obračun i rangiranje | `TripPlanner` |
| Dijeljenje | `ShareCode`, `Csv` |
| Baza i otvoreni plan | `Database`, `PlanStore`, `res/data/schema.sql` |
| Canvas | `MapPainter`, `TripPainter`, `CalendarPainter`, `GuidePainter`, `SideBar.h`, `Drawing.h` |
| Ekrani | `ViewCities.h`, `ViewTransports.h`, `ViewStays.h`, `ViewTransfers.h`, `ViewTrips.h`, `ViewMap.h`, `ViewCalendar.h`, `ViewGuide.h` |
| Prozor i datoteke | `MainWindow.h`, `MainView.h`, `MenuBar.h`, `ToolBar.h`, `DialogSettings.h`, `DialogCode.h` |

Prevodi se mijenjaju u `tools/make_translations.py`, prazan plan i primjer u `tools/make_plans.py`, a obrisi država i katalog u `tools/make_map_data.py`.

## Poznata ograničenja

- Mjesto koje nije u katalogu ne može se nacrtati; iznad liste na karti piše koje nedostaje.
- Datumi se na svim jezicima pišu kao dd.mm.gggg, jer ih tako prikazuju natID polja za datum.
- Letovi sačuvani u verziji 0.1 (`flights.txt`) ne učitavaju se u novu bazu.

## Izvori podataka

Obrisi država: Natural Earth (public domain); sporne granice Kosova i Krima su isprekidane. Gradovi: [GeoNames](https://www.geonames.org) (CC BY 4.0). Aerodromi: [OpenFlights](https://openflights.org/data) (ODbL).
