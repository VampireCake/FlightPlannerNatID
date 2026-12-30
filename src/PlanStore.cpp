#include "PlanStore.h"
#include "Format.h"
#include <gui/Types.h>
#include <cstdlib>
#include <filesystem>

namespace fs = std::filesystem;

namespace
{
    // Putanje su u natID-u UTF-8, a std::filesystem na Windowsu to mora izricito znati
    fs::path toPath(const td::String& fileName)
    {
        return fs::path(reinterpret_cast<const char8_t*>(fileName.c_str()));
    }

    td::String toString(const fs::path& path)
    {
        const std::u8string text = path.u8string();
        return td::String(reinterpret_cast<const char*>(text.c_str()));
    }

    // Folder za korisnicke podatke, isti kao u verziji 0.1
    fs::path dataFolder()
    {
#if defined(_WIN32)
        if (const wchar_t* appData = _wgetenv(L"LOCALAPPDATA"); appData && *appData)
            return fs::path(appData) / "FlightPlannerNatID";
#elif defined(__APPLE__)
        if (const char* home = std::getenv("HOME"); home && *home)
            return fs::path(home) / "Library" / "Application Support" / "FlightPlannerNatID";
#else
        if (const char* data = std::getenv("XDG_DATA_HOME"); data && *data)
            return fs::path(data) / "FlightPlannerNatID";
        if (const char* home = std::getenv("HOME"); home && *home)
            return fs::path(home) / ".local" / "share" / "FlightPlannerNatID";
#endif
        return fs::temp_directory_path() / "FlightPlannerNatID";
    }

    bool copyPlan(const fs::path& from, const fs::path& to)
    {
        std::error_code error;
        if (!to.parent_path().empty())
            fs::create_directories(to.parent_path(), error);
        if (fs::equivalent(from, to, error))
            return false;
        error.clear();
        if (!fs::copy_file(from, to, fs::copy_options::overwrite_existing, error) || error)
            return false;
        // Predlozak iz instalacijskog foldera moze biti samo za citanje
        fs::permissions(to, fs::perms::owner_read | fs::perms::owner_write, fs::perm_options::add, error);
        return true;
    }
}

PlanStore::PlanStore()
: _homeCity("Sarajevo")
{
    _catalog.load(gui::getResFileName(":places"));
}

void PlanStore::notify(Change change)
{
    for (const auto& listener : _listeners)
        listener(change);
}

td::String PlanStore::defaultFileName(const char* name)
{
    return toString(dataFolder() / name);
}

bool PlanStore::exists(const td::String& fileName)
{
    std::error_code error;
    return !fileName.isEmpty() && fs::is_regular_file(toPath(fileName), error);
}

td::String PlanStore::planName() const
{
    return toString(toPath(_fileName).stem());
}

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

bool PlanStore::createPlan(const td::String& templateFile, const td::String& fileName)
{
    std::error_code error;
    if (exists(_fileName) && fs::equivalent(toPath(_fileName), toPath(fileName), error))
        return false;               // ne prepisuje se plan koji je upravo otvoren
    return copyPlan(toPath(templateFile), toPath(fileName)) && openPlan(fileName);
}

bool PlanStore::savePlanAs(const td::String& fileName)
{
    return copyPlan(toPath(_fileName), toPath(fileName)) && openPlan(fileName);
}

td::String PlanStore::planCode() const
{
    return td::String(share::encode(SharedPlan{ planName(), _data }).c_str());
}

td::String PlanStore::tripCode() const
{
    const Trip* trip = selectedTrip();
    if (!trip)
        return td::String();
    SharedPlan plan;
    plan.name = trip->city.name;
    plan.data.cities.push_back(trip->city);
    plan.data.transports = { trip->outbound, trip->inbound };
    if (trip->stay.id != 0)
        plan.data.stays.push_back(trip->stay);
    if (trip->hasArrival)
        plan.data.transfers.push_back(trip->arrival);
    if (trip->hasDeparture && !(trip->hasArrival && trip->arrival.id == trip->departure.id))
        plan.data.transfers.push_back(trip->departure);
    return td::String(share::encode(plan).c_str());
}

