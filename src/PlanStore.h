//
//  Otvoreni plan i rezultati pretrage. Svi ekrani citaju podatke odavde i mijenjaju ih samo
//  preko ovih metoda; poslije svake izmjene promjena je vec u bazi, a ekrani su obavijesteni.
//
#pragma once
#include "Database.h"
#include "PlaceCatalog.h"
#include "ShareCode.h"
#include "TripPlanner.h"
#include <functional>

class PlanStore
{
public:
    // Plan: otvoren je drugi plan, pa stari ID-evi vise ne vrijede. City: izabran je drugi grad za unos.
    enum class Change { Plan, Data, Trips, Selection, City };
    using Listener = std::function<void(Change)>;
private:
    Database _db;
    PlanData _data;
    PlaceCatalog _catalog;
    TripFilter _filter;
    std::vector<Trip> _trips;
    int _selected = -1;
    td::INT4 _currentCity = 0;
    bool _favoritesOnly = false;
    td::String _fileName;
    td::String _homeCity;
    std::vector<Listener> _listeners;

    void notify(Change change);
    void search();
    bool reload();
    bool findCity(const std::vector<City>& cities, const td::String& name, City& found) const;
public:
    PlanStore();

    void addListener(const Listener& listener) { _listeners.push_back(listener); }

    // Datoteke
    bool openPlan(const td::String& fileName);
    // Pravi novi plan kopiranjem predloska iz resursa (prazan plan ili primjer)
    bool createPlan(const td::String& templateFile, const td::String& fileName);
    bool savePlanAs(const td::String& fileName);
    // Kod za slanje porukom: cijeli plan ili samo izabrano putovanje
    td::String planCode() const;
    td::String tripCode() const;
    // Primljeni plan se uvijek snima u novu datoteku, da se ne pomijesa s vlastitim
    bool createFromCode(const td::String& templateFile, const td::String& fileName, const SharedPlan& plan);
    const td::String& fileName() const { return _fileName; }
    td::String planName() const;
    static td::String defaultFileName(const char* name);
    static bool exists(const td::String& fileName);

    // Posljednja greska baze, za poruku korisniku
    const td::String& databaseError() const { return _db.getError(); }

    // Podaci
    const PlanData& data() const { return _data; }
    const PlaceCatalog& catalog() const { return _catalog; }
    const City* city(td::INT4 id) const { return findByID(_data.cities, id); }
    td::String cityName(td::INT4 id) const;
    const td::String& homeCity() const { return _homeCity; }
    void setHomeCity(const td::String& name) { _homeCity = name; }
    // Grad s kojim korisnik radi; isti je na svim ekranima za unos
    td::INT4 currentCity() const { return _currentCity; }
    void setCurrentCity(td::INT4 id);
    NextStep nextStep() const { return TripPlanner::nextStep(_data); }

    bool save(City& city) { return _db.save(city) && reload(); }
    bool save(Transport& transport) { return _db.save(transport) && reload(); }
    // Snima polazak i povratak zajedno: ili oba, ili nijedan
    bool save(Transport& outbound, Transport& inbound);
    bool save(Stay& stay) { return _db.save(stay) && reload(); }
    bool save(Transfer& transfer) { return _db.save(transfer) && reload(); }
    bool removeCity(td::INT4 id) { return _db.removeCity(id) && reload(); }
    bool removeTransport(td::INT4 id) { return _db.removeTransport(id) && reload(); }
    bool removeStay(td::INT4 id) { return _db.removeStay(id) && reload(); }
    bool removeTransfer(td::INT4 id) { return _db.removeTransfer(id) && reload(); }
    // Isti red dva puta bi samo udvostrucio prijedloge
    bool hasSame(const Transport& transport) const;
    // Dodaje opcije iz CSV-a; gradovi kojih nema u planu prave se automatski, a opcije koje vec
    // postoje preskacu. Vraca broj dodanih.
    int importTransports(const std::vector<ImportedTransport>& rows);
    City cityFromCatalog(const td::String& name) const;

    // Pretraga
    const TripFilter& filter() const { return _filter; }
    bool favoritesOnly() const { return _favoritesOnly; }
    void setFilter(const TripFilter& filter, bool favoritesOnly);
    const std::vector<Trip>& trips() const { return _trips; }
    int selectedIndex() const { return _selected; }
    const Trip* selectedTrip() const;
    void selectTrip(int index);
    void selectCheapestForCity(td::INT4 cityID);
    bool isFavorite(const Trip& trip) const;
    void toggleFavorite();
};