bool PlanStore::createFromCode(const td::String& templateFile, const td::String& fileName, const SharedPlan& plan)
{
    if (!createPlan(templateFile, fileName))
        return false;
    // Baza je prazna i ID-eve dodjeljuje redom od 1, isto kao sto su zapisani u primljenom planu
    bool ok = true;
    for (City city : plan.data.cities)
    {
        city.id = 0;
        ok = ok && _db.save(city);
    }
    for (Transport transport : plan.data.transports)
    {
        transport.id = 0;
        ok = ok && _db.save(transport);
    }
    for (Stay stay : plan.data.stays)
    {
        stay.id = 0;
        ok = ok && _db.save(stay);
    }
    for (Transfer transfer : plan.data.transfers)
    {
        transfer.id = 0;
        ok = ok && _db.save(transfer);
    }
    for (const Favorite& favorite : plan.data.favorites)
        ok = ok && _db.setFavorite(favorite, true);
    return reload() && ok;
}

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

td::String PlanStore::cityName(td::INT4 id) const
{
    const City* pCity = city(id);
    return pCity ? pCity->name : td::String();
}

void PlanStore::setCurrentCity(td::INT4 id)
{
    if (id == _currentCity || !city(id))
        return;
    _currentCity = id;
    notify(Change::City);
}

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

City PlanStore::cityFromCatalog(const td::String& name) const
{
    City result;
    result.name = name;
    if (const Place* place = _catalog.find(name))
    {
        result.country = place->country;
        result.lat = place->lat;
        result.lon = place->lon;
        result.hasPosition = true;
    }
    return result;
}

bool PlanStore::findCity(const std::vector<City>& cities, const td::String& name, City& found) const
{
    for (const City& city : cities)
        if (fmt::fold(city.name) == fmt::fold(name))
        {
            found = city;
            return true;
        }
    return false;
}

bool PlanStore::hasSame(const Transport& t) const
{
    for (const Transport& other : _data.transports)
        if (other.id != t.id && other.cityID == t.cityID && other.direction == t.direction && other.kind == t.kind &&
            other.origin == t.origin && other.destination == t.destination && other.date == t.date &&
            other.price == t.price && other.extra == t.extra)
            return true;
    return false;
}

int PlanStore::importTransports(const std::vector<ImportedTransport>& rows)
{
    int nAdded = 0;
    std::vector<City> cities = _data.cities;
    for (const ImportedTransport& row : rows)
    {
        City city;
        if (!findCity(cities, row.cityName, city))
        {
            city = cityFromCatalog(row.cityName);
            if (!_db.save(city))
                continue;
            cities.push_back(city);
        }
        Transport transport = row.transport;
        transport.id = 0;
        transport.cityID = city.id;
        if (!hasSame(transport) && _db.save(transport))
            ++nAdded;
    }
    reload();
    return nAdded;
}

void PlanStore::setFilter(const TripFilter& filter, bool favoritesOnly)
{
    _filter = filter;
    _favoritesOnly = favoritesOnly;
    search();
}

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

const Trip* PlanStore::selectedTrip() const
{
    return _selected >= 0 && _selected < static_cast<int>(_trips.size()) ? &_trips[_selected] : nullptr;
}

void PlanStore::selectTrip(int index)
{
    if (index == _selected || index < 0 || index >= static_cast<int>(_trips.size()))
        return;
    _selected = index;
    notify(Change::Selection);
}

void PlanStore::selectCheapestForCity(td::INT4 cityID)
{
    int best = -1;
    for (size_t i = 0; i < _trips.size(); ++i)
        if (_trips[i].city.id == cityID && (best < 0 || _trips[i].total < _trips[best].total))
            best = static_cast<int>(i);
    selectTrip(best);
}

bool PlanStore::isFavorite(const Trip& trip) const
{
    for (const Favorite& favorite : _data.favorites)
        if (favorite == trip.key())
            return true;
    return false;
}

void PlanStore::toggleFavorite()
{
    if (const Trip* trip = selectedTrip())
        if (_db.setFavorite(trip->key(), !isFavorite(*trip)))
            reload();
}
